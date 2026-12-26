/* SPDX-License-Identifier: GPL-2.0-or-later
 *
 * xmas_hat.c -- the Christmas hat (Mary, 2026-12-24). Port, not in the
 * binary.
 *
 * Part of ESSENTIALS: XMAS_HAT.obj, XMAS_HAT.png (its alpha says which part
 * takes the colour: the grey cloth, never the fur) and XMAS_HAT.ini, where
 * the hat sits on each fighter -- a bone and a matrix in that bone's space,
 * fitted by tools/mods/xmas_hat.py. Drawn after the body with the bones the
 * body was just posed with, so it goes where the head goes, whatever the
 * animation. HD MODELS' fighters have lines of their own (HD_KANO...), on the
 * head bone of the model itself, fitted by tools/mods/xmas_hat_hd.py: theirs
 * and the game's are apart, one can be moved without the other.
 *
 * Worn when the player's palette says so (PALETTE STUDIO), and by every
 * playable fighter on 24 and 25 December. It is only drawn: nothing here is
 * the fight's state, so online each side may see a different hat and the
 * fight is the same. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <time.h>

#include "platform/gl.h"
#include "../decomp/lime/lime.h"
#include "mods.h"
#include "custom_palettes.h"
#include "rollback.h"
#include "xmas_hat.h"
#include "hd_rig.h"
#include "mkx_light.h"

#ifndef GL_NORMAL_ARRAY
#define GL_NORMAL_ARRAY 0x8075
#endif
#ifndef GL_TEXTURE0
#define GL_TEXTURE0 0x84C0
#endif

int  port_image_load(const char *path, unsigned char **rgba, int *w, int *h);   /* draw_gl.c */
void port_image_to_gl(unsigned name, unsigned char *rgba, int w, int h);
int  port_pal_of_texture(const void *tex);

#define HV 2048
static struct {
    int tried, ok, n, w, h;
    float pos[HV][3], uv[HV][2], nrm[HV][3];
    unsigned char *pic;
} H;
static struct { char name[40]; int bone; float m[12]; } g_fit[96];
static int g_nfit;

static void norm3(float *v)
{
    float l = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (l > 1e-9f) {
        v[0] /= l;
        v[1] /= l;
        v[2] /= l;
    }
}

static void read_fit(FILE *f)
{
    char line[400];

    while (fgets(line, sizeof line, f) && g_nfit < (int)(sizeof g_fit / sizeof g_fit[0])) {
        float *m = g_fit[g_nfit].m;
        if (line[0] == ';')
            continue;
        if (sscanf(line, " %39[^= ] = %d %f %f %f %f %f %f %f %f %f %f %f %f", g_fit[g_nfit].name,
                   &g_fit[g_nfit].bone, m, m + 1, m + 2, m + 3, m + 4, m + 5, m + 6, m + 7, m + 8,
                   m + 9, m + 10, m + 11) == 14 && g_fit[g_nfit].bone >= 0 && g_fit[g_nfit].bone < 150)
            g_nfit++;
    }
}

/* the hat's own shade, as the fighters from Mortal Kombat X bring theirs: how
 * much of what is round each place the hat itself hides (its folds, under
 * the brim, inside) */
static float g_shade[HV];

