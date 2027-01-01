/* =========================================================================
 * Port, not in the binary: what is seen of Rain's moves (logic/port_rain.c)
 * and of his and Noob Saibot's animalities (logic/port_animal.c). Part of
 * Particles.c.
 *
 * The pictures are the player's ("aditional textures/rain_fx", written by
 * tools/build/rain_fx.py): the orb, its splash, its drops and the lightning
 * are Mortal Kombat Trilogy HD's, with its times; the fire of the change, the
 * skull and the crack the UMK3 web game's. Each is square, its axis at the
 * centre; a unit is 0.8 of the arcade's pixels, as for Noob's. Missing files
 * draw nothing.
 * ========================================================================= */
#include "logic/port_animal.h"
#include "logic/port_friend.h"
#include "../../runtime/port_animals.h"

/* the same size for every one of them, whoever fights: the engine's pixels,
 * 64 to a unit of the world, 17 of them 16 units (ANIMAL_PX) */
#define PR_PX (17.0f / 16.0f / 64.0f)

extern float SceneTint[];
TEXTURE *limeTextureFromRGBA(const char *name, const unsigned char *rgba, int w, int h);

static TEXTURE *pr_tex(char kind, int n)
{
    static TEXTURE *cache[26][16];
    static unsigned char tried[26][16];
    int k = kind - 'a';
    char f[64];

    if (k < 0 || k >= 26 || n < 0 || n >= 16)
        return NULL;
    if (!tried[k][n]) {
        tried[k][n] = 1;
        snprintf(f, sizeof f, "rain_fx/%c%d.png", kind, n);
        cache[k][n] = lime_load_extra_texture(f);
    }
    return cache[k][n];
}

static void pr_sprite(char kind, int n, float x, float y, float z, float side,
                      int mirror, float alpha)
{
    TEXTURE *tex = pr_tex(kind, n);
    float size = side * PR_PX;

    if (tex)
        /* face_sprite puts its middle half a side past the point, in y */
        limeDrawFaceMeSprite(tex, FaceMeMatrix, x, y - size * 0.5f, z,
                             mirror ? 1.0f : 0.0f, 0.0f, mirror ? -1.0f : 1.0f, 1.0f,
                             size, 1.0f, 1.0f, 1.0f, alpha);
}

/* the picture at `t` of `n` played `ticks` each, -1 past the last */
static int pr_at(float t, const unsigned char *ticks, int n)
{
    int i, sum = 0;

    for (i = 0; i < n; i++)
        if (t < (float)(sum += ticks[i]))
            return i;
    return -1;
}

static struct { float t, x, y; int dx; } pr_bolt[6];
static struct { float t, x, y, z; } pr_splash[2];
static struct { float t, pos[3], off; int mirror; long draw; } pr_orb[2];
static int pr_live;                     /* the clocks above are set */

void port_rain_fx_reset(void)
{
    int i;

    for (i = 0; i < 6; i++)
        pr_bolt[i].t = -1.0f;
    for (i = 0; i < 2; i++) {
        pr_splash[i].t  = -1.0f;
        pr_orb[i].draw  = -100;
    }
    pr_live = 1;
}

/* the lightning at the victim's feet, dx of the engine's pixels aside */
void port_rain_fx_bolt(int victim, int dx)
{
    int i, old = 0;

    if (!pr_live)
        port_rain_fx_reset();
    for (i = 0; i < 6; i++) {
        if (pr_bolt[i].t >= 0.0f && pr_bolt[i].t < 1.5f && pr_bolt[i].dx == dx)
            return;                     /* this same one, asked for again */
        if (pr_bolt[i].t < 0.0f) {
            old = i;
            break;
        }
        if (pr_bolt[i].t > pr_bolt[old].t)
            old = i;
    }
    pr_bolt[old].t  = 0.0f;
    pr_bolt[old].dx = dx;
    pr_bolt[old].x  = pn_fighter[victim & 1][0] + (float)dx / 64.0f;
    pr_bolt[old].y  = pn_fighter[victim & 1][1];
}

