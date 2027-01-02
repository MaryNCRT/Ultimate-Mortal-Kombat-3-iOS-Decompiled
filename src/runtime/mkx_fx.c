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

void rgl_mesh_fullbright(int on);       /* render/rgl_ff.c */

enum { FIRE, LAVA, WATER, FOG, SKY, MOON, HALL, RED, PICS };
enum { M_MIST, M_SOUL, M_LAVA, M_WATER, M_WELL, MADE };
static const char *const k_pic[PICS] = { "FIRE", "LAVA", "WATER", "FOG", "SKYNIGHT", "MOON", "HALL", "SKYRED" };

static struct { int w, h; unsigned char *px; } g_pic[PICS];
static struct { int w, h; GLuint gl; double at; unsigned char *px; } g_made[MADE];
static GLuint g_sky[3];                 /* the night, its moon; a closed hall */
static GLuint g_fire[3];                /* as it comes; white, to be tinted; green */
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
        if (!g_pic[k].px && k != RED)     /* RED: not in a file from before it */
            return 0;
    for (k = 0; k < 3; k++) {
        g_sky[k] = upload(0, g_pic[SKY + k].w, g_pic[SKY + k].h, g_pic[SKY + k].px, k == 0);
        free(g_pic[SKY + k].px);
        g_pic[SKY + k].px = NULL;
    }
    if (g_pic[RED].px) {
        void rgl_roof_sky(unsigned gl);         /* render/rgl_ff.c */
        rgl_roof_sky(upload(0, g_pic[RED].w, g_pic[RED].h, g_pic[RED].px, 1));
        free(g_pic[RED].px);
        g_pic[RED].px = NULL;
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
        for (j = 0; j < c; j++) {
            unsigned char *q = p + j * 4;
            const int hot = q[1] > 170 ? q[1] - 170 : 0;
            q[0] = (unsigned char)(q[1] / 9 + hot);
            q[2] = (unsigned char)(q[1] / 7 + hot);
        }
        g_fire[2] = upload(0, g_pic[FIRE].w, g_pic[FIRE].h, p, 0);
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
    static const int size[MADE] = { 256, 256, 128, 128, 256 };
    const double now = plat_time();
    const int n = size[m];
    const float t = (float)fmod(now, 4096.0);
    unsigned char *p;
    int x, y;

    /* the mists are made once and drift by where they are read: made anew
     * each moment, they flickered (Mary) */
    if (g_made[m].gl && ((m != M_LAVA && m != M_WATER && m != M_WELL) || (now - g_made[m].at < 0.033 && now >= g_made[m].at)))
        return g_made[m].gl;
    if (!g_made[m].px && !(g_made[m].px = (unsigned char *)malloc((size_t)n * n * 4 * (m == M_WATER ? 17 : 1))))
        return 0;
    g_made[m].at = now;
#pragma omp parallel for private(x, p)      /* every core: 2 ms of each frame, on one */
    for (y = 0; y < n; y++)
        for (x = 0, p = g_made[m].px + (size_t)y * n * 4; x < n; x++, p += 4) {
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
            case M_WELL: {              /* that game's molten lake, green: what the well holds */
                const float s = (float)g_pic[LAVA].w / n;
                const float a = at(LAVA, x * s + t * 16, y * s + t * 7, 1), b = at(LAVA, x * s - t * 11 + 90, y * s + t * 13 + 40, 1), c = at(LAVA, x * s * 2 + t * 5, y * s * 2 - t * 9, 0);
                const float hot = powf((a + b) / 510.0f, 1.2f) * 1.5f + c / 255.0f * 0.28f, top = ease(0.75f, 1.3f, hot);
                p[0] = ub(14.0f * hot + 120.0f * top);
                p[1] = ub(24.0f + 235.0f * hot);
                p[2] = ub(20.0f * hot + 70.0f * top);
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
    return g_made[m].gl = upload(g_made[m].gl, n, n, g_made[m].px, m == M_LAVA || m == M_WELL);
}

/* THE BALCONY's well: what it holds, just under its rim. Drawn with the floor
 * it is in, whose place and size it has */
#define WELL_Y 667.7f
#define WELL_R 179.0f
static void well(void)
{
    static float v[96][3], t[96][2];
    const GLuint gl = made(M_WELL);
    GLint was = 0;
    int i, k;

    if (!gl)
        return;
    for (i = 0; i < 96; i++) {
        const float a = (float)(i / 3 + (i % 3 == 2)) * 6.2831853f / 32.0f, r = i % 3 ? WELL_R : 0.0f;
        v[i][0] = cosf(a) * r;
        v[i][1] = WELL_Y + sinf(a) * r;
        v[i][2] = -27.0f;
        for (k = 0; k < 2; k++)
            t[i][k] = v[i][k] * 0.0030f;
    }
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &was);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, gl);
    glDisable(GL_CULL_FACE);
    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_COLOR_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_VERTEX_ARRAY);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glVertexPointer(3, GL_FLOAT, 0, v);
    glTexCoordPointer(2, GL_FLOAT, 0, t);
    rgl_mesh_fullbright(2);
    glDrawArrays(GL_TRIANGLES, 0, 96);
    rgl_mesh_fullbright(0);
    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnable(GL_CULL_FACE);
    glBindTexture(GL_TEXTURE_2D, (GLuint)was);
}

