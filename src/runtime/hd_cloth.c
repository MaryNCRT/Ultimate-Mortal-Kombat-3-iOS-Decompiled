/* SPDX-License-Identifier: GPL-2.0-or-later
 *
 * hd_cloth.c -- what hangs on a model from Mortal Kombat X. Port, not in the
 * binary.
 *
 * Chains of that game's own cloth bones (<skin>.cloth, layout:
 * launcher/app/ui/src/lib/mods/hdcloth.js) as points tied to one another: they
 * keep their speed in the stage while he moves, fall, are drawn back a little
 * to how the animation has them, and do not go through him or the floor. On
 * the game's ticks, sixty a second. Seen only: nothing of the fight reads it. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mods.h"
#include "hd_cloth.h"

#define CHAINS 24
#define CAPS 16
typedef struct { int first, n, bone[16]; float pull, kept, len[16], tip; } Chain;     /* its points: n + 1, the last its end */
typedef struct { int a, b; float r; } Cap;
struct HdCloth {
    float unit;
    int nchain, ncap, nodes;
    Chain chain[CHAINS];
    Cap cap[CAPS];
    float room[CLOTH_NODES][CAPS];      /* how near each may come to each */
};

static float dist(const float *a, const float *b)
{
    float x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2];
    return sqrtf(x * x + y * y + z * z);
}

/* the nearest place of a line between two points */
static void nearest(const float *a, const float *b, const float *p, float *o)
{
    float d[3], l = 0, t = 0;
    int k;
    for (k = 0; k < 3; k++) {
        d[k] = b[k] - a[k];
        l += d[k] * d[k];
        t += d[k] * (p[k] - a[k]);
    }
    t = l > 0 ? t / l : 0;
    t = t < 0 ? 0 : t > 1 ? 1 : t;
    for (k = 0; k < 3; k++)
        o[k] = a[k] + d[k] * t;
}

/* a chain's points where the bones are; its end goes on as its last link does */
static void points(const Chain *c, const float *world, float (*o)[3])
{
    int i, k;
    for (i = 0; i < c->n; i++)
        memcpy(o[i], world + c->bone[i] * 12 + 9, sizeof o[i]);
    for (k = 0; k < 3; k++)
        o[c->n][k] = 2 * o[c->n - 1][k] - o[c->n - 2][k];
}

static int by_size(const void *a, const void *b)
{
    float x = *(const float *)a, y = *(const float *)b;
    return (x > y) - (x < y);
}

