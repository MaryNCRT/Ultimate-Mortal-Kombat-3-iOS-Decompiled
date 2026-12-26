/* SPDX-License-Identifier: GPL-2.0-or-later
 *
 * hd_statue.c -- Shao Kahn's death with a model brought in for him. Port, not
 * in the binary.
 *
 * The game's scene of it (SK_LOOP) does not have the fighter: his body is a
 * still mesh of it, "Object01", in the last frame of SHADEAD. HD MODELS' Shao
 * Kahn brings himself in that pose beside the skin as <skin>.statue (layout:
 * launcher/app/ui/src/lib/mods/hdstatue.js), already in that mesh's space, and
 * it is drawn in its place while his HD model is the one on screen. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mods.h"
#include "platform/gl.h"
#include "../decomp/lime/lime.h"
#include "hd_statue.h"
#include "hd_tints.h"
#include "rollback.h"

#ifndef GL_TEXTURE0
#define GL_TEXTURE0 0x84C0
#endif
#define KAHN 0x19

extern unsigned char Players[];
extern long Character2;
extern float SceneTint[];
TEXTURE *port_pal_texture(TEXTURE *t, int n);   /* draw_gl.c */

static struct {
    const void *skin;
    int n, tried;
    char name[160];
    float *v;                           /* x y z u v light */
    unsigned char *col;
    TEXTURE *pic;
} g_st;

void port_hdstatue_forget(const void *skin)
{
    if (!skin || g_st.skin != skin)
        return;
    if (g_st.pic)
        limeDeleteTexture(g_st.pic);
    free(g_st.v);
    free(g_st.col);
    memset(&g_st, 0, sizeof g_st);
}

void port_hdstatue_loaded(const void *skin, const char *skinfile)
{
    char rel[160], path[1024], head[4], pic[96];
    uint32_t n;
    FILE *f;

    if (!skin || !skinfile)
        return;
    port_hdstatue_forget(skin);
    snprintf(rel, sizeof rel, "%s.statue", skinfile);
    if (!mods_find(rel, path, sizeof path) || !(f = fopen(path, "rb")))
        return;
    port_hdstatue_forget(g_st.skin);
    if (fread(head, 1, 4, f) == 4 && !memcmp(head, "HDK1", 4) && fread(&n, 4, 1, f) == 1
        && n > 0 && n < 300000 && n % 3 == 0 && fread(pic, 1, 96, f) == 96
        && (g_st.v = malloc((size_t)n * 24)) != NULL && (g_st.col = malloc((size_t)n * 4)) != NULL
        && fread(g_st.v, 24, n, f) == n) {
        pic[95] = 0;
        g_st.n = (int)n;
        g_st.skin = skin;
        snprintf(g_st.name, sizeof g_st.name, "%.*s%s", (int)(mods_real_name(skinfile) - skinfile), skinfile, pic);
        printf("hd_statue: %s, %d triangles\n", rel, g_st.n / 3);
    } else {
        printf("hd_statue: %s left out\n", rel);
        free(g_st.v);
        free(g_st.col);
        memset(&g_st, 0, sizeof g_st);
    }
    fclose(f);
}

int port_hdstatue_draw(const void *set_, int index, TEXTURE **tex)
{
    const MESHSETINFO *set = set_;
    void *P32 *c;
    TEXTURE *pic, *worn;
    int i, j, second;

    /* his body: the first of that scene's forty-odd meshes */
    if (index != 0 || Character2 != KAHN || set->numMeshes < 30
        || strncmp(set->meshes[0]->meshName, "Object01", 9) || strncmp(set->meshes[1]->meshName, "Plane001", 9))
        return 0;
    c = (void *P32 *)(uintptr_t)(unsigned long)((const long *)(Players + 0x5f0))[1];
    if (!c)
        return 0;
    worn = c[0x14 / 4];
    second = worn && strstr((const char *)worn->_pad00, "DIFFUSE2") != NULL;
    if (!g_st.skin || c[0x30 / 4] != g_st.skin) {
        if (second)                     /* the game's own, in the colour he fought in */
            *tex = worn;
        return 0;
    }
    if (!g_st.tried) {
        g_st.tried = 1;
        g_st.pic = limeLoadTexture(g_st.name, 0, 0);
    }
    if (!g_st.pic)
        return 0;
    if (rb_nodraw())
        return 1;
    pic = second && port_hd_tinted(g_st.name) ? port_pal_texture(g_st.pic, 2) : g_st.pic;
    for (i = 0; i < g_st.n; i++) {
        for (j = 0; j < 3; j++) {
            float x = 255.0f * SceneTint[j] * g_st.v[i * 6 + 5];
            g_st.col[i * 4 + j] = (unsigned char)(x < 0.0f ? 0.0f : x > 255.0f ? 255.0f : x);
        }
        g_st.col[i * 4 + 3] = 255;
    }
    glEnable(GL_DEPTH_TEST);
    glShadeModel(0x1d01);               /* GL_SMOOTH */
    glClientActiveTexture(GL_TEXTURE0);
    glActiveTexture(GL_TEXTURE0);
    glDisableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glVertexPointer(3, GL_FLOAT, 24, g_st.v);
    glTexCoordPointer(2, GL_FLOAT, 24, g_st.v + 3);
    glColorPointer(4, GL_UNSIGNED_BYTE, 0, g_st.col);
    glBindTexture(GL_TEXTURE_2D, pic->name);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, (float)GL_MODULATE);
    glEnable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);            /* his skirt has two sides */
    glDrawArrays(GL_TRIANGLES, 0, g_st.n);
    glDisableClientState(GL_COLOR_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
    glEnable(GL_CULL_FACE);
    glBindTexture(GL_TEXTURE_2D, 0);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, (float)GL_REPLACE);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    return 1;
}
