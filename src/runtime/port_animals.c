/*
 * port_animals.c -- Port, not in the binary: the elephant of Rain's animality
 * and the centipede of Noob Saibot's (logic/port_animal.c), drawn.
 *
 * They are the port's own low-poly models, made as the game's own animals are
 * (one still shape for each pose) after the UMK3 web game's drawings of them
 * (tools/build/animals.py). The player's "aditional textures/rain_fx" holds
 * them -- or, in the Godot version, what is built into it; without them
 * nothing is drawn. Every shape is turned into world places here, between the
 * two poses it is in, and drawn as hd_statue.c draws its own.
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "platform/gl.h"
#include "../decomp/lime/lime.h"
#include "port_animals.h"
#include "rollback.h"

#ifndef GL_TEXTURE0
#define GL_TEXTURE0 0x84C0
#endif

extern float SceneTint[];
const char *lime_platform_asset_root(void);
TEXTURE *lime_load_extra_texture(const char *file);
#ifdef UMK3_GODOT
const char *godot_base(const char *rel, char *out, size_t n);
#endif

typedef struct {
    int       tried, verts, tris, frames;
    unsigned char *file;
    const float *uv, *light, *at;
    const uint16_t *tri;
    float    *now;                      /* x, y, z, u, v of every corner */
    unsigned char *col;
    TEXTURE  *tex;
} ANIMAL;

static ANIMAL g_elephant, g_centipede, g_ball, g_pin, g_flower[3];

static int animal_load_as(ANIMAL *m, const char *name, const char *skin)
{
    char full[1200], pic[64];
    unsigned char *b;
    uint32_t n[3];
    size_t want;
    long size;
    FILE *f;

    if (m->tried)
        return m->file != NULL;
    m->tried = 1;
    snprintf(full, sizeof full, "%s/../aditional textures/rain_fx/%s.mdl",
             lime_platform_asset_root(), name);
    f = fopen(full, "rb");
#ifdef UMK3_GODOT
    if (!f) {
        char rel[64];
        snprintf(rel, sizeof rel, "textures/rain_fx/%s.mdl", name);
        f = fopen(godot_base(rel, full, sizeof full), "rb");
    }
#endif
    if (!f)
        return 0;
    fseek(f, 0, SEEK_END);
    size = ftell(f);
    fseek(f, 0, SEEK_SET);
    b = size > 16 && size < 8 << 20 ? malloc((size_t)size) : NULL;
    if (!b || fread(b, 1, (size_t)size, f) != (size_t)size || memcmp(b, "PAN1", 4)) {
        fclose(f);
        free(b);
        return 0;
    }
    fclose(f);
    memcpy(n, b + 4, 12);
    want = 16 + (size_t)n[0] * (12 + 12 * (size_t)n[2]) + 6 * (size_t)n[1];
    if (!n[0] || n[0] > 65535 || !n[1] || n[1] > 65535 || !n[2] || n[2] > 64
        || want > (size_t)size) {
        free(b);
        return 0;
    }
    m->verts  = (int)n[0];
    m->tris   = (int)n[1];
    m->frames = (int)n[2];
    m->uv     = (const float *)(b + 16);
    m->light  = m->uv + 2 * m->verts;
    m->at     = m->light + m->verts;
    m->tri    = (const uint16_t *)(m->at + 3 * m->verts * m->frames);
    for (long i = 0; i < 3L * m->tris; i++)
        if (m->tri[i] >= m->verts) {
            free(b);
            return 0;
        }
    m->now = malloc((size_t)m->tris * 3 * 5 * sizeof(float));
    m->col = malloc((size_t)m->tris * 3 * 4);
    if (!m->now || !m->col) {
        free(b); free(m->now); free(m->col);
        return 0;
    }
    snprintf(pic, sizeof pic, "rain_fx/%s.png", skin);
    m->tex  = lime_load_extra_texture(pic);
    m->file = b;
    return 1;
}

static int animal_load(ANIMAL *m, const char *name)
{
    return animal_load_as(m, name, name);
}

static void animal_triangles(const float *now, const unsigned char *col, int n, TEXTURE *tex)
{
    glClientActiveTexture(GL_TEXTURE0);
    glActiveTexture(GL_TEXTURE0);
    glDisableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glVertexPointer(3, GL_FLOAT, 20, now);
    glTexCoordPointer(2, GL_FLOAT, 20, now + 3);
    glColorPointer(4, GL_UNSIGNED_BYTE, 0, col);
    glBindTexture(GL_TEXTURE_2D, tex->name);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, (float)GL_MODULATE);
    glEnable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);            /* ears and tusks have two sides */
    glDrawArrays(GL_TRIANGLES, 0, n);
    glDisableClientState(GL_COLOR_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
    glEnable(GL_CULL_FACE);
    glBindTexture(GL_TEXTURE_2D, 0);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, (float)GL_REPLACE);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
}

