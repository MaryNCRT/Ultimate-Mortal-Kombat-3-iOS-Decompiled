/* mkx_fx.c -- ILUMINACION MKX: fire, mist, lava and water from Mortal Kombat X
 * in place of this game's own on its stages. Port, not in the binary.
 *
 * The pictures come from the player's own copy of that game: the launcher
 * (lib/mods/hdfx.js) puts them in MKX_FX.fx, beside the stages' lights. The
 * meshes, their places and how they move stay this game's; only what is on
 * them changes, so nothing of a stage is taken away. A flame goes through its
 * frames; mist, lava and water are made here, a small picture some twenty
 * times a second, out of that game's own moved over itself. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mkx_light.h"
#include "mods.h"
#include "platform/gl.h"
#include "render/rgl.h"
#include "../decomp/lime/lime.h"

#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif
#ifndef GL_TEXTURE0
#define GL_TEXTURE0 0x84C0
#endif

enum { FIRE, LAVA, WATER, FOG, SKY, MOON, PICS };
enum { M_MIST, M_SOUL, M_LAVA, M_WATER, MADE };
static const char *const k_pic[PICS] = { "FIRE", "LAVA", "WATER", "FOG", "SKYNIGHT", "MOON" };

static struct { int w, h; unsigned char *px; } g_pic[PICS];
static struct { int w, h; GLuint gl; double at; unsigned char *px; } g_made[MADE];
static GLuint g_sky[2];                 /* the night, its moon */
static GLuint g_fire[2];                /* as it comes; and white, to be tinted */
static int g_state;                     /* 0 not looked for yet, 1 here, -1 not */

#include "platform/platform.h"

static GLuint upload(GLuint gl, int w, int h, const void *px, int rep)
{
    GLint was = 0;

    glGetIntegerv(GL_TEXTURE_BINDING_2D, &was);
    if (!gl)
        glGenTextures(1, &gl);
    glBindTexture(GL_TEXTURE_2D, gl);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, rep ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, rep ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
    glBindTexture(GL_TEXTURE_2D, (GLuint)was);
    return gl;
}

static int load(void)
{
    char path[1024];
    unsigned char head[24];
    FILE *f;
    unsigned n, i, k;

    if (g_state)
        return g_state > 0;
    g_state = -1;
    if (!mods_find("MKX_FX.fx", path, sizeof path) || (f = fopen(path, "rb")) == NULL)
        return 0;
    if (fread(head, 1, 12, f) == 12 && memcmp(head, "MKXF\1\0\0\0", 8) == 0) {
        memcpy(&n, head + 8, 4);
        for (i = 0; i < n && fread(head, 1, 24, f) == 24; i++) {
            unsigned w, h;
            unsigned char *px;
            memcpy(&w, head + 16, 4);
            memcpy(&h, head + 20, 4);
            head[15] = 0;
            if (w < 16 || h < 16 || w > 2048 || h > 2048 || !(px = (unsigned char *)malloc((size_t)w * h * 4)))
                break;
            if (fread(px, 4, (size_t)w * h, f) != (size_t)w * h) {
                free(px);
                break;
            }
            for (k = 0; k < PICS; k++)
                if (strcmp((char *)head, k_pic[k]) == 0 && !g_pic[k].px) {
                    g_pic[k].w = (int)w;
                    g_pic[k].h = (int)h;
                    g_pic[k].px = px;
                    px = NULL;
                }
            free(px);
        }
    }
    fclose(f);
    for (k = 0; k < PICS; k++)
        if (!g_pic[k].px)
            return 0;
    for (k = 0; k < 2; k++) {
        g_sky[k] = upload(0, g_pic[SKY + k].w, g_pic[SKY + k].h, g_pic[SKY + k].px, k == 0);
        free(g_pic[SKY + k].px);
        g_pic[SKY + k].px = NULL;
    }
    {
        const size_t c = (size_t)g_pic[FIRE].w * g_pic[FIRE].h;
        unsigned char *p = g_pic[FIRE].px;
        size_t j;
        g_fire[0] = upload(0, g_pic[FIRE].w, g_pic[FIRE].h, p, 0);
        for (j = 0; j < c; j++) {
            unsigned char *q = p + j * 4;
            q[0] = q[1] = q[2] = q[0] > q[1] ? (unsigned char)((q[0] + q[1]) / 2) : q[1];
        }
        g_fire[1] = upload(0, g_pic[FIRE].w, g_pic[FIRE].h, p, 0);
        free(p);
        g_pic[FIRE].px = NULL;
    }
    printf("mkx_fx: %s\n", path);
    return (g_state = 1) > 0;
}