static void shade_hat(const int *src)
{
    int i, j, k, r;

    for (i = 0; i < H.n; i++) {
        const float *n = H.nrm[i];
        int hid = 0, all = 0;

        for (j = 0; j < i && src[j] != src[i]; j++)
            ;
        if (j < i) {                    /* the same place */
            g_shade[i] = g_shade[j];
            continue;
        }
        for (r = 0; r < 64; r++) {      /* all round, evenly */
            float z = 1.0f - (r + 0.5f) / 32.0f, a = r * 2.399963f, q = sqrtf(1.0f - z * z);
            float d[3], o[3], up;

            d[0] = q * cosf(a);
            d[1] = q * sinf(a);
            d[2] = z;
            up = d[0] * n[0] + d[1] * n[1] + d[2] * n[2];
            if (up < 0.1f)
                continue;
            all++;
            memcpy(o, H.pos[i], sizeof o);
            for (k = 0; k < H.n; k += 3) {
                const float *A = H.pos[k], *B = H.pos[k + 1], *C = H.pos[k + 2];
                float e[3], f[3], p[3], t[3], s[3], det, u, v, w;
                int c;

                if (src[k] == src[i] || src[k + 1] == src[i] || src[k + 2] == src[i])
                    continue;
                for (c = 0; c < 3; c++) {
                    e[c] = B[c] - A[c];
                    f[c] = C[c] - A[c];
                    t[c] = o[c] - A[c];
                }
                p[0] = d[1] * f[2] - d[2] * f[1];
                p[1] = d[2] * f[0] - d[0] * f[2];
                p[2] = d[0] * f[1] - d[1] * f[0];
                det = e[0] * p[0] + e[1] * p[1] + e[2] * p[2];
                if (fabsf(det) < 1e-12f)
                    continue;
                u = (t[0] * p[0] + t[1] * p[1] + t[2] * p[2]) / det;
                if (u < 0.0f || u > 1.0f)
                    continue;
                s[0] = t[1] * e[2] - t[2] * e[1];
                s[1] = t[2] * e[0] - t[0] * e[2];
                s[2] = t[0] * e[1] - t[1] * e[0];
                v = (d[0] * s[0] + d[1] * s[1] + d[2] * s[2]) / det;
                if (v < 0.0f || u + v > 1.0f)
                    continue;
                w = (f[0] * s[0] + f[1] * s[1] + f[2] * s[2]) / det;
                if (w > 1e-4f) {
                    hid++;
                    break;
                }
            }
        }
        g_shade[i] = 1.0f - 0.65f * (all ? (float)hid / all : 0.0f);
    }
}

static void read_obj(FILE *f)
{
    enum { MAX = 4096 };
    float (*v)[3] = malloc(MAX * sizeof *v), (*t)[2] = malloc(MAX * sizeof *t), (*vn)[3] = calloc(MAX, sizeof *vn);
    int nv = 0, nt = 0, i, *src = malloc(HV * sizeof *src);
    char line[256];

    while (v && t && vn && src && fgets(line, sizeof line, f)) {
        if (line[0] == 'v' && line[1] == ' ' && nv < MAX)
            nv += sscanf(line + 2, "%f %f %f", &v[nv][0], &v[nv][1], &v[nv][2]) == 3;
        else if (line[0] == 'v' && line[1] == 't' && nt < MAX)
            nt += sscanf(line + 3, "%f %f", &t[nt][0], &t[nt][1]) == 2;
        else if (line[0] == 'f' && line[1] == ' ') {
            int a[3], b[3], ok = 1;
            float p[3], q[3], n[3];
            if (sscanf(line + 2, "%d/%d%*s %d/%d%*s %d/%d", a, b, a + 1, b + 1, a + 2, b + 2) != 6 || H.n + 3 > HV)
                continue;
            for (i = 0; i < 3; i++)
                ok &= a[i] >= 1 && a[i] <= nv && b[i] >= 1 && b[i] <= nt;
            if (!ok)
                continue;
            for (i = 0; i < 3; i++) {
                p[i] = v[a[1] - 1][i] - v[a[0] - 1][i];
                q[i] = v[a[2] - 1][i] - v[a[0] - 1][i];
            }
            n[0] = p[1] * q[2] - p[2] * q[1];
            n[1] = p[2] * q[0] - p[0] * q[2];
            n[2] = p[0] * q[1] - p[1] * q[0];
            for (i = 0; i < 3; i++) {
                int c;
                memcpy(H.pos[H.n], v[a[i] - 1], sizeof H.pos[0]);
                H.uv[H.n][0] = t[b[i] - 1][0];
                H.uv[H.n][1] = 1.0f - t[b[i] - 1][1];
                for (c = 0; c < 3; c++)
                    vn[a[i] - 1][c] += n[c];
                src[H.n++] = a[i] - 1;
            }
        }
    }
    for (i = 0; src && vn && i < H.n; i++) {
        memcpy(H.nrm[i], vn[src[i]], sizeof H.nrm[0]);
        norm3(H.nrm[i]);
    }
    if (src && vn)
        shade_hat(src);
    free(v);
    free(t);
    free(vn);
    free(src);
}