/* that game's flames out of it, green; x, y, z its middle, in the world */
static void well_fire(float x, float y, float z)
{
    static float v[54][3], t[54][2];
    const double now = fmod(plat_time(), 4096.0);
    int i, c;

    for (c = 0; c < 9; c++) {           /* from the far ones to the near */
        const float a = c * 2.399f, r = 0.55f + 0.23f * (float)c, cx = x + cosf(a) * r * 0.95f, cy = y + 1.9f - (float)c * 0.46f;
        const float live = 0.5f + 0.2f * sinf((float)now * 1.7f + c * 2.1f), tall = (1.0f + 0.55f * (float)((c * 5) % 4) / 3.0f) * live, wide = tall * 0.36f;
        const int f = ((int)(now * 24.0) + c * 7) % 36;
        for (i = 0; i < 6; i++) {
            const int right = i == 1 || i == 2 || i == 4, up = i == 2 || i == 4 || i == 5;
            v[c * 6 + i][0] = cx + (right ? wide : -wide);
            v[c * 6 + i][1] = cy;
            v[c * 6 + i][2] = z + (up ? tall : -0.08f);
            t[c * 6 + i][0] = ((float)(f % 6) + (right ? 0.96f : 0.04f)) / 6.0f;
            t[c * 6 + i][1] = ((float)(f / 6) + (up ? 0.04f : 0.96f)) / 6.0f;
        }
    }
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_COLOR_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_VERTEX_ARRAY);
    glBindTexture(GL_TEXTURE_2D, g_fire[2]);
    glColor4f(1.0f, 1.0f, 1.0f, 0.8f);
    glVertexPointer(3, GL_FLOAT, 0, v);
    glTexCoordPointer(2, GL_FLOAT, 0, t);
    rgl_mesh_fullbright(2);
    glDrawArrays(GL_TRIANGLES, 0, 54);
    rgl_mesh_fullbright(0);
    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glDepthMask(GL_TRUE);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_BLEND);
    glEnable(GL_CULL_FACE);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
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
    if (strstr(set->name, "STREET") || strstr(set->name, "CAVE_LEVEL") || strstr(set->name, "SCISLAC"))
        load();                         /* the red sky: without it their light (roof_kind, rgl_ff.c) waited for a fight on THE ROOFTOP */
    if (strstr(set->name, "BALCONY") && strcmp(mesh->meshName, "backfloor") == 0 && load())
        well();
    if (strstr(set->name, "ROOFTOP") && strcmp(mesh->meshName, "Plane006") == 0 && load() && mesh->numVerts <= 64) {
        /* its sky is all round now (godot/rooftop.gdshaderinc): the card it is
         * on made as large as what may be seen of it */
        memcpy(v, mesh->verts, (size_t)mesh->numVerts * sizeof v[0]);
        for (m = 0; m < mesh->numVerts; m++) {
            short *q = (short *)&v[m];
            fire = q[0] * 3; q[0] = (short)(fire > 32767 ? 32767 : fire < -32767 ? -32767 : fire);
            fire = q[2] * 8; q[2] = (short)(fire > 32767 ? 32767 : fire < -32767 ? -32767 : fire);
        }
        out = *mesh;
        out.verts = v;
        return &out;
    }
    if (strncmp(t, "ALPHA_GYMIST1", 13) == 0 || strncmp(t, "ALPHA_gymist1", 13) == 0) m = M_MIST;
    else if (strncasecmp(t, "SOULMIST", 8) == 0) m = M_SOUL;
    else if (strncasecmp(t, "LAIR4", 5) == 0) m = M_LAVA;
    else if (strncasecmp(t, "WATERFRONT_ANIMWATERB", 21) == 0) m = M_WATER;
    else if (strstr(set->name, "GRAVEYARD") && strncmp(t, "SKY3", 4) == 0) sky = 0;
    else if (strstr(set->name, "GRAVEYARD") && strncmp(t, "MOON", 4) == 0) sky = 1;
    else if (strncasecmp(set->name, "FIRE1", 5) == 0) fire = 0;
    else if (strncasecmp(set->name, "TORCHFIRE", 9) == 0) fire = 1;
    else if (strstr(set->name, "BALCONY") && strncmp(t, "FLAME3", 6) == 0) fire = strncmp(mesh->meshName, "fire", 4) == 0 ? 2 : 0;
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
    out = *mesh;
    pic.name = g_fire[fire];
    *tex = &pic;
    out.verts = v;
    return &out;
}