/* `bend`: one shape's corner, of its own x, y, z, to where it is now */
static void animal_draw(ANIMAL *m, int a, int b, float mix, const float at[3],
                        int dir, float px, void (*bend)(const float in[3], float out[3]))
{
    const float *pa, *pb;
    int i, j;

    if (!m->tex || rb_nodraw())
        return;
    a = a < 0 ? 0 : a >= m->frames ? m->frames - 1 : a;
    b = b < 0 ? 0 : b >= m->frames ? m->frames - 1 : b;
    pa = m->at + 3 * m->verts * a;
    pb = m->at + 3 * m->verts * b;
    for (i = 0; i < 3 * m->tris; i++) {
        int    v = m->tri[i];
        float *o = m->now + 5 * i, p[3], q[3];

        for (j = 0; j < 3; j++)
            p[j] = q[j] = pa[3 * v + j] + (pb[3 * v + j] - pa[3 * v + j]) * mix;
        if (bend)
            bend(p, q);
        o[0] = at[0] + (float)dir * q[0] * px;
        o[1] = at[1] + q[1] * px;
        o[2] = at[2] + q[2] * px;
        o[3] = m->uv[2 * v];
        o[4] = m->uv[2 * v + 1];
        for (j = 0; j < 3; j++) {
            float c = 255.0f * SceneTint[j] * m->light[v];
            m->col[4 * i + j] = (unsigned char)(c < 0.0f ? 0.0f : c > 255.0f ? 255.0f : c);
        }
        m->col[4 * i + 3] = 255;
        if (m == &g_ball) {             /* round: its light is its place's */
            float l = 0.62f + 0.38f * (q[2] / 15.75f) - 0.12f * (q[1] / 15.75f);
            for (j = 0; j < 3; j++) {
                float c = 255.0f * SceneTint[j] * l;
                m->col[4 * i + j] = (unsigned char)(c < 0.0f ? 0.0f : c > 255.0f ? 255.0f : c);
            }
        }
        if (m == &g_centipede && i % 3 == 2 && o[2] < at[2] && o[2 - 5] < at[2] && o[2 - 10] < at[2])
            memcpy(o, o - 5, 12), memcpy(o - 10, o - 5, 12);    /* under the floor */
    }
    glEnable(GL_DEPTH_TEST);
    glDepthMask(1);
    glShadeModel(0x1d01);               /* GL_SMOOTH */
    animal_triangles(m->now, m->col, 3 * m->tris, m->tex);
}

void port_elephant_draw(const float at[3], int dir, float px, int a, int b, float mix)
{
    if (animal_load(&g_elephant, "elephant"))
        animal_draw(&g_elephant, a, b, mix, at, dir, px, NULL);
}

static float g_turn[2], g_up, g_tall;

static void object_bend(const float in[3], float out[3])
{
    float z = in[2] * g_tall - g_up;

    out[0] = in[0] * g_turn[0] + z * g_turn[1];
    out[1] = in[1];
    out[2] = z * g_turn[0] - in[0] * g_turn[1];
}

static void object_draw(ANIMAL *m, const float at[3], float px, float turn, float up, float tall)
{
    g_turn[0] = cosf(turn);
    g_turn[1] = sinf(turn);
    g_up      = up;
    g_tall    = tall;
    animal_draw(m, 0, 0, 0.0f, at, 1, px, object_bend);
}

void port_ball_draw(const float at[3], float px, float turn)
{
    if (animal_load(&g_ball, "ball"))
        object_draw(&g_ball, at, px, turn, 0.0f, 1.0f);
}

void port_pin_draw(const float at[3], float px, float turn, float up, float tall)
{
    if (animal_load(&g_pin, "pin"))
        object_draw(&g_pin, at, px, turn, up, tall);
}

void port_flower_draw(const float at[3], int dir, float px, int colour, int a, int b, float mix)
{
    static const char *skin[3] = { "flower0", "flower1", "flower2" };

    if (colour >= 0 && colour < 3 && animal_load_as(&g_flower[colour], "flower", skin[colour]))
        animal_draw(&g_flower[colour], a, b, mix, at, dir, px, NULL);
}

static CENTIPATH g_path;
static float     g_head;

/* its body is straight in the file, the mouth at 0 and the tail behind */
static void centipede_bend(const float in[3], float out[3])
{
    float p[2], w[2];

    g_path(g_head + in[0], p, w);
    out[0] = p[0] - w[1] * in[2];
    out[1] = in[1];
    out[2] = p[1] + w[0] * in[2];
}

void port_centipede_draw(const float at[3], int dir, float px, float head,
                         float open, float steps, CENTIPATH path)
{
    int k = (int)floorf(steps), a = ((k % 8) + 8) % 8, b = (a + 1) % 8;
    int wide = open > 0.5f ? 8 : 0;

    if (!animal_load(&g_centipede, "centipede"))
        return;
    g_path = path;
    g_head = head;
    animal_draw(&g_centipede, a + wide, b + wide, steps - (float)k, at, dir, px, centipede_bend);
}

void port_animal_picture(TEXTURE *tex, const float at[3], float w, float h,
                         float turn, int flat, float alpha)
{
    static const float q[6][2] = { {-1,-1}, {1,-1}, {1,1}, {-1,-1}, {1,1}, {-1,1} };
    float v[30], c = cosf(turn), s = sinf(turn);
    unsigned char col[24];
    int i;

    if (!tex || rb_nodraw())
        return;
    memset(col, 255, sizeof col);
    for (i = 0; i < 6; i++)
        col[4 * i + 3] = (unsigned char)(255.0f * (alpha < 0.0f ? 0.0f : alpha > 1.0f ? 1.0f : alpha));
    for (i = 0; i < 6; i++) {
        float x = q[i][0] * w * 0.5f, y = q[i][1] * h * 0.5f;
        float rx = x * c - y * s, ry = x * s + y * c;

        v[5 * i]     = at[0] + rx;
        v[5 * i + 1] = at[1] + (flat ? ry : 0.0f);
        v[5 * i + 2] = at[2] + (flat ? 0.0f : ry);
        v[5 * i + 3] = (q[i][0] + 1.0f) * 0.5f;
        v[5 * i + 4] = (1.0f - q[i][1]) * 0.5f;
    }
    glEnable(GL_DEPTH_TEST);
    animal_triangles(v, col, 6, tex);
}