/* the orb breaking on him */
void port_rain_fx_splash(int victim)
{
    const float *at = pn_fighter[victim & 1];

    if (!pr_live)
        port_rain_fx_reset();
    victim &= 1;
    if (pr_splash[victim].t >= 0.0f && pr_splash[victim].t < 1.5f)
        return;
    pr_splash[victim].t = 0.0f;
    pr_splash[victim].x = at[0];
    pr_splash[victim].y = at[1];
    pr_splash[victim].z = at[2] + 50.0f * PR_PX;
}

/* GameCode.c's object loop, each draw the orb flies: where its projectile
 * is; what strikes of it is 39 ahead (port_rain.c, rain_orb_stk) */
void port_rain_fx_orb(const float pos[3], int mirror, int side)
{
    side &= 1;
    if (!pr_live)
        port_rain_fx_reset();
    if (pn_draws - pr_orb[side].draw > 2) {
        pr_orb[side].t   = 0.0f;
        pr_orb[side].off = (pn_fighter[side ^ 1][0] >= pn_fighter[side][0] ? 39.0f : -39.0f) / 64.0f;
    }
    pr_orb[side].pos[0] = pos[0];
    pr_orb[side].pos[1] = pos[1];
    pr_orb[side].pos[2] = pos[2];
    pr_orb[side].mirror = mirror;
    pr_orb[side].draw   = pn_draws;
}

static void pr_draw_splash(int i, float step)
{
    static const unsigned char fall[6]  = { 1, 7, 7, 7, 7, 255 };
    static const unsigned char floor_[8] = { 4, 4, 4, 4, 4, 4, 4, 4 };
    float t = pr_splash[i].t, x = pr_splash[i].x, y = pr_splash[i].y, z = pr_splash[i].z;
    float up = (z - ShadowOffset) / PR_PX;
    int k, n, busy = 0;

    if (t < 24.0f) {
        pr_sprite('s', (int)(t / 4.0f), x, y, z, 170.7f, 0, 1.0f);
        busy = 1;
    }
    for (k = 0; k < 10; k++) {          /* five a side, 2..5 away, 9..12 up */
        float vx = (2.0f + (float)(k * 7 % 10) / 3.0f) * (k & 1 ? 1.0f : -1.0f);
        float vy = 9.0f + (float)(k * 3 % 10) / 3.0f;
        /* falling 0.75 a tick, to the floor */
        float down = (vy + sqrtf(vy * vy + 1.5f * up)) / 0.75f;

        if (t < down) {
            n = pr_at(t, fall, 6);
            pr_sprite('d', n < 0 ? 5 : n, x + vx * t * PR_PX, y,
                      z + (vy * t - 0.375f * t * t) * PR_PX, 42.7f, vx < 0.0f, 1.0f);
            busy = 1;
        } else if ((n = pr_at(t - down, floor_, 8)) >= 0) {
            pr_sprite('d', 6 + n, x + vx * down * PR_PX, y, ShadowOffset, 42.7f, 0, 1.0f);
            busy = 1;
        }
    }
    pr_splash[i].t = busy ? t + step : -1.0f;
}

static void pr_draw_bolt(int i, float step)
{
    static const unsigned char bolt[4]  = { 2, 2, 3, 3 };
    static const unsigned char rings[6] = { 8, 5, 5, 5, 5, 5 };
    int n = pr_at(pr_bolt[i].t, rings, 6), b = pr_at(pr_bolt[i].t, bolt, 4);
    float t = pr_bolt[i].t - 4.0f;      /* on the floor from its third */

    n = t < 0.0f ? -2 : pr_at(t, rings, 6);
    if (n >= 0)
        pr_sprite('r', n, pr_bolt[i].x, pr_bolt[i].y, ShadowOffset, 213.3f, 0, 1.0f);
    if (b >= 0)
        pr_sprite('b', b, pr_bolt[i].x, pr_bolt[i].y, ShadowOffset, 512.0f, pr_bolt[i].dx < 0, 1.0f);
    pr_bolt[i].t = n == -1 && b < 0 ? -1.0f : pr_bolt[i].t + step;
}

