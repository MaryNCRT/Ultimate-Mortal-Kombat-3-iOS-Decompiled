/* mkx_light.c -- ILUMINACION MKX: the fighters from Mortal Kombat X (HD
 * MODELS) lit as that game lights them, in place of all of this port's light.
 * Port, not in the binary.
 *
 * What it is lit by is read out of the player's own copy of that game by the
 * launcher (lib/mods/hdlight.js), which writes, beside each skin,
 *
 *     <skin>.lit              a part a line: its picture as it comes, the
 *                             sheet with its normals, zones and shade, and
 *                             its material's numbers
 *
 * and for each stage of this game MKX_<STAGE>.rig, the lights of the stage of
 * that one it goes with, and what its room gives back. The sum is done a
 * pixel in the shader (render/shaders/mkx.hlsli); here the files are read,
 * the normals made and each part given its numbers. Without them, or with
 * OpenGL, the option is not there and nothing changes. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mkx_light.h"
#include "hd_tints.h"
#include "mods.h"
#include "platform/gl.h"
#include "render/rgl.h"
#include "../decomp/lime/lime.h"

TEXTURE *port_pal_texture(TEXTURE *t, int n);   /* draw_gl.c */
extern limeVECTOR3 *RenderVerts;        /* int16 triples, as drawn */

#ifndef GL_NORMAL_ARRAY
#define GL_NORMAL_ARRAY 0x8075
#endif
#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif
#ifndef GL_REPEAT
#define GL_REPEAT 0x2901
#endif

int port_mkx_light;
float port_mkx_fade[4] = { 1, 1, 1, 1 };

/* ------------------------------------------------------------ the stages */

static struct {
    char stage[64];                     /* whose rig is in, "" none yet */
    int ok;
    GLuint room;
} g_rig;

static int rig_path(const char *stage, char *out, size_t n)
{
    char name[96];

    snprintf(name, sizeof name, "MKX_%s.rig", stage);
    return mods_find(name, out, n);
}

int port_mkx_has(void)
{
    char path[1024];

    return rgl_mkx_ok() && rig_path("DEFAULT", path, sizeof path);
}

static int rig_read(const char *path)
{
    unsigned char head[24], *px = NULL;
    static float l[RGL_MAX_LIGHTS][16];
    unsigned n, w, h;
    float boost;
    FILE *f = fopen(path, "rb");
    int ok = 0;

    if (!f)
        return 0;
    if (fread(head, 1, 24, f) == 24 && memcmp(head, "MKXL\1\0\0\0", 8) == 0) {
        memcpy(&n, head + 8, 4);
        memcpy(&boost, head + 12, 4);
        memcpy(&w, head + 16, 4);
        memcpy(&h, head + 20, 4);
        if (n >= 1 && n <= RGL_MAX_LIGHTS && w == 1024 && h == 144
            && fread(l, 64, n, f) == n && (px = (unsigned char *)malloc((size_t)w * h * 4)) != NULL
            && fread(px, 4, (size_t)w * h, f) == (size_t)w * h) {
            GLint was = 0;
            glGetIntegerv(GL_TEXTURE_BINDING_2D, &was);
            if (!g_rig.room)
                glGenTextures(1, &g_rig.room);
            glBindTexture(GL_TEXTURE_2D, g_rig.room);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, (GLsizei)w, (GLsizei)h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
            glBindTexture(GL_TEXTURE_2D, (GLuint)was);
            rgl_mkx_rig(&l[0][0], (int)n, boost, g_rig.room, px[(size_t)w * 128 * 4 + 3] == 255);
            printf("mkx_light: %s, %u lights, x%.2f on a fighter\n", path, n, (double)boost);
            ok = 1;
        }
        free(px);
    }
    fclose(f);
    return ok;
}

/* "IPAD_GRAVEYARD_LEVEL_SCENE" -> its rig; none of its own, or no stage: the
 * training room's */
static int rig(void)
{
    char s[64], path[1024], *p;

    if (g_rig.stage[0] && strcmp(g_rig.stage + 1, rgl_stage_now) == 0)
        return g_rig.ok;
    snprintf(g_rig.stage, sizeof g_rig.stage, ">%s", rgl_stage_now);
    snprintf(s, sizeof s, "%s", strncmp(rgl_stage_now, "IPAD_", 5) == 0 ? rgl_stage_now + 5 : rgl_stage_now);
    if ((p = strstr(s, "_LEVEL")) != NULL)
        *p = 0;
    if (strncmp(s, "SCISLAC", 7) == 0)
        s[7] = 0;                       /* its other one is lit the same */
    return g_rig.ok = (s[0] && rig_path(s, path, sizeof path) && rig_read(path))
                      || (rig_path("DEFAULT", path, sizeof path) && rig_read(path));
}