HdCloth *port_hdcloth_load(const char *skinfile, const float *rest, int bones,
                           int (*at)(const void *ctx, int v, float p[3], int *bone), const void *ctx)
{
    char rel[160], path[1024], line[512];
    HdCloth *c;
    FILE *f;
    float *d, p[3], o[3];
    int i, j, k, b, n;

    snprintf(rel, sizeof rel, "%s.cloth", skinfile);
    if (!mods_find(rel, path, sizeof path) || !(f = fopen(path, "r")))
        return NULL;
    c = (HdCloth *)calloc(1, sizeof *c);
    while (c && fgets(line, sizeof line, f)) {
        Chain *h = &c->chain[c->nchain < CHAINS ? c->nchain : 0];
        Cap *q = &c->cap[c->ncap < CAPS ? c->ncap : 0];
        const char *s = line + 6;
        int a, z;

        sscanf(line, "unit %f", &c->unit);
        if (sscanf(line, "capsule %d %d", &a, &z) == 2 && c->ncap < CAPS && a >= 0 && z >= 0 && a < bones && z < bones) {
            q->a = a;
            q->b = z;
            c->ncap++;
        } else if (!strncmp(line, "chain ", 6) && c->nchain < CHAINS && sscanf(s, "%f %f%n", &h->pull, &h->kept, &n) == 2) {
            for (h->n = 0, s += n; h->n < 16 && sscanf(s, "%d%n", &b, &n) == 1 && b >= 0 && b < bones; s += n)
                h->bone[h->n++] = b;
            if (h->n < 2 || c->nodes + h->n + 1 > CLOTH_NODES)
                continue;
            h->first = c->nodes;
            c->nodes += h->n + 1;
            c->nchain++;
        }
    }
    fclose(f);
    if (!c || !c->nchain || !(c->unit > 0)) {
        free(c);
        return NULL;
    }
    /* as thick as the model is there: the middle of its skin's distances */
    d = (float *)malloc(sizeof(float) * 20000);
    for (i = 0; d && i < c->ncap; i++) {
        Cap *q = &c->cap[i];
        const float *a = rest + q->a * 12 + 9, *z = rest + q->b * 12 + 9;
        for (n = 0, j = 0; n < 20000 && at(ctx, j, p, &b); j++)
            if (b == q->a || b == q->b) {
                nearest(a, z, p, o);
                /* past its ends is another's */
                if (dist(o, a) > 0 && dist(o, z) > 0)
                    d[n++] = dist(p, o);
            }
        if (n > 8) {
            qsort(d, (size_t)n, sizeof *d, by_size);
            q->r = d[n / 2];
        }
    }
    free(d);
    /* what lies closer than that as it is worn may stay so */
    for (i = 0; i < c->nchain; i++) {
        Chain *h = &c->chain[i];
        float x[17][3];
        points(h, rest, x);
        for (j = 0; j < h->n; j++)
            h->len[j] = dist(x[j], x[j + 1]);
        for (j = 0; j <= h->n; j++)
            for (k = 0; k < c->ncap; k++) {
                nearest(rest + c->cap[k].a * 12 + 9, rest + c->cap[k].b * 12 + 9, x[j], o);
                c->room[h->first + j][k] = fminf(c->cap[k].r, dist(o, x[j]) * 0.95f);
            }
    }
    printf("hd_cloth: %s, %d that hang\n", rel, c->nchain);
    return c;
}

void port_hdcloth_free(HdCloth *c) { free(c); }

/* a row vector through a player's place, and back; dir: a way, not a place */
static void out_(const float *m, const float *p, float *o)
{
    int k;
    float q[3] = { p[0], p[1], p[2] };
    for (k = 0; k < 3; k++)
        o[k] = q[0] * m[k] + q[1] * m[4 + k] + q[2] * m[8 + k] + m[12 + k];
}
static void in_(const float *m, float size2, const float *p, float *o)
{
    int k;
    float q[3] = { p[0] - m[12], p[1] - m[13], p[2] - m[14] };
    for (k = 0; k < 3; k++)
        o[k] = (q[0] * m[k * 4] + q[1] * m[k * 4 + 1] + q[2] * m[k * 4 + 2]) / size2;
}

/* the turn that takes way a to way b, put after a bone's own */
static void swing(float *r, const float *a, const float *b)
{
    float la = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]), lb = sqrtf(b[0] * b[0] + b[1] * b[1] + b[2] * b[2]);
    float x[3], c, s, v[3];
    int i, k;

    if (!(la > 0) || !(lb > 0))
        return;
    x[0] = (a[1] * b[2] - a[2] * b[1]) / (la * lb);
    x[1] = (a[2] * b[0] - a[0] * b[2]) / (la * lb);
    x[2] = (a[0] * b[1] - a[1] * b[0]) / (la * lb);
    c = (a[0] * b[0] + a[1] * b[1] + a[2] * b[2]) / (la * lb);
    if (c < -0.999f)
        return;
    s = 1 / (1 + c);
    for (i = 0; i < 3; i++) {           /* v' = v c + x*v + x (x.v)/(1+c) */
        float *w = r + i * 3, t = x[0] * w[0] + x[1] * w[1] + x[2] * w[2];
        v[0] = x[1] * w[2] - x[2] * w[1];
        v[1] = x[2] * w[0] - x[0] * w[2];
        v[2] = x[0] * w[1] - x[1] * w[0];
        for (k = 0; k < 3; k++)
            v[k] += w[k] * c + x[k] * t * s;
        memcpy(w, v, sizeof v);
    }
}

