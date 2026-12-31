/* hud_bars.c -- the Godot version's own bars of a fight: health, the run and
 * the fighter's eyes with a fire burning behind them. Port, not in the binary;
 * the values are DrawPlayerPlate's (GameCode.c), which draws HUD_TPAGE.PNG in
 * every other build.
 *
 * Laid out as Mortal Kombat Trilogy's (Mary's pictures): a long bar whose inner
 * end leans, a short one under it, and a leaning window with his eyes. It is
 * all drawn from shapes, so it is as sharp as the screen. */
#ifdef UMK3_GODOT

#include <math.h>
#include <stdlib.h>
#include <string.h>

void limeFillQuadGrad(const float *xy, const float *c);
void limeTexQuadGrad(void *t, const float *xy, const float *uv, const float *c);
void *limeTextureFromRGBA(const char *key, const unsigned char *rgba, int w, int h);
double plat_time(void);
void *lime_load_extra_texture(const char *file);

#define LEAN 0.74f                      /* every leaning end: so much across by one down */

/* ---------------------------------------------------------------- the fire */

#define FW 128
#define FH 64
#define FCOLS 4
#define FROWS 8
#define FRAMES (FCOLS * FROWS)
#define FIRE_FPS 15.0

static void *g_fire, *g_digits, *g_coin;

static float lattice(int x, int y, int seed)
{
    unsigned h = (unsigned)x * 374761393u + (unsigned)y * 668265263u + (unsigned)seed * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (float)((h ^ (h >> 16)) & 0xffff) / 65535.0f;
}

static float noise(float x, float y, int py, int seed)  /* the same again every `py` upwards */
{
    int xi = (int)floorf(x), yi = (int)floorf(y), y0 = ((yi % py) + py) % py, y1 = (y0 + 1) % py;
    float fx = x - xi, fy = y - yi;
    fx = fx * fx * (3 - 2 * fx);
    fy = fy * fy * (3 - 2 * fy);
    return (lattice(xi, y0, seed) * (1 - fx) + lattice(xi + 1, y0, seed) * fx) * (1 - fy)
         + (lattice(xi, y1, seed) * (1 - fx) + lattice(xi + 1, y1, seed) * fx) * fy;
}

static unsigned char tone(float v) { return (unsigned char)(v <= 0 ? 0 : v >= 1 ? 255 : v * 255); }

/* Two seconds of it that join their own beginning: each layer climbs a whole
 * number of its periods. */
static void fire_make(void)
{
    const int W = FW * FCOLS, H = FH * FROWS;
    unsigned char *px = (unsigned char *)malloc((size_t)W * H * 4);
    int f, x, y;

    if (!px)
        return;
    for (f = 0; f < FRAMES; f++) {
        float t = (float)f / FRAMES;
        for (y = 0; y < FH; y++)
            for (x = 0; x < FW; x++) {
                unsigned char *p = px + ((size_t)(f / FCOLS * FH + y) * W + f % FCOLS * FW + x) * 4;
                float u = (float)x / FH, v = (float)y / FH;     /* v 0 the top */
                float bend = noise(u * 2.2f, v * 1.6f + t * 4, 4, 5) - 0.5f;
                float a = noise((u + bend * 0.34f) * 3.4f, v * 1.9f + t * 5, 5, 1);
                float b = noise((u + bend * 0.40f) * 7.5f, v * 3.6f + t * 11, 11, 2);
                float c = noise((u + bend * 0.30f) * 15.f, v * 7.0f + t * 23, 23, 3);
                float n = a * 0.52f + b * 0.32f + c * 0.16f;
                float heat = (n - 0.47f) * 2.7f + v * v * 0.62f + 0.20f;
                heat = heat < 0 ? 0 : heat > 1.15f ? 1.15f : heat;
                p[0] = tone(heat * 2.1f);
                p[1] = tone(heat * heat * 1.02f);
                p[2] = tone((heat - 0.72f) * 0.9f);
                p[3] = tone(heat * 2.4f);
            }
    }
    g_fire = limeTextureFromRGBA("hud:fire", px, W, H);
    free(px);
}

void hud_bars_ready(void)
{
    static int asked;

    if (!g_fire)
        fire_make();
    if (!asked) {
        asked = 1;
        g_digits = lime_load_extra_texture("ui/hud_digits.png");
        g_coin = lime_load_extra_texture("ui/hud_coin.png");
    }
}

