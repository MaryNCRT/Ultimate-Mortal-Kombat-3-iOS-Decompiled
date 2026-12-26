/* SPDX-License-Identifier: GPL-2.0-or-later
 *
 * hd_cloth.c -- what hangs on a model from Mortal Kombat X. Port, not in the
 * binary.
 *
 * That game's cloth as its package has it set up (<skin>.cloth, layout:
 * launcher/app/ui/src/lib/mods/hdcloth.js): a mesh of points, some worn on
 * him, with that game's gravity, damping, friction, stiffness, radii and body
 * capsules. A step as its setup lists it: links, bends, then no point farther
 * from where it is worn than its cloth is long; and out of his body. Its bones
 * go with the triangles nearest to them. On the game's ticks, sixty a second.
 * Seen only: nothing of the fight reads it. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mods.h"
#include "hd_cloth.h"

#define TRIS 1024
#define SPANS 3072
#define MOVED 160
#define LEFT 0.2f                       /* how much of his way it is left behind by: here he
                                         * is at full speed from one tick to the next */
#define JUMP 7.0f                       /* centimetres a frame a leg may go under what hangs */
#define SETTLE 40                       /* steps before it is first seen */

typedef struct { int n, bone[4]; float w[4], at[4][3], r, bend; int fixed, piece; } Point;
typedef struct { int a, b; float len; } Span;
typedef struct { int p[4]; float w[4], rest, k; } Bend;
typedef struct { int bone, first, last; float a[3], b[3], ra, rb, tall; unsigned char on[CLOTH_NODES / 8]; } Cap;
typedef struct { int bone, n, tri[3]; float w[3], at[3][3], turn[3][9]; } Moved;
typedef struct { float gravity, damping, friction, stiff; } Piece;
struct HdCloth {
    int np, nt, nspan, nbend, ntie, ncap, nmoved, npiece;
    Point point[CLOTH_NODES];
    int tri[TRIS][3];
    Span span[SPANS], tie[CLOTH_NODES];
    Bend bend[SPANS];
    float near_[CLOTH_CAPS][CLOTH_NODES];
    Cap cap[CLOTH_CAPS];
    Moved moved[MOVED];
    Piece piece[32];
};

