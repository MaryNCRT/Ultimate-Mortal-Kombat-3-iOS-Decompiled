/* SPDX-License-Identifier: GPL-2.0-or-later
 *
 * hd_hat.c -- the hat of a model brought in for Kung Lao. Port, not in the
 * binary.
 *
 * HD MODELS' Kung Lao brings his own hat beside the skin as <skin>.hat
 * (layout: launcher/app/ui/src/lib/mods/hdhat.js), its vertices already in
 * the space of the game's hat meshes, and it is drawn in their place: in a
 * hand, spinning, thrown (lime/RenderScene.c). On his head it goes by the
 * model's own head bone and the place Mortal Kombat X gives it there. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mods.h"
#include "platform/gl.h"
#include "../decomp/lime/lime.h"
#include "hd_hat.h"
#include "hd_rig.h"
#include "rollback.h"

#ifndef GL_TEXTURE0
#define GL_TEXTURE0 0x84C0
#endif
#define HATS 4
typedef struct {
    const void *skin, *tex;
    int n, tried;
    uint32_t bone, g;                   /* worn on; the game's hangs on */
    float worn[12], into[12];           /* to `bone`; from `g` to the hat mesh */
    char name[128];
    float *v;                           /* x y z u v light */
    TEXTURE *pic;
} Hat;
static Hat g_hat[HATS];

void port_hdhat_forget(const void *skin)
{
    for (int i = 0; skin && i < HATS; i++)
        if (g_hat[i].skin == skin) {
            if (g_hat[i].pic)
                limeDeleteTexture(g_hat[i].pic);
            free(g_hat[i].v);
            memset(&g_hat[i], 0, sizeof g_hat[i]);
        }
}

void port_hdhat_loaded(const void *skin, const char *skinfile)
{
    char rel[160], path[1024], head[4], pic[96];
    uint32_t n;
    Hat *h = NULL;
    FILE *f;
    int i;

    if (!skin || !skinfile)
        return;
    port_hdhat_forget(skin);
    snprintf(rel, sizeof rel, "%s.hat", skinfile);
    if (!mods_find(rel, path, sizeof path) || !(f = fopen(path, "rb")))
        return;
    for (i = 0; i < HATS && !h; i++)
        if (!g_hat[i].skin)
            h = &g_hat[i];
    if (h && fread(head, 1, 4, f) == 4 && !memcmp(head, "HDH2", 4) && fread(&n, 4, 1, f) == 1
        && n > 0 && n < 60000 && n % 3 == 0 && fread(&h->bone, 4, 1, f) == 1 && fread(&h->g, 4, 1, f) == 1
        && fread(h->worn, 4, 12, f) == 12 && fread(h->into, 4, 12, f) == 12 && fread(pic, 1, 96, f) == 96
        && (h->v = malloc((size_t)n * 24)) != NULL && fread(h->v, 24, n, f) == n) {
        pic[95] = 0;
        h->n = (int)n;
        h->skin = skin;
        snprintf(h->name, sizeof h->name, "%.*s%s", (int)(mods_real_name(skinfile) - skinfile), skinfile, pic);
        printf("hd_hat: %s, %d triangles\n", rel, h->n / 3);
    } else {
        printf("hd_hat: %s left out\n", rel);
        if (h) {
            free(h->v);
            memset(h, 0, sizeof *h);
        }
    }
    fclose(f);
}

/* a, then b: three rows and a place each */
static void then(const float *a, const float *b, float *o)
{
    float r[12];
    int i, j;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 3; j++)
            r[i * 3 + j] = a[i * 3] * b[j] + a[i * 3 + 1] * b[3 + j] + a[i * 3 + 2] * b[6 + j]
                         + (i == 3 ? b[9 + j] : 0.0f);
    memcpy(o, r, sizeof r);
}

void port_hdhat_wears(const void *skin, const void *tex)
{
    for (int i = 0; i < HATS; i++)
        if (g_hat[i].skin == skin && skin)
            g_hat[i].tex = tex;
}

int port_hdhat_draw(const void *tex, int worn, const float tint[3], float alpha)
{
    static unsigned char *col;
    static int most;
    Hat *h = NULL;
    int i, j;

    for (i = 0; tex && i < HATS && !h; i++)
        if (g_hat[i].skin && g_hat[i].tex == tex)
            h = &g_hat[i];
    if (!h)
        return 0;
    if (!h->tried) {
        h->tried = 1;
        h->pic = limeLoadTexture(h->name, 0, 0);
    }
    if (!h->pic)
        return 0;
    if (rb_nodraw())
        return 1;
    if (h->n > most) {
        free(col);
        col = malloc((size_t)h->n * 4);
        most = col ? h->n : 0;
        if (!col)
            return 0;
    }
    for (i = 0; i < h->n; i++) {
        for (j = 0; j < 3; j++) {
            float c = 255.0f * tint[j] * h->v[i * 6 + 5];
            col[i * 4 + j] = (unsigned char)(c < 0.0f ? 0.0f : c > 255.0f ? 255.0f : c);
        }
        col[i * 4 + 3] = (unsigned char)(alpha <= 0.0f ? 0.0f : alpha >= 1.0f ? 255.0f : alpha * 255.0f);
    }
    glPushMatrix();
    if (worn) {
        float m[12], g[16] = { 0 };
        if (port_hdrig_seen_from(h->skin, (int)h->bone, (int)h->g, m)) {
            then(h->worn, m, m);
            then(m, h->into, m);
            for (i = 0; i < 4; i++)
                for (j = 0; j < 3; j++)
                    g[i * 4 + j] = m[i * 3 + j];
            g[15] = 1.0f;
            glMultMatrixf(g);
        }
    }
    glEnable(GL_DEPTH_TEST);
    glShadeModel(0x1d01);               /* GL_SMOOTH */
    glClientActiveTexture(GL_TEXTURE0);
    glActiveTexture(GL_TEXTURE0);
    glDisableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glVertexPointer(3, GL_FLOAT, 24, h->v);
    glTexCoordPointer(2, GL_FLOAT, 24, h->v + 3);
    glColorPointer(4, GL_UNSIGNED_BYTE, 0, col);
    glBindTexture(GL_TEXTURE_2D, h->pic->name);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, (float)GL_MODULATE);
    glEnable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);            /* the brim's inside shows */
    glDrawArrays(GL_TRIANGLES, 0, h->n);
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