/* --------------------------------------------------------------- the shapes */

typedef struct { float edge, dir, s; } SIDE;    /* x is measured from the player's edge inwards */

static void quad4(const SIDE *k, float x0, float x1, float x2, float x3, float y0, float y1,
                  const float *top, const float *low)
{                                       /* along the top, then back along the foot */
    float xy[8] = { k->edge + k->dir * x0 * k->s, y0 * k->s, k->edge + k->dir * x1 * k->s, y0 * k->s,
                    k->edge + k->dir * x2 * k->s, y1 * k->s, k->edge + k->dir * x3 * k->s, y1 * k->s };
    float c[16];
    memcpy(c, top, 16); memcpy(c + 4, top, 16);
    memcpy(c + 8, low, 16); memcpy(c + 12, low, 16);
    limeFillQuadGrad(xy, c);
}

/* the part of a bar up to `x` at its top, its end leaning, nothing before x0 */
static void fill(const SIDE *k, float x0, float x, float y0, float y1, const float *top, const float *low)
{
    float b = x - (y1 - y0) * LEAN;

    if (x <= x0)
        return;
    if (b < x0) {                       /* its last corner: a triangle */
        float y = y0 + (x - x0) / LEAN, m[4];
        int i;
        for (i = 0; i < 4; i++)
            m[i] = top[i] + (low[i] - top[i]) * (y - y0) / (y1 - y0);
        quad4(k, x0, x, x0, x0, y0, y, top, m);
        return;
    }
    quad4(k, x0, x, b, x0, y0, y1, top, low);
}

/* and the rest of it, from `x` to its end */
static void gone(const SIDE *k, float x0, float x, float x1, float y0, float y1, const float *top, const float *low)
{
    float y = y0 + (x - x0) / LEAN, m[4];
    int i;

    if (x >= x1)
        return;
    if (y >= y1) {
        quad4(k, x, x1, x1 - (y1 - y0) * LEAN, x - (y1 - y0) * LEAN, y0, y1, top, low);
        return;
    }
    for (i = 0; i < 4; i++)
        m[i] = top[i] + (low[i] - top[i]) * (y - y0) / (y1 - y0);
    if (y > y0)
        quad4(k, x, x1, x1 - (y - y0) * LEAN, x0, y0, y, top, m);
    quad4(k, x0, x1 - (y - y0) * LEAN, x1 - (y1 - y0) * LEAN, x0, y, y1, m, low);
}

/* a line with soft sides, `w` wide: no stairs on the leaning ones */
static void line(const SIDE *k, float x0, float y0, float x1, float y1, float w, const float *c0, const float *c1)
{
    float ax = k->edge + k->dir * x0 * k->s, ay = y0 * k->s, bx = k->edge + k->dir * x1 * k->s, by = y1 * k->s;
    float dx = bx - ax, dy = by - ay, len = sqrtf(dx * dx + dy * dy), nx, ny;
    float h = w * k->s * 0.5f, at[4];
    int i;

    if (len <= 0)
        return;
    dx /= len; dy /= len; nx = -dy; ny = dx;
    ax -= dx * h; ay -= dy * h; bx += dx * h; by += dy * h;     /* the corners meet */
    at[0] = -h - 0.7f; at[1] = -h + 0.3f; at[2] = h - 0.3f; at[3] = h + 0.7f;
    if (at[1] > at[2])
        at[1] = at[2] = 0;
    for (i = 0; i < 3; i++) {
        float a0 = i == 0 ? 0 : 1, a1 = i == 2 ? 0 : 1;
        float xy[8] = { ax + nx * at[i], ay + ny * at[i], bx + nx * at[i], by + ny * at[i],
                        bx + nx * at[i + 1], by + ny * at[i + 1], ax + nx * at[i + 1], ay + ny * at[i + 1] };
        float c[16] = { c0[0], c0[1], c0[2], c0[3] * a0, c1[0], c1[1], c1[2], c1[3] * a0,
                        c1[0], c1[1], c1[2], c1[3] * a1, c0[0], c0[1], c0[2], c0[3] * a1 };
        limeFillQuadGrad(xy, c);
    }
}

static const float SHADOW[4] = { 0.02f, 0.0f, 0.0f, 0.62f };
static const float GOLD_HI[4] = { 1.0f, 0.86f, 0.52f, 1.0f }, GOLD_LO[4] = { 0.62f, 0.38f, 0.12f, 1.0f };