/* a picture's channel anywhere on it, smooth, 0..255: x, y in its pixels */
static float at(int k, float x, float y, int c)
{
    const int w = g_pic[k].w, h = g_pic[k].h;
    const float fx = floorf(x), fy = floorf(y), a = x - fx, b = y - fy;
    const int x0 = (int)fx & (w - 1), y0 = (int)fy & (h - 1), x1 = (x0 + 1) & (w - 1), y1 = (y0 + 1) & (h - 1);
    const unsigned char *p = g_pic[k].px;

    return (p[(y0 * w + x0) * 4 + c] * (1 - a) + p[(y0 * w + x1) * 4 + c] * a) * (1 - b)
         + (p[(y1 * w + x0) * 4 + c] * (1 - a) + p[(y1 * w + x1) * 4 + c] * a) * b;
}

static unsigned char ub(float v)
{
    return (unsigned char)(v < 0.0f ? 0 : v > 255.0f ? 255 : (int)(v + 0.5f));
}

static float ease(float a, float b, float x)
{
    x = (x - a) / (b - a);
    x = x < 0.0f ? 0.0f : x > 1.0f ? 1.0f : x;
    return x * x * (3.0f - 2.0f * x);
}

/* the picture `m` as it is now */
static GLuint made(int m)
{
    static const int size[MADE] = { 256, 256, 128, 128 };
    const double now = plat_time();
    const int n = size[m];
    const float t = (float)fmod(now, 4096.0);
    unsigned char *p;
    int x, y;

    /* the mists are made once and drift by where they are read: made anew
     * each moment, they flickered (Mary) */
    if (g_made[m].gl && ((m != M_LAVA && m != M_WATER) || (now - g_made[m].at < 0.033 && now >= g_made[m].at)))
        return g_made[m].gl;
    if (!g_made[m].px && !(g_made[m].px = (unsigned char *)malloc((size_t)n * n * 4 * (m == M_WATER ? 17 : 1))))
        return 0;
    g_made[m].at = now;
    for (y = 0, p = g_made[m].px; y < n; y++)
        for (x = 0; x < n; x++, p += 4) {
            const float u = (float)x / n, v = (float)y / n;
            switch (m) {
            case M_LAVA: {              /* red far away, to yellow nearer */
                const float s = (float)g_pic[LAVA].w / n;
                const float a = at(LAVA, x * s * 2 + t * 9, y * s * 3 + t * 5, 0), b = at(LAVA, x * s * 2 - t * 7 + 90, y * s * 3 + t * 8 + 40, 0);
                const float ga = at(LAVA, x * s * 2 + t * 9, y * s * 3 + t * 5, 1), gb = at(LAVA, x * s * 2 - t * 7 + 90, y * s * 3 + t * 8 + 40, 1);
                const float hot = (ga + gb) * 0.5f / 255.0f, near_ = ease(0.0f, 0.75f, v);
                p[0] = ub((a + b) * 0.5f * (0.72f + 0.35f * near_));
                p[1] = ub(255.0f * powf(hot, 1.25f) * (0.18f + 1.35f * near_));
                p[2] = ub(60.0f * hot * hot * hot * near_);
                p[3] = 255;
                break;
            }
            case M_WATER: {             /* that game's ripples under this stage's sky */
                const float s = (float)g_pic[WATER].w / n, far_ = 1.0f - v;
                const float nx = at(WATER, x * s * 2 + t * 14, y * s * (2 + 2 * far_) + t * 6, 0) + at(WATER, x * s * 2 - t * 11 + 77, y * s * (2 + 2 * far_) + t * 9 + 31, 0) - 256.0f;
                const float ny = at(WATER, x * s * 2 + t * 14, y * s * (2 + 2 * far_) + t * 6, 1) + at(WATER, x * s * 2 - t * 11 + 77, y * s * (2 + 2 * far_) + t * 9 + 31, 1) - 256.0f;
                const float up = ny / 90.0f, glint = ease(0.25f, 1.1f, up + fabsf(nx) / 260.0f) * (0.25f + 0.75f * far_);
                const float k = 1.0f + 0.55f * up;
                p[0] = ub((16 + 34 * far_ * far_) * k + 120 * glint);
                p[1] = ub((38 + 52 * far_ * far_) * k + 96 * glint);
                p[2] = ub((66 + 34 * far_ * far_) * k + 104 * glint);
                p[3] = 255;
                break;
            }
            default: {                  /* mist: that game's, two of it passing */
                const float s = (float)g_pic[FOG].w / n;
                const float a = at(FOG, x * s, y * s * 0.6f, 1), b = at(FOG, x * s + 200, y * s * 0.8f + 120, 1);
                const float f = ease(0.12f, 0.8f, (a + b) / 510.0f);
                if (m == M_MIST) {      /* a band across, as this game's own */
                    p[0] = 96; p[1] = 150; p[2] = 165;
                    p[3] = ub(0.0f * f * ease(0.0f, 0.22f, v) * ease(0.62f, 0.3f, v) * ease(0.0f, 0.2f, u) * ease(1.0f, 0.8f, u));
                } else if (m == M_SOUL) {
                    p[0] = 140; p[1] = 0; p[2] = 0;
                    p[3] = ub(255.0f * (0.35f + 0.65f * f) * ease(0.05f, 0.85f, v) * ease(0.0f, 0.2f, v));
                }

            } }
        }
    if (m == M_WATER) {                 /* its sheet is sixteen of it */
        unsigned char *big = g_made[m].px + (size_t)n * n * 4;
        for (y = 0; y < n * 4; y++)
            for (x = 0; x < 4; x++)
                memcpy(big + ((size_t)y * n * 4 + x * n) * 4, g_made[m].px + (size_t)(y % n) * n * 4, (size_t)n * 4);
        return g_made[m].gl = upload(g_made[m].gl, n * 4, n * 4, big, 0);
    }
    return g_made[m].gl = upload(g_made[m].gl, n, n, g_made[m].px, m == M_LAVA);
}

