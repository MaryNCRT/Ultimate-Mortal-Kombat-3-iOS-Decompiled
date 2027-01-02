/* SPDX-License-Identifier: GPL-2.0-or-later
 *
 * hd_rig.c -- a model that moves with its own skeleton. Port, not in the
 * binary.
 *
 * HD MODELS' fighters (docs/mods/HD-MODELS.md) come with about two hundred
 * bones, face, fingers and clothes among them, and with an idle of their own.
 * The launcher writes them beside the skin as <skin>.hdrig (its layout is in
 * launcher/app/ui/src/lib/mods/hdrig.js). Each time the fighter is posed:
 *
 *   in a move    every bone turned as the fighter's bone it follows, but at
 *                its own distance from the bone above: the move is the
 *                game's, the body the model's, and nothing stretches
 *   in stance    the model's own animation instead, eased in and out
 *   walking      its own too, ahead, back or running, as far on as the ground
 *                he has covered, so the feet do not slide
 *   the face     its own animation, all the time
 *
 * and the mesh is skinned here with all of them. Only what is drawn changes:
 * no bone the fight looks at is touched, so an online fight may use it. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../decomp/lime/lime.h"
#include "hd_rig.h"
#include "hd_cloth.h"
#include "xmas_hat.h"

extern float ShadowOffset;             /* the stage's floor */
#include "mods.h"

/* RenderScene.c */
const void *port_own_skin(const void *skin);     /* Players.c */
const void *port_own_pose(const void *skin, long frame);
int port_scene_whip(const void *scene, long frame, const float from[3], float (*out)[3], int n);
double plat_time(void);
extern int port_tick_unseen;            /* game_main.c: another tick follows in this frame */
extern umk3_long GamePaused;
extern umk3_long DoIntro;
extern int port_hdcloth_calm;           /* hd_cloth.c */

#define EASE 0.12f                      /* seconds into and out of the idle */
#define MANE 12                         /* bones of the hair that hangs from the head */
#define BONES 1024
#define CLIPS 64
/* clips' kinds past the walks', as in hdrig.js: 5 a move once, 6 and 7 on a
 * spear, then */
enum { THROWN = 8, DOWN, UP, HELD, LYING, FACE, LEVEL, MADE };
#define MOOD 0.08f                      /* into and out of such a face */
#define QUICK 0.05f                     /* the same, into a move played once */
/* the game's own time (Rig.timed): into a blow at once, for it to
 * land when the game's does; out of it as fast as the game's own is out */
#define STRIKE 0.034f
#define SETTLE 0.067f

typedef struct { float r[9], t[3]; } Mat;
typedef struct { float q[4], t[3]; } Loc;
typedef struct {
    int32_t parent, follows, joint;
    Loc rest, rel;                      /* from the file, as they are in it */
} Bone;
typedef struct { float p[3]; uint16_t b[4]; float w[4]; } Vert;
typedef struct {
    uint32_t kind, frames, bones;
    float fps;                          /* kind 2 on: a whole turn's way ahead; 5 on: turns a second */
    const uint32_t *bone;
    const Loc *key;
} Clip;
typedef struct { uint32_t clip, first, last; } Run;
/* Mortal Kombat 11's faces are not moved by bones: each is a list of points and
 * how far each goes. How much of one there is, is how far its bone (one that
 * holds nothing) is from its place, against `unit`, so a face comes and goes
 * and is mixed as every other does */
typedef struct { uint32_t v; float d[3]; } Moved;
typedef struct { int32_t bone; float unit; uint32_t n; const Moved *at; } Morph;
#define MORPHS 32
/* a leg (plant): its bones, and what of the sole is looked at, the model's and
 * the game's own */
#define LEGS 4
#define SOLE 260
typedef struct {
    int thigh, shin, foot;
    int n, own_n;
    int at[SOLE], own[SOLE];
} Leg;
typedef struct Rig {
    const SKININFO *skin[2];
    int start[2], n[2];
    void *file;
    int nb, nv, nclips, nruns;
    float rooty;
    const Bone *bone;
    const Vert *vert;
    const unsigned char *shade;         /* a vertex, or NULL */
    const Run *run;
    Clip clip[CLIPS];
    Loc *local;                         /* at rest, from the parent */
    Mat *world, *move, *restinv;
    float *out;
    Mat pal[8];                         /* the fighter's first bones as they were left */
    int level;                          /* his head, or -1 */
    int chest, hips;                    /* the bone a spear sticks in; the hips */
    long caught;                        /* the last tick he was on one */
    int walk;                           /* which g_walk */
    float turn, going;                  /* how far on his walk is, 0..1; his speed */
    double last;
    HdCloth *cloth;                     /* what hangs, or NULL */
    float behind;                       /* how far back he stands, so as not to be before the game's own */
    int measured;
    int guard;                          /* his stance put right by hand (put_right) */
    int timed;                          /* STRIKE and SETTLE: all, but in a test of the old blend */
    Morph morph[MORPHS];
    int nmorphs;
    float *face;                        /* the points at rest with their faces on, or NULL */
    int calm;                           /* what hangs on him is not thrown up (hd_cloth.c) */
    Leg *leg;                           /* LEGS of them, or NULL: not looked for yet, or none */
    unsigned char *part;                /* each bone: leg * 4 + 1 thigh, 2 shin, 3 foot; 0 none of them */
    int legs;                           /* -1 none to be found */
    float floor;                        /* where the game's own feet are in his stance */
    struct Rig *next;
} Rig;
/* as many as are loaded: a character select goes through all of them. One let
 * go keeps its place here for the next, so no Rig ever moves */
static Rig *g_rigs;
long port_hdrig_tick;
static long g_speared = -100, g_pulled = -100;
/* each player's own, for two of the same fighter */
static struct {
    const void *p;
    float at[3], turn, going;
    double when;
    double last, idle;                  /* when he was posed; his stance's time */
    float weight[CLIPS + 1];            /* of the game's pose, then each clip's */
    float once[CLIPS];                  /* how far on each move played once is */
    long seen[CLIPS];                   /* at which tick */
    long was;                           /* the game's frame, and which way it */
    int mood;                           /* the face he makes, and how much */
    float moody;
    int up;                             /* went: ducking plays back to rise */
    float m[16];                        /* his place in the stage */
    HdHang hang;
    int placed;
    long left, left_at, held_at;        /* the frame before `was`, when it went, and the last tick it was not let back */
    float pose[150][12];                /* the game's own pose, as it was last taken */
    float whip[MANE][3], whipped;       /* his hair thrown: its line from the head, and how much */
} g_walk[7];
#define SELECT 4                        /* from here on the character select's own, never a fight's: who stands
                                         * on its left, who on its right, and whoever a picture is taken of */

static void mat_of(const float *q, float *m)
{
    const float x = q[0], y = q[1], z = q[2], w = q[3];
    m[0] = 1 - 2 * (y * y + z * z); m[1] = 2 * (x * y + w * z); m[2] = 2 * (x * z - w * y);
    m[3] = 2 * (x * y - w * z); m[4] = 1 - 2 * (x * x + z * z); m[5] = 2 * (y * z + w * x);
    m[6] = 2 * (x * z + w * y); m[7] = 2 * (y * z - w * x); m[8] = 1 - 2 * (x * x + y * y);
}
static void quat_of(const float *m, float *q)
{
    float t = m[0] + m[4] + m[8], s, n;
    if (t > 0) {
        s = sqrtf(t + 1) * 2;
        q[3] = s / 4; q[0] = (m[5] - m[7]) / s; q[1] = (m[6] - m[2]) / s; q[2] = (m[1] - m[3]) / s;
    } else if (m[0] > m[4] && m[0] > m[8]) {
        s = sqrtf(1 + m[0] - m[4] - m[8]) * 2;
        q[0] = s / 4; q[3] = (m[5] - m[7]) / s; q[1] = (m[1] + m[3]) / s; q[2] = (m[2] + m[6]) / s;
    } else if (m[4] > m[8]) {
        s = sqrtf(1 + m[4] - m[0] - m[8]) * 2;
        q[1] = s / 4; q[3] = (m[6] - m[2]) / s; q[0] = (m[1] + m[3]) / s; q[2] = (m[5] + m[7]) / s;
    } else {
        s = sqrtf(1 + m[8] - m[0] - m[4]) * 2;
        q[2] = s / 4; q[3] = (m[1] - m[3]) / s; q[0] = (m[2] + m[6]) / s; q[1] = (m[5] + m[7]) / s;
    }
    n = sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
    for (int i = 0; i < 4; i++)
        q[i] /= n > 0 ? n : 1;
}
/* a, then b (row vectors) */
static void mul(const Mat *a, const Mat *b, Mat *o)
{
    Mat r;
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            r.r[i * 3 + j] = a->r[i * 3] * b->r[j] + a->r[i * 3 + 1] * b->r[3 + j] + a->r[i * 3 + 2] * b->r[6 + j];
    for (int j = 0; j < 3; j++)
        r.t[j] = a->t[0] * b->r[j] + a->t[1] * b->r[3 + j] + a->t[2] * b->r[6 + j] + b->t[j];
    *o = r;
}
static void inverse(const Mat *a, Mat *o)
{
    Mat r;
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            r.r[i * 3 + j] = a->r[j * 3 + i];
    for (int j = 0; j < 3; j++)
        r.t[j] = -(a->t[0] * r.r[j] + a->t[1] * r.r[3 + j] + a->t[2] * r.r[6 + j]);
    *o = r;
}
static void mat_loc(const Loc *l, Mat *o)
{
    mat_of(l->q, o->r);
    memcpy(o->t, l->t, sizeof o->t);
}
/* t of the way from a to b, the short way round */
static void mix(const Loc *a, const Loc *b, float t, Loc *o)
{
    float d = 0, n = 0, s;
    int i;
    for (i = 0; i < 4; i++)
        d += a->q[i] * b->q[i];
    s = d < 0 ? -t : t;
    for (i = 0; i < 4; i++) {
        o->q[i] = a->q[i] * (1 - t) + b->q[i] * s;
        n += o->q[i] * o->q[i];
    }
    n = n > 0 ? 1 / sqrtf(n) : 1;
    for (i = 0; i < 4; i++)
        o->q[i] *= n;
    for (i = 0; i < 3; i++)
        o->t[i] = a->t[i] * (1 - t) + b->t[i] * t;
}