void port_mkx_stage(int on, float floor)
{
    rgl_mkx_floor = floor;
    rgl_mkx_stage(!on ? 0 : port_mkx_light && port_hd_models && port_hd_seen && mods_skin_hd_count() && rgl_mkx_ok() && rgl_stage_now[0] && rig() ? 1 : -1);
}

/* ----------------------------------------------------------- the fighters */

typedef struct {
    long first;
    char name[2][96];                   /* the picture, the sheet */
    TEXTURE *tex[2];
    int tried;
    float mat[9];
} Lit;

typedef struct {
    const void *skin;                   /* the block; NULL free */
    int n;
    Lit *p;
    const unsigned short *tris;         /* the mesh `weld` was made for */
    long nfaces;
    int nv;
    int *weld;                          /* each vertex's first at its place */
    float *nrm;
} Skin;

static Skin g_skin[64];
static Skin *g_now;

static Skin *find(const void *skin)
{
    int i;

    for (i = 0; skin && i < 64; i++)
        if (g_skin[i].skin == skin)
            return &g_skin[i];
    return NULL;
}

static void drop(Skin *s)
{
    int i, j, k;

    if (!s)
        return;
    for (i = 0; i < s->n; i++)
        for (k = 0; k < 2; k++) {
            TEXTURE *t = s->p[i].tex[k];
            if (!t)
                continue;
            for (j = i; j < s->n; j++)  /* shared by several parts */
                if (s->p[j].tex[k] == t)
                    s->p[j].tex[k] = NULL;
            limeDeleteTexture(t);
        }
    free(s->p);
    free(s->weld);
    free(s->nrm);
    if (g_now == s)
        g_now = NULL;
    memset(s, 0, sizeof *s);
}

void port_mkx_forget(const void *skin)
{
    if (!skin)
        return;
    drop(find(*(void *const *)skin));
    drop(find(skin));
}

void port_mkx_loaded(const void *skin, const char *filename)
{
    char rel[160], path[1024], line[400];
    const void *blk[2];
    FILE *f;
    int i, n = 0;

    if (!skin || !filename)
        return;
    snprintf(rel, sizeof rel, "%s.lit", filename);
    if (!mods_find(rel, path, sizeof path) || !(f = fopen(path, "r")))
        return;
    blk[0] = skin;
    blk[1] = *(void *const *)skin;
    while (fgets(line, sizeof line, f)) {
        const int pre = (int)(mods_real_name(filename) - filename);
        char t[2][96];
        Skin *s;
        Lit q, *p;
        int b;

        memset(&q, 0, sizeof q);
        if (line[0] == '#'
            || sscanf(line, "%d %ld %95s %95s %f %f %f %f %f %f %f %f %f", &b, &q.first, t[0], t[1], &q.mat[0], &q.mat[1],
                      &q.mat[2], &q.mat[3], &q.mat[4], &q.mat[5], &q.mat[6], &q.mat[7], &q.mat[8]) != 13
            || b < 0 || b > 1 || !blk[b])
            continue;
        for (i = 0; i < 2; i++)
            snprintf(q.name[i], sizeof q.name[i], "%.*s%s", pre, filename, t[i]);
        if (!(s = find(blk[b])))
            for (i = 0; i < 64 && !s; i++)
                if (!g_skin[i].skin)
                    (s = &g_skin[i])->skin = blk[b];
        if (!s || !(p = (Lit *)realloc(s->p, sizeof *p * (size_t)(s->n + 1))))
            continue;
        s->p = p;
        p[s->n++] = q;
        n++;
    }
    fclose(f);
    printf("mkx_light: %s, %d parts\n", rel, n);
}

/* the vertices at one place are one: the model's are cut where its picture
 * is, and a normal of half the triangles shows the cut. By the first pose it
 * is seen in; those cut stay together in all of them */
static int weld(Skin *s, const unsigned short *tris, long nfaces)
{
    const short *v = (const short *)RenderVerts;
    int nv = 0, i, size = 1;
    int *hash;

    for (i = 0; i < nfaces * 3; i++)
        if (tris[i] >= nv)
            nv = tris[i] + 1;
    while (size < nv * 2)
        size *= 2;
    free(s->weld);
    free(s->nrm);
    s->weld = (int *)malloc(sizeof(int) * (size_t)nv);
    s->nrm = (float *)malloc(sizeof(float) * 3 * (size_t)nv);
    hash = (int *)malloc(sizeof(int) * (size_t)size);
    s->nv = 0;
    if (s->weld && s->nrm && hash) {
        memset(hash, -1, sizeof(int) * (size_t)size);
        for (i = 0; i < nv; i++) {
            const short *a = v + i * 3;
            unsigned h = ((unsigned)(unsigned short)a[0] * 73856093u ^ (unsigned)(unsigned short)a[1] * 19349663u
                          ^ (unsigned)(unsigned short)a[2] * 83492791u) & (unsigned)(size - 1);
            while (hash[h] >= 0 && memcmp(v + hash[h] * 3, a, 6) != 0)
                h = (h + 1) & (unsigned)(size - 1);
            if (hash[h] < 0)
                hash[h] = i;
            s->weld[i] = hash[h];
        }
        s->nv = nv;
        s->tris = tris;
        s->nfaces = nfaces;
    }
    free(hash);
    return s->nv;
}