/* a mesh about to be drawn: another one in its place, or itself */
const MESHINFO *port_mkx_fx(const MESHSETINFO *set, const MESHINFO *mesh, TEXTURE **tex)
{
    static MESHINFO out;
    static TEXTURE pic;
    static LIMEVERTEX v[64];
    const char *t = mesh->textureName;
    int m = -1, fire = -1, sky = -1;

    if (!rgl_mkx_lit() || !*tex || !t || g_state < 0)
        return mesh;
    if (strncmp(t, "ALPHA_GYMIST1", 13) == 0 || strncmp(t, "ALPHA_gymist1", 13) == 0) m = M_MIST;
    else if (strncasecmp(t, "SOULMIST", 8) == 0) m = M_SOUL;
    else if (strncasecmp(t, "LAIR4", 5) == 0) m = M_LAVA;
    else if (strncasecmp(t, "WATERFRONT_ANIMWATERB", 21) == 0) m = M_WATER;
    else if (strstr(set->name, "GRAVEYARD") && strncmp(t, "SKY3", 4) == 0) sky = 0;
    else if (strstr(set->name, "GRAVEYARD") && strncmp(t, "MOON", 4) == 0) sky = 1;
    else if (strncasecmp(set->name, "FIRE1", 5) == 0) fire = 0;
    else if (strncasecmp(set->name, "TORCHFIRE", 9) == 0) fire = 1;
    if ((m < 0 && fire < 0 && sky < 0) || !load())
        return mesh;
    memcpy(&pic, *tex, sizeof pic);
    if (sky >= 0) {
        pic.name = g_sky[sky];
        *tex = &pic;
        if (sky || mesh->numVerts > 64)
            return mesh;
        memcpy(v, mesh->verts, (size_t)mesh->numVerts * sizeof v[0]);
        for (sky = 0; sky < mesh->numVerts; sky++)
            v[sky].u = v[sky].u * 2.0f + (float)fmod(plat_time() * 0.0004, 1.0);    /* twice round, and drifting */
        out = *mesh;
        out.verts = v;
        return &out;
    }
    if (m >= 0) {
        if (!(pic.name = made(m)))
            return mesh;
        *tex = &pic;
        return mesh;
    }
    if (mesh->numVerts < 3 || mesh->numVerts > 64)
        return mesh;
    {   /* its frame, upright however the card is turned */
        float mv[16], e[64][2], lo[2] = { 1e9f, 1e9f }, hi[2] = { -1e9f, -1e9f };
        const int f = (int)(fmod(plat_time(), 4096.0) * 24.0) + (int)(((size_t)mesh / 64 + (size_t)(set->numMeshes)) % 36);
        int i, k;
        glGetFloatv(GL_MODELVIEW_MATRIX, mv);
        for (i = 0; i < mesh->numVerts; i++)
            for (k = 0; k < 2; k++) {
                const LIMEVERTEX *q = &mesh->verts[i];
                const short *s = (const short *)q;
                e[i][k] = mv[k] * s[0] + mv[4 + k] * s[1] + mv[8 + k] * s[2];
                if (e[i][k] < lo[k]) lo[k] = e[i][k];
                if (e[i][k] > hi[k]) hi[k] = e[i][k];
            }
        if (hi[0] - lo[0] < 1e-6f || hi[1] - lo[1] < 1e-6f)
            return mesh;
        memcpy(v, mesh->verts, (size_t)mesh->numVerts * sizeof v[0]);
        for (i = 0; i < mesh->numVerts; i++) {
            const float a = (e[i][0] - lo[0]) / (hi[0] - lo[0]), b = (hi[1] - e[i][1]) / (hi[1] - lo[1]);
            v[i].u = ((float)(f % 6) + 0.04f + 0.92f * a) / 6.0f;
            v[i].v = ((float)(f / 6 % 6) + 0.04f + 0.92f * b) / 6.0f;
        }
    }
    pic.name = g_fire[fire];
    *tex = &pic;
    out = *mesh;
    out.verts = v;
    return &out;
}

