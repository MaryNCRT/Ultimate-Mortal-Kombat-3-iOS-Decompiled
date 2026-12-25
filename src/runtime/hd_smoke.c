/* SPDX-License-Identifier: GPL-2.0-or-later
 *
 * hd_smoke.c -- the smoke off a model from Mortal Kombat X. Port, not in the
 * binary.
 *
 * HD MODELS' two Smokes bring that game's smoke beside the skin as
 * <skin>.smoke (layout: launcher/app/ui/src/lib/mods/hdsmoke.js). The game
 * goes on making its own particles, its random numbers being the fight's; they
 * are only not drawn. These have their own, and live on the game's ticks. */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "mods.h"
#include "platform/gl.h"
#include "../decomp/lime/lime.h"
#include "hd_rig.h"
#include "hd_smoke.h"
#include "rollback.h"

#ifndef GL_TEXTURE0
#define GL_TEXTURE0 0x84C0
#endif
#define SMOKES 4
#define PUFFS 600
#define SLOTS 512                       /* the game's particles */
typedef struct { float n, life[2], alpha[21]; } Way;
typedef struct {
    const void *skin;
    char name[2][128];
    int across[2], down[2], sheets, tried;
    TEXTURE *pic[2];
    Way way[2];                         /* standing, moving */
    float unit, size[2], grow, rise[2], off, col[3];
} Smoke;
typedef struct {
    int smoke, way, sheet, flip;        /* smoke: 1 on, 0 a free one */
    float p[3], v, size, turn, age, life;
} Puff;
static Smoke g_smoke[SMOKES];
static Puff g_puff[PUFFS];
static struct { long tick; float at[3], left; } g_who[2];
static unsigned char g_hidden[SLOTS];
static int g_hide;
static long g_drawn;
static unsigned g_seed = 0x5eed;

static float rnd(void)                  /* its own: the fight's is not to move */
{
    g_seed = g_seed * 1664525u + 1013904223u;
    return (float)(g_seed >> 8) / 16777216.0f;
}

static float between(const float *a) { return a[0] + (a[1] - a[0]) * rnd(); }

static Smoke *find(const void *skin)
{
    int i;
    for (i = 0; skin && i < SMOKES; i++)
        if (g_smoke[i].skin == skin)
            return &g_smoke[i];
    return NULL;
}

void port_hdsmoke_forget(const void *skin)
{
    Smoke *s = find(skin);
    int i;

    if (!s)
        return;
    for (i = 0; i < PUFFS; i++)
        if (g_puff[i].smoke == (int)(s - g_smoke) + 1)
            g_puff[i].smoke = 0;
    for (i = 0; i < 2; i++)
        if (s->pic[i])
            limeDeleteTexture(s->pic[i]);
    memset(s, 0, sizeof *s);
}

static int way_of(const char *p, Way *w)
{
    int i, n;

    if (sscanf(p, "%f %f %f%n", &w->n, &w->life[0], &w->life[1], &n) != 3)
        return 0;
    for (i = 0; i < 21; i++) {
        p += n;
        if (sscanf(p, "%f%n", &w->alpha[i], &n) != 1)
            return 0;
    }
    return w->life[0] > 0 && w->life[1] > 0;
}