int xmas_hat_have(void)
{
    char p[1200];
    FILE *f;

    if (H.tried)
        return H.ok;
    H.tried = 1;
    if (mods_find("XMAS_HAT.ini", p, sizeof p) && (f = fopen(p, "r")) != NULL) {
        read_fit(f);
        fclose(f);
    }
    /* HD MODELS' fighters', in a file of their own */
    if (mods_find("XMAS_HAT_HD.ini", p, sizeof p) && (f = fopen(p, "r")) != NULL) {
        read_fit(f);
        fclose(f);
    }
    if (mods_find("XMAS_HAT.obj", p, sizeof p) && (f = fopen(p, "r")) != NULL) {
        read_obj(f);
        fclose(f);
    }
    if (g_nfit && H.n && mods_find_texture("XMAS_HAT", p, sizeof p))
        H.ok = port_image_load(p, &H.pic, &H.w, &H.h);
    printf("christmas hat: %s (%d triangles, %d heads)%s\n", H.ok ? "ready" : "not in the mods",
           H.n / 3, g_nfit, H.ok && xmas_hat_day() ? ", worn by everyone today" : "");
    return H.ok;
}

int xmas_hat_day(void)
{
    static int day = -1, left;

    if (day < 0 || --left <= 0) {
        const char *e = getenv("UMK3_XMAS");    /* a test aid: 1 it is, 0 it is not */
        time_t now = time(NULL);
        struct tm *t = localtime(&now);
        day = e ? atoi(e) != 0 : t && t->tm_mon == 11 && (t->tm_mday == 24 || t->tm_mday == 25);
        left = 3600;
    }
    return day;
}

/* umk3.ini xmas_hat=, SETTINGS > GAME > CHRISTMAS HAT (Mary): 0 nobody
 * wears one here, 1 everybody, 2 by the date. A palette with its own HAT set
 * keeps it. */
int port_xmas_hat = 2;

extern long GameMode;
static int g_net_day;

void xmas_hat_net_day(int day)
{
    g_net_day = day != 0;
}

int xmas_hat_worn(int flag)
{
    if (flag == 1 || flag == 2)
        return flag == 1;
    if (port_xmas_hat != 2)
        return port_xmas_hat;
    return xmas_hat_day() || (GameMode == 1 && g_net_day);
}

int xmas_hat_for(int n)
{
    float c[CP_N];
    return xmas_hat_worn(n >= CP_LIVE && cp_colour(n, c) ? (int)c[CP_HAT] : 0);
}

/* ---- which head: the added skin's own line, else the game's model's */
static struct { const void *skin; char stem[48]; long on; } g_skin[64];
static int g_skin_next;

void xmas_hat_skin(const void *skin, const char *file, int added)
{
    int i;

    (void)file;
    for (i = 0; i < 64; i++)            /* the address again: another model's now */
        if (g_skin[i].skin == skin)
            g_skin[i].skin = NULL;
    if (!skin || added <= 0)
        return;
    i = g_skin_next++ % 64;
    g_skin[i].skin = skin;
    g_skin[i].on = -100;
    mods_skin_stem(added, g_skin[i].stem, sizeof g_skin[i].stem);
}

static int fit_named(const char *s, size_t n)
{
    int i;
    size_t k;

    for (i = 0; i < g_nfit; i++) {
        for (k = 0; k < n && toupper((unsigned char)s[k]) == g_fit[i].name[k] && g_fit[i].name[k]; k++)
            ;
        if (k == n && !g_fit[i].name[k])
            return i;
    }
    return -1;
}

static int fit_of(const char *model, const void *skin)
{
    const char *e;
    int i, k;

    for (i = 0; i < 64; i++)
        if (skin && g_skin[i].skin == skin && (k = fit_named(g_skin[i].stem, strlen(g_skin[i].stem))) >= 0)
            return k;
    if (!model)
        return -1;
    e = strstr(model, "_STANDARD");
    return fit_named(model, e ? (size_t)(e - model) : strlen(model));
}

/* on a bone of the model's own skeleton, not one of the fighter's */
static int fit_hd(int f)
{
    return strncmp(g_fit[f].name, "HD_", 3) == 0;
}

/* ---- each fighter's palette, kept while he is ice (its sheet has none) */
static struct { const void *who; const char *model; int n; } g_who[16];