static Rig *find(const void *skin)
{
    for (Rig *r = g_rigs; skin && r; r = r->next)
        if (r->skin[0] == skin || r->skin[1] == skin)
            return r;
    return NULL;
}
int port_hdrig_has(const void *skin) { return find(skin) != NULL; }

static void drop(Rig *r)
{
    Rig *next = r->next;

    port_hdcloth_free(r->cloth);
    free(r->file);
    free(r->local);
    free(r->world);
    free(r->move);
    free(r->restinv);
    free(r->out);
    free(r->leg);
    free(r->part);
    free(r->face);
    memset(r, 0, sizeof *r);
    r->next = next;
}
void port_hdrig_forget(const void *skin)
{
    Rig *r = find(skin);
    if (r)
        drop(r);
}

/* the file laid out and every number in it that points somewhere looked at */
static int lay(Rig *r, char *b, size_t size)
{
    uint32_t h[4];
    size_t o = 24;
    int i, j;

    if (size < o || memcmp(b, "HDR1", 4))
        return 0;
    memcpy(h, b + 4, sizeof h);
    memcpy(&r->rooty, b + 20, 4);
    if (h[0] == 0 || h[0] > BONES || h[1] > 200000 || h[2] > CLIPS || h[3] > 256)
        return 0;
    r->nb = (int)h[0]; r->nv = (int)h[1]; r->nclips = (int)h[2]; r->nruns = (int)h[3];
    if (size < o + h[0] * sizeof(Bone) + h[1] * sizeof(Vert))
        return 0;
    r->bone = (const Bone *)(void *)(b + o);
    o += h[0] * sizeof(Bone);
    r->vert = (const Vert *)(void *)(b + o);
    o += h[1] * sizeof(Vert);
    for (i = 0; i < r->nclips; i++) {
        Clip *c = &r->clip[i];
        if (size < o + 16)
            return 0;
        memcpy(c, b + o, 16);
        o += 16;
        if (!c->frames || c->frames > 4096 || c->bones > h[0]
            || size < o + (size_t)c->bones * 4 + (size_t)c->frames * c->bones * sizeof(Loc))
            return 0;
        c->bone = (const uint32_t *)(void *)(b + o);
        o += (size_t)c->bones * 4;
        c->key = (const Loc *)(void *)(b + o);
        o += (size_t)c->frames * c->bones * sizeof(Loc);
        for (j = 0; j < (int)c->bones; j++)
            if (c->bone[j] >= h[0])
                return 0;
    }
    if (size < o + h[3] * sizeof(Run))
        return 0;
    r->run = (const Run *)(void *)(b + o);
    o += h[3] * sizeof(Run);
    r->chest = -1;                      /* a file from before it had one */
    if (size >= o + 4)
        memcpy(&r->chest, b + o, 4);
    if (r->chest >= r->nb)
        r->chest = -1;
    r->shade = size >= o + 8 + h[1] ? (const unsigned char *)b + o + 8 : NULL;
    r->hips = -1;
    if (size >= o + 8)
        memcpy(&r->hips, b + o + 4, 4);
    if (r->hips >= r->nb)
        r->hips = -1;
    for (i = 0; i < r->nruns; i++)
        if (r->run[i].clip >= h[2])
            return 0;
    o = (o + 8 + h[1] + 3) & ~(size_t)3;
    if (r->shade && size >= o + 8 && !memcmp(b + o, "MRPH", 4)) {
        uint32_t n;
        memcpy(&n, b + o + 4, 4);
        o += 8;
        if (n > MORPHS)
            return 0;
        for (i = 0; i < (int)n; i++) {
            Morph *m = &r->morph[i];
            if (size < o + 12)
                return 0;
            memcpy(&m->bone, b + o, 4);
            memcpy(&m->unit, b + o + 4, 4);
            memcpy(&m->n, b + o + 8, 4);
            o += 12;
            if (m->bone < 0 || m->bone >= r->nb || r->bone[m->bone].parent < 0 || !(m->unit > 0)
                || m->n > h[1] || size < o + (size_t)m->n * sizeof(Moved))
                return 0;
            m->at = (const Moved *)(void *)(b + o);
            o += (size_t)m->n * sizeof(Moved);
            for (j = 0; j < (int)m->n; j++)
                if (m->at[j].v >= h[1])
                    return 0;
        }
        r->nmorphs = (int)n;
    }
    for (i = 0; i < r->nb; i++)
        if (r->bone[i].parent >= i || r->bone[i].parent < -1)
            return 0;
    for (i = 0; i < r->nv; i++)
        for (j = 0; j < 4; j++)
            if (r->vert[i].b[j] != 0xffff && r->vert[i].b[j] >= r->nb)
                return 0;
    return 1;
}

static int skin_at(const void *ctx, int v, float p[3], int *bone)
{
    const Rig *r = (const Rig *)ctx;

    if (v >= r->nv)
        return 0;
    memcpy(p, r->vert[v].p, sizeof(float) * 3);
    *bone = r->vert[v].b[0] == 0xffff ? -1 : r->vert[v].b[0];
    return 1;
}

/* the turn that takes u's way to v's, for rows */
static void toward(const float *u, const float *v, Mat *o)
{
    float a = sqrtf(u[0] * u[0] + u[1] * u[1] + u[2] * u[2]), b = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]), c, n[3], k;
    int i, j;

    memset(o, 0, sizeof *o);
    o->r[0] = o->r[4] = o->r[8] = 1;
    if (a < 1e-6f || b < 1e-6f)
        return;
    for (i = 0; i < 3; i++)
        n[i] = (u[(i + 1) % 3] * v[(i + 2) % 3] - u[(i + 2) % 3] * v[(i + 1) % 3]) / (a * b);
    c = (u[0] * v[0] + u[1] * v[1] + u[2] * v[2]) / (a * b);
    if (c < -0.999f)
        return;
    k = 1 / (1 + c);
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            o->r[i * 3 + j] = (i == j ? c : 0) + k * n[i] * n[j];
    o->r[1] += n[2]; o->r[3] -= n[2];
    o->r[5] += n[0]; o->r[7] -= n[0];
    o->r[6] += n[1]; o->r[2] -= n[1];
}
/* a's turn with b's taken back: what a is from b */
static void turned(const Mat *a, const Mat *b, float *q)
{
    float m[9];
    int i, j;

    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            m[i * 3 + j] = a->r[i * 3] * b->r[j * 3] + a->r[i * 3 + 1] * b->r[j * 3 + 1] + a->r[i * 3 + 2] * b->r[j * 3 + 2];
    quat_of(m, q);
}

/* Classic Sub-Zero's stance and walk, put right by hand (Mary): Mortal Kombat
 * X's has an arm stretched out low before him, which from the side reaches for
 * nobody, and kept him a body's width behind where the fight has him. The elbow
 * bent and the hand up before his chest, still moving half of what it did; the
 * rest of him as that game has it. Once, as the file is read */
#define GUARD_BACK 10.0f                /* what he stands back, of the 39 his hand asked for */
static void put_right(Rig *r)
{
    static const float at[3] = { 31, -7, 7 }, out[3] = { -0.15f, -1, -0.30f };   /* the hand from the shoulder; where the elbow goes */
    static short in[BONES];
    int arm[3] = { -1, -1, -1 }, i, j, k, f, pass;

    for (i = 0; i < r->nb; i++)
        if (r->bone[i].joint && r->bone[i].follows >= 10 && r->bone[i].follows <= 12)
            arm[r->bone[i].follows - 10] = i;       /* upper arm, forearm and hand of the one before him */
    if (arm[0] < 0 || arm[1] < 0 || arm[2] < 0 || r->bone[arm[0]].parent < 0 || r->bone[arm[1]].parent < 0)
        return;
    for (k = 0; k < r->nclips; k++) {
        const Clip *c = &r->clip[k];
        float mean[3] = { 0, 0, 0 };

        if (c->kind != 0 && c->kind != 2 && c->kind != 3)
            continue;
        memset(in, -1, sizeof in);
        for (i = 0; i < (int)c->bones; i++)
            in[c->bone[i]] = (short)i;
        if (in[arm[0]] < 0 || in[arm[1]] < 0)
            continue;
        for (pass = 0; pass < 2; pass++)
            for (f = 0; f < (int)c->frames; f++) {
                Loc *key = (Loc *)(uintptr_t)&c->key[(size_t)f * c->bones];      /* the file's, in our own memory */
                Mat *w = r->world, m, d1, d2, a, b;
                float up[3], fore[3], to[3], e[3], h[3], u[3], l1, l2, far_, x, y, s;

                for (i = 0; i < r->nb; i++) {
                    if (r->bone[i].follows < 0) {
                        mat_loc(&r->bone[i].rest, &w[i]);
                        continue;
                    }
                    mat_loc(in[i] >= 0 ? &key[in[i]] : &r->local[i], &m);
                    if (r->bone[i].parent >= 0)
                        mul(&m, &w[r->bone[i].parent], &w[i]);
                    else
                        w[i] = m;
                }
                for (j = 0; j < 3; j++) {
                    up[j] = w[arm[1]].t[j] - w[arm[0]].t[j];
                    fore[j] = w[arm[2]].t[j] - w[arm[1]].t[j];
                }
                if (!pass) {
                    for (j = 0; j < 3; j++)
                        mean[j] += (up[j] + fore[j]) / c->frames;
                    continue;
                }
                l1 = sqrtf(up[0] * up[0] + up[1] * up[1] + up[2] * up[2]);
                l2 = sqrtf(fore[0] * fore[0] + fore[1] * fore[1] + fore[2] * fore[2]);
                for (far_ = 0, j = 0; j < 3; j++) {
                    to[j] = at[j] + (up[j] + fore[j] - mean[j]) * 0.5f;
                    far_ += to[j] * to[j];
                }
                far_ = sqrtf(far_);
                if (far_ < 1 || l1 < 1 || l2 < 1)
                    continue;
                for (j = 0; j < 3; j++)
                    u[j] = to[j] / far_;
                if (far_ > (l1 + l2) * 0.98f)
                    far_ = (l1 + l2) * 0.98f;
                x = (l1 * l1 + far_ * far_ - l2 * l2) / (2 * l1 * far_);
                x = x > 1 ? 1 : x < -1 ? -1 : x;
                y = sqrtf(1 - x * x);
                s = out[0] * u[0] + out[1] * u[1] + out[2] * u[2];
                for (j = 0; j < 3; j++)
                    e[j] = out[j] - u[j] * s;
                s = sqrtf(e[0] * e[0] + e[1] * e[1] + e[2] * e[2]);
                for (j = 0; j < 3; j++) {
                    e[j] = l1 * (x * u[j] + y * (s > 1e-4f ? e[j] / s : 0));
                    h[j] = far_ * u[j] - e[j];
                }
                toward(up, e, &d1);
                for (j = 0; j < 3; j++)
                    up[j] = fore[0] * d1.r[j] + fore[1] * d1.r[3 + j] + fore[2] * d1.r[6 + j];
                toward(up, h, &d2);
                mul(&w[arm[0]], &d1, &a);
                turned(&a, &w[r->bone[arm[0]].parent], key[in[arm[0]]].q);
                mul(&w[r->bone[arm[1]].parent], &d1, &b);
                mul(&w[arm[1]], &d1, &a);
                mul(&a, &d2, &a);
                turned(&a, &b, key[in[arm[1]]].q);
            }
    }
    for (i = 0; i < r->nb; i++)
        mat_loc(&r->bone[i].rest, &r->world[i]);
}