static float dot(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static void sub(const float *a, const float *b, float *o) { int k; for (k = 0; k < 3; k++) o[k] = a[k] - b[k]; }
static void cross(const float *a, const float *b, float *o)
{
    float x = a[1] * b[2] - a[2] * b[1], y = a[2] * b[0] - a[0] * b[2], z = a[0] * b[1] - a[1] * b[0];
    o[0] = x; o[1] = y; o[2] = z;
}
static float unit(float *a)
{
    float l = sqrtf(dot(a, a));
    int k;
    for (k = 0; k < 3 && l > 0; k++)
        a[k] /= l;
    return l;
}
static float dist(const float *a, const float *b) { float d[3]; sub(a, b, d); return sqrtf(dot(d, d)); }

/* a place from a bone, where the bone is */
static void put(const float *bone, const float *p, float *o)
{
    int k;
    for (k = 0; k < 3; k++)
        o[k] = p[0] * bone[k] + p[1] * bone[3 + k] + p[2] * bone[6 + k] + bone[9 + k];
}
static void worn(const Point *v, const float *world, float *o)
{
    float q[3];
    int i, k;
    o[0] = o[1] = o[2] = 0;
    for (i = 0; i < v->n; i++) {
        put(world + v->bone[i] * 12, v->at[i], q);
        for (k = 0; k < 3; k++)
            o[k] += q[k] * v->w[i];
    }
}
/* a triangle's own turn (rows) and place, its first corner */
static void frame(const float *a, const float *b, const float *c, float *r)
{
    float u[3];
    sub(b, a, r);
    unit(r);
    sub(c, a, u);
    cross(r, u, r + 6);
    unit(r + 6);
    cross(r + 6, r, r + 3);
}
/* how much of each corner the place of a triangle nearest to p is */
static float nearest_tri(const float *a, const float *b, const float *c, const float *p, float *w)
{
    float best = 1e30f, q[3];
    int i, j, k;
    /* the few that a cloth has: tried over, finely enough for a weight */
    for (i = 0; i <= 12; i++)
        for (j = 0; i + j <= 12; j++) {
            float u = i / 12.0f, v = j / 12.0f, d;
            for (k = 0; k < 3; k++)
                q[k] = a[k] * (1 - u - v) + b[k] * u + c[k] * v;
            d = dist(q, p);
            if (d < best) {
                best = d;
                w[0] = 1 - u - v; w[1] = u; w[2] = v;
            }
        }
    return best;
}

/* links, bends, ties and what each bone goes with, from the cloth at rest */
static int woven(HdCloth *c, int p0, int t0, int m0, const float (*x)[3], const float *rest)
{
    int i, j, k, e, f;

    for (i = t0; i < c->nt; i++)
        for (e = 0; e < 3; e++) {
            int a = c->tri[i][e], b = c->tri[i][(e + 1) % 3], had = 0;
            for (j = t0; j < i && !had; j++)
                for (f = 0; f < 3; f++) {
                    int d = c->tri[j][f], g = c->tri[j][(f + 1) % 3];
                    if ((d == a && g == b) || (d == b && g == a)) {     /* two triangles' */
                        Bend *n = &c->bend[c->nbend];
                        float along[3], u[3], v[3], ha, hb, ta, tb, l, m[3], g_[3], s;
                        int A = c->tri[i][(e + 2) % 3], B = c->tri[j][(f + 2) % 3];
                        had = 1;
                        if (c->nbend >= SPANS)
                            return 0;
                        sub(x[b], x[a], along);
                        l = unit(along);
                        sub(x[A], x[a], u);
                        sub(x[B], x[a], v);
                        ta = dot(u, along); tb = dot(v, along);
                        ha = sqrtf(fmaxf(0, dot(u, u) - ta * ta)); hb = sqrtf(fmaxf(0, dot(v, v) - tb * tb));
                        if (!(ha > 0) || !(hb > 0) || !(l > 0))
                            break;
                        n->p[0] = A; n->p[1] = B; n->p[2] = a; n->p[3] = b;
                        n->w[0] = hb / (ha + hb); n->w[1] = ha / (ha + hb);
                        s = (n->w[0] * ta + n->w[1] * tb) / l;
                        n->w[2] = -(1 - s); n->w[3] = -s;
                        for (k = 0; k < 3; k++)
                            m[k] = n->w[0] * x[A][k] + n->w[1] * x[B][k] + n->w[2] * x[a][k] + n->w[3] * x[b][k];
                        cross(along, u, g_);
                        cross(v, along, u);
                        for (k = 0; k < 3; k++)
                            g_[k] += u[k];
                        unit(g_);
                        n->rest = dot(m, g_);
                        n->k = (c->point[A].bend + c->point[B].bend + c->point[a].bend + c->point[b].bend) / 4;
                        c->nbend++;
                        break;
                    }
                }
            if (!had) {
                if (c->nspan >= SPANS)
                    return 0;
                c->span[c->nspan].a = a;
                c->span[c->nspan].b = b;
                c->span[c->nspan++].len = dist(x[a], x[b]);
            }
        }
    for (i = p0; i < c->np; i++) {
        Span *t = &c->tie[c->ntie];
        if (c->point[i].fixed)
            continue;
        t->a = -1;
        t->b = i;
        for (j = p0; j < c->np; j++)
            if (c->point[j].fixed && (t->a < 0 || dist(x[i], x[j]) < t->len)) {
                t->a = j;
                t->len = dist(x[i], x[j]);
            }
        c->ntie += t->a >= 0;
    }
    for (i = m0; i < c->nmoved; i++) {
        Moved *n = &c->moved[i];
        const float *b = rest + n->bone * 12;
        float near[3] = { 1e30f, 1e30f, 1e30f }, w[3], all = 0;
        n->n = 0;
        for (j = t0; j < c->nt; j++) {
            float d = nearest_tri(x[c->tri[j][0]], x[c->tri[j][1]], x[c->tri[j][2]], b + 9, w);
            for (k = 0; k < 3 && d >= near[k]; k++)
                ;
            if (k == 3)
                continue;
            for (e = 2; e > k; e--) {
                near[e] = near[e - 1];
                n->tri[e] = n->tri[e - 1];
            }
            near[k] = d;
            n->tri[k] = j;
            n->n += n->n < 3;
        }
        for (j = 0; j < n->n; j++)
            all += n->w[j] = 1 / (near[j] * near[j] + 1e-4f);
        for (j = 0; j < n->n; j++) {
            const int *t = c->tri[n->tri[j]];
            float r[9], d[3];
            n->w[j] = n->w[j] / all < 0.01f ? 0 : n->w[j] / all;
            frame(x[t[0]], x[t[1]], x[t[2]], r);
            sub(b + 9, x[t[0]], d);
            for (k = 0; k < 3; k++)
                n->at[j][k] = dot(d, r + k * 3);
            for (e = 0; e < 3; e++)
                for (k = 0; k < 3; k++)
                    n->turn[j][e * 3 + k] = dot(b + e * 3, r + k * 3);
        }
    }
    return 1;
}

static unsigned char g_bent[CLOTH_CAPS]; /* this one stands far from how it does at rest */

/* how far a place is into a capsule, and which way is out */
static float into(const Cap *q, const float *cap, const float *p, float more, float *n)
{
    float ab[3], d[3], l2, t, l;
    int k;
    sub(cap + 3, cap, ab);
    sub(p, cap, d);
    l2 = dot(ab, ab);
    t = l2 > 0 ? dot(d, ab) / l2 : 0;
    t = t < 0 ? 0 : t > 1 ? 1 : t;
    for (k = 0; k < 3; k++)
        n[k] = d[k] - ab[k] * t;
    l = unit(n);
    return l > 0 ? q->ra + (q->rb - q->ra) * t + more - l : 0;
}
static void at_rest(const Point *q, const float *rest, float x[3])
{
    int i, k;
    x[0] = x[1] = x[2] = 0;
    for (i = 0; i < q->n; i++) {
        float y[3];
        put(rest + q->bone[i] * 12, q->at[i], y);
        for (k = 0; k < 3; k++)
            x[k] += y[k] * q->w[i];
    }
}

static int by_size(const void *a, const void *b)
{
    float x = *(const float *)a, y = *(const float *)b;
    return (x > y) - (x < y);
}

HdCloth *port_hdcloth_load(const char *skinfile, const float *rest, int bones,
                           int (*at)(const void *ctx, int v, float p[3], int *bone), const void *ctx)
{
    char rel[160], path[1024], line[4096];
    float (*x)[3];
    HdCloth *c;
    FILE *f;
    int i, n, ok = 1, p0 = 0, t0 = 0, m0 = 0;

    snprintf(rel, sizeof rel, "%s.cloth", skinfile);
    if (!mods_find(rel, path, sizeof path) || !(f = fopen(path, "r")))
        return NULL;
    c = (HdCloth *)calloc(1, sizeof *c);
    x = (float (*)[3])calloc(CLOTH_NODES, sizeof *x);
    ok = c && x;
    while (ok) {
        const char *s = line + 1;
        int more = fgets(line, sizeof line, f) != NULL;
        if (!more || !strncmp(line, "cloth ", 6)) {     /* the one before is all there */
            ok = !c->npiece || woven(c, p0, t0, m0, (const float (*)[3])x, rest);
            if (!more || !ok)
                break;
            p0 = c->np; t0 = c->nt; m0 = c->nmoved;
            ok = c->npiece < 32;
            if (ok) {
                Piece *q = &c->piece[c->npiece++];
                ok = sscanf(line + 6, "%f %f %f %f", &q->gravity, &q->damping, &q->friction, &q->stiff) == 4;
            }
        } else if (line[0] == 'v' && c->npiece) {
            Point *v = &c->point[c->np];
            ok = c->np < CLOTH_NODES && sscanf(s, "%d %f %f %d%n", &v->fixed, &v->r, &v->bend, &v->n, &n) == 4 && v->n > 0 && v->n <= 4;
            for (i = 0; ok && i < v->n; i++) {
                s += n;
                ok = sscanf(s, "%d %f %f %f %f%n", &v->bone[i], &v->w[i], &v->at[i][0], &v->at[i][1], &v->at[i][2], &n) == 5 && v->bone[i] >= 0 && v->bone[i] < bones;
            }
            if (ok) {
                v->piece = c->npiece - 1;
                worn(v, rest, x[c->np++]);
            }
        } else if (line[0] == 't' && c->npiece) {
            int *t = c->tri[c->nt];
            ok = c->nt < TRIS && sscanf(s, "%d %d %d", t, t + 1, t + 2) == 3;
            for (i = 0; ok && i < 3; i++)
                ok = (t[i] += p0) >= p0 && t[i] < c->np;
            c->nt += ok;
        } else if (line[0] == 'c' && c->npiece) {
            Cap *q = &c->cap[c->ncap];
            int left, one;
            ok = c->ncap < CLOTH_CAPS && sscanf(s, "%d %f %f %f %f %f %f %f %f %d%n", &q->bone, q->a, q->a + 1, q->a + 2, q->b, q->b + 1, q->b + 2, &q->ra, &q->rb, &left, &n) == 10 && q->bone >= 0 && q->bone < bones;
            q->first = p0;
            q->last = c->np;
            for (; ok && left > 0; left--) {
                s += n;
                ok = sscanf(s, "%d%n", &one, &n) == 1 && one >= 0 && (one += p0) < c->np;
                if (ok)
                    q->on[one >> 3] |= (unsigned char)(1 << (one & 7));
            }
            c->ncap += ok;
        } else if (line[0] == 'b' && c->npiece) {
            ok = c->nmoved < MOVED && sscanf(s, "%d", &i) == 1 && i >= 0 && i < bones;
            if (ok)
                c->moved[c->nmoved++].bone = i;
        }
    }
    fclose(f);
    free(x);
    if (!ok || !c->npiece) {
        printf("hd_cloth: %s left out (not as expected)\n", rel);
        free(c);
        return NULL;
    }
    /* that game's capsules are within the skin here and there: as thick as
     * three quarters of it, a quarter more at the most */
    {
        float *d = (float *)malloc(sizeof(float) * 20000), v[3], a[3], b[3], o[3];
        for (i = 0; d && i < c->ncap; i++) {
            Cap *q = &c->cap[i];
            float grow, cap[6], ab[3], l2, t;
            int j, bone, many = 0;
            put(rest + q->bone * 12, q->a, a);
            put(rest + q->bone * 12, q->b, b);
            memcpy(cap, a, sizeof a);
            memcpy(cap + 3, b, sizeof b);
            sub(b, a, ab);
            l2 = dot(ab, ab);
            for (j = 0; many < 20000 && at(ctx, j, v, &bone); j++) {
                if (bone != q->bone || !(l2 > 0))
                    continue;
                sub(v, a, o);
                t = dot(o, ab) / l2;
                if (t > 0 && t < 1) {
                    float r = q->ra + (q->rb - q->ra) * t;
                    d[many++] = (r - into(q, cap, v, 0, o)) / r;
                }
            }
            if (many < 24)
                continue;
            qsort(d, (size_t)many, sizeof *d, by_size);
            grow = fminf(1.25f, fmaxf(1, d[many * 3 / 4]));
            /* no thicker than leaves the cloth where it hangs on the model */
            for (j = q->first; j < q->last; j++)
                if (!c->point[j].fixed && (q->on[j >> 3] >> (j & 7) & 1)) {
                    at_rest(&c->point[j], rest, v);
                    grow = fmaxf(1, fminf(grow, 1 - into(q, cap, v, 0, o) / q->ra));
                }
            q->ra *= grow;
            q->rb *= grow;
        }
        free(d);
        /* and how near each point may come: its own thickness, or as near as it
         * is there, where some lie closer than that */
        for (i = 0; i < c->ncap; i++) {
            Cap *q = &c->cap[i];
            float cap[6];
            int j;
            put(rest + q->bone * 12, q->a, cap);
            put(rest + q->bone * 12, q->b, cap + 3);
            sub(cap + 3, cap, a);
            unit(a);
            q->tall = fabsf(a[1]);
            for (j = q->first; j < q->last; j++) {
                at_rest(&c->point[j], rest, v);
                c->near_[i][j] = fminf(c->point[j].r, -into(q, cap, v, 0, o));
            }
        }
    }
    printf("hd_cloth: %s, %d cloths, %d points, %d triangles, %d bones\n", rel, c->npiece, c->np, c->nt, c->nmoved);
    return c;
}

void port_hdcloth_free(HdCloth *c) { free(c); }

/* a row vector through a player's place, and back */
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

static int hits(const Cap *q, int i) { return i >= q->first && i < q->last && (q->on[i >> 3] >> (i & 7) & 1); }

/* a leg does not come through between two points either: the middle of a link
 * that is in him takes both its ends out, and they do not gain speed by it */
static void middles(const HdCloth *c, float (*p)[3], float (*was)[3], const float (*side)[3], const float (*cap)[6])
{
    int i, j, k;
    for (j = 0; j < c->ncap; j++) {
        const Cap *q = &c->cap[j];
        for (i = 0; i < c->nspan; i++) {
            const Span *s = &c->span[i];
            float m[3], n[3], w[3], in, a = !c->point[s->a].fixed, b = !c->point[s->b].fixed;
            if (a + b == 0 || !(hits(q, s->a) || hits(q, s->b)))
                continue;
            for (k = 0; k < 3; k++)
                m[k] = (p[s->a][k] + p[s->b][k]) / 2;
            in = into(q, cap[j], m, (c->near_[j][s->a] + c->near_[j][s->b]) / 2, n);
            if (!(in > 0))
                continue;
            for (k = 0; k < 3; k++)
                m[k] = (side[s->a][k] + side[s->b][k]) / 2;
            into(q, cap[j], m, 0, w);
            if (!g_bent[j] && dot(w, n) < 0)          /* he is past it: the step's own way round */
                continue;
            in = in * 2 / (a + b);
            for (k = 0; k < 3; k++) {
                p[s->a][k] += n[k] * in * a;
                p[s->b][k] += n[k] * in * b;
                if (was) {
                    was[s->a][k] += n[k] * in * a;
                    was[s->b][k] += n[k] * in * b;
                }
            }
        }
    }
}

/* one step of `part` of a tick; cap: the capsules' ends as they are in it,
 * before: as they were in the last; side: where each point is worn */
static void step(const HdCloth *c, HdHang *h, const float *up, float part, const float (*side)[3], const float (*before)[6], const float (*cap)[6], const float *m, float size2, float floor)
{
    float (*p)[3] = h->p, d[3], n[3];
    int i, j, k;

    for (i = 0; i < c->np; i++) {
        const Piece *q = &c->piece[c->point[i].piece];
        float keep = powf(1 - q->damping, part);      /* a tick: a second of it would hang in no air at all */
        if (c->point[i].fixed)
            continue;
        for (k = 0; k < 3; k++) {
            float v = (p[i][k] - h->was[i][k]) * keep;
            h->was[i][k] = p[i][k];
            p[i][k] += v + up[k] * q->gravity * part * part / 3600;
        }
    }
    for (i = 0; i < c->nspan; i++) {
        const Span *s = &c->span[i];
        float ia = !c->point[s->a].fixed, ib = !c->point[s->b].fixed, l;
        sub(p[s->b], p[s->a], d);
        l = sqrtf(dot(d, d));
        if (!(l > 0) || ia + ib == 0)
            continue;
        l = (l - s->len) / l * c->piece[c->point[s->a].piece].stiff / (ia + ib);
        for (k = 0; k < 3; k++) {
            p[s->a][k] += d[k] * l * ia;
            p[s->b][k] -= d[k] * l * ib;
        }
    }
    for (i = 0; i < c->nbend; i++) {
        const Bend *b = &c->bend[i];
        float along[3], u[3], v[3], all = 0;
        for (k = 0; k < 3; k++)
            d[k] = b->w[0] * p[b->p[0]][k] + b->w[1] * p[b->p[1]][k] + b->w[2] * p[b->p[2]][k] + b->w[3] * p[b->p[3]][k];
        if (b->rest > 1e-4f || b->rest < -1e-4f) {
            sub(p[b->p[3]], p[b->p[2]], along);
            sub(p[b->p[0]], p[b->p[2]], u);
            sub(p[b->p[1]], p[b->p[2]], v);
            cross(along, u, n);
            cross(v, along, u);
            for (k = 0; k < 3; k++)
                n[k] += u[k];
            unit(n);
            for (k = 0; k < 3; k++)
                d[k] -= n[k] * b->rest;
        }
        for (j = 0; j < 4; j++)
            all += c->point[b->p[j]].fixed ? 0 : b->w[j] * b->w[j];
        for (j = 0; j < 4 && all > 1e-6f; j++)
            for (k = 0; k < 3 && !c->point[b->p[j]].fixed; k++)
                p[b->p[j]][k] -= d[k] * b->w[j] / all * b->k;
    }
    for (i = 0; i < c->ntie; i++) {
        const Span *s = &c->tie[i];
        float l;
        sub(p[s->b], p[s->a], d);
        l = sqrtf(dot(d, d));
        for (k = 0; k < 3 && l > s->len; k++)
            p[s->b][k] = p[s->a][k] + d[k] * s->len / l;
    }
    for (j = 0; j < c->ncap; j++) {
        const Cap *q = &c->cap[j];
        const float *a = cap[j], *b = cap[j] + 3;
        float ab[3], l2;
        sub(b, a, ab);
        l2 = dot(ab, ab);
        for (i = q->first; i < q->last; i++) {
            float t, r, l, drag, o[3];
            int round;
            if (c->point[i].fixed || !(q->on[i >> 3] >> (i & 7) & 1))
                continue;
            sub(p[i], a, d);
            t = l2 > 0 ? dot(d, ab) / l2 : 0;
            t = t < 0 ? 0 : t > 1 ? 1 : t;
            for (k = 0; k < 3; k++)
                o[k] = a[k] + ab[k] * t;
            r = q->ra + (q->rb - q->ra) * t + c->near_[j][i];
            sub(p[i], o, n);
            l = unit(n);
            if (l >= r || !(l > 0))
                continue;
            /* out on the side it is worn on, round him if it got to the other;
             * of a leg that is up or down flat, on the side it lies */
            sub(side[i], a, d);
            t = l2 > 0 ? dot(d, ab) / l2 : 0;
            t = t < 0 ? 0 : t > 1 ? 1 : t;
            for (k = 0; k < 3; k++)
                d[k] -= ab[k] * t;
            unit(d);
            round = !g_bent[j] && dot(d, n) < 0;
            for (k = 0; k < 3 && round; k++)
                n[k] += d[k] * 0.4f;
            unit(n);
            sub(p[i], a, d);
            t = l2 > 0 ? dot(d, ab) / l2 : 0;
            t = t < 0 ? 0 : t > 1 ? 1 : t;
            for (k = 0; k < 3; k++)
                p[i][k] = o[k] + n[k] * r;
            /* put out of him, not thrown: from here it goes no faster outward
             * than he does; and along him it drags */
            for (k = 0; k < 3; k++)
                o[k] = before[j][k] + (before[j][3 + k] - before[j][k]) * t;
            for (k = 0; k < 3; k++)
                d[k] = p[i][k] - h->was[i][k] - (a[k] + ab[k] * t - o[k]);
            t = dot(d, n);
            for (k = 0; k < 3; k++)
                d[k] -= n[k] * t;
            /* as hard as it is pressed on him */
            drag = sqrtf(dot(d, d));
            drag = drag > 0 ? fminf(1, c->piece[c->point[i].piece].friction * (r - l) / drag) : 0;
            for (k = 0; k < 3; k++)
                h->was[i][k] += d[k] * (round ? 1 : drag) + (t > 0 ? n[k] * t : 0);
        }
    }
    middles(c, p, h->was, side, cap);
    for (i = 0; i < c->np; i++) {
        float o[3];
        if (c->point[i].fixed)
            continue;
        out_(m, p[i], o);
        if (o[2] < floor) {
            o[2] = floor;
            in_(m, size2, o, p[i]);
        }
    }
}

/* where a place by a capsule goes as that goes from `a` to `b`: as far along
 * it and as far off it, turned as its axis turns */
static void along_with(const float *a, const float *b, const float *p, float *q)
{
    float u[3], v[3], w[3], d[3], x[3], la, lb, c, t;
    int k;
    sub(a + 3, a, u); sub(b + 3, b, v); sub(p, a, d);
    la = unit(u); lb = unit(v);
    if (!(la > 0) || !(lb > 0)) {
        for (k = 0; k < 3; k++)
            q[k] = p[k] + b[k] - a[k];
        return;
    }
    cross(u, v, w);
    c = dot(u, v);
    if (c < -0.9f)
        c = -0.9f;
    cross(w, d, x);
    t = dot(w, d) / (1 + c);
    for (k = 0; k < 3; k++)
        q[k] = b[k] + d[k] * c + x[k] + w[k] * t;
}

/* this game ducks in four frames: a leg that jumps would go through what
 * hangs on it, so that goes with the part of him it is by and hangs from
 * there on. A walk's legs are slower than that */
static void carried(const HdCloth *c, HdHang *h, const float (*now)[6], int steps, long tick)
{
    float mean[3] = { 0 }, jump = 0, l;
    int i, j, k, n;

    for (j = 0; j < c->ncap; j++)
        for (k = 0; k < 6; k++)
            mean[k % 3] += (now[j][k] - h->cap[j][k]) / (2 * c->ncap);
    for (j = 0; j < c->ncap; j++)
        for (n = 0; n < 6; n += 3) {
            for (k = 0, l = 0; k < 3; k++)
                l += (now[j][n + k] - h->cap[j][n + k] - mean[k]) * (now[j][n + k] - h->cap[j][n + k] - mean[k]);
            jump = fmaxf(jump, sqrtf(l) / steps);
        }
    jump = fminf(1, (jump - JUMP) / JUMP);
    if (!(jump > 0))
        return;
    if (getenv("UMK3_LOG_CLOTH"))
        printf("hd_cloth: %ld jump %.2f\n", tick, jump);
    for (i = 0; i < c->np; i++) {
        float to[3] = { 0 }, all = 0;
        if (c->point[i].fixed)
            continue;
        for (j = 0; j < c->ncap; j++) {
            float o[3], q[3], gap, w;
            if (!hits(&c->cap[j], i))
                continue;
            gap = fmaxf(0, -into(&c->cap[j], h->cap[j], h->p[i], c->near_[j][i], o));
            w = 1 / (1 + gap * gap);
            along_with(h->cap[j], now[j], h->p[i], q);
            for (k = 0; k < 3; k++)
                to[k] += q[k] * w;
            all += w;
        }
        for (k = 0; k < 3 && all > 0; k++) {
            float o = (to[k] / all - h->p[i][k]) * jump;
            h->was[i][k] += o + (h->p[i][k] - h->was[i][k]) * jump;
            h->p[i][k] += o;
        }
    }
}

/* what he throws up with him does not go on up by itself for long: he comes up
 * out of a duck in three ticks, and his hair stood on end after */
#define TUG 4.0f                        /* a tick: more than any walk or jump */
#define RISE 1.2f                       /* a tick, past where he goes himself */
int port_hdcloth_calm;                  /* hd_rig.c: this one's is kept so; 2: his legs too */
static void calm(const HdCloth *c, HdHang *h, const float *up, float own)
{
    int i, k;

    own = fmaxf(own, 0) + RISE;
    for (i = 0; i < c->np; i++) {
        float v[3], over;
        if (c->point[i].fixed)
            continue;
        sub(h->p[i], h->was[i], v);
        if ((over = dot(v, up) - own) > 0)
            for (k = 0; k < 3; k++)
                h->was[i][k] += up[k] * over;
    }
}

void port_hdcloth_move(const HdCloth *c, HdHang *h, float *world, const float *m, long tick, float floor)
{
    float size2 = m[0] * m[0] + m[1] * m[1] + m[2] * m[2], up[3], cap[CLOTH_CAPS][6], before[CLOTH_CAPS][6], now[CLOTH_CAPS][6], from[CLOTH_NODES][3], side[CLOTH_NODES][3], p[CLOTH_NODES][3], then[16], most = 0, l;
    long steps = tick - h->tick;
    int i, j, k, n, fresh, all;

    if (!(size2 > 0))
        return;
    l = sqrtf(size2);
    /* not seen for a while, put somewhere else at once or turned about: worn anew */
    fresh = h->of != c || steps < 0 || steps > 20 || dist(m + 12, h->m + 12) > 90 * l || dot(m, h->m) < 0.5f * size2;
    for (k = 0; k < 3; k++)             /* the stage's up, its z, in his */
        up[k] = m[k * 4 + 2] / l;
    for (j = 0; j < c->ncap; j++) {
        put(world + c->cap[j].bone * 12, c->cap[j].a, now[j]);
        put(world + c->cap[j].bone * 12, c->cap[j].b, now[j] + 3);
        sub(now[j] + 3, now[j], then);
        unit(then);
        g_bent[j] = c->cap[j].tall - fabsf(dot(then, up)) > 0.4f;
    }
    if (fresh) {
        for (i = 0; i < c->np; i++) {
            worn(&c->point[i], world, h->p[i]);
            memcpy(h->was[i], h->p[i], sizeof h->p[i]);
        }
        memcpy(h->cap, now, sizeof now);
        steps = SETTLE;
    } else if (steps > 0) {
        if (steps > 4)
            steps = 4;
        /* they are the stage's: he goes, they are left behind */
        memcpy(then, h->m, sizeof then);
        for (k = 12; k < 15; k++)
            then[k] = m[k] + (h->m[k] - m[k]) * LEFT;
        for (i = 0; i < c->np; i++) {
            float o[3];
            out_(then, h->p[i], o);
            in_(m, size2, o, h->p[i]);
            out_(then, h->was[i], o);
            in_(m, size2, o, h->was[i]);
        }
    }
    for (i = 0; i < c->np; i++) {
        memcpy(from[i], h->p[i], sizeof from[i]);
        worn(&c->point[i], world, side[i]);
    }
    if (!fresh && steps > 0)
        carried(c, h, (const float (*)[6])now, (int)steps, tick);
    if (!fresh && steps > 0 && port_hdcloth_calm) {
        /* what it is worn on goes too far in a tick for it to follow: as it is
         * worn there, and from there on it hangs */
        float far_ = 0, with;
        for (i = n = 0; i < c->np; i++)
            if (c->point[i].fixed) {
                far_ += dist(side[i], from[i]);
                n++;
            }
        with = n ? fminf(1, (far_ / n / steps - TUG) / TUG) : 0;
        for (i = 0; i < c->np && with > 0; i++)
            for (k = 0; k < 3 && !c->point[i].fixed; k++) {
                h->was[i][k] += (h->p[i][k] - h->was[i][k]) * with + (side[i][k] - h->p[i][k]) * with;
                h->p[i][k] += (side[i][k] - h->p[i][k]) * with;
            }
        /* and what it strikes goes there with it: her thighs, coming down from
         * a duck, threw Sheeva's skirt up from where it already hung */
        if (port_hdcloth_calm > 1 && with > 0) {
            for (i = 0; i < c->np; i++)
                for (k = 0; k < 3 && c->point[i].fixed; k++)
                    h->p[i][k] += (side[i][k] - h->p[i][k]) * with;
            for (j = 0; j < c->ncap; j++)
                for (k = 0; k < 6; k++)
                    h->cap[j][k] += (now[j][k] - h->cap[j][k]) * with;
        }
    }
    for (i = 0; i < c->np; i++)
        memcpy(from[i], h->p[i], sizeof from[i]);
    /* a pose of this game may be far from the last one: what hangs is taken
     * there in shorter steps, or a leg would be through it */
    for (j = 0; j < c->ncap; j++)
        most = fmaxf(most, fmaxf(dist(now[j], h->cap[j]), dist(now[j] + 3, h->cap[j] + 3)) / fmaxf(c->cap[j].ra * 0.5f, 1e-3f));
    all = (int)steps * (fresh ? 1 : (int)fminf(6, fmaxf(1, ceilf(most / (steps > 0 ? steps : 1)))));
    for (n = 1; n <= all; n++) {
        float t = (float)n / all, part = (float)steps / all;
        memcpy(before, n == 1 ? h->cap : cap, sizeof before);
        for (j = 0; j < c->ncap; j++)
            for (k = 0; k < 6; k++)
                cap[j][k] = h->cap[j][k] + (now[j][k] - h->cap[j][k]) * t;
        for (i = 0; i < c->np; i++)
            if (c->point[i].fixed) {
                float o[3];
                worn(&c->point[i], world, o);
                for (k = 0; k < 3; k++)
                    h->p[i][k] = from[i][k] + (o[k] - from[i][k]) * t;
            }
        /* was is as far back as a whole step: a shorter one's is less */
        if (n == 1 && part < 1)
            for (i = 0; i < c->np; i++)
                for (k = 0; k < 3; k++)
                    h->was[i][k] = h->p[i][k] - (h->p[i][k] - h->was[i][k]) * part;
        step(c, h, up, part, (const float (*)[3])side, (const float (*)[6])before, (const float (*)[6])cap, m, size2, floor);
        if (n == all && part < 1)
            for (i = 0; i < c->np; i++)
                for (k = 0; k < 3; k++)
                    h->was[i][k] = h->p[i][k] - (h->p[i][k] - h->was[i][k]) / part;
    }
    if (steps > 0 && !fresh && port_hdcloth_calm) {
        float own = 0;                  /* where it is worn goes up by, a tick */
        for (i = n = 0; i < c->np; i++)
            if (c->point[i].fixed) {
                float d[3];
                sub(h->p[i], from[i], d);
                own += dot(d, up);
                n++;
            }
        calm(c, h, up, n ? own / n / steps : 0);
    }
    if (steps > 0 || fresh) {
        memcpy(h->cap, now, sizeof now);
        memcpy(h->m, m, sizeof h->m);
        h->tick = tick;
        h->of = c;
    }
    /* as it is drawn, between two ticks as well: worn where he is now, and out
     * of him as he is now */
    for (i = 0; i < c->np; i++)
        if (c->point[i].fixed)
            worn(&c->point[i], world, h->p[i]);
    memcpy(p, h->p, sizeof p);
    for (n = 0; n < 8; n++) {
        for (j = 0; j < c->ncap; j++)
            for (i = c->cap[j].first; i < c->cap[j].last; i++) {
                float o[3], in;
                if (c->point[i].fixed || !hits(&c->cap[j], i) || !((in = into(&c->cap[j], now[j], p[i], c->near_[j][i], o)) > 0))
                    continue;
                for (k = 0; k < 3; k++)
                    p[i][k] += o[k] * in;
            }
        middles(c, p, NULL, (const float (*)[3])side, (const float (*)[6])now);
    }
    if (getenv("UMK3_LOG_CLOTH")) {     /* port diagnostic: how deep it is in him, a bone's thickness aside */
        float worst = 0;
        int in_ = 0, of = 0;
        for (j = 0; j < c->ncap; j++)
            for (i = 0; i < c->nt; i++) {
                float o[3], x[3], d;
                const int *t = c->tri[i];
                if (!hits(&c->cap[j], t[0]) && !hits(&c->cap[j], t[1]) && !hits(&c->cap[j], t[2]))
                    continue;
                for (k = 0; k < 3; k++)
                    x[k] = (p[t[0]][k] + p[t[1]][k] + p[t[2]][k]) / 3;
                d = into(&c->cap[j], now[j], x, 0, o);
                of++;
                in_ += d > 0;
                if (d > worst) {
                    worst = d;
                    memcpy(cap[0], &c->cap[j].bone, sizeof(int));
                    memcpy(&cap[0][1], &t[0], sizeof(int));
                }
            }
        if (worst > 0) {
            int b, t;
            memcpy(&b, cap[0], sizeof b);
            memcpy(&t, &cap[0][1], sizeof t);
            printf("hd_cloth: %d points, %ld, in him %.1f, %d of %d, bone %d point %d\n", c->np, tick, worst, in_, of, b, t);
        }
    }
    for (i = 0; i < c->nmoved; i++) {
        const Moved *b = &c->moved[i];
        float r[9] = { 0 }, at[3] = { 0 }, *w = world + b->bone * 12;
        for (j = 0; j < b->n; j++) {
            const int *t = c->tri[b->tri[j]];
            float f[9];
            int e, q;
            if (!(b->w[j] > 0))
                continue;
            frame(p[t[0]], p[t[1]], p[t[2]], f);
            for (k = 0; k < 3; k++) {
                at[k] += b->w[j] * (p[t[0]][k] + b->at[j][0] * f[k] + b->at[j][1] * f[3 + k] + b->at[j][2] * f[6 + k]);
                for (e = 0; e < 3; e++)
                    for (q = 0; q < 3; q++)
                        r[e * 3 + k] += b->w[j] * b->turn[j][e * 3 + q] * f[q * 3 + k];
            }
        }
        if (!(unit(r) > 1e-3f))
            continue;
        l = dot(r, r + 3);
        for (k = 0; k < 3; k++)
            r[3 + k] -= r[k] * l;
        if (!(unit(r + 3) > 1e-3f))
            continue;
        {
            float z[3];                 /* its third row on the side it was */
            cross(r, r + 3, z);
            l = dot(z, r + 6) < 0 ? -1.0f : 1.0f;
            for (k = 0; k < 3; k++)
                r[6 + k] = z[k] * l;
        }
        memcpy(w, r, sizeof r);
        memcpy(w + 9, at, sizeof at);
    }
}