static int *pal_of(const void *who, const char *model)
{
    static int next;
    int i;

    for (i = 0; i < 16; i++)
        if (g_who[i].who == who) {
            if (g_who[i].model != model)
                g_who[i].n = 0;
            g_who[i].model = model;
            return &g_who[i].n;
        }
    i = next++ % 16;
    g_who[i].who = who;
    g_who[i].model = model;
    g_who[i].n = 0;
    return &g_who[i].n;
}

int xmas_hat_wears(const void *who, const char *model, const void *skin, const void *tex, const void *ice)
{
    int *n;

    if (!xmas_hat_have() || fit_of(model, skin) < 0)
        return 0;
    n = pal_of(who, model);
    if (tex && tex != ice)
        *n = port_pal_of_texture(tex);
    return xmas_hat_for(*n);
}

/* ---- the picture in a colour: hue, saturation x, light x, intensity */
static unsigned sheet_of(const float c[4], int live)
{
    static struct { GLuint gl; float c[4]; unsigned used; } s[7];
    static unsigned clock;
    int i, k = 0;
    unsigned char *px;
    float rgb[3], sat, hp, x;

    clock++;
    if (live)
        k = 0;                          /* the studio's, made again as it moves */
    else {
        for (i = 1; i < 7; i++)
            if (s[i].gl && memcmp(s[i].c, c, sizeof s[i].c) == 0) {
                s[i].used = clock;
                return s[i].gl;
            }
        for (k = 1, i = 2; i < 7; i++)
            if (s[i].used < s[k].used)
                k = i;
    }
    if (s[k].gl && memcmp(s[k].c, c, sizeof s[k].c) == 0)
        return s[k].gl;
    px = malloc((size_t)H.w * H.h * 4);
    if (!px)
        return s[k].gl;
    if (!s[k].gl)
        glGenTextures(1, &s[k].gl);
    memcpy(s[k].c, c, sizeof s[k].c);
    s[k].used = clock;
    sat = 0.91f * c[1];
    sat = sat < 0.0f ? 0.0f : sat > 1.0f ? 1.0f : sat;
    hp = fmodf(c[0] / 60.0f + 6.0f, 6.0f);
    x = 1.0f - fabsf(fmodf(hp, 2.0f) - 1.0f);
    rgb[0] = hp < 1 || hp >= 5 ? 1.0f : hp < 2 || hp >= 4 ? x : 0.0f;
    rgb[1] = hp >= 1 && hp < 3 ? 1.0f : hp < 4 ? x : 0.0f;
    rgb[2] = hp >= 3 && hp < 5 ? 1.0f : hp >= 2 ? x : 0.0f;
    for (i = 0; i < H.w * H.h; i++) {
        const unsigned char *a = H.pic + i * 4;
        float m = a[3] / 255.0f, v = (a[0] + a[1] + a[2]) / 3.0f * 1.75f * c[2] * (1.0f + 0.6f * c[3]);
        int j;
        for (j = 0; j < 3; j++) {
            float o = v * (1.0f - sat + sat * rgb[j]);
            o = a[j] * (1.0f - m) + (o > 255.0f ? 255.0f : o) * m;
            px[i * 4 + j] = (unsigned char)(o + 0.5f);
        }
        px[i * 4 + 3] = 255;
    }
    port_image_to_gl(s[k].gl, px, H.w, H.h);
    free(px);
    return s[k].gl;
}

/* a sheet as the fighters' (mkx_light.c): flat, all one cloth, nothing darker */
static unsigned flat_sheet(void)
{
    static GLuint gl;

    if (!gl) {
        unsigned char px[4 * 4 * 4];
        int i;

        for (i = 0; i < 16; i++) {
            px[i * 4] = px[i * 4 + 1] = 128;
            px[i * 4 + 2] = 0;
            px[i * 4 + 3] = 255;
        }
        glGenTextures(1, &gl);
        port_image_to_gl(gl, px, 4, 4);
    }
    return gl;
}