/* a standing torch, iron, and that game's fire in it (mkx_torch, two of them:
 * x, x, how far, how tall): THE BALCONY's arch has one at each side in the
 * picture Mary goes by */
#define TORCH_R 10
#define TORCH_P 9
static void torch(float x, float y, float floor, float tall, int n)
{
    static const float pro[TORCH_P][2] = { { 0.20f, 0.0f }, { 0.17f, 0.04f }, { 0.05f, 0.09f }, { 0.045f, 0.45f }, { 0.07f, 0.48f }, { 0.045f, 0.51f }, { 0.05f, 0.84f }, { 0.19f, 0.93f }, { 0.23f, 1.0f } };
    static GLuint iron;
    static float uv[TORCH_P * TORCH_R * 6 + 90][2];
    static float v[TORCH_P * TORCH_R * 6 + 90][3], nr[TORCH_P * TORCH_R * 6 + 90][3];
    float q[6][3], t[6][2];
    const double now = fmod(plat_time(), 4096.0);
    int i, j, k, c = 0;

    for (i = 0; i + 1 < TORCH_P; i++)
        for (j = 0; j < TORCH_R; j++)
            for (k = 0; k < 6; k++) {
                const int up = k == 2 || k == 4 || k == 5, r = k == 1 || k == 2 || k == 4;
                const float *p = pro[i + up], a = ((float)(j + r) + (i > 1 && i < 6 ? p[1] * 9.0f : 0.0f)) * 6.2831853f / TORCH_R;
                const float w = p[0] * (i > 1 && i < 6 && (j + r) % 2 ? 1.5f : 1.0f);   /* its shaft twisted */
                const float s = pro[i][0] - pro[i + 1][0], h = (pro[i + 1][1] - pro[i][1]) * tall, l = sqrtf(s * s + h * h);
                v[c][0] = x + cosf(a) * w; v[c][1] = y + sinf(a) * w; v[c][2] = floor + p[1] * tall;
                nr[c][0] = cosf(a) * h / l; nr[c][1] = sinf(a) * h / l; nr[c][2] = s / l;
                c++;
            }
    for (j = 0; j < 5; j++) {           /* claws round the bowl, out and up */
        const float a = (float)j * 1.2566f + 0.5f, ca = cosf(a), sa = sinf(a), z = floor + tall;
        const float o[3][2] = { { 0.21f, -0.10f }, { 0.34f, 0.02f }, { 0.30f, 0.19f } };
        for (i = 0; i < 2; i++)
            for (k = 0; k < 6; k++) {
                const int up = k == 2 || k == 4 || k == 5, r = k == 1 || k == 2 || k == 4;
                const float w = (i + up == 2 ? 0.004f : 0.035f) * (r ? 1.0f : -1.0f);
                v[c][0] = x + ca * o[i + up][0] - sa * w; v[c][1] = y + sa * o[i + up][0] + ca * w; v[c][2] = z + o[i + up][1];
                nr[c][0] = ca * 0.7f; nr[c][1] = sa * 0.7f; nr[c][2] = 0.7f;
                c++;
            }
    }
    if (!iron) {                        /* dark, worn */
        unsigned char p[32 * 32 * 4];
        unsigned r = 7;
        for (i = 0; i < 32 * 32; i++) {
            r = r * 1103515245u + 12345u;
            k = (int)(r >> 16 & 15);
            p[i * 4] = (unsigned char)(44 + k); p[i * 4 + 1] = (unsigned char)(34 + k); p[i * 4 + 2] = (unsigned char)(24 + k / 2); p[i * 4 + 3] = 255;
        }
        iron = upload(0, 32, 32, p, 1);
    }
    for (i = 0; i < c; i++) {
        uv[i][0] = (v[i][0] + v[i][1]) * 3.0f;
        uv[i][1] = v[i][2] * 3.0f;
    }
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, iron);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDisableClientState(GL_COLOR_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glTexCoordPointer(2, GL_FLOAT, 0, uv);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glVertexPointer(3, GL_FLOAT, 0, v);
    glNormalPointer(GL_FLOAT, 0, nr);
    glDrawArrays(GL_TRIANGLES, 0, c);
    glDisableClientState(GL_NORMAL_ARRAY);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glBindTexture(GL_TEXTURE_2D, g_fire[0]);
    for (j = 0; j < 2; j++) {           /* two of it, not in step */
        const int f = ((int)(now * 24.0) + n * 13 + j * 17) % 36;
        const float w = j ? 0.30f : 0.40f, h = j ? 1.15f : 0.95f;
        for (k = 0; k < 6; k++) {
            const int up = k == 2 || k == 4 || k == 5, r = k == 1 || k == 2 || k == 4;
            q[k][0] = x + (r ? w : -w); q[k][1] = y - 0.02f * (float)j; q[k][2] = floor + tall - 0.10f + (up ? h : 0.0f);
            t[k][0] = ((float)(f % 6) + (r ? 0.96f : 0.04f)) / 6.0f;
            t[k][1] = ((float)(f / 6) + (up ? 0.04f : 0.96f)) / 6.0f;
        }
        glColor4f(1.0f, 1.0f, 1.0f, 0.85f);
        glVertexPointer(3, GL_FLOAT, 0, q);
        glTexCoordPointer(2, GL_FLOAT, 0, t);
        rgl_mesh_fullbright(2);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        rgl_mesh_fullbright(0);
    }
    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glDepthMask(GL_TRUE);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_CULL_FACE);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
}