void port_hdsmoke_loaded(const void *skin, const char *skinfile)
{
    char rel[160], path[1024], line[512], pic[96];
    Smoke t, *s = NULL;
    int i, a, b, ok = 0;
    FILE *f;

    if (!skin || !skinfile)
        return;
    port_hdsmoke_forget(skin);
    snprintf(rel, sizeof rel, "%s.smoke", skinfile);
    if (!mods_find(rel, path, sizeof path) || !(f = fopen(path, "r")))
        return;
    memset(&t, 0, sizeof t);
    while (fgets(line, sizeof line, f)) {
        if (t.sheets < 2 && sscanf(line, "sheet %95s %d %d", pic, &a, &b) == 3 && a > 0 && b > 0) {
            snprintf(t.name[t.sheets], sizeof t.name[0], "%.*s%s", (int)(mods_real_name(skinfile) - skinfile), skinfile, pic);
            t.across[t.sheets] = a;
            t.down[t.sheets++] = b;
        } else if (!strncmp(line, "still ", 6))
            ok |= way_of(line + 6, &t.way[0]);
        else if (!strncmp(line, "moving ", 7))
            ok |= way_of(line + 7, &t.way[1]) << 1;
        else if (sscanf(line, "unit %f", &t.unit) != 1 && sscanf(line, "size %f %f", &t.size[0], &t.size[1]) != 2
                 && sscanf(line, "grow %f", &t.grow) != 1 && sscanf(line, "rise %f %f", &t.rise[0], &t.rise[1]) != 2
                 && sscanf(line, "off %f", &t.off) != 1)
            sscanf(line, "colour %f %f %f", &t.col[0], &t.col[1], &t.col[2]);
    }
    fclose(f);
    for (i = 0; i < SMOKES && !s; i++)
        if (!g_smoke[i].skin)
            s = &g_smoke[i];
    if (!s || ok != 3 || !t.sheets || !(t.unit > 0)) {
        printf("hd_smoke: %s left out\n", rel);
        return;
    }
    t.skin = skin;
    *s = t;
    printf("hd_smoke: %s\n", rel);
}

int port_hdsmoke_puff(int who, const void *skin, const float *m)
{
    Smoke *s = find(skin);
    float cm, gone = 0, d;
    long ticks;
    int i, k, way;

    if (!s)
        return 0;
    g_hide = 1;
    ticks = port_hdrig_tick - g_who[who].tick;
    for (k = 0; k < 3; k++)
        gone += (m[12 + k] - g_who[who].at[k]) * (m[12 + k] - g_who[who].at[k]);
    cm = s->unit * sqrtf(m[0] * m[0] + m[1] * m[1] + m[2] * m[2]);
    if (ticks <= 0 || !(cm > 0))
        return 1;
    gone = sqrtf(gone) / cm;
    g_who[who].tick = port_hdrig_tick;
    memcpy(g_who[who].at, m + 12, sizeof g_who[who].at);
    if (ticks > 6)                      /* he was not there */
        ticks = 1, gone = 0;
    way = gone > 0.5f && gone < 200;
    g_who[who].left += way ? s->way[1].n * gone : s->way[0].n * (float)ticks / 60.0f;
    if (g_who[who].left > 10)
        g_who[who].left = 10;
    for (i = 0; i < PUFFS && g_who[who].left >= 1; i++) {
        Puff *p = &g_puff[i];
        float b[3], a, c;

        if (p->smoke)
            continue;
        g_who[who].left -= 1;
        if (!port_hdrig_somewhere(skin, rnd, b))
            break;
        a = rnd() * 6.2831853f;
        c = rnd() * 2 - 1;
        d = sqrtf(1 - c * c);
        for (k = 0; k < 3; k++)
            p->p[k] = b[0] * m[k] + b[1] * m[4 + k] + b[2] * m[8 + k] + m[12 + k]
                    + s->off * cm * (k == 0 ? d * cosf(a) : k == 1 ? d * sinf(a) : c);
        p->smoke = (int)(s - g_smoke) + 1;
        p->way = way;
        p->sheet = rnd() < 0.5f ? 0 : s->sheets - 1;
        p->flip = (int)(rnd() * 4);
        p->v = between(s->rise) * cm;
        p->size = between(s->size) * cm;
        p->turn = rnd() * 6.2831853f;
        p->age = 0;
        p->life = between(s->way[way].life);
    }
    return 1;
}

void port_hdsmoke_slot(long slot)
{
    if (slot >= 0 && slot < SLOTS)
        g_hidden[slot] = (unsigned char)g_hide;
    g_hide = 0;
}

int port_hdsmoke_hides(long slot) { return slot >= 0 && slot < SLOTS && g_hidden[slot]; }