int port_hdrig_loaded(const void *skin_p, const char *skinfile)
{
    const SKININFO *skin = (const SKININFO *)skin_p;
    char rel[160], path[1024];
    Rig r, *to = NULL;
    FILE *f;
    long size;
    char *b;
    int i, have;

    if (!skin || !skinfile)
        return 0;
    port_hdrig_forget(skin);
    snprintf(rel, sizeof rel, "%s.hdrig", skinfile);
    if (!mods_find(rel, path, sizeof path) || !(f = fopen(path, "rb")))
        return 0;
    memset(&r, 0, sizeof r);
    fseek(f, 0, SEEK_END);
    size = ftell(f);
    fseek(f, 0, SEEK_SET);
    b = size > 0 ? malloc((size_t)size) : NULL;
    have = b && fread(b, 1, (size_t)size, f) == (size_t)size;
    fclose(f);
    r.file = b;
    r.timed = !getenv("UMK3_HD_UNTIMED");
    r.calm = strstr(skinfile, "KITANA") || strstr(skinfile, "SCORPION") ? 1 : strstr(skinfile, "SHEEVA") ? 2 : 0;
    r.skin[0] = skin;
    r.skin[1] = skin->next;
    r.n[0] = skin->numMatrices;
    r.start[1] = r.n[0];
    r.n[1] = skin->next ? skin->next->numMatrices : 0;
    for (to = g_rigs; to && to->skin[0]; to = to->next)
        ;
    if (!to && (to = calloc(1, sizeof *to)) != NULL) {
        to->next = g_rigs;
        g_rigs = to;
    }
    /* an empty second block has a vertex of its own that is not in the file */
    if (!have || !to || !lay(&r, b, (size_t)size) || r.nv < r.n[0]) {
        printf("hd_rig: %s left out (%s)\n", rel, !to ? "no memory" : "not as expected");
        drop(&r);
        return 0;
    }
    r.local = malloc(sizeof(Loc) * (size_t)r.nb);
    r.world = malloc(sizeof(Mat) * (size_t)r.nb);
    r.move = malloc(sizeof(Mat) * (size_t)r.nb);
    r.restinv = malloc(sizeof(Mat) * (size_t)r.nb);
    r.out = calloc((size_t)(r.n[0] + r.n[1]) * 3, sizeof(float));
    if (r.nmorphs)
        r.face = malloc(sizeof(float) * 3 * (size_t)r.nv);
    if (!r.local || !r.world || !r.move || !r.restinv || !r.out || (r.nmorphs && !r.face)) {
        drop(&r);
        return 0;
    }
    for (i = 0; i < r.nb; i++) {
        Mat w, l;
        mat_loc(&r.bone[i].rest, &w);
        inverse(&w, &r.restinv[i]);
        if (r.bone[i].parent >= 0)
            mul(&w, &r.restinv[r.bone[i].parent], &l);
        else
            l = w;
        quat_of(l.r, r.local[i].q);
        memcpy(r.local[i].t, l.t, sizeof l.t);
        r.world[i] = w;
    }
    r.guard = strstr(skinfile, "OLDSUBZERO") != NULL;
    if (r.guard)
        put_right(&r);
    r.cloth = port_hdcloth_load(skinfile, (const float *)r.world, r.nb, skin_at, &r);
    r.next = to->next;
    *to = r;
    printf("hd_rig: %s, %d bones, %d vertices, %d animations\n", rel, r.nb, r.nv, r.nclips);
    return 1;
}

/* his points at rest, with the face he has now */
static void faces(Rig *r)
{
    int i, v, tell = getenv("UMK3_LOG_RIG") != NULL;

    for (v = 0; v < r->nv; v++)
        memcpy(r->face + v * 3, r->vert[v].p, sizeof(float) * 3);
    for (i = 0; i < r->nmorphs; i++) {
        const Morph *m = &r->morph[i];
        Mat up, l;
        float d = 0;
        inverse(&r->world[r->bone[m->bone].parent], &up);
        mul(&r->world[m->bone], &up, &l);
        for (v = 0; v < 3; v++)
            d += (l.t[v] - r->local[m->bone].t[v]) * (l.t[v] - r->local[m->bone].t[v]);
        d = sqrtf(d) / m->unit;
        if (tell && d > 0.004f)         /* port diagnostic, with UMK3_LOG_RIG */
            printf("hd_face: %ld way %d %.2f\n", port_hdrig_tick, i, d);
        if (d < 0.004f)
            continue;
        d = d > 1 ? 1 : d;
        for (v = 0; v < (int)m->n; v++) {
            float *p = r->face + m->at[v].v * 3;
            p[0] += m->at[v].d[0] * d;
            p[1] += m->at[v].d[1] * d;
            p[2] += m->at[v].d[2] * d;
        }
    }
}

/* `at` seconds in; of a walk, how much of it is done */
static void clip_at(const Clip *c, double at, uint32_t i, Loc *o)
{
    /* the last frame is the first again */
    double n = c->frames > 1 ? c->frames - 1 : 1, x = c->kind >= 5 && c->kind != HELD && c->kind != FACE ? (at < 1 ? at : 1) * n : fmod(at * (c->kind >= 2 && c->kind != HELD && c->kind != FACE ? n : c->fps), n);
    uint32_t a = (uint32_t)x, b = a + 1 < c->frames ? a + 1 : a;
    mix(&c->key[a * c->bones + i], &c->key[b * c->bones + i], (float)(x - a), o);
}

void port_hdrig_ground(const void *p, const void *skin, const float *m)
{
    Rig *r = find(skin);
    double now = plat_time();
    float size, d;
    int i, k = -1;

    if (!r)
        return;
    for (i = 0; i < 4 && k < 0; i++)
        if (g_walk[i].p == p)
            k = i;
    for (i = 0; i < 4 && k < 0; i++)
        if (!g_walk[i].p || now - g_walk[i].when > 1)
            k = i;
    if (k < 0)
        k = 0;
    if (g_walk[k].p != p) {
        memset(&g_walk[k], 0, sizeof g_walk[k]);
        g_walk[k].was = g_walk[k].mood = -1;
    }
    size = m[0] * m[0] + m[1] * m[1] + m[2] * m[2];
    d = 0;
    for (i = 0; i < 3; i++)
        d += size > 0 ? (m[12 + i] - g_walk[k].at[i]) * m[i] / size : 0;
    if (g_walk[k].p == p && now > g_walk[k].when) {
        float dt = (float)(now - g_walk[k].when);
        if (dt > 0.2f || d > 100 || d < -100)
            g_walk[k].going = 0;
        else if (!GamePaused)           /* a little evened out: a frame may have no tick */
            g_walk[k].going += (d / dt - g_walk[k].going) * (dt < 0.06f ? dt / 0.06f : 1);
    }
    g_walk[k].p = p;
    g_walk[k].when = now;
    for (i = 0; i < 3; i++)
        g_walk[k].at[i] = m[12 + i];
    memcpy(g_walk[k].m, m, sizeof g_walk[k].m);
    r->going = g_walk[k].going;
    r->walk = k;
}

/* a fighter with no place of his in a fight, who walks all the same (the
 * character select, godot_select.h): how fast, in his model's units a second,
 * -1 he does not; ease: seconds from his walk into his stance, 0 as in a fight */
static float g_pace = -1, g_pace_ease;
static int g_select;

/* the select is a place apart: its slow walk is only while it draws its own
 * fighter (on 1 the left's, 2 the right's, 3 a picture's, then 0), and what he
 * does there is kept apart too, each his own: two in one place mixed their
 * moves and dropped what hangs on them at every frame. A fight
 * never sees any of it: its moves begin and end in the game's own time */
void port_hdrig_select(int on, float units, float ease)
{
    g_select = on;
    g_pace = on ? units : -1;
    g_pace_ease = on ? ease : 0;
}