/* gold round a leaning shape, over a dark edge that parts it from the stage */
static void frame(const SIDE *k, float x0, float x1, float y0, float y1, float w)
{
    float x2 = x1 - (y1 - y0) * LEAN;
    int i;

    for (i = 0; i < 2; i++) {
        const float *hi = i ? GOLD_HI : SHADOW, *lo = i ? GOLD_LO : SHADOW;
        float t = i ? w : w + 1.2f;
        line(k, x0, y0, x1, y0, t, hi, hi);
        line(k, x0, y1, x2, y1, t, lo, lo);
        line(k, x0, y0, x0, y1, t, hi, lo);
        line(k, x1, y0, x2, y1, t, hi, lo);
    }
}

/* one bar: what is left of it over what is gone, lit along its top */
void hud_bar(float edge, float dir, float s, float x0, float x1, float y0, float y1, float left, int kind)
{
    static const float tone_[2][3][4] = {
        { { 0.25f, 0.35f, 0.60f, 0.86f }, { 0.10f, 0.16f, 0.41f, 0.86f }, { 0.04f, 0.06f, 0.20f, 0.86f } },     /* health */
        { { 0.42f, 0.68f, 0.32f, 0.92f }, { 0.15f, 0.46f, 0.13f, 0.92f }, { 0.04f, 0.21f, 0.05f, 0.92f } },     /* the run */
    };
    static const float gone_hi[4] = { 0.40f, 0.11f, 0.10f, 0.95f }, gone_lo[4] = { 0.17f, 0.04f, 0.04f, 0.95f };
    static const float shine[4] = { 1, 1, 1, 0.20f }, none[4] = { 1, 1, 1, 0.0f }, hot[4] = { 0.80f, 0.86f, 0.95f, 0.75f };
    const float (*c)[4] = tone_[kind != 0];
    SIDE k = { edge, dir, s };
    float mid = y0 + (y1 - y0) * 0.42f, x;

    left = left < 0 ? 0 : left > 1 ? 1 : left;
    x = x0 + (x1 - x0) * left;
    gone(&k, x0, x, x1, y0, y1, gone_hi, gone_lo);   /* only where he has lost it: his is seen through */
    if (left > 0) {
        fill(&k, x0, x, y0, mid, c[0], c[1]);
        fill(&k, x0, x - (mid - y0) * LEAN, mid, y1, c[1], c[2]);
        fill(&k, x0, x - 0.5f, y0 + 0.4f, y0 + (y1 - y0) * 0.34f, shine, none);
        if (left < 1 && x - (y1 - y0) * LEAN > x0)
            line(&k, x, y0, x - (y1 - y0) * LEAN, y1, 0.8f, hot, hot);
    }
    frame(&k, x0, x1, y0, y1, 0.8f);
}