/* ------------------------------------------------------------ the animals */

/* the centipede's way: along the floor to the rival, up over the crack and
 * down it. `s` from where the floor is left; x from there, z over it. */
#define CP_STEP 2.0f
#define CP_N    200
#define CP_LEGS 11.0f                   /* its middle over the floor */
#define CP_TOP  58.0f                   /* so far along, its mouth is on him */
static float cp_x[CP_N], cp_z[CP_N], cp_end, cp_from;
static int   cp_back;

static void cp_build(void)
{
    float x = 0.0f, z = CP_LEGS, s = 0.0f, a;
    int i;

    for (i = 0; i < CP_N; i++, s += CP_STEP) {
        cp_x[i] = x;
        cp_z[i] = z;
        if (s < 20.0f)
            a = 45.0f * s / 20.0f;
        else if (s < 34.0f)
            a = 45.0f;
        else if (s < 82.0f)
            a = 45.0f - 135.0f * (s - 34.0f) / 48.0f;
        else
            a = -90.0f;
        a *= 3.14159265f / 180.0f;
        x += cosf(a) * CP_STEP;
        z += sinf(a) * CP_STEP;
    }
    cp_end = x;
}

static void cp_path(float along, float out[2], float way[2])
{
    float s = along - cp_from, f, dx, dz, l;
    int i;

    if (s <= 0.0f) {
        out[0] = along;
        out[1] = CP_LEGS;
        way[0] = 1.0f;
        way[1] = 0.0f;
        return;
    }
    i = (int)(s / CP_STEP);
    if (i > CP_N - 2)
        i = CP_N - 2;
    f = s / CP_STEP - (float)i;
    if (f > 1.0f)
        f = 1.0f;
    dx = cp_x[i + 1] - cp_x[i];
    dz = cp_z[i + 1] - cp_z[i];
    l  = sqrtf(dx * dx + dz * dz);
    out[0] = cp_from + cp_x[i] + dx * f;
    out[1] = cp_z[i] + dz * f;
    way[0] = dx / l;
    way[1] = dz / l;
}

/* coming out it goes the same way the other way round, on its feet */
static void cp_path_back(float along, float out[2], float way[2])
{
    cp_path(-along, out, way);
}

static float pr_ease(float t)
{
    t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
    return t * t * (3.0f - 2.0f * t);
}

/* a soft dark round on the floor under it */
static void pr_shadow(float x, float y, float w, float h)
{
    static TEXTURE *tex;
    float at[3];

    if (!tex) {
        unsigned char *b = calloc(1, 64 * 64 * 4);
        int i, j;

        if (!b)
            return;
        for (j = 0; j < 64; j++)
            for (i = 0; i < 64; i++) {
                float u = ((float)i - 31.5f) / 31.5f, v = ((float)j - 31.5f) / 31.5f;
                float a = 1.0f - u * u - v * v;
                b[4 * (64 * j + i) + 3] = (unsigned char)(a > 0.0f ? 130.0f * a : 0.0f);
            }
        tex = limeTextureFromRGBA("port:animal-shadow", b, 64, 64);
        free(b);
        if (!tex)
            return;
    }
    at[0] = x;
    at[1] = y;
    at[2] = ShadowOffset + 0.01f;
    port_animal_picture(tex, at, w * PR_PX, h * PR_PX, 0.0f, 1, 1.0f);
}

