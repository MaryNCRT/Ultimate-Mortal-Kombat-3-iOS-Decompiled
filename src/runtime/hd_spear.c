/* SPDX-License-Identifier: GPL-2.0-or-later
 *
 * hd_spear.c -- the spear of a model brought in for Scorpion. Port, not in the
 * binary.
 *
 * HD MODELS' Scorpion brings Mortal Kombat X's spear beside the skin as
 * <skin>.spear (layout: launcher/app/ui/src/lib/mods/hdspear.js): the head,
 * and two links of its chain repeated as far as the spear has gone. It is
 * drawn where the game draws its two sprites (GameCode.c RenderExtras). */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mods.h"
#include "platform/gl.h"
#include "../decomp/lime/lime.h"
#include "hd_rig.h"
#include "hd_spear.h"
#include "rollback.h"

#ifndef GL_TEXTURE0
#define GL_TEXTURE0 0x84C0
#endif
#define SPEARS 4
#define LINKS 400                       /* pairs, far more than a stage is wide */
typedef struct {
    const void *skin;
    uint32_t head, link, hand[2];
    float step;
    float *v;                           /* x y z u v light */
    unsigned char *col;
    int tried;
    char name[128];
    TEXTURE *pic;
} Spear;
static Spear g_spear[SPEARS];

static void drop(Spear *s)
{
    if (s->pic)
        limeDeleteTexture(s->pic);
    free(s->v);
    free(s->col);
    memset(s, 0, sizeof *s);
}

void port_hdspear_forget(const void *skin)
{
    for (int i = 0; skin && i < SPEARS; i++)
        if (g_spear[i].skin == skin)
            drop(&g_spear[i]);
}

void port_hdspear_loaded(const void *skin, const char *skinfile)
{
    char rel[160], path[1024], head[4], pic[96];
    Spear *s = NULL;
    uint32_t i, j, n;
    FILE *f;

    if (!skin || !skinfile)
        return;
    port_hdspear_forget(skin);
    snprintf(rel, sizeof rel, "%s.spear", skinfile);
    if (!mods_find(rel, path, sizeof path) || !(f = fopen(path, "rb")))
        return;
    for (i = 0; i < SPEARS && !s; i++)
        if (!g_spear[i].skin)
            s = &g_spear[i];
    if (s && fread(head, 1, 4, f) == 4 && !memcmp(head, "HDS1", 4) && fread(&s->head, 4, 1, f) == 1
        && fread(&s->link, 4, 1, f) == 1 && fread(&s->step, 4, 1, f) == 1 && fread(s->hand, 4, 2, f) == 2
        && fread(pic, 1, 96, f) == 96 && s->head > 0 && s->link > 0 && s->head < 60000 && s->link < 60000
        && s->head % 3 == 0 && s->link % 3 == 0 && s->step > 0.01f && (n = s->head + s->link) > 0
        && (s->v = malloc((size_t)n * 24)) != NULL && (s->col = malloc((size_t)n * 4)) != NULL
        && fread(s->v, 24, n, f) == n) {
        pic[95] = 0;
        s->skin = skin;
        snprintf(s->name, sizeof s->name, "%.*s%s", (int)(mods_real_name(skinfile) - skinfile), skinfile, pic);
        for (i = 0; i < n; i++) {
            float c = 255.0f * s->v[i * 6 + 5];
            for (j = 0; j < 3; j++)
                s->col[i * 4 + j] = (unsigned char)(c < 0.0f ? 0.0f : c > 255.0f ? 255.0f : c);
            s->col[i * 4 + 3] = 255;
        }
        printf("hd_spear: %s, %u triangles and %u a pair of links\n", rel, s->head / 3, s->link / 3);
    } else {
        printf("hd_spear: %s left out\n", rel);
        if (s)
            drop(s);
    }
    fclose(f);
}