/* skin: a fighter whose light the hat takes too, or NULL */
static void hat_draw(int n, const float m[12], const float fade[3], float alpha, const void *skin)
{
    /* wool: rough, hardly shines, some light goes through it */
    static const float wool[9] = { 0.8f, 0.8f, 0.12f, 0.12f, 0.0f, 0.0f, 0.35f, 0.35f, 0.0f };
    static float pos[HV][3], nrm[HV][3];
    int lit;
    static unsigned char col[HV][4];
    int i, j;
    float c[CP_N], hc[4] = { 0.0f, 1.0f, 1.0f, 0.0f };
    unsigned gl;

    if (rb_nodraw())
        return;
    if (n >= CP_LIVE && cp_colour(n, c) && c[CP_HAT + 0] != 2.0f)
        memcpy(hc, &c[CP_HAT - 4], sizeof hc);
    gl = sheet_of(hc, n == CP_LIVE);
    lit = skin && port_mkx_lights(skin);

    for (i = 0; i < H.n; i++) {
        const float *p = H.pos[i], *q = H.nrm[i];
        float nn[3], l;
        for (j = 0; j < 3; j++) {
            pos[i][j] = p[0] * m[j] + p[1] * m[3 + j] + p[2] * m[6 + j] + m[9 + j];
            nn[j] = q[0] * m[j] + q[1] * m[3 + j] + q[2] * m[6 + j];
        }
        norm3(nn);
        memcpy(nrm[i], nn, sizeof nn);
        l = (0.80f + 0.20f * nn[1]) * 1.25f;    /* a little darker under than over */
        if (lit)
            l = g_shade[i];
        for (j = 0; j < 3; j++) {
            float v = 255.0f * l * fade[j];
            col[i][j] = (unsigned char)(v < 0.0f ? 0.0f : v > 255.0f ? 255.0f : v);
        }
        col[i][3] = (unsigned char)(alpha <= 0.0f ? 0.0f : alpha >= 1.0f ? 255.0f : alpha * 255.0f);
    }

    glPushMatrix();
    glEnable(GL_DEPTH_TEST);
    glShadeModel(0x1d01);               /* GL_SMOOTH */
    glClientActiveTexture(GL_TEXTURE0);
    glActiveTexture(GL_TEXTURE0);
    glDisableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glVertexPointer(3, GL_FLOAT, 0, pos);
    glTexCoordPointer(2, GL_FLOAT, 0, H.uv);
    glColorPointer(4, GL_UNSIGNED_BYTE, 0, col);
    glBindTexture(GL_TEXTURE_2D, gl);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, (float)GL_MODULATE);
    glEnable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);            /* the brim's inside shows */
    if (lit) {
        glEnableClientState(GL_NORMAL_ARRAY);
        glNormalPointer(GL_FLOAT, 0, nrm);
        port_mkx_thing(flat_sheet(), wool);
        glBindTexture(GL_TEXTURE_2D, gl);
    }
    glDrawArrays(GL_TRIANGLES, 0, H.n);
    if (lit) {
        port_mkx_thing(0, NULL);
        glDisableClientState(GL_NORMAL_ARRAY);
    }
    glDisableClientState(GL_COLOR_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
    glBindTexture(GL_TEXTURE_2D, 0);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, (float)GL_REPLACE);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glPopMatrix();
}

/* o = a then b (3x3 and a translation, row vectors) */
static void then12(const float *a, const float *b, float *o)
{
    int i, j;

    for (i = 0; i < 4; i++)
        for (j = 0; j < 3; j++)
            o[i * 3 + j] = a[i * 3] * b[j] + a[i * 3 + 1] * b[3 + j] + a[i * 3 + 2] * b[6 + j]
                         + (i == 3 ? b[9 + j] : 0.0f);
}

/* Sindel's hair is a mane swept up and back: no hat goes over it */
const float *xmas_hat_tucks(const void *skin)
{
    int i, f;

    for (i = 0; skin && i < 64; i++)
        if (g_skin[i].skin == skin && strcmp(g_skin[i].stem, "HD_SINDEL") == 0
            && port_hdrig_tick - g_skin[i].on < 30 && (f = fit_named("HD_SINDEL", 9)) >= 0)
            return g_fit[f].m;
    return NULL;
}

int xmas_hat_on(const void *skin)
{
    int i;

    for (i = 0; skin && i < 64; i++)
        if (g_skin[i].skin == skin)
            return port_hdrig_tick - g_skin[i].on < 30;
    return 0;
}