/* the ground past a stage's floor and its grass, where nothing was drawn and
 * the screen's black showed: under all of it, out to where the mist ends it */
void port_mkx_ground(float floor)
{
    float q[4];

    if (!rgl_mkx_ground(q))
        return;
    {
        const float d = q[3], z = floor - 0.08f;
        const float v[12][3] = { { -d, 0, z }, { d, 0, z }, { d, d, z }, { -d, 0, z }, { d, d, z }, { -d, d, z },
                                /* and up a little at its end, to the sky's foot */
                                { -d, d, z }, { d, d, z }, { d, d, z + d * 0.004f }, { -d, d, z }, { d, d, z + d * 0.004f }, { -d, d, z + d * 0.004f } };
        glDisable(GL_TEXTURE_2D);
        glDisable(GL_CULL_FACE);
        glDisableClientState(GL_NORMAL_ARRAY);
        glDisableClientState(GL_COLOR_ARRAY);
        glDisableClientState(GL_TEXTURE_COORD_ARRAY);
        glEnableClientState(GL_VERTEX_ARRAY);
        glColor4f(q[0] / 255.0f, q[1] / 255.0f, q[2] / 255.0f, 1.0f);
        glVertexPointer(3, GL_FLOAT, 0, v);
        glDrawArrays(GL_TRIANGLES, 0, 12);
        glDisableClientState(GL_VERTEX_ARRAY);
        glEnable(GL_TEXTURE_2D);
        glEnable(GL_CULL_FACE);
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    }
}