void port_hdcloth_move(const HdCloth *c, HdHang *h, float *world, const float *m, long tick, float floor)
{
    float size2 = m[0] * m[0] + m[1] * m[1] + m[2] * m[2], x[17][3], o[3], g[3], fall;
    long steps = tick - h->tick;
    int i, j, k, q, fresh, n;

    if (!(size2 > 0))
        return;
    /* not seen for a while, or put somewhere else at once: as it is animated */
    fresh = h->of != c || steps < 0 || steps > 20 || dist(m + 12, h->m + 12) > 80 * c->unit * sqrtf(size2);
    if (steps > 4)
        steps = 4;
    fall = 981.0f / 3600.0f * c->unit;
    for (k = 0; k < 3; k++)             /* the stage's down, its z, in his */
        g[k] = -m[k * 4 + 2] / sqrtf(size2) * fall;
    for (i = 0; i < c->nchain; i++) {
        const Chain *l = &c->chain[i];
        float (*p)[3] = &h->p[l->first], (*was)[3] = &h->was[l->first];

        points(l, world, x);
        if (fresh) {
            for (j = 0; j <= l->n; j++) {
                out_(m, x[j], p[j]);
                memcpy(was[j], p[j], sizeof p[j]);
            }
            continue;
        }
        /* they are kept in the stage: he goes, they are left behind */
        for (j = 0; j <= l->n; j++) {
            in_(m, size2, p[j], p[j]);
            in_(m, size2, was[j], was[j]);
        }
        for (n = 0; n < steps; n++) {
            for (j = 1; j <= l->n; j++)
                for (k = 0; k < 3; k++) {
                    float v = (p[j][k] - was[j][k]) * l->kept, most = 12 * c->unit;
                    v = v > most ? most : v < -most ? -most : v;
                    was[j][k] = p[j][k];
                    p[j][k] += v + g[k] + (x[j][k] - p[j][k]) * l->pull;
                }
            for (q = 0; q < 4; q++) {
                memcpy(p[0], x[0], sizeof p[0]);
                for (j = 1; j <= l->n; j++) {
                    float d = dist(p[j - 1], p[j]), s = d > 0 ? (d - l->len[j - 1]) / d : 0, hold = j == 1 ? 0 : 0.5f;
                    for (k = 0; k < 3; k++) {
                        float e = (p[j][k] - p[j - 1][k]) * s;
                        p[j - 1][k] += e * hold;
                        p[j][k] -= e * (1 - hold);
                    }
                }
                for (j = 1; j <= l->n; j++) {
                    for (k = 0; k < c->ncap; k++) {
                        float room = c->room[l->first + j][k], d;
                        int a;
                        nearest(world + c->cap[k].a * 12 + 9, world + c->cap[k].b * 12 + 9, p[j], o);
                        d = dist(p[j], o);
                        if (d < room && d > 0)
                            for (a = 0; a < 3; a++)
                                p[j][a] = o[a] + (p[j][a] - o[a]) * room / d;
                    }
                    out_(m, p[j], o);
                    if (o[2] < floor) {
                        o[2] = floor;
                        in_(m, size2, o, p[j]);
                    }
                }
            }
        }
        memcpy(p[0], x[0], sizeof p[0]);
        /* each link at its own length from where he is now, for a frame
         * between two ticks */
        for (j = 1; j <= l->n; j++) {
            float d = dist(p[j - 1], p[j]), s = d > 0 ? l->len[j - 1] / d : 0;
            for (k = 0; k < 3 && s > 0; k++)
                p[j][k] = p[j - 1][k] + (p[j][k] - p[j - 1][k]) * s;
        }
        for (j = 0; j < l->n; j++) {
            float a[3], b[3], *w = world + l->bone[j] * 12;
            for (k = 0; k < 3; k++) {
                a[k] = x[j + 1][k] - x[j][k];
                b[k] = p[j + 1][k] - p[j][k];
            }
            swing(w, a, b);
            memcpy(w + 9, p[j], sizeof p[j]);
        }
        for (j = 0; j <= l->n; j++) {
            out_(m, p[j], p[j]);
            out_(m, was[j], was[j]);
        }
    }
    h->of = c;
    h->tick = tick;
    memcpy(h->m, m, sizeof h->m);
}