void xmas_hat_draw(const void *who, const char *model, const void *skin,
                   const float *bones, const float fade[3], float alpha)
{
    int f = fit_of(model, skin), i;
    float m[12], head[12];

    if (f < 0)
        return;
    if (fit_hd(f)) {
        if (!port_hdrig_bone(skin, g_fit[f].bone, head))
            return;
        bones = head;
        for (i = 0; i < 64; i++)
            if (g_skin[i].skin == skin)
                g_skin[i].on = port_hdrig_tick;
    } else
        bones += g_fit[f].bone * 12;
    then12(g_fit[f].m, bones, m);
    hat_draw(*pal_of(who, model), m, fade, alpha, fit_hd(f) ? skin : NULL);
}

/* ---- Kung Lao's: taken off, held, thrown, spinning */
int port_scene_hat_seat(void *scene, float m[16], int *bone);   /* RenderScene.c */

static struct { const void *who, *tex, *skin; int n; float m[12], fade[3]; } g_prop[4];
static int g_prop_at;

/* the hat in his own hat's mesh: worn on the bone, seen from the mesh that
 * is worn on the same bone, its middle on the mesh's (it spins on it) */
static int prop_seat(int f, void *scene, float o[12])
{
    /* the middle of his hat's meshes (hat_head: -228.7,-32,176.2 ..
     * -170.6,26.2,205.1), every one of them the same hat */
    static const float mid[3] = { -199.65f, -2.9f, 190.65f };
    float k[16], inv[12], lo[3], hi[3], d;
    int bone, i, j;

    if (!port_scene_hat_seat(scene, k, &bone) || bone != g_fit[f].bone)
        return 0;
    /* the key's inverse: it is a turn and a move (its scale is 1) */
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            inv[i * 3 + j] = k[j * 4 + i];
    for (j = 0; j < 3; j++)
        inv[9 + j] = -(k[12] * inv[j] + k[13] * inv[3 + j] + k[14] * inv[6 + j]);
    then12(g_fit[f].m, inv, o);
    for (j = 0; j < 3; j++) {
        lo[j] = 1e9f;
        hi[j] = -1e9f;
        for (i = 0; i < H.n; i++) {
            d = H.pos[i][0] * o[j] + H.pos[i][1] * o[3 + j] + H.pos[i][2] * o[6 + j];
            if (d < lo[j]) lo[j] = d;
            if (d > hi[j]) hi[j] = d;
        }
        o[9 + j] = mid[j] - (lo[j] + hi[j]) * 0.5f;
    }
    return 1;
}

void xmas_hat_prop_for(const void *who, const char *model, const void *skin, const void *tex,
                       void *scene, const float fade[3])
{
    int f = fit_of(model, skin), i;

    int hd = f >= 0 && fit_hd(f);

    if (hd)                             /* in his hand it is the game's bones */
        f = fit_of(model, NULL);
    for (i = 0; i < 4 && g_prop[i].who != who; i++)
        ;
    if (i == 4) {
        static int next;
        i = next++ % 4;
        g_prop[i].who = NULL;
    }
    g_prop_at = i;
    g_prop[i].tex = NULL;
    if (f < 0 || !prop_seat(f, scene, g_prop[i].m)) {
        g_prop[i].who = NULL;
        g_prop_at = -1;
        return;
    }
    g_prop[i].who = who;
    g_prop[i].tex = tex;
    g_prop[i].skin = hd ? skin : NULL;
    g_prop[i].n = *pal_of(who, model);
    memcpy(g_prop[i].fade, fade, sizeof g_prop[i].fade);
}

/* he took it off by the studio, or the slot is another fighter's now */
void xmas_hat_prop_none(const void *who)
{
    int i;

    for (i = 0; i < 4; i++)
        if (g_prop[i].who == who) {
            g_prop[i].who = NULL;
            g_prop[i].tex = NULL;
        }
}

int xmas_hat_prop_of(const void *tex)
{
    int i;

    for (i = 0; tex && i < 4; i++)
        if (g_prop[i].tex == tex) {
            g_prop_at = i;
            return 1;
        }
    return 0;
}

void xmas_hat_prop(float alpha)
{
    if (g_prop_at < 0)
        return;
    hat_draw(g_prop[g_prop_at].n, g_prop[g_prop_at].m, g_prop[g_prop_at].fade, alpha, g_prop[g_prop_at].skin);
    glEnable(GL_CULL_FACE);             /* as the scene has it */
}