static void pr_elephant(float t, const float at[3], int dir)
{
    /* the tick and the pose it is in by then (tools/build/animals.py) */
    static const short key[][2] = {
        { 104, 0 }, { 112, 4 }, { 120, 5 }, { 128, 6 }, { 136, 7 }, { 142, 7 },
        { 150, 8 }, { 158, 9 }, { 165, 10 }, { 172, 11 }, { 179, 12 }, { 185, 13 },
        { 207, 13 }, { 211, 14 }, { 215, 15 }, { 224, 15 }, { 230, 16 }, { 238, 17 },
        { 246, 18 }, { 254, 19 }, { 264, 0 }
    };
    const int n = (int)(sizeof key / sizeof key[0]);
    int i, a, b;
    float mix;

    if (t < (float)key[0][0] || t >= (float)key[n - 1][0]) {
        float s = (t < 104.0f ? 104.0f - t : t - 264.0f) / 14.0f;  /* swaying */

        i   = (int)s;
        a   = i % 4;
        b   = (i + 1) % 4;
        mix = s - (float)i;
    } else {
        for (i = 0; i < n - 2 && t >= (float)key[i + 1][0]; i++)
            ;
        a   = key[i][1];
        b   = key[i + 1][1];
        mix = (t - (float)key[i][0]) / (float)(key[i + 1][0] - key[i][0]);
    }
    pr_shadow(at[0], at[1], 190.0f, 90.0f);
    port_elephant_draw(at, dir, PR_PX, a, b, mix);
}

static void pr_centipede(float t, const float at[3], int dir, float far_)
{
    float head, legs, bite, deep;

    cp_from = far_ - cp_end;
    bite = cp_from + CP_TOP;
    deep = cp_from + 240.0f;            /* all of it is under the floor */
    if (t < (float)CEN_OUT) {
        float from = bite < 50.0f ? bite : 50.0f;

        if (t < (float)CEN_DIVE)
            head = from + (bite - from) * pr_ease((t - CEN_CRAWL) / (float)(CEN_BITE - CEN_CRAWL));
        else
            head = bite + (deep - bite) * pr_ease((t - CEN_DIVE) / (float)(CEN_EATEN - CEN_DIVE));
        if (t >= (float)CEN_BITE && t < (float)CEN_DIVE)
            head += 1.5f * sinf(t * 1.1f);      /* worrying him */
        legs = head / 5.0f + t / 12.0f;
        if (t < (float)CEN_EATEN)
            port_centipede_draw(at, dir, PR_PX, head,
                                t >= (float)(CEN_BITE - 14) && t < (float)CEN_BITE ? 1.0f : 0.0f,
                                legs, cp_path);
    } else {
        /* back over the floor, its mouth where he stood and past it */
        deep = cp_from + 125.0f;        /* its mouth just under the crack */
        head = deep + (-50.0f - deep) * pr_ease((t - CEN_OUT) / (float)(CEN_BACK - CEN_OUT));
        port_centipede_draw(at, dir, PR_PX, -head, 0.0f, t / 3.0f, cp_path_back);
    }
}