/* the walk he is in, of the clip his frame asks for, moved on by dt */
static const Clip *walk(Rig *r, const Clip *c, float dt)
{
    float way = g_pace >= 0 ? g_pace : r->going, *turn = &g_walk[r->walk].turn;
    int i;

    if (c->kind == 2 && way < 0)
        for (i = 0; i < r->nclips; i++)
            if (r->clip[i].kind == 3)
                c = &r->clip[i];
    /* against a wall or the other fighter he goes on walking, slowly */
    way /= c->fps;
    if (way < 0.35f && g_pace < 0)
        way = 0.35f;
    *turn = fmodf(*turn + way * dt, 1.0f);
    r->turn = *turn;
    return c;
}

/* the Christmas hat on: what is of the head and would come through it is kept
 * under it, and the hair comes out below the brim behind. In the hat's space:
 * how high a place may be by how far it is from the middle; what would be
 * higher is pressed under that, in the same order (tools/mods/xmas_hat_hd.py) */
#define HAT_BONE 7

/* and her mane, which stands straight back from the top of the head, is worn
 * down with the hat on: its own chain of bones comes out under the brim, a
 * little gathered, and falls behind her. It keeps the swing it has: only what is
 * missing to hang so far down is added (WORK's check: tools/mods/xmas_hat_hd.py) */
/* the longest chain of bones on the head, its last MANE */
static int hair_chain(const Rig *r, int *bone)
{
    int i, j, k, last = -1, most = 0;

    for (i = HAT_BONE + 1; i < r->nb; i++) {
        for (k = 0, j = i; j > HAT_BONE; j = r->bone[j].parent)
            k++;
        if (j == HAT_BONE && k >= MANE && k > most) {
            most = k;
            last = i;
        }
    }
    if (last < 0)
        return 0;
    for (k = most - 1, j = last; k >= 0; k--, j = r->bone[j].parent)
        if (k >= most - MANE)
            bone[k - (most - MANE)] = j;
    return 1;
}

/* Sindel's hair throw: the game hides her and draws a body and a whip of hair,
 * a mesh each a frame. She is drawn herself, and her hair goes where that
 * whip does: the bones on its middle line, each turned as the line is */
static struct { const void *skin, *scene; long frame; } g_whip;

void port_hdrig_whip(const void *skin, const void *scene, long frame)
{
    g_whip.skin = skin;
    g_whip.scene = scene;
    g_whip.frame = frame;
}

static void whip(Rig *r, int own_, float dt)
{
    float (*at)[3] = g_walk[own_].whip, line[MANE][3], old[MANE][3], new_[MANE][3], w;
    const Mat *head = &r->world[HAT_BONE < r->nb ? HAT_BONE : 0];
    int bone[MANE], i, k, on = 0;

    if ((g_whip.skin != r->skin[0] && g_walk[own_].whipped <= 0) || r->nb <= HAT_BONE || !hair_chain(r, bone))
        return;
    if (g_whip.skin == r->skin[0]) {
        g_whip.skin = NULL;
        on = port_scene_whip(g_whip.scene, g_whip.frame, r->world[bone[0]].t, line, MANE);
    }
    if (on) {
        /* kept from the head, which moves between the whip's frames */
        for (k = 0; k < MANE; k++)
            for (i = 0; i < 3; i++) {
                float to = line[k][i] - head->t[i];
                at[k][i] += (to - at[k][i]) * (g_walk[own_].whipped > 0 && dt < 0.03f ? dt / 0.03f : 1);
            }
        g_walk[own_].whipped = g_walk[own_].whipped + dt / 0.05f > 1 ? 1 : g_walk[own_].whipped + dt / 0.05f;
    } else if ((g_walk[own_].whipped -= dt / 0.15f) <= 0) {
        g_walk[own_].whipped = 0;
        return;
    }
    w = g_walk[own_].whipped * g_walk[own_].whipped * (3 - 2 * g_walk[own_].whipped);
    for (k = 0; k < MANE; k++)
        for (i = 0; i < 3; i++) {
            old[k][i] = r->world[bone[k]].t[i];
            /* its root stays on her head */
            new_[k][i] = k ? old[k][i] + (at[k][i] + head->t[i] - old[k][i]) * w * (k < 3 ? k / 3.0f : 1) : old[k][i];
        }
    for (k = 0; k < MANE; k++) {
        const int a = k < MANE - 1 ? k : k - 1;
        float u[3], v[3], c[3], lu = 0, lv = 0, d = 0;
        Mat turn, *m = &r->world[bone[k]];

        for (i = 0; i < 3; i++) {
            u[i] = old[a + 1][i] - old[a][i];
            v[i] = new_[a + 1][i] - new_[a][i];
            lu += u[i] * u[i];
            lv += v[i] * v[i];
        }
        lu = sqrtf(lu);
        lv = sqrtf(lv);
        if (lu > 1e-3f && lv > 1e-3f) {
            float q[4], n;
            for (i = 0; i < 3; i++)
                d += u[i] * v[i] / (lu * lv);
            c[0] = (u[1] * v[2] - u[2] * v[1]) / (lu * lv);
            c[1] = (u[2] * v[0] - u[0] * v[2]) / (lu * lv);
            c[2] = (u[0] * v[1] - u[1] * v[0]) / (lu * lv);
            if (d > -0.999f) {          /* the least turn from one to the other */
                q[0] = c[0], q[1] = c[1], q[2] = c[2], q[3] = 1 + d;
                n = sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
                for (i = 0; i < 4; i++)
                    q[i] /= n;
                mat_of(q, turn.r);
                memset(turn.t, 0, sizeof turn.t);
                mul(m, &turn, m);
            }
        }
        memcpy(m->t, new_[k], sizeof m->t);
        mul(&r->restinv[bone[k]], m, &r->move[bone[k]]);
    }
}

static void mane(Rig *r)
{
    static const float down[MANE] = { 18, 40, 58, 68, 72, 74, 75, 76, 76, 76, 76, 76 };
    static const float drop[3] = { 0, -9, 2 };
    const Mat *head = &r->world[HAT_BONE];
    Mat rest, h, l[MANE];
    float d[MANE][3], at[3];
    int bone[MANE], i, j, k;

    if (r->nb <= HAT_BONE || !hair_chain(r, bone))
        return;
    /* the head's space with the axes the model stands in: y up, z forward */
    mat_loc(&r->bone[HAT_BONE].rest, &rest);
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            h.r[i * 3 + j] = rest.r[i] * head->r[j] + rest.r[3 + i] * head->r[3 + j] + rest.r[6 + i] * head->r[6 + j];
    memcpy(h.t, head->t, sizeof h.t);
    inverse(&h, &rest);
    for (k = 0; k < MANE; k++)
        mul(&r->world[bone[k]], &rest, &l[k]);
    for (k = 0; k < MANE; k++)
        for (i = 0; i < 3; i++)
            d[k][i] = k < MANE - 1 ? l[k + 1].t[i] - l[k].t[i] : d[k - 1][i];
    for (i = 0; i < 3; i++)
        at[i] = l[0].t[i] + drop[i];
    for (k = 0; k < MANE; k++) {
        float add = down[k] - atan2f(-d[k][1], -d[k][2] > 1e-3f ? -d[k][2] : 1e-3f) * 57.29578f;
        float c, s, thin = 0.72f + (k > 6 ? 0.028f * (k - 6) : 0), way[3], len;
        Mat o = l[k];

        add = add < 0 ? 0 : add > 80 ? 80 : add;
        c = cosf(add / 57.29578f);
        s = sinf(add / 57.29578f);
        way[0] = d[k][0];
        way[1] = d[k][1] * c + d[k][2] * s;
        way[2] = d[k][2] * c - d[k][1] * s;
        len = sqrtf(way[0] * way[0] + way[1] * way[1] + way[2] * way[2]);
        if (len < 1e-4f)
            return;
        for (i = 0; i < 3; i++) {
            float *q = &o.r[i * 3], y = q[1] * c + q[2] * s, z = q[2] * c - q[1] * s, along;
            along = (1 - thin) * (q[0] * way[0] + y * way[1] + z * way[2]) / (len * len);
            q[0] = q[0] * thin + way[0] * along;
            q[1] = y * thin + way[1] * along;
            q[2] = z * thin + way[2] * along;
        }
        memcpy(o.t, at, sizeof at);
        mul(&o, &h, &r->world[bone[k]]);
        mul(&r->restinv[bone[k]], &r->world[bone[k]], &r->move[bone[k]]);
        for (i = 0; i < 3; i++)
            at[i] += way[i];
    }
}

static void tuck(Rig *r, const float *fit)
{
    const Mat *head;
    Mat m, back;
    float up[3], over;
    int i, k, v;

    if (r->nb <= HAT_BONE)
        return;
    head = &r->world[HAT_BONE];
    memcpy(m.r, fit, sizeof m.r);
    memcpy(m.t, fit + 9, sizeof m.t);
    mul(&m, head, &m);
    {   /* rows of different lengths: not a turn, inverted as it is */
        const float *a = m.r;
        float d = a[0] * (a[4] * a[8] - a[5] * a[7]) - a[1] * (a[3] * a[8] - a[5] * a[6]) + a[2] * (a[3] * a[7] - a[4] * a[6]);
        if (fabsf(d) < 1e-9f)
            return;
        d = 1.0f / d;
        back.r[0] = (a[4] * a[8] - a[5] * a[7]) * d;
        back.r[1] = (a[2] * a[7] - a[1] * a[8]) * d;
        back.r[2] = (a[1] * a[5] - a[2] * a[4]) * d;
        back.r[3] = (a[5] * a[6] - a[3] * a[8]) * d;
        back.r[4] = (a[0] * a[8] - a[2] * a[6]) * d;
        back.r[5] = (a[2] * a[3] - a[0] * a[5]) * d;
        back.r[6] = (a[3] * a[7] - a[4] * a[6]) * d;
        back.r[7] = (a[1] * a[6] - a[0] * a[7]) * d;
        back.r[8] = (a[0] * a[4] - a[1] * a[3]) * d;
    }
    memcpy(up, &m.r[3], sizeof up);
    for (v = 0; v < r->n[0] + r->n[1] && v < r->nv; v++) {
        const Vert *x = &r->vert[v];
        float *o = &r->out[v * 3], p[3], q[3], w = 0, far_, h, e;
        const float d = 0.02f;

        for (i = 0; i < 3; i++)
            p[i] = o[i] - m.t[i];
        q[1] = p[0] * back.r[1] + p[1] * back.r[4] + p[2] * back.r[7];
        if (q[1] < -0.16f)
            continue;
        for (k = 0; k < 4 && x->b[k] != 0xffff; k++) {
            for (i = x->b[k]; i >= 0 && i != HAT_BONE; i = r->bone[i].parent)
                ;
            if (i == HAT_BONE)
                w += x->w[k];
        }
        if (w <= 0.5f)
            continue;
        q[0] = p[0] * back.r[0] + p[1] * back.r[3] + p[2] * back.r[6];
        q[2] = p[0] * back.r[2] + p[1] * back.r[5] + p[2] * back.r[8];
        far_ = sqrtf(q[0] * q[0] + q[2] * q[2]);
        e = far_ > 0.27f ? 0.27f / far_ : 1.0f;
        h = -0.082f + (0.128f * q[2] - 0.087f * q[0]) * e;      /* the brim's lower edge, not level */
        e = far_ / 0.19f;
        h += far_ < 0.19f ? 0.2f - 0.17f * e * e : far_ < 0.22f ? 0.03f - 1.4f * (far_ - 0.19f)
             : -0.012f;
        if (q[1] <= h - d)
            continue;
        over = h - d * expf(-(q[1] - h + d) / d) - q[1];
        for (i = 0; i < 3; i++)
            o[i] += up[i] * over;
    }
}