void port_hdsmoke_draw(void)
{
    static float v[PUFFS * 6 * 5];
    static unsigned char col[PUFFS * 6 * 4];
    float mv[16], x[3], y[3], dt;
    int i, j, k, sm, sh, on = 0;

    dt = (float)(port_hdrig_tick - g_drawn) / 60.0f;
    g_drawn = port_hdrig_tick;
    if (dt < 0 || dt > 0.2f)
        dt = 0.2f;
    for (i = 0; i < PUFFS; i++)
        if (g_puff[i].smoke) {
            g_puff[i].age += dt;
            g_puff[i].p[2] += g_puff[i].v * dt;
            if (g_puff[i].age >= g_puff[i].life)
                g_puff[i].smoke = 0;
            else
                on = 1;
        }
    if (!on || rb_nodraw())
        return;
    glGetFloatv(GL_MODELVIEW_MATRIX, mv);
    {
        float a = sqrtf(mv[0] * mv[0] + mv[4] * mv[4] + mv[8] * mv[8]), b = sqrtf(mv[1] * mv[1] + mv[5] * mv[5] + mv[9] * mv[9]);
        if (!(a > 0) || !(b > 0))
            return;
        for (k = 0; k < 3; k++) {
            x[k] = mv[k * 4] / a;
            y[k] = mv[k * 4 + 1] / b;
        }
    }
    glClientActiveTexture(GL_TEXTURE0);
    glActiveTexture(GL_TEXTURE0);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, (float)GL_MODULATE);
    glEnable(GL_TEXTURE_2D);
    for (sm = 0; sm < SMOKES; sm++) {
        Smoke *s = &g_smoke[sm];

        if (s->skin && !s->tried)
            for (s->tried = 1, i = 0; i < s->sheets; i++)
                s->pic[i] = limeLoadTexture(s->name[i], 0, 0);
        for (sh = 0; s->skin && sh < s->sheets; sh++) {
            int n = 0;

            if (!s->pic[sh])
                continue;
            for (i = 0; i < PUFFS; i++) {
                static const int corner[6] = { 0, 1, 2, 0, 2, 3 };
                const Puff *p = &g_puff[i];
                float t, a, h, c, d;
                int cell, q, cells = s->across[sh] * s->down[sh];

                if (p->smoke != sm + 1 || p->sheet != sh)
                    continue;
                t = p->age / p->life;
                q = (int)(t * 20);
                q = q > 19 ? 19 : q;
                a = s->way[p->way].alpha[q] + (s->way[p->way].alpha[q + 1] - s->way[p->way].alpha[q]) * (t * 20 - q);
                cell = (int)(t * (float)(cells - 1) + 0.5f);
                h = p->size * (1 + (s->grow - 1) * t) * 0.5f;
                c = cosf(p->turn) * h;
                d = sinf(p->turn) * h;
                for (j = 0; j < 6; j++, n++) {
                    int right = corner[j] == 1 || corner[j] == 2, up = corner[j] >= 2;
                    float sx = right ? 1.0f : -1.0f, sy = up ? 1.0f : -1.0f;

                    for (k = 0; k < 3; k++)
                        v[n * 5 + k] = p->p[k] + x[k] * (sx * c - sy * d) + y[k] * (sx * d + sy * c);
                    /* half a texel of a 256 cell in: the next drawing stays out */
                    v[n * 5 + 3] = ((float)(cell % s->across[sh]) + ((p->flip & 1) != right ? 0.998f : 0.002f)) / (float)s->across[sh];
                    v[n * 5 + 4] = ((float)(cell / s->across[sh]) + (((p->flip >> 1) & 1) != up ? 0.002f : 0.998f)) / (float)s->down[sh];
                    for (k = 0; k < 3; k++)
                        col[n * 4 + k] = (unsigned char)(powf(s->col[k], 1 / 2.2f) * 255.0f);
                    col[n * 4 + 3] = (unsigned char)(a * 255.0f + rnd());
                }
            }
            if (!n)
                continue;
            glVertexPointer(3, GL_FLOAT, 20, v);
            glTexCoordPointer(2, GL_FLOAT, 20, v + 3);
            glColorPointer(4, GL_UNSIGNED_BYTE, 0, col);
            glBindTexture(GL_TEXTURE_2D, s->pic[sh]->name);
            glDrawArrays(GL_TRIANGLES, 0, n);
        }
    }
    glDisableClientState(GL_COLOR_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
    glEnable(GL_CULL_FACE);
    glBindTexture(GL_TEXTURE_2D, 0);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
}