/* what the logic says (port_animal), smoothed between its ticks */
static void port_animals_draw(float step)
{
    static float clock;
    const PORTANIMAL *a = &port_animal;
    int back = a->kind == ANIMAL_ELEPHANT ? ELE_BACK : CEN_BACK, i;
    float t, far_, at[3], floor_[3], x0, y;

    if (a->kind == ANIMAL_NONE)
        return;
    if (cp_end == 0.0f)
        cp_build();
    clock += step;
    if (clock < (float)a->t || clock > (float)a->t + 1.0f)
        clock = clock < (float)a->t || clock > (float)a->t + 2.0f ? (float)a->t : (float)a->t + 1.0f;
    t    = clock;
    y    = pn_fighter[a->side & 1][1];
    x0   = (float)a->x / 64.0f;
    far_ = (float)(a->vx - a->x) * (float)a->dir * 16.0f / 17.0f;
    at[0] = x0;
    at[1] = y;
    at[2] = ShadowOffset;

    limeEnableAlphaBlending_Basic();
    if (a->kind == ANIMAL_CENTIPEDE && t >= (float)CEN_HOLE) {
        float open = pr_ease((t - CEN_HOLE) / 14.0f)
                     * (1.0f - pr_ease((t - (float)(CEN_BACK - 24)) / 20.0f));

        floor_[0] = (float)a->vx / 64.0f;
        floor_[1] = y;
        floor_[2] = ShadowOffset + 0.012f;
        if (open > 0.02f)
            port_animal_picture(pr_tex('t', 0), floor_, 132.0f * open * PR_PX,
                                330.0f * open * PR_PX, 0.0f, 1, 1.0f);
        if (t >= (float)CEN_SKULL) {    /* out of it, rolling toward Noob */
            float r = t - CEN_SKULL, run = r < 38.0f ? r : 38.0f;
            float go = 76.0f * (1.0f - (1.0f - run / 38.0f) * (1.0f - run / 38.0f));

            floor_[0] -= (float)a->dir * go * PR_PX;
            floor_[2] = ShadowOffset + (11.0f + (r < 16.0f ? 26.0f * sinf(r * 0.19635f) : 0.0f)) * PR_PX;
            port_animal_picture(pr_tex('k', 0), floor_, 32.0f * PR_PX, 32.0f * PR_PX,
                                (float)a->dir * go / 11.0f, 0, 1.0f);
        }
    }
    if (t >= (float)(CHANGE_IN + CHANGE_SWAP) && t < (float)(back + CHANGE_SWAP)) {
        if (a->kind == ANIMAL_ELEPHANT)
            pr_elephant(t, at, a->dir);
        else
            pr_centipede(t, at, a->dir, far_);
    }
    limeDisableDepthTest();
    limeEnableAlphaBlending_Basic();
    if (a->kind == ANIMAL_ELEPHANT && t >= (float)ELE_CATCH && t < (float)ELE_GONE) {
        /* the ball of water about the rival, on the trunk's end */
        const float *him = pn_fighter[(a->side & 1) ^ 1];
        float grow = 0.5f + 0.5f * pr_ease((t - ELE_CATCH) / 8.0f);

        /* see-through: he is in it */
        floor_[0] = him[0] + (float)a->dir * 38.0f * PR_PX;
        floor_[1] = him[1] - 50.0f * PR_PX;
        floor_[2] = him[2] + 64.0f * PR_PX;
        port_animal_picture(pr_tex('o', 6 + (int)(t / 3.0f) % 5), floor_, 250.0f * grow * PR_PX,
                            250.0f * grow * PR_PX, 0.0f, 0, 0.5f);
        limeDisableDepthTest();
        limeEnableAlphaBlending_Basic();
    }
    for (i = 0; i < 2; i++) {
        float f = t - (float)(i ? back : CHANGE_IN);

        if (f < 0.0f || f >= (float)CHANGE_LEN)
            continue;
        pr_sprite('f', (int)(f / 3.0f), pn_fighter[a->side & 1][0], y, ShadowOffset, 400.0f, 0, 1.0f);
        if (a->kind == ANIMAL_ELEPHANT && fabsf(pn_fighter[a->side & 1][0] - x0) > 0.45f)
            pr_sprite('f', (int)(f / 3.0f), x0, y, ShadowOffset, 400.0f, 1, 1.0f);
    }
}

/* ------------------------------------------------ the two friendships
 *
 * Logic in port_friend.c. Everything is worked out from the clock alone, so
 * nothing of it has to be kept: what falls where is the same every time. */
#define PF_NEAR (-45.0f)        /* the lane, in units, before the fighters */

static int pf_rand(int i, int salt, int n)
{
    unsigned h = (unsigned)(i * 7919 + salt * 104729 + 12345);

    h ^= h >> 7;
    h *= 2654435761u;
    h ^= h >> 15;
    return (int)(h % (unsigned)n);
}