/* the window: the fire, and his eyes before it (a picture of 288 x 120) */
void hud_eyes(float edge, float dir, float s, float x0, float y0, float y1, void *eyes)
{
    static const float back_hi[4] = { 0.10f, 0.01f, 0.01f, 1 }, back_lo[4] = { 0.42f, 0.07f, 0.01f, 1 };
    static const float foot[4] = { 0, 0, 0, 0.55f }, none[4] = { 0, 0, 0, 0 };
    SIDE k = { edge, dir, s };
    const float h = y1 - y0, pic = h * 288.0f / 120.0f, w = pic + h * 0.6f, x1 = x0 + w, x2 = x1 - h * LEAN;
    float xy[8] = { edge + dir * x0 * s, y0 * s, edge + dir * x1 * s, y0 * s,
                    edge + dir * x2 * s, y1 * s, edge + dir * x0 * s, y1 * s };
    float white[16];
    int i;

    hud_bars_ready();
    for (i = 0; i < 16; i++)
        white[i] = 1.0f;
    quad4(&k, x0, x1, x2, x0, y0, y1, back_hi, back_lo);
    if (g_fire) {                       /* a frame and the next, one over the other */
        double t = plat_time() * FIRE_FPS + (dir < 0 ? 13.0 : 0.0);
        int f = (int)fmod(t, FRAMES), n;
        float part = (float)(t - floor(t));
        for (n = 0; n < 2; n++) {
            int g = (f + n) % FRAMES;
            float u0 = (g % FCOLS * FW + 1.0f) / (FW * FCOLS), v0 = (g / FCOLS * FH + 1.0f) / (FH * FROWS);
            float du = (FW - 2.0f) / (FW * FCOLS), dv = (FH - 2.0f) / (FH * FROWS);
            float uv[8] = { u0, v0, u0 + du, v0, u0 + du * (x2 - x0) / w, v0 + dv, u0, v0 + dv };
            if (n)
                for (i = 0; i < 4; i++)
                    white[i * 4 + 3] = part;
            limeTexQuadGrad(g_fire, xy, uv, white);
        }
        for (i = 0; i < 4; i++)
            white[i * 4 + 3] = 1.0f;
    }
    if (eyes) {
        const float cut = (x1 - (x0 + pic)) / LEAN;     /* how far down his picture is whole */
        const float foot_u = 0.004f + 0.992f * (x2 - x0) / pic, y = y0 + cut;
        float at[8] = { xy[0], xy[1], edge + dir * (x0 + pic) * s, y0 * s,
                        edge + dir * (x0 + pic) * s, y * s, xy[0], y * s };
        float uv[8] = { 0.004f, 0.01f, 0.996f, 0.01f, 0.996f, 0.01f + 0.98f * cut / h, 0.004f, 0.01f + 0.98f * cut / h };
        limeTexQuadGrad(eyes, at, uv, white);
        at[1] = at[3] = y * s; at[4] = xy[4]; at[5] = at[7] = y1 * s;
        uv[1] = uv[3] = uv[5]; uv[4] = foot_u; uv[5] = uv[7] = 0.99f;
        limeTexQuadGrad(eyes, at, uv, white);
    }
    quad4(&k, x0, x2 + h * 0.25f * LEAN, x2, x0, y1 - h * 0.25f, y1, none, foot);
    frame(&k, x0, x1, y0, y1, 0.9f);
}

/* A player's: `half` is half the screen in the HUD's units, the clock in its
 * middle. `boxed` 0 is TAG TEAM's, whose portraits and partners have the edge
 * and what is under the bars. */
void hud_player(float edge, float dir, float s, float half, float health, float run, int boxed, void *eyes)
{
    /* as thin and as long as Mortal Kombat X's (Mary's picture): right up to the clock */
    float x0 = boxed ? 9.0f : 19.0f;

    hud_bar(edge, dir, s, x0, half - 17.0f, 8.0f, 14.0f, health, 0);
    hud_bar(edge, dir, s, x0, x0 + 96.0f, 15.8f, 19.4f, run, 1);
    if (boxed)
        hud_eyes(edge, dir, s, x0, 21.5f, 43.5f, eyes);
}

/* The clock, in the figures of tools/art/hud_art.py, and the coin of a round
 * won; 0 when its picture is not there, and the game's own is drawn. */
int hud_clock(float cx, float s, int value)
{
    static const float white[16] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };
    char t[8];
    int n = 0, i, v = value < 0 ? 0 : value > 999 ? 999 : value;
    float h = 20.0f, step, x;

    if (!g_digits)
        return 0;
    do
        t[n++] = (char)(v % 10);        /* the last figure first */
    while ((v /= 10) && n < 8);
    if (n > 2)
        h *= 0.72f;
    step = h * 0.61f;
    x = cx + step * s * (n - 2) * 0.5f;
    for (i = 0; i < n; i++, x -= step * s) {
        float w = h * 0.75f * s, y0 = (15.0f - h * 0.5f) * s, a = x + (step * s - w) * 0.5f;
        float xy[8] = { a, y0, a + w, y0, a + w, y0 + h * s, a, y0 + h * s };
        float u0 = (t[i] * 96.0f + 0.5f) / 960.0f, u1 = (t[i] * 96.0f + 95.5f) / 960.0f;
        float uv[8] = { u0, 0.004f, u1, 0.004f, u1, 0.996f, u0, 0.996f };
        limeTexQuadGrad(g_digits, xy, uv, white);
    }
    return 1;
}

int hud_coin(float x, float y, float size)
{
    static const float white[16] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };
    static const float uv[8] = { 0.002f, 0.002f, 0.998f, 0.002f, 0.998f, 0.998f, 0.002f, 0.998f };
    float xy[8] = { x, y, x + size, y, x + size, y + size, x, y + size };

    if (!g_coin)
        return 0;
    limeTexQuadGrad(g_coin, xy, uv, white);
    return 1;
}

#endif