/* How far ahead (his x) and how tall the game's own model of him is, in the
 * pose the palette has: what an HD model must not stand before (hd_rig.c).
 * 0 when he has no other look with him. The boxes a fight goes by are the
 * game's and are the same in both. */
static int own_reach(const void *skin, const void *pal_p, float out[3])
{
    const SKINMATRIX43 *pal = (const SKINMATRIX43 *)pal_p;
    const SKININFO *s = (const SKININFO *)port_own_skin(skin);
    int i, k;

    if (!s || s->numMatrices <= 0)
        return 0;
    out[0] = out[2] = -1e9f;
    out[1] = 1e9f;
    for (i = 0; i < s->numMatrices; i++) {
        const float *at = (const float *)((const char *)s->matricesA + (size_t)i * 0x30), *w = s->weights + i * 4;
        const unsigned char *b = (const unsigned char *)s->indexes + (size_t)i * 4;
        float x = 0, y = 0;
        for (k = 0; k < 4; k++) {
            const float *v = at + k * 3, *m;
            if (b[k] == 0xff || b[k] >= 150)
                continue;
            m = (const float *)&pal[b[k]];
            x += v[0] * m[0] + v[1] * m[3] + v[2] * m[6] + w[k] * m[9];
            y += v[0] * m[1] + v[1] * m[4] + v[2] * m[7] + w[k] * m[10];
        }
        out[0] = x > out[0] ? x : out[0];
        out[1] = y < out[1] ? y : out[1];
        out[2] = y > out[2] ? y : out[2];
    }
    return 1;
}

/* his own clips with his feet where he stands: all but an uppercut, which is
 * a way down with no hold after it, and its way back */
static int settled(const Rig *r, int k)
{
    int kind = (int)r->clip[k].kind;

    if (kind == DOWN)
        return k + 1 < r->nclips && r->clip[k + 1].kind == HELD;
    if (kind == UP)
        return k > 0 && r->clip[k - 1].kind == HELD;
    return kind == 0 || (kind >= 2 && kind <= 4) || kind == HELD;
}

/* how far his stance reaches before the game's own: his farthest in any of it
 * against the nearest the other keeps back in its own */
static float lean(Rig *r, const void *skin)
{
    const Clip *c = NULL;
    float most = -1e9f, own = 1e9f, reach[3];
    static short in[BONES];
    int i, k, v, n;
    long f;

    for (i = 0; i < r->nruns; i++)
        if (r->clip[r->run[i].clip].kind == 0) {
            c = &r->clip[r->run[i].clip];
            for (f = (long)r->run[i].first; f <= (long)r->run[i].last; f++) {
                const void *pal = port_own_pose(skin, f);
                if (pal && own_reach(skin, pal, reach) && reach[0] < own)
                    own = reach[0];
            }
        }
    if (!c || own > 1e8f)
        return 0;
    if (r->guard)                       /* his body where the game's is, not his hand */
        return GUARD_BACK;
    memset(in, -1, sizeof in);
    for (i = 0; i < (int)c->bones; i++)
        in[c->bone[i]] = (short)i;
    for (n = 0; n < 24; n++) {
        Mat *w = r->world, m;
        for (i = 0; i < r->nb; i++) {
            Loc l = r->local[i];
            if (in[i] >= 0)
                clip_at(c, (double)n / 24 * (c->frames - 1) / c->fps, (uint32_t)in[i], &l);
            if (r->bone[i].follows < 0) {
                mat_loc(&r->bone[i].rest, &w[i]);
                continue;
            }
            mat_loc(&l, &m);
            if (r->bone[i].parent >= 0)
                mul(&m, &w[r->bone[i].parent], &w[i]);
            else
                w[i] = m;
        }
        for (i = 0; i < r->nb; i++)
            mul(&r->restinv[i], &w[i], &r->move[i]);
        for (v = 0; v < r->nv; v++) {
            const Vert *x = &r->vert[v];
            float s = 0;
            for (k = 0; k < 4 && x->b[k] != 0xffff; k++) {
                const Mat *q = &r->move[x->b[k]];
                if (r->bone[x->b[k]].follows < 0)
                    break;              /* what does not move with him */
                s += x->w[k] * (x->p[0] * q->r[0] + x->p[1] * q->r[3] + x->p[2] * q->r[6] + q->t[0]);
            }
            if ((k == 4 || x->b[k] == 0xffff) && s > most)
                most = s;
        }
    }
    return most > own ? most - own : 0;
}

/* how low some of the game's own model is, in a pose of its */
static float own_low(const SKININFO *s, const SKINMATRIX43 *pal, const int *list, int n)
{
    float low = 1e9f;
    int i, k;

    for (i = 0; i < n; i++) {
        const float *at = (const float *)((const char *)s->matricesA + (size_t)list[i] * 0x30), *w = s->weights + list[i] * 4;
        const unsigned char *b = (const unsigned char *)s->indexes + (size_t)list[i] * 4;
        float y = 0;
        for (k = 0; k < 4; k++) {
            const float *v = at + k * 3, *m;
            if (b[k] == 0xff || b[k] >= 150)
                continue;
            m = (const float *)&pal[b[k]];
            y += v[0] * m[1] + v[1] * m[4] + v[2] * m[7] + w[k] * m[10];
        }
        low = y < low ? y : low;
    }
    return low;
}

static float sole_low(const Rig *r, const Leg *l)
{
    float low = 1e9f;
    int i, k;

    for (i = 0; i < l->n; i++) {
        const Vert *x = &r->vert[l->at[i]];
        float y = 0;
        for (k = 0; k < 4 && x->b[k] != 0xffff; k++) {
            const Mat *m = &r->move[x->b[k]];
            y += x->w[k] * (x->p[0] * m->r[1] + x->p[1] * m->r[4] + x->p[2] * m->r[7] + m->t[1]);
        }
        low = y < low ? y : low;
    }
    return low;
}

/* his legs: from each foot's joint -- the first of its leg that is low at rest --
 * up to the knee's and the hip's */
static void find_legs(Rig *r, const void *skin)
{
    const SKININFO *s = (const SKININFO *)port_own_skin(skin);
    unsigned char own[256];
    float lo = 1e9f, hi = -1e9f, sum = 0;
    Mat w;
    int i, k, j, n = 0, many = 0;
    long f;

    r->legs = -1;
    if (!s || s->numMatrices <= 0 || !(r->leg = calloc(LEGS, sizeof *r->leg)) || !(r->part = calloc((size_t)r->nb, 1)))
        return;
    for (i = 0; i < r->nb; i++)
        if (r->bone[i].joint) {
            mat_loc(&r->bone[i].rest, &w);
            lo = w.t[1] < lo ? w.t[1] : lo;
            hi = w.t[1] > hi ? w.t[1] : hi;
        }
    for (i = 0; i < r->nb && n < LEGS; i++) {
        int a = r->bone[i].parent, b;
        float knee;
        while (a >= 0 && !r->bone[a].joint)     /* past what only turns with them */
            a = r->bone[a].parent;
        b = a >= 0 ? r->bone[a].parent : -1;
        while (b >= 0 && !r->bone[b].joint)
            b = r->bone[b].parent;
        if (!r->bone[i].joint || a < 0 || b < 0 || r->part[a])
            continue;
        mat_loc(&r->bone[i].rest, &w);
        if (w.t[1] > lo + (hi - lo) * 0.17f)
            continue;
        mat_loc(&r->bone[a].rest, &w);
        knee = w.t[1];
        if (knee < lo + (hi - lo) * 0.17f)
            continue;                   /* the toes */
        mat_loc(&r->bone[b].rest, &w);
        if (w.t[1] < knee)
            continue;
        r->leg[n].thigh = b;
        r->leg[n].shin = a;
        r->leg[n].foot = i;
        r->part[b] = (unsigned char)(n * 4 + 1);
        r->part[a] = (unsigned char)(n * 4 + 2);
        r->part[i] = (unsigned char)(n * 4 + 3);
        n++;
    }
    for (i = 0; i < r->nb; i++)         /* parents are before their own */
        if (!r->part[i] && r->bone[i].parent >= 0 && r->bone[i].follows >= 0)
            r->part[i] = r->part[r->bone[i].parent];
    for (k = 0; k < n; k++) {
        Leg *l = &r->leg[k];
        int all = 0, step;
        memset(own, 0, sizeof own);
        for (i = 0; i < r->nb; i++)
            if (r->part[i] == k * 4 + 3 && r->bone[i].joint && r->bone[i].follows >= 0 && r->bone[i].follows < 150)
                own[r->bone[i].follows] = 1;
        for (j = 0; j < 2; j++) {
            step = all / SOLE + 1;
            for (all = 0, i = 0; i < r->nv; i++) {
                int b = -1, q;
                float most = 0;
                for (q = 0; q < 4 && r->vert[i].b[q] != 0xffff; q++)
                    if (r->vert[i].w[q] > most)
                        most = r->vert[i].w[q], b = r->vert[i].b[q];
                if (b >= 0 && r->part[b] == k * 4 + 3 && all++ % step == 0 && j && l->n < SOLE)
                    l->at[l->n++] = i;
            }
        }
        for (all = 0, j = 0; j < 2; j++) {
            step = all / SOLE + 1;
            for (all = 0, i = 0; i < s->numMatrices; i++) {
                const unsigned char *b = (const unsigned char *)s->indexes + (size_t)i * 4;
                const float *x = s->weights + i * 4;
                int q, best = 0;
                for (q = 1; q < 4; q++)
                    if (b[q] != 0xff && x[q] > x[best])
                        best = q;
                if (b[best] != 0xff && own[b[best]] && all++ % step == 0 && j && l->own_n < SOLE)
                    l->own[l->own_n++] = i;
            }
        }
        if (!l->n || !l->own_n)
            return;
    }
    for (i = 0; i < r->nruns; i++)
        if (r->clip[r->run[i].clip].kind == 0)
            for (f = (long)r->run[i].first; f <= (long)r->run[i].last; f++) {
                const SKINMATRIX43 *pal = port_own_pose(skin, f);
                float y = 1e9f, q;
                for (k = 0; pal && k < n; k++)
                    y = (q = own_low(s, pal, r->leg[k].own, r->leg[k].own_n)) < y ? q : y;
                if (pal && n)
                    sum += y, many++;
            }
    if (getenv("UMK3_LOG_RIG"))
        printf("hd_rig: %d legs found, %d frames of his stance\n", n, many);
    if (!many)
        return;
    r->floor = sum / many;
    r->legs = n;
}