static void pf_flowers(const PORTFRIEND *f, float t, float y)
{
    float vx = (float)f->vx / 64.0f, p[3];
    int i;

    for (i = 0; i < 16; i++) {          /* half before him, half behind */
        static const short born[16] = { 4, 8, 16, 24, 28, 40, 44, 52,
                                        60, 68, 72, 84, 92, 100, 108, 116 };
        float a = t - 130.0f - (float)born[i], n;
        int k, front = i & 1;

        if (a < 0.0f)
            continue;
        n = a / 6.0f;
        k = n >= 6.0f ? 6 : (int)n;
        p[0] = vx + (float)((i * 5 % 16) * 9 - 68 + pf_rand(i, 1, 7)) * 1.25f * PR_PX;
        p[1] = y + (front ? -44.0f - (float)pf_rand(i, 2, 18)
                          : 40.0f + (float)pf_rand(i, 2, 18)) * PR_PX;
        p[2] = ShadowOffset;
        port_flower_draw(p, pf_rand(i, 3, 2) ? 1 : -1, PR_PX * 0.88f, i % 3,
                         k, k < 6 ? k + 1 : 6, n - (float)k);
    }
    limeEnableAlphaBlending_Basic();
    for (i = 0; i * 3 < FRIEND_RAIN_LEN; i++) {
        float a = t - 3.0f * (float)i, down;

        if (a < 0.0f || a > 97.0f)
            continue;
        p[0] = vx + (float)((pf_rand(i, 4, 7) - pf_rand(i, 5, 7)) * 8) * 1.25f * PR_PX;
        p[1] = y + (float)(pf_rand(i, 6, 90) - 45) * PR_PX;
        down = 2.0f * a + 0.2f * a * a;         /* of 320, in the arcade's */
        if (down < 320.0f) {
            p[2] = ShadowOffset + (320.0f - down + 8.0f) * 1.25f * PR_PX;
            port_animal_picture(pr_tex('w', 0), p, 13.0f * PR_PX,
                                (22.0f + 0.12f * down) * PR_PX, 0.0f, 0, 1.0f);
            continue;
        }
        a -= 35.3f;
        if (a < 6.0f) {
            p[2] = ShadowOffset + 7.0f * PR_PX;
            port_animal_picture(pr_tex('w', 1), p, 15.0f * PR_PX, 15.0f * PR_PX, 0.0f, 0, 0.8f);
        } else if (a < 60.0f) {
            p[2] = ShadowOffset + 0.006f + 0.0001f * (float)(i % 20);
            port_animal_picture(pr_tex('w', 2), p, 24.0f * PR_PX, 15.0f * PR_PX, 0.0f, 1,
                                a < 36.0f ? 0.75f : 0.75f * (60.0f - a) / 24.0f);
        }
    }
}

static void pf_shadow(float x, float y, float side, float alpha)
{
    float p[3];

    p[0] = x;
    p[1] = y;
    p[2] = ShadowOffset + 0.005f;
    limeEnableAlphaBlending_Basic();
    port_animal_picture(pr_tex('w', 3), p, side * PR_PX, side * 0.7f * PR_PX, 0.0f, 1, alpha);
}