static void normals(Skin *s)
{
    const short *v = (const short *)RenderVerts;
    float *n = s->nrm;
    long t;
    int i;

    memset(n, 0, sizeof(float) * 3 * (size_t)s->nv);
    for (t = 0; t < s->nfaces; t++) {
        const unsigned short *q = s->tris + t * 3;
        const short *a = v + q[0] * 3, *b = v + q[1] * 3, *c = v + q[2] * 3;
        const float ux = (float)(b[0] - a[0]), uy = (float)(b[1] - a[1]), uz = (float)(b[2] - a[2]);
        const float wx = (float)(c[0] - a[0]), wy = (float)(c[1] - a[1]), wz = (float)(c[2] - a[2]);
        const float x = uy * wz - uz * wy, y = uz * wx - ux * wz, z = ux * wy - uy * wx;
        for (i = 0; i < 3; i++) {
            float *o = n + s->weld[q[i]] * 3;
            o[0] += x;
            o[1] += y;
            o[2] += z;
        }
    }
    for (i = 0; i < s->nv; i++) {
        float *o = n + i * 3;
        const float *a = n + s->weld[i] * 3;
        float l;
        if (a != o) {                   /* the first of its place comes before it */
            memcpy(o, a, sizeof(float) * 3);
            continue;
        }
        l = o[0] * o[0] + o[1] * o[1] + o[2] * o[2];
        l = l > 1e-20f ? 1.0f / sqrtf(l) : 0.0f;
        o[0] *= l;
        o[1] *= l;
        o[2] *= l;
    }
}

int port_mkx_begin(const void *skin, const unsigned short *tris, long nfaces)
{
    Skin *s = port_mkx_light && rgl_mkx_ok() ? find(skin) : NULL;

    g_now = NULL;
    if (!s || !s->n || !rig())
        return 0;
    if ((s->tris != tris || s->nfaces != nfaces || !s->nv) && !weld(s, tris, nfaces))
        return 0;
    normals(s);
    g_now = s;
    glNormalPointer(GL_FLOAT, 0, s->nrm);
    return 1;
}

int port_mkx_part(long first, int palette)
{
    Lit *p = NULL;
    TEXTURE *t;
    int i, k;

    for (i = 0; g_now && i < g_now->n && !p; i++)
        if (g_now->p[i].first == first)
            p = &g_now->p[i];
    if (!p) {
        port_mkx_end();
        return 0;
    }
    rgl_want_mips = 1;
    if (!p->tried) {
        p->tried = 1;
        for (k = 0; k < 2; k++) {
            for (i = 0; i < g_now->n && !p->tex[k]; i++)
                if (g_now->p[i].tex[k] && strcmp(g_now->p[i].name[k], p->name[k]) == 0)
                    p->tex[k] = g_now->p[i].tex[k];
            if (!p->tex[k])
                p->tex[k] = limeLoadTexture(p->name[k], 0, 0);
            if (!p->tex[k])
                printf("mkx_light: %s not found\n", p->name[k]);
        }
    }
    t = p->tex[0];
    if (t && palette && (palette >= 9 || port_hd_tinted(p->name[0])))
        t = port_pal_texture(t, palette);
    rgl_want_mips = 0;
    if (!t || !p->tex[1]) {
        port_mkx_end();
        return 0;
    }
    glBindTexture(GL_TEXTURE_2D, t->name);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glEnableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_COLOR_ARRAY);
    glColor4f(port_mkx_fade[0], port_mkx_fade[1], port_mkx_fade[2], port_mkx_fade[3]);
    rgl_mkx(p->tex[1]->name, p->mat);
    return 1;
}

int port_mkx_lights(const void *skin)
{
    Skin *s = port_mkx_light && rgl_mkx_ok() ? find(skin) : NULL;

    return s && s->n && rig();
}

void port_mkx_thing(unsigned sheet, const float mat[9])
{
    rgl_mkx(sheet, mat);
}

void port_mkx_end(void)
{
    rgl_mkx(0, NULL);
    glDisableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
}