/* the ground past a stage's floor and its grass, where nothing was drawn and
 * the screen's black showed: under all of it, out to where the mist ends it */
void port_mkx_ground(float floor)
{
    float q[4], h[5], o[4];

    /* a closed stage's far wall over the black one it has, as light on it, so
     * the candles before it stay (mkx_hall: its middle, how
     * far, how wide, how tall, how far below the floor) */
    if (rgl_mkx_hall(h) && load()) {
        well_fire(1.7f, 10.2f, floor - 0.36f);
        const float x = h[0], y = h[1], w = h[2] * 0.5f, z = floor - h[4];
        const float v[6][3] = { { x - w, y, z }, { x + w, y, z }, { x + w, y, z + h[3] }, { x - w, y, z }, { x + w, y, z + h[3] }, { x - w, y, z + h[3] } };
        static const float t[6][2] = { { 0, 1 }, { 1, 1 }, { 1, 0 }, { 0, 1 }, { 1, 0 }, { 0, 0 } };
        glEnable(GL_TEXTURE_2D);
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE);
        glDepthMask(GL_FALSE);
        glDisable(GL_CULL_FACE);
        glDisableClientState(GL_NORMAL_ARRAY);
        glDisableClientState(GL_COLOR_ARRAY);
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);
        glEnableClientState(GL_VERTEX_ARRAY);
        glBindTexture(GL_TEXTURE_2D, g_sky[2]);
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
        glVertexPointer(3, GL_FLOAT, 0, v);
        glTexCoordPointer(2, GL_FLOAT, 0, t);
        rgl_mesh_fullbright(2);         /* its light is in its picture */
        glDrawArrays(GL_TRIANGLES, 0, 6);
        rgl_mesh_fullbright(0);
        glDisableClientState(GL_VERTEX_ARRAY);
        glDisableClientState(GL_TEXTURE_COORD_ARRAY);
        glDepthMask(GL_TRUE);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDisable(GL_BLEND);
        glEnable(GL_CULL_FACE);
    }
    if (rgl_mkx_torch(o) && load()) {
        torch(o[0], o[2], floor, o[3], 0);
        torch(o[1], o[2], floor, o[3], 1);
    }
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