static void pf_bowls(const PORTFRIEND *f, float t, float y)
{
    float p[3], d = (float)f->dir, r = t - (float)FRIEND_ROLL;
    int i;

    for (i = 0; i < FRIEND_PINS; i++) {
        static const signed char row[FRIEND_PINS] = { 0, 1, 2, 1, 0 };
        float x = (float)(f->pins + f->dir * i * FRIEND_PIN_GAP) / 64.0f;
        float lane = y + (PF_NEAR - 16.0f * (float)(row[i] - 1)) * PR_PX;
        float a = t - (float)port_friend_pin_hit(i), up, tall = 1.0f, turn = 0.0f;

        if (a <= 0.0f) {                /* rises out of the floor */
            tall = t < 12.0f ? 0.08f * t + 0.02f : 1.0f;
            p[2] = ShadowOffset;
            pf_shadow(x, lane, 26.0f, 0.8f * tall);
            p[0] = x;
            p[1] = lane;
            port_pin_draw(p, PR_PX, 0.0f, 0.0f, tall);
            continue;
        }
        {
            float vx = 0.5f * (float)(pf_rand(i, 11, 7) - pf_rand(i, 12, 7));
            float vy = 7.0f + (float)pf_rand(i, 13, 7), land = 2.0f * vy / 0.5f + 2.5f;
            float b = a < land ? a : land;

            x += vx * b * 1.25f * PR_PX;
            up = (20.0f + vy * b - 0.25f * b * b) * 1.25f;
            turn = -d * a * 0.349f;
            if (a >= land) {            /* lies */
                up = 9.5f;
                turn = (pf_rand(i, 14, 2) ? 1.0f : -1.0f)
                       * (82.0f + (float)pf_rand(i, 15, 16)) * 0.01745f;
            } else if (up < 9.5f)
                up = 9.5f;
        }
        pf_shadow(x, lane, a < 1.0f ? 26.0f : 44.0f, up > 60.0f ? 0.25f : 0.7f);
        p[0] = x;
        p[1] = lane;
        p[2] = ShadowOffset + up * PR_PX;
        port_pin_draw(p, PR_PX, turn, 30.0f, 1.0f);
    }

    if (r < 110.0f) {                   /* the ball: his hand, then the lane */
        float go = r <= 0.0f ? 0.0f : r >= 6.0f ? 1.0f : r / 6.0f;

        p[0] = (float)f->x / 64.0f
               + d * (-34.0f * (1.0f - go) * PR_PX + (r > 0.0f ? r * (float)FRIEND_SPEED / 64.0f : 0.0f));
        p[1] = y + PF_NEAR * go * PR_PX - 24.0f * (1.0f - go) * PR_PX;
        p[2] = ShadowOffset + (15.8f + 56.0f * (1.0f - go) * (1.0f - go)) * PR_PX;
        pf_shadow(p[0], p[1], 40.0f, 0.3f + 0.5f * go);
        port_ball_draw(p, PR_PX, r > 0.0f ? d * r * 0.2094f : 0.0f);
    }
}

static void port_friends_draw(float step)
{
    static float clock;
    const PORTFRIEND *f = &port_friend;
    float y;

    if (f->kind == FRIEND_NONE)
        return;
    clock += step;
    if (!f->over && (clock < (float)f->t || clock > (float)f->t + 1.0f))
        clock = clock < (float)f->t || clock > (float)f->t + 2.0f ? (float)f->t : (float)f->t + 1.0f;
    y = pn_fighter[f->side & 1][1];
    limeEnableAlphaBlending_Basic();
    if (f->kind == FRIEND_FLOWERS)
        pf_flowers(f, clock, y);
    else
        pf_bowls(f, clock, y);
    limeDisableDepthTest();
    limeEnableAlphaBlending_Basic();
}

void port_rain_fx_draw(void)
{
    float step = GamePaused ? 0.0f : 1.0f / limeFPSScaleFactor;
    int i;

    if (!pr_live)
        port_rain_fx_reset();
    port_animals_draw(step);
    port_friends_draw(step);
    limeEnableAlphaBlending_Basic();
    for (i = 0; i < 6; i++)
        if (pr_bolt[i].t >= 0.0f)
            pr_draw_bolt(i, step);
    for (i = 0; i < 2; i++) {
        /* asked for in this draw: pn_draws goes up after it */
        if (pn_draws - pr_orb[i].draw <= 1) {
            int n = (int)(pr_orb[i].t / 3.0f);

            pr_sprite('o', n < 11 ? n : 6 + (n - 6) % 5, pr_orb[i].pos[0] + pr_orb[i].off,
                      pr_orb[i].pos[1], pr_orb[i].pos[2] + 50.0f * PR_PX, 85.3f,
                      pr_orb[i].off < 0.0f, 1.0f);
            pr_orb[i].t += step;
        }
        if (pr_splash[i].t >= 0.0f)
            pr_draw_splash(i, step);
    }
}