int port_hdspear_draw(const void *skin, const float *m, const float start[3], const float end[3], int stuck, int tip)
{
    Spear *s = NULL;
    float from[3], to[3], x[3], y[3], z[3], flat, way, len, size, g[16] = { 0 };
    int i, k, n, hand = 0;

    for (i = 0; skin && i < SPEARS && !s; i++)
        if (g_spear[i].skin == skin)
            s = &g_spear[i];
    if (!s)
        return 0;
    if (!s->tried) {
        s->tried = 1;
        s->pic = limeLoadTexture(s->name, 0, 0);
    }
    if (!s->pic)
        return 0;
    if (rb_nodraw())
        return 1;

    /* straight, as it flies: at the height of the hand that threw it, the
     * one further out towards where it goes */
    memcpy(from, start, sizeof from);
    memcpy(to, end, sizeof to);
    way = end[0] < start[0] ? -1.0f : 1.0f;
    for (k = 0; k < 2; k++) {
        float b[3], w[3];
        if (!port_hdrig_bone_at(skin, (int)s->hand[k], b))
            continue;
        for (i = 0; i < 3; i++)
            w[i] = b[0] * m[i] + b[1] * m[4 + i] + b[2] * m[8 + i] + m[12 + i];
        if (!hand || (w[0] - from[0]) * way > 0.0f)
            memcpy(from, w, sizeof from);
        hand = 1;
    }
    if (hand && !stuck) {
        to[1] = from[1];
        to[2] = from[2];
    }
    size = sqrtf(m[0] * m[0] + m[1] * m[1] + m[2] * m[2]);
    if (size <= 0.0f)
        return 1;
    if ((to[0] - from[0]) * way <= 0.0f)        /* still in the hand */
        memcpy(to, from, sizeof to);
    for (len = 0.0f, i = 0; i < 3; i++)
        len += (to[i] - from[i]) * (to[i] - from[i]);
    len = sqrtf(len);
    for (i = 0; i < 3; i++)
        x[i] = len > 1e-5f ? (to[i] - from[i]) / len : i == 0 ? way : 0.0f;
    /* across: x by the world's up, z; then its own up */
    flat = sqrtf(x[0] * x[0] + x[1] * x[1]);
    z[0] = flat > 1e-5f ? x[1] / flat : 0.0f;
    z[1] = flat > 1e-5f ? -x[0] / flat : 1.0f;
    z[2] = 0.0f;
    y[0] = z[1] * x[2] - z[2] * x[1];
    y[1] = z[2] * x[0] - z[0] * x[2];
    y[2] = z[0] * x[1] - z[1] * x[0];

    glPushMatrix();
    for (i = 0; i < 3; i++) {
        g[i] = x[i] * size;
        g[4 + i] = y[i] * size;
        g[8 + i] = z[i] * size;
    }
    memcpy(g + 12, to, sizeof to);
    g[15] = 1.0f;
    glMultMatrixf(g);
    glEnable(GL_DEPTH_TEST);
    glShadeModel(0x1d01);               /* GL_SMOOTH */
    glClientActiveTexture(GL_TEXTURE0);
    glActiveTexture(GL_TEXTURE0);
    glDisableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glVertexPointer(3, GL_FLOAT, 24, s->v);
    glTexCoordPointer(2, GL_FLOAT, 24, s->v + 3);
    glColorPointer(4, GL_UNSIGNED_BYTE, 0, s->col);
    glBindTexture(GL_TEXTURE_2D, s->pic->name);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, (float)GL_MODULATE);
    glEnable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);
    if (tip)
        glDrawArrays(GL_TRIANGLES, 0, (int)s->head);
    n = (int)(len / (s->step * size) + 0.5f);
    n = n > LINKS ? LINKS : n;
    for (i = 0; i < n; i++) {
        glTranslatef(-s->step, 0.0f, 0.0f);
        glDrawArrays(GL_TRIANGLES, (int)s->head, (int)s->link);
    }
    glDisableClientState(GL_COLOR_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
    glEnable(GL_CULL_FACE);
    glBindTexture(GL_TEXTURE_2D, 0);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, (float)GL_REPLACE);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glPopMatrix();
    return 1;
}