/* A blow is the game's own pose on other legs, longer or shorter than the ones
 * it was made for: his feet were over the floor, or in it (Mary). Where the
 * game's own foot is down his is too: the whole of him up or down for the one
 * that asks for the least, and the knee bent for the other. A foot the game has in
 * the air stays in it. `much`: how much of him is in such a pose */
#define DOWN_BY 2.0f                    /* the game's own foot this near its floor is on it */
#define UP_BY 7.0f
static void plant(Rig *r, const void *skin, const SKINMATRIX43 *pal, float much)
{
    const SKININFO *s = (const SKININFO *)port_own_skin(skin);
    float w[LEGS], need[LEGS], by, top = 0, most = 0;
    int i, k, j;

    if (!s || much <= 0.001f)
        return;
    for (k = 0; k < r->legs; k++) {
        float h = (own_low(s, pal, r->leg[k].own, r->leg[k].own_n) - r->floor - DOWN_BY) / (UP_BY - DOWN_BY);
        h = h < 0 ? 0 : h > 1 ? 1 : h;
        w[k] = 1 - h * h * (3 - 2 * h);
        need[k] = r->floor - sole_low(r, &r->leg[k]);
        h = (fabsf(need[k]) - 16) / 8;      /* that far he is in a move of his own, his legs up */
        h = h < 0 ? 0 : h > 1 ? 1 : h;
        w[k] *= 1 - h * h * (3 - 2 * h);
        if (w[k] > top)
            top = w[k], most = need[k];
    }
    if (top <= 0)
        return;
    by = most;
    for (k = 0; k < r->legs; k++) {
        float x = need[k] * w[k] + most * (1 - w[k]);
        by = x < by ? x : by;
    }
    by *= top;
    by = (by > 16 ? 16 : by < -16 ? -16 : by) * much;
    for (i = 0; i < r->nb; i++)
        if (r->bone[i].follows >= 0)
            r->world[i].t[1] += by;
    for (k = 0; k < r->legs; k++) {
        const Leg *l = &r->leg[k];
        float up = need[k] * w[k] * much - by * w[k], a[3], b[3], to[3], u[3], e[3], h[3], l1 = 0, l2 = 0, far_ = 0, x, y, d = 0, hip[3], knee[3], is[3];
        Mat d1, d2;
        up = up > 16 ? 16 : up;
        if (up < 0.05f)
            continue;
        memcpy(hip, r->world[l->thigh].t, sizeof hip);
        memcpy(knee, r->world[l->shin].t, sizeof knee);
        for (j = 0; j < 3; j++) {
            a[j] = knee[j] - hip[j];
            b[j] = r->world[l->foot].t[j] - knee[j];
            to[j] = a[j] + b[j] + (j == 1 ? up : 0);
            l1 += a[j] * a[j];
            l2 += b[j] * b[j];
            far_ += to[j] * to[j];
        }
        l1 = sqrtf(l1), l2 = sqrtf(l2), far_ = sqrtf(far_);
        if (l1 < 1 || l2 < 1 || far_ < 1 || far_ > l1 + l2 || far_ < fabsf(l1 - l2) + 0.1f)
            continue;
        for (j = 0; j < 3; j++) {
            u[j] = to[j] / far_;
            d += a[j] * u[j];
        }
        x = (l1 * l1 + far_ * far_ - l2 * l2) / (2 * l1 * far_);
        x = x > 1 ? 1 : x < -1 ? -1 : x;
        y = sqrtf(1 - x * x);
        for (d = 0, j = 0; j < 3; j++)
            d += a[j] * u[j];
        for (far_ = 0, j = 0; j < 3; j++) {     /* the knee the way it is bent already */
            e[j] = a[j] - u[j] * d;
            far_ += e[j] * e[j];
        }
        far_ = sqrtf(far_);
        if (far_ < 0.05f)
            continue;
        for (j = 0; j < 3; j++) {
            e[j] = l1 * (x * u[j] + y * e[j] / far_);
            h[j] = to[j] - e[j];
            is[j] = hip[j] + e[j];
        }
        toward(a, e, &d1);
        toward(b, h, &d2);
        for (i = 0; i < r->nb; i++) {
            Mat *m = &r->world[i], was;
            const Mat *t;
            const float *from, *at;
            if (r->part[i] < k * 4 + 1 || r->part[i] > k * 4 + 3)
                continue;
            if (r->part[i] == k * 4 + 3) {
                m->t[1] += up;
                continue;
            }
            t = r->part[i] == k * 4 + 1 ? &d1 : &d2;
            from = r->part[i] == k * 4 + 1 ? hip : knee;
            at = r->part[i] == k * 4 + 1 ? hip : is;
            was = *m;
            for (j = 0; j < 3; j++)
                was.t[j] -= from[j];
            mul(&was, t, m);
            for (j = 0; j < 3; j++)
                m->t[j] += at[j];
        }
    }
    for (i = 0; i < r->nb; i++)
        if (r->bone[i].follows >= 0)
            mul(&r->restinv[i], &r->world[i], &r->move[i]);
}

/* his bones, and what hangs on them, as far back as he is */
static void back(Rig *r, float by, SKINMATRIX43 *pal, int npal)
{
    int i;

    for (i = 0; i < r->nb; i++) {
        const Bone *b = &r->bone[i];
        r->world[i].t[0] -= by;
        if (b->joint && b->follows >= 0 && b->follows < npal)
            ((float *)&pal[b->follows])[9] -= by;
    }
    for (i = 0; i < 8 && i < npal; i++)
        memcpy(&r->pal[i], &pal[i], sizeof(Mat));
}

void port_hdrig_pose(const void *skin, long frame, void *pal_p, int npal)
{
    SKINMATRIX43 *pal = (SKINMATRIX43 *)pal_p;
    Rig *r = find(skin);
    static Mat base[BONES];
    static short in[CLIPS][BONES];
    const Clip *body = NULL, *face = NULL, *level = NULL;
    const Run *made = NULL;
    float part[CLIPS + 1], hip[3] = { 0, 0, 0 }, reach[3], *weight;
    float stands = 0;
    int reaches;
    double now;
    float dt;
    int i, k, v, to, own_, placed, mood = -1;

    if (!r)
        return;
    if (g_select)
        r->walk = SELECT + g_select - 1;
    else if (r->walk >= SELECT)
        r->walk = 0;
    own_ = r->walk;
    if (g_select && g_walk[own_].p != skin) {       /* another one there: nothing of who was */
        memset(&g_walk[own_], 0, sizeof g_walk[own_]);
        g_walk[own_].was = g_walk[own_].mood = -1;
        g_walk[own_].p = skin;
    }
    reaches = getenv("UMK3_LOG_RIG") && own_reach(skin, pal_p, reach);
    now = plat_time();
    dt = g_walk[own_].last > 0 ? (float)(now - g_walk[own_].last) : 1.0f;
    if (dt > 0.5f)                      /* not drawn for a while: at once */
        g_walk[own_].weight[0] = -1;
    r->last = g_walk[own_].last = now;
    placed = now - g_walk[own_].when < 0.25;
    if (placed && !r->measured && port_own_skin(skin)) {        /* first: it uses his bones */
        r->measured = 1;
        r->behind = lean(r, skin);
        find_legs(r, skin);
        printf("hd_rig: %p has %d legs, floor %.1f\n", skin, r->legs, r->floor);
        printf("hd_rig: %p stands %.1f back\n", skin, r->behind);
    }
    /* rising, landing and the like, the game goes back for one tick to the
     * frame it just left. With STRIKE that is a jolt of the whole body: he
     * stays as he was for that tick, and goes if it lasts. Not again for a
     * while, or a frame that shakes on purpose would stand still. */
    if (r->timed && placed && npal <= 150 && dt < 0.5f) {
        if (frame != g_walk[own_].was && frame == g_walk[own_].left
            && (port_hdrig_tick == g_walk[own_].held_at
                || (port_hdrig_tick - g_walk[own_].left_at <= 3 && port_hdrig_tick - g_walk[own_].held_at > 12))) {
            g_walk[own_].held_at = port_hdrig_tick;
            frame = g_walk[own_].was;
            memcpy(pal, g_walk[own_].pose, (size_t)npal * sizeof g_walk[own_].pose[0]);
        } else {
            if (frame != g_walk[own_].was) {
                g_walk[own_].left = g_walk[own_].was;
                g_walk[own_].left_at = port_hdrig_tick;
            }
            memcpy(g_walk[own_].pose, pal, (size_t)npal * sizeof g_walk[own_].pose[0]);
        }
    }
    if (GamePaused)
        dt = 0;
    else if (dt > 0.05f)
        dt = 0.05f;
    g_walk[own_].idle += dt;
    if (getenv("UMK3_LOG_RIG")) {       /* port diagnostic: a fighter's frames as they change */
        if (g_walk[own_].was != frame)
            printf("hd_rig: tick %.0f, skin %p, frame %ld\n", now * 60, skin, frame);
    }
    for (i = 0; i < r->nruns; i++) {
        const Run *u = &r->run[i];
        const Clip *c = &r->clip[u->clip];
        if (frame < (long)u->first || frame > (long)u->last)
            continue;
        if (c->kind == FACE) {
            mood = (int)u->clip;
            continue;
        }
        if (c->kind == 6 || c->kind == 7) {
            if (port_hdrig_tick - g_speared >= 4 || (c->kind == 7) != (port_hdrig_tick - g_pulled < 4))
                continue;
        } else if (c->kind == DOWN) {
            /* the same frames down and back up; in at the last of them, from
             * a crouched move, he is down already */
            if (g_walk[own_].was != frame) {
                int in_ = g_walk[own_].was >= (long)u->first && g_walk[own_].was <= (long)u->last;
                /* on his way up the game goes a frame back and forth: still up,
                 * not down for the one tick */
                g_walk[own_].up = in_ && (g_walk[own_].was > frame || (r->timed && g_walk[own_].up && frame != (long)u->last));
                if (!in_ && frame == (long)u->last) {
                    g_walk[own_].once[u->clip] = 1;
                    g_walk[own_].seen[u->clip] = port_hdrig_tick;
                }
            }
            if (g_walk[own_].up)
                continue;
        } else if (c->kind == HELD) {
            /* the one before it here is the way down: once it is over */
            if (g_walk[own_].up || frame != (long)u->last || i == 0 || g_walk[own_].once[r->run[i - 1].clip] < 1)
                continue;
            g_walk[own_].seen[r->run[i - 1].clip] = port_hdrig_tick;
        } else if (c->kind == UP && !g_walk[own_].up)
            continue;
        body = c;
        made = c->kind == MADE ? u : NULL;
    }
    g_walk[own_].was = frame;
    if (mood == g_walk[own_].mood && mood >= 0)
        g_walk[own_].moody = g_walk[own_].moody + dt / MOOD > 1 ? 1 : g_walk[own_].moody + dt / MOOD;
    else if ((g_walk[own_].moody -= dt / MOOD) <= 0) {
        g_walk[own_].moody = 0;
        g_walk[own_].mood = mood;
    }
    if (made) {
        /* made by hand (hdmade.js): the pose of the frame the game shows, so it
         * lasts what the game's does, and after the last of them one a tick */
        double n = body->frames > 1 ? body->frames - 1 : 1, x, to_ = (double)(frame - (long)made->first);
        long gone;
        k = (int)(body - r->clip);
        gone = port_hdrig_tick - g_walk[own_].seen[k];
        x = g_walk[own_].once[k] * n;
        if (!g_walk[own_].seen[k] || gone > 12 || (frame != (long)made->last && x > to_ + 1.5))
            x = to_;                    /* another one, or from its start again */
        else if (!GamePaused)
            for (; gone > 0; gone--)
                if (x < to_ - 0.05)
                    x += (to_ - x) * 0.7 * body->fps / 60;      /* slower where hdmade.js says so */
                else if (frame == (long)made->last)
                    x = x < to_ - 0.001 ? to_ : x + 1;
        g_walk[own_].once[k] = (float)(x < n ? x / n : 1);
        g_walk[own_].seen[k] = port_hdrig_tick;
    } else if (body && body->kind >= 5 && body->kind != HELD) {
        /* from its start, unless he was in it a moment ago: the game goes
         * back and forth between two frames */
        k = (int)(body - r->clip);
        if (!g_walk[own_].seen[k] || port_hdrig_tick - g_walk[own_].seen[k] > 12)
            g_walk[own_].once[k] = 0;
        else if (!GamePaused && (g_walk[own_].once[k] += (port_hdrig_tick - g_walk[own_].seen[k]) * body->fps / 60) > 1)
            g_walk[own_].once[k] = 1;
        g_walk[own_].seen[k] = port_hdrig_tick;
        if (body->kind == 6 || body->kind == 7)
            r->caught = port_hdrig_tick;
    } else if (body && body->kind >= 2 && body->kind != HELD)
        body = walk(r, body, dt);
    else if (g_pace > 0)                /* his last steps, slower and slower as he comes to stand */
        for (i = 0; i < r->nclips; i++)
            if (r->clip[i].kind == 2) {
                walk(r, &r->clip[i], dt);
                break;
            }
    for (i = 0; i < r->nclips; i++)
        if (r->clip[i].kind == 1)
            face = &r->clip[i];
        else if (r->clip[i].kind == LEVEL && (!placed || DoIntro)) {
            level = &r->clip[i];
            r->level = (int)level->bone[level->bones - 1];
        }
    /* from what he was in to what he is in, all of them one between them */
    to = body ? (int)(body - r->clip) + 1 : 0;
    weight = g_walk[own_].weight;
    if (weight[0] < 0 || dt >= 1) {
        memset(weight, 0, sizeof g_walk[own_].weight);
        weight[to] = 1;
    } else if (weight[to] < 1) {
        float was = weight[to], is = was + dt / (g_pace_ease > 0 ? g_pace_ease : !r->timed ? body && body->kind >= 5 ? QUICK : EASE : body && body->kind < 5 ? SETTLE : STRIKE);
        is = is > 1 ? 1 : is;
        for (i = 0; i <= r->nclips; i++)
            weight[i] = i == to ? is : weight[i] * (1 - is) / (1 - was);
    }
    for (i = 0; i <= r->nclips; i++)
        part[i] = weight[i] * weight[i] * (3 - 2 * weight[i]);
    memset(in, -1, sizeof in);
    for (k = 0; k < r->nclips; k++)
        for (i = 0; i < (int)r->clip[k].bones; i++)
            in[k][r->clip[k].bone[i]] = (short)i;

    /* where the game has his hips: thrown through the air, or lying */
    if (r->hips >= 0 && r->bone[r->hips].follows >= 0 && r->bone[r->hips].follows < npal) {
        const float *g = (const float *)&pal[r->bone[r->hips].follows], *t = r->bone[r->hips].rel.t;
        for (i = 0; i < 3; i++)
            hip[i] = t[0] * g[i] + t[1] * g[3 + i] + t[2] * g[6 + i] + g[9 + i];
        hip[1] += ((const float *)&pal[0])[10] * (r->rooty - 1);
    }
    for (i = 0; i < r->nb; i++) {
        const Bone *b = &r->bone[i];
        Loc l = r->local[i], own;
        Mat m;

        if (b->follows < 0 || b->follows >= npal) {
            mat_loc(&b->rest, &r->world[i]);
            base[i] = r->world[i];
            memset(&r->move[i], 0, sizeof r->move[i]);
            r->move[i].r[0] = r->move[i].r[4] = r->move[i].r[8] = 1;
            continue;
        }
        /* as the fighter's bone turns */
        mat_loc(&b->rel, &m);
        {
            Mat g;
            memcpy(g.r, &pal[b->follows], sizeof g.r);
            memcpy(g.t, (const float *)&pal[b->follows] + 9, sizeof g.t);
            g.t[1] += ((const float *)&pal[0])[10] * (r->rooty - 1);
            mul(&m, &g, &base[i]);
        }
        if (b->parent >= 0) {
            Mat up, t;
            inverse(&base[b->parent], &up);
            mul(&base[i], &up, &t);
            quat_of(t.r, l.q);          /* and its own place */
        } else {
            quat_of(base[i].r, l.q);
            memcpy(l.t, base[i].t, sizeof l.t);
        }
        if (face && in[face - r->clip][i] >= 0)
        {
            clip_at(face, g_walk[own_].idle, (uint32_t)in[face - r->clip][i], &l);
            k = g_walk[own_].mood;
            if (g_walk[own_].moody > 0 && k >= 0 && k < r->nclips && r->clip[k].kind == FACE && in[k][i] >= 0) {
                clip_at(&r->clip[k], g_walk[own_].idle, (uint32_t)in[k][i], &own);
                mix(&l, &own, g_walk[own_].moody, &l);
            }
        } else {
            float all = part[0];
            for (k = 0; k < r->nclips; k++) {
                const Clip *c = &r->clip[k];
                if (c->kind == 1 || c->kind == LEVEL || part[k + 1] <= 0)
                    continue;
                if (in[k][i] >= 0)
                    clip_at(c, c->kind == HELD ? g_walk[own_].idle : c->kind >= 5 ? g_walk[own_].once[k] : c->kind >= 2 ? r->turn : g_walk[own_].idle, (uint32_t)in[k][i], &own);
                else
                    own = r->local[i];
                if (b->parent < 0 && (c->kind == THROWN || c->kind == LYING)) {
                    own.t[0] += hip[0];
                    if (c->kind == THROWN)
                        own.t[1] += hip[1];
                }
                all += part[k + 1];
                mix(&l, &own, part[k + 1] / all, &l);
            }
        }
        mat_loc(&l, &m);
        if (b->parent >= 0)
            mul(&m, &r->world[b->parent], &r->world[i]);
        else
            r->world[i] = m;
        /* in the intro he does not take his eyes off the other one */
        if (level && in[level - r->clip][i] >= 0) {
            Mat was = r->world[i];
            clip_at(level, 0, (uint32_t)in[level - r->clip][i], &own);
            if (i != r->level) {            /* the neck goes half the way */
                quat_of(was.r, l.q);
                mix(&l, &own, 0.5f, &own);
            }
            mat_loc(&own, &r->world[i]);
            memcpy(r->world[i].t, was.t, sizeof was.t);
        }
        mul(&r->restinv[i], &r->world[i], &r->move[i]);
    }
    /* in the character select every one of them stands on the same spot, his
     * hips over it: each game has its own in another place, and one after the
     * other they jumped aside. Never in a fight */
    if (g_select && r->hips >= 0) {
        float mid[2] = { part[0] * hip[0], part[0] * hip[2] }, all = part[0];
        for (k = 0; k < r->nclips; k++) {
            if (r->clip[k].kind == 1 || part[k + 1] <= 0 || in[k][r->hips] < 0)
                continue;
            mid[0] += part[k + 1] * r->clip[k].key[in[k][r->hips]].t[0];
            mid[1] += part[k + 1] * r->clip[k].key[in[k][r->hips]].t[2];
            all += part[k + 1];
        }
        for (i = 0; all > 0 && i < r->nb; i++) {
            r->world[i].t[0] -= mid[0] / all;
            r->world[i].t[2] -= mid[1] / all;
            mul(&r->restinv[i], &r->world[i], &r->move[i]);
        }
    }
    if (placed && r->legs > 0) {
        float much = part[0];
        for (k = 0; k < r->nclips; k++)
            if (r->clip[k].kind == MADE || ((r->clip[k].kind == DOWN || r->clip[k].kind == UP) && !settled(r, k)))
                much += part[k + 1];
        plant(r, skin, (const SKINMATRIX43 *)pal_p, much > 1 ? 1 : much);
        if (getenv("UMK3_LOG_RIG"))
            for (k = 0; k < r->legs; k++)
                printf("hd_sole: %p frame %ld leg %d much %.2f own %.1f hd %.1f\n", skin, frame, k, much,
                       own_low((const SKININFO *)port_own_skin(skin), (const SKINMATRIX43 *)pal_p, r->leg[k].own, r->leg[k].own_n) - r->floor,
                       sole_low(r, &r->leg[k]) - r->floor);
    }
    /* and what hangs on him: with no place of his but in a fight */
    if (r->cloth) {
        static const float still[16] = { 1, 0, 0, 0, 0, 0, 1, 0, 0, -1, 0, 0, 0, 0, 0, 1 };
        if (g_walk[own_].placed != placed)
            g_walk[own_].hang.of = NULL;
        g_walk[own_].placed = placed;
        port_hdcloth_calm = r->calm;
        port_hdcloth_move(r->cloth, &g_walk[own_].hang, (float *)r->world, placed ? g_walk[own_].m : still, placed ? port_hdrig_tick : (long)(now * 60), 
                          /* thrown through the Subway's roof the floor is the street's already while
                           * he is still under it: what hangs would be drawn up to it */
                          placed && g_walk[own_].m[14] > ShadowOffset - 0.5f ? ShadowOffset : -1e6f);
        for (i = 0; i < r->nb; i++)
            mul(&r->restinv[i], &r->world[i], &r->move[i]);
    }
    if (xmas_hat_tucks(r->skin[0]))
        mane(r);
    whip(r, own_, dt);
    /* what hangs on the fighter's joints goes where the model's are */
    for (i = 0; i < r->nb; i++) {
        const Bone *b = &r->bone[i];
        Mat m;
        if (!b->joint || b->follows < 0 || b->follows >= npal)
            continue;
        mat_loc(&b->rel, &m);
        inverse(&m, &m);
        mul(&m, &r->world[i], &m);
        memcpy(&pal[b->follows], &m, sizeof m);
    }
    /* In his stance he is never before the game's own model, not by a pixel:
     * one that leans out looks as if it could be hit where the fight has
     * nobody. One distance, found once, for the whole of it and for what he
     * walks, ducks and blocks out of it, so his feet do not slide; a blow is
     * where the game has it, fist and all */
    if (getenv("UMK3_LOG_RIG") && placed) {     /* how far his joints are from the game's own model's */
        float far_ = 0;
        for (i = 0; i < r->nb; i++) {
            const Bone *b = &r->bone[i];
            float d = 0;
            if (!b->joint || b->follows < 0 || b->follows >= npal)
                continue;
            for (k = 0; k < 3; k++)
                d += (r->world[i].t[k] - base[i].t[k]) * (r->world[i].t[k] - base[i].t[k]);
            far_ = d > far_ ? d : far_;
        }
        printf("hd_lag: %p %ld frame %ld in %d kind %d once %.2f weight %.2f far %.1f\n", skin, port_hdrig_tick, frame, to, body ? (int)body->kind : -1, body ? g_walk[own_].once[to - 1] : 0.0f, weight[to], sqrtf(far_));
    }
    if (placed && port_own_skin(skin)) {
        for (k = 0; k < r->nclips; k++)
            if (settled(r, k))
                stands += part[k + 1] * r->behind;
    }
    back(r, stands, pal, npal);
    if (port_tick_unseen)
        return;
    if (r->face)
        faces(r);
    for (v = 0; v < r->n[0] + r->n[1]; v++) {
        const Vert *x = &r->vert[v];
        const float *p = r->face ? r->face + v * 3 : x->p;
        float *o = &r->out[v * 3], s[3] = { 0, 0, 0 };
        if (v >= r->nv)
            break;
        for (k = 0; k < 4 && x->b[k] != 0xffff; k++) {
            const Mat *m = &r->move[x->b[k]];
            for (i = 0; i < 3; i++)
                s[i] += x->w[k] * (p[0] * m->r[i] + p[1] * m->r[3 + i] + p[2] * m->r[6 + i] + m->t[i]);
        }
        s[0] -= stands;
        memcpy(o, s, sizeof s);
    }
    if (getenv("UMK3_LOG_RIG") && reaches && placed) {
        float most = -1e9f, low = 1e9f, high = -1e9f;
        for (v = 0; v < r->n[0] + r->n[1] && v < r->nv; v++) {
            const float *o = &r->out[v * 3];
            most = o[0] > most ? o[0] : most;
            low = o[1] < low ? o[1] : low;
            high = o[1] > high ? o[1] : high;
        }
        printf("hd_reach: skin %p frame %ld own %.1f tall %.1f..%.1f hd %.1f tall %.1f..%.1f back %.1f\n", skin, frame, reach[0], reach[1], reach[2], most, low, high, stands);
    }
    {
        const float *fit = xmas_hat_tucks(r->skin[0]);
        if (fit)
            tuck(r, fit);
    }
}

int port_hdrig_skipped;

void port_hdrig_speared(int pulled)
{
    g_speared = port_hdrig_tick;
    if (pulled)
        g_pulled = port_hdrig_tick;
}

int port_hdrig_unseen(const void *skin)
{
    if (!port_tick_unseen || !find(skin))
        return 0;
    port_hdrig_skipped = 1;
    return 1;
}

int port_hdrig_caught(const void *skin, float out[3])
{
    Rig *r = find(skin);

    return r && r->caught && port_hdrig_tick - r->caught < 3 && port_hdrig_bone_at(skin, r->chest, out);
}

int port_hdrig_somewhere(const void *skin, float (*rnd)(void), float out[3])
{
    Rig *r = find(skin);
    float lo = 0, hi = 0, at, best = 0;
    int i, k, n = -1, up = 0;

    if (!r || !(r->last > 0) || r->nv <= 0)
        return 0;
    for (k = 0; k < 3; k++) {           /* along whichever way he is longest */
        float a = r->out[k], b = a;
        for (i = 0; i < r->nv; i += 37) {
            float y = r->out[i * 3 + k];
            a = y < a ? y : a;
            b = y > b ? y : b;
        }
        if (b - a > hi - lo)
            lo = a, hi = b, up = k;
    }
    at = lo + (hi - lo) * rnd();
    for (i = 0; i < 24; i++) {
        float d;
        k = (int)(rnd() * (float)r->nv) % r->nv;
        d = fabsf(r->out[k * 3 + up] - at);
        if (n < 0 || d < best)
            n = k, best = d;
    }
    memcpy(out, r->out + n * 3, sizeof(float) * 3);
    return 1;
}

long port_hdrig_frame(const void *skin)
{
    Rig *r = find(skin);

    return r ? g_walk[r->walk].was : -1;
}

const unsigned char *port_hdrig_shade(const void *skin)
{
    Rig *r = find(skin);

    return !r || !r->shade ? NULL : r->shade + r->start[r->skin[0] == skin ? 0 : 1];
}

const float *port_hdrig_verts(const void *skin)
{
    Rig *r = find(skin);
    return !r || !(r->last > 0) ? NULL : &r->out[(size_t)r->start[r->skin[0] == skin ? 0 : 1] * 3];
}

int port_hdrig_bone_at(const void *skin, int bone, float out[3])
{
    Rig *r = find(skin);

    if (!r || !(r->last > 0) || bone < 0 || bone >= r->nb)
        return 0;
    memcpy(out, r->world[bone].t, sizeof(float) * 3);
    return 1;
}

int port_hdrig_bone(const void *skin, int bone, float out[12])
{
    Rig *r = find(skin);

    if (!r || !(r->last > 0) || bone < 0 || bone >= r->nb)
        return 0;
    memcpy(out, &r->world[bone], sizeof(float) * 12);
    return 1;
}

int port_hdrig_seen_from(const void *skin, int bone, int g, float out[12])
{
    Rig *r = find(skin);
    Mat m;

    if (!r || !(r->last > 0) || bone < 0 || bone >= r->nb || g < 0 || g >= 8)
        return 0;
    inverse(&r->pal[g], &m);
    mul(&r->world[bone], &m, &m);
    memcpy(out, &m, sizeof m);
    return 1;
}
