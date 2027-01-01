/* SPDX-License-Identifier: GPL-2.0-or-later
 *
 * skin_mats.c -- a modded skin's own textures, one per part. Port, not in
 * the binary.
 *
 * The game draws a skin block with one texture (the outfit's diffuse; the
 * second block with its own). A model brought in through REPLACE MODEL
 * (launcher ui/src/lib/mods/modelin.js) can have several materials, each
 * with its own picture, UVs that run past 0..1 (tiling) and transparency.
 * Instead of packing them onto one sheet, the launcher writes the skin's
 * triangles grouped by material and, beside it, `<skin>.mats` -- text, one
 * part a line:
 *
 *      block first count alpha texture [texture2]
 *
 *   block     0 the body, 1 the second skin
 *   first     the part's first triangle in the block, count how many
 *   alpha     1: the picture has transparency (drawn after the rest,
 *             alpha-tested and blended)
 *   texture   the part's picture, or `-` for the block's own texture (the
 *             outfit chosen)
 *   texture2  optional: the part's picture in COLOR 2. Without it, COLOR 2
 *             takes <texture>2 when there is one (A.png -> A2.png), else
 *             the part's own -- so each colour can have its own set of
 *             sheets, one a part.
 *
 * The record LoadAnimatedCharacter bakes keeps the skin's triangle order
 * (RenderIndexes, three indices a face), so a part is a run of indices.
 * Frozen, each part has its iced copy (`<texture>_ICE`, the launcher writes
 * it); babality and the shadow draw the whole block with the texture the
 * game passes, as before. A file whose parts all use the block's own
 * texture, opaque, is no parts at all.
 *
 * SMOOTH MODELS leaves a mod's model as it is made (REPLACE MODEL's are
 * already dense) unless its .mats has a line
 *
 *      smooth
 *
 * -- a low-poly model meant to be smoothed (the Noob Saibot skins,
 * tools/mods/obj_rigid_skin.py). Its parts then stay parts on the smoothed
 * mesh: the subdivision keeps the input's face order and gives every face
 * the same number of triangles, so a part's run of triangles is a run of
 * subdivided ones (umk_subsurf_out_range), drawn with the part's texture
 * (port_skin_mats_draw_runs). */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mods.h"
#include "platform/gl.h"
#include "../decomp/lime/lime.h"
#include "skin_mats.h"
#include "rollback.h"
#include "palettes.h"
#include "hd_tints.h"
#include "hd_rig.h"
#include "mkx_light.h"
#include "xmas_hat.h"
#ifdef UMK3_REAL_GL
#include "render/rgl.h"
#endif

TEXTURE *port_pal_texture(TEXTURE *t, int n);   /* draw_gl.c */

#ifndef GL_REPEAT
#define GL_REPEAT 0x2901
#endif
#ifndef GL_TEXTURE_WRAP_S
#define GL_TEXTURE_WRAP_S 0x2802
#define GL_TEXTURE_WRAP_T 0x2803
#endif

typedef struct {
    long first, count;
    int alpha;
    int cap;                /* his own cap: not drawn under the Christmas hat */
    char name[96];          /* "" the block's own texture */
    char name2[96];         /* COLOR 2's; "" <name>2, else name */
    TEXTURE *tex[2][2];     /* [colour][plain, iced]: loaded on the first draw */
    int tried[2][2];
} Part;

typedef struct {
    const void *skin;       /* the block's SKININFO */
    int n;
    Part *p;
} Mats;

#define MATS_MAX 64
static Mats g_mats[MATS_MAX];
static const Mats *g_use;
static int g_ice, g_col;
static int g_lit;                       /* ILUMINACION MKX (mkx_light.c) */
static int g_pal;                       /* the palette the fighter wears (3.. palettes.c), 0 none */

static Mats *find(const void *skin)
{
    int i;
    if (!skin)
        return NULL;
    for (i = 0; i < MATS_MAX; i++)
        if (g_mats[i].skin == skin)
            return &g_mats[i];
    return NULL;
}

static void drop(Mats *m)
{
    int i;
    for (i = 0; i < m->n; i++) {
        int c, k;
        for (c = 0; c < 2; c++)
            for (k = 0; k < 2; k++)
                if (m->p[i].tex[c][k]
                    && (c == 0 || m->p[i].tex[c][k] != m->p[i].tex[0][k]))
                    limeDeleteTexture(m->p[i].tex[c][k]);
    }
    free(m->p);
    if (g_use == m)
        g_use = NULL;
    memset(m, 0, sizeof *m);
}

static void add(const void *skin, const Part *pt)
{
    Mats *m = find(skin);
    int i;
    if (!m)
        for (i = 0; i < MATS_MAX && !m; i++)
            if (!g_mats[i].skin) {
                m = &g_mats[i];
                m->skin = skin;
            }
    if (!m)
        return;
    m->p = (Part *)realloc(m->p, sizeof(Part) * (size_t)(m->n + 1));
    m->p[m->n++] = *pt;
}

/* A skin a mod brings (REPLACE MODEL): SMOOTH MODELS and what it does to
 * the plain skin (the tuck under a hat) leave it alone. Such a model is
 * already dense; subdividing it again cost frames for nothing (Mary). */
#define CUSTOM_MAX 16
static const void *g_custom[CUSTOM_MAX];

static void custom_set(const void *skin, int on)
{
    int i;
    for (i = 0; i < CUSTOM_MAX; i++)
        if (g_custom[i] == (on ? NULL : skin)) {
            g_custom[i] = on ? skin : NULL;
            if (on)
                return;
        }
}

/* the mod's models whose .mats asks for SMOOTH MODELS ("smooth") */
static const void *g_smooth[CUSTOM_MAX];

static void smooth_set(const void *skin, int on)
{
    int i;
    if (!skin)
        return;
    for (i = 0; i < CUSTOM_MAX; i++)
        if (g_smooth[i] == (on ? NULL : skin)) {
            g_smooth[i] = on ? skin : NULL;
            if (on)
                return;
        }
}

int port_skin_mats_smooth(const void *skin)
{
    int i;
    if (!skin)
        return 0;
    for (i = 0; i < CUSTOM_MAX; i++)
        if (g_smooth[i] == skin)
            return 1;
    return 0;
}

int port_skin_custom(const void *skin)
{
    int i;
    if (!skin)
        return 0;
    for (i = 0; i < CUSTOM_MAX; i++)
        if (g_custom[i] == skin)
            return 1;
    return 0;
}

/* ---- what glows (HD MODELS; the launcher's lib/mods/hdglow.js): Kano's eye.
 * <skin>.glow beside the skin:
 *
 *     sheet <png> <r> <g> <b> <min> <max> <speed> [eyes|skin]
 *     tris <block> <triangle> ...      a spot of the sheet above
 *     boost <first> <last>             the frames it burns in
 *
 * Each spot is drawn again over the model, added to what is there, in its
 * colour between min and max as Mortal Kombat X beats it. An additive draw is
 * a light to DYNAMIC LIGHTS (render/rgl_ff.c), so each is one where it is;
 * `eyes` shine in their own shape and light only what is right by them, `whole`
 * (Ermac's) so too, and nothing of the eye under them is seen; and
 * `skin` (Ermac's hands, Sindel's veins) nothing. */
#define GLOWS 128
typedef struct {
    const void *skin;                   /* the block; NULL free */
    char     name[96];
    TEXTURE *tex;
    int      tried, eyes;
    float    col[3], min, max, speed;
    long     burn[2];                   /* first, last frame; none: 0, -1 */
    int      n;
    int     *tri;
} Glow;
static Glow g_glow[GLOWS];

static void glow_drop(const void *skin)
{
    int i;
    for (i = 0; skin && i < GLOWS; i++)
        if (g_glow[i].skin == skin) {
            if (g_glow[i].tex)
                limeDeleteTexture(g_glow[i].tex);
            free(g_glow[i].tri);
            memset(&g_glow[i], 0, sizeof g_glow[i]);
        }
}

static void glow_load(const void *skin, const char *filename)
{
    static char line[8192];
    char rel[160], path[1024], tex[96] = "";
    const void *blk[2];
    Glow sheet;
    FILE *f;
    int i, n = 0;

    snprintf(rel, sizeof rel, "%s.glow", filename);
    if (!mods_find(rel, path, sizeof path) || !(f = fopen(path, "r")))
        return;
    blk[0] = skin;
    blk[1] = *(void *const *)skin;
    memset(&sheet, 0, sizeof sheet);
    sheet.burn[1] = -1;
    while (fgets(line, sizeof line, f)) {
        long a, b;

        if (sscanf(line, "sheet %95s %f %f %f %f %f %f", tex, &sheet.col[0], &sheet.col[1], &sheet.col[2],
                   &sheet.min, &sheet.max, &sheet.speed) == 7) {
            sheet.eyes = strstr(line, " whole") ? 3 : strstr(line, " eyes") ? 1 : strstr(line, " skin") ? 2 : 0;
            snprintf(sheet.name, sizeof sheet.name, "%.*s%s",
                     (int)(mods_real_name(filename) - filename), filename, tex);
        } else if (strncmp(line, "tris ", 5) == 0 && sheet.name[0]) {
            char *p = line + 5, *e;
            long blki = strtol(p, &e, 10), v;
            int cap = 0;
            Glow *g = NULL;

            for (i = 0; i < GLOWS && !g; i++)
                if (!g_glow[i].skin)
                    g = &g_glow[i];
            if (!g || e == p || blki < 0 || blki > 1 || !blk[blki])
                continue;
            *g = sheet;
            for (p = e; v = strtol(p, &e, 10), e != p; p = e) {
                if (g->n == cap) {
                    int *t = (int *)realloc(g->tri, sizeof(int) * (size_t)(cap += 64));
                    if (!t)
                        break;
                    g->tri = t;
                }
                g->tri[g->n++] = (int)v;
            }
            if (g->n) {
                g->skin = blk[blki];
                n++;
            }
        } else if (sscanf(line, "boost %ld %ld", &a, &b) == 2)
            for (i = 0; i < GLOWS; i++)
                if (g_glow[i].skin && (g_glow[i].skin == blk[0] || g_glow[i].skin == blk[1])) {
                    g_glow[i].burn[0] = a;
                    g_glow[i].burn[1] = b;
                }
    }
    fclose(f);
    printf("skin_mats: %s, %d spots that glow\n", rel, n);
}

extern float rgl_emit_reach, rgl_emit_power;    /* render/rgl_ff.c */

static void glow_draw(const void *skin, const unsigned short *tris, long nfaces)
{
    static unsigned short idx[1200];
    int i, k, on = 0, spots = 0;
    float m[16], own[16];

    for (i = 0; i < GLOWS; i++)
        spots += g_glow[i].skin == skin;
    for (i = 0; i < GLOWS; i++) {
        Glow *g = &g_glow[i];
        float b;
        long frame;
        int n = 0, burns = 0;

        if (g->skin != skin)
            continue;
        if (!g->tried) {
            g->tried = 1;
            g->tex = limeLoadTexture(g->name, 0, 0);
        }
        if (!g->tex)
            continue;
        b = g->min + (g->max - g->min) * (0.5f + 0.5f * sinf(port_hdrig_tick / 60.0f * g->speed * 6.2831853f));
        frame = port_hdrig_frame(skin);
        if (frame >= g->burn[0] && frame <= g->burn[1])
            b = g->max * 2.0f, burns = 1;
        for (k = 0; k < g->n && n + 3 <= 1200; k++)
            if (g->tri[k] >= 0 && g->tri[k] < nfaces) {
                memcpy(idx + n, tris + (size_t)g->tri[k] * 3, 3 * sizeof *idx);
                n += 3;
            }
        if (!n)
            continue;
        if (!on) {
            on = 1;
            glDisableClientState(GL_COLOR_ARRAY);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            glDepthMask(GL_FALSE);
            /* a hair nearer the eye than the skin it lies on */
            glMatrixMode(GL_MODELVIEW);
            glPushMatrix();
            glGetFloatv(GL_MODELVIEW_MATRIX, m);
            for (k = 0; k < 16; k++)    /* the eyes': under a millimetre */
                own[k] = k % 4 != 3 ? m[k] * 0.9998f : m[k];
            for (k = 0; k < 16; k++)
                if (k % 4 != 3)
                    m[k] *= 0.997f;
            glLoadMatrixf(m);
        }
        glBindTexture(GL_TEXTURE_2D, g->tex->name);
        if (g->eyes) {
            /* its own strength e: the hue covers 1 - exp(-1.5 e) of what is
             * there -- 15 hides the eye, 0.35 only tints it -- and at its own
             * depth, so that the lids cut it to the eye's shape */
            float top = fmaxf(g->col[0], fmaxf(g->col[1], g->col[2])) * b, a = g->eyes == 3 ? 1 : 1 - expf(-1.5f * top);
            if (!(top > 0))
                continue;
            glPushMatrix();
            glLoadMatrixf(own);
            rgl_emit_power = 0.0f;
            glBlendFunc(GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);
            glColor4f(0, 0, 0, a);
            glDrawElements(GL_TRIANGLES, n, GL_UNSIGNED_SHORT, idx);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            /* and a little of it on the lids and the mask round them */
            rgl_emit_reach = 0.16f;
            rgl_emit_power = g->eyes != 2 ? 0.016f * top / (top + 2) : 0.0f;
            glColor4f(powf(g->col[0] * b / top, 1 / 2.2f), powf(g->col[1] * b / top, 1 / 2.2f), powf(g->col[2] * b / top, 1 / 2.2f), a);
            glDrawElements(GL_TRIANGLES, n, GL_UNSIGNED_SHORT, idx);
            glPopMatrix();
            continue;
        }
        glColor4f(powf(g->col[0] * b > 1 ? 1 : g->col[0] * b, 1 / 2.2f), powf(g->col[1] * b > 1 ? 1 : g->col[1] * b, 1 / 2.2f),
                  powf(g->col[2] * b > 1 ? 1 : g->col[2] * b, 1 / 2.2f), 1.0f);
        rgl_emit_reach = burns ? 1.6f : 0.8f;
        rgl_emit_power = burns ? 0.2f : spots > 2 ? 0.08f / (float)spots : 0.04f;
        glDrawElements(GL_TRIANGLES, n, GL_UNSIGNED_SHORT, idx);
    }
    rgl_emit_reach = 0.0f;
    rgl_emit_power = 1.0f;
    if (on) {
        glPopMatrix();
        limeDisableAlphaBlending();
        glDepthMask(GL_TRUE);
        glEnableClientState(GL_COLOR_ARRAY);
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    }
}

void port_skin_mats_loaded(const void *skin, const char *filename)
{
    char rel[160], path[1024], line[256];
    const void *blk[2];
    FILE *f;
    int b;

    if (!skin || !filename)
        return;
    if (mods_find(filename, path, sizeof path)) {
        custom_set(skin, 1);
        if (*(void *const *)skin)
            custom_set(*(void *const *)skin, 1);
        printf("skin_mats: %s is a mod's model: no SMOOTH MODELS on it\n",
               filename);
    }
    snprintf(rel, sizeof rel, "%s.mats", filename);
    if (!mods_find(rel, path, sizeof path) || !(f = fopen(path, "r")))
        return;
    blk[0] = skin;
    blk[1] = *(void *const *)skin;      /* SKININFO+0x00, the second block */
    glow_load(skin, filename);
    port_mkx_loaded(skin, filename);
    while (fgets(line, sizeof line, f)) {
        Part pt;
        char tex[96], tex2[96];
        int got;
        memset(&pt, 0, sizeof pt);
        tex2[0] = 0;
        if (strncmp(line, "smooth", 6) == 0
            && (line[6] == 0 || line[6] == ' ' || line[6] == '\r' || line[6] == '\n')) {
            smooth_set(blk[0], 1);
            smooth_set(blk[1], 1);
            printf("skin_mats: %s asks for SMOOTH MODELS\n", rel);
            continue;
        }
        if (sscanf(line, "cap %d %ld", &b, &pt.first) == 2) {   /* after the parts: which one is his cap */
            Mats *m = b >= 0 && b <= 1 ? find(blk[b]) : NULL;
            int i;
            for (i = 0; m && i < m->n; i++)
                if (m->p[i].first == pt.first)
                    m->p[i].cap = 1;
            continue;
        }
        if (line[0] == '#'
            || (got = sscanf(line, "%d %ld %ld %d %95s %95s", &b, &pt.first,
                             &pt.count, &pt.alpha, tex, tex2)) < 5
            || b < 0 || b > 1 || !blk[b] || pt.first < 0 || pt.count <= 0)
            continue;
        if (got == 6 && strcmp(tex2, "-") != 0)
            snprintf(pt.name2, sizeof pt.name2, "%.*s%s",
                     (int)(mods_real_name(filename) - filename), filename, tex2);
        /* an added skin's parts: its own sheets first, under its prefix
         * ("@S1@"), the game's where it has none (mods.c) */
        if (strcmp(tex, "-") != 0)
            snprintf(pt.name, sizeof pt.name, "%.*s%s",
                     (int)(mods_real_name(filename) - filename), filename, tex);
        add(blk[b], &pt);
    }
    fclose(f);
    for (b = 0; b < 2; b++) {
        Mats *m = find(blk[b]);
        int i, own = 0;
        if (!m)
            continue;
        for (i = 0; i < m->n; i++)
            own |= m->p[i].name[0] || m->p[i].alpha;
        printf("skin_mats: %s block %d, %d parts%s\n", rel, b, m->n,
               own ? "" : " (all the block's own texture: none)");
        if (!own)
            drop(m);
    }
}

void port_skin_mats_forget(const void *skin)
{
    Mats *m;
    if (!skin)
        return;
    port_mkx_forget(skin);
    glow_drop(skin);
    glow_drop(*(void *const *)skin);
    custom_set(skin, 0);
    smooth_set(skin, 0);
    if (*(void *const *)skin) {
        custom_set(*(void *const *)skin, 0);
        smooth_set(*(void *const *)skin, 0);
    }
    if ((m = find(skin)) != NULL)
        drop(m);
    if ((m = find(*(void *const *)skin)) != NULL)
        drop(m);
}

int port_skin_mats_has(const void *skin)
{
    return find(skin) != NULL;
}

void port_skin_mats_use(const void *skin, int ice, const void *tex)
{
    /* the colour: the sheet the fighter is drawn with, COLOR 2's by its
     * name (draw_gl.c keeps "res/Textures/<file>" in the TEXTURE) */
    const char *nm = tex ? (const char *)((const TEXTURE *)tex)->_pad00 : "";
    g_use = find(skin);
    g_ice = ice != 0;
    g_col = strstr(nm, "_DIFFUSE2") || strstr(nm, "_DIFFUSE_LITE2")
            || strstr(nm, "_DIFFUSE_LOW2");
    /* a palette on the sheet (its "@P<n>@" mark): each part's own sheet
     * recoloured the same way (Mary: Noob's skins, their own textures) */
    {
        const char *m = strstr(nm, "@P"), *rest;
        g_pal = m ? pal_strip(m, &rest) : 0;
    }
}

/* "A.png" -> "A_ICE.png" */
static void iced(const char *name, char *out, size_t n)
{
    const char *dot = strrchr(name, '.');
    int stem = dot ? (int)(dot - name) : (int)strlen(name);
    snprintf(out, n, "%.*s_ICE%s", stem, name, dot ? dot : "");
}

/* a run of triangles of `tris` (unsigned short or int indices, `type`) */
static void part(const Part *pt, const void *tris, unsigned type, long first,
                 long count, long nfaces, unsigned tex_name)
{
    if (first >= nfaces)
        return;
    if (first + count > nfaces)
        count = nfaces - first;
    if (g_lit && port_mkx_part(first, g_pal ? g_pal : g_col ? 2 : 0))
        ;
    else if (pt->tex[g_col][g_ice]) {
        TEXTURE *t = pt->tex[g_col][g_ice];
        if (!g_ice && (g_col || g_pal) && port_hd_tinted(pt->name)) {   /* HD MODELS: its own colours */
            if (pt->tex[0][0])
                t = port_pal_texture(pt->tex[0][0], g_pal ? g_pal : 2);
        } else if (g_pal >= 9 && !g_ice)       /* the custom palettes only (custom_palettes.h CP_LIVE..) */
            t = port_pal_texture(t, g_pal);
        glBindTexture(GL_TEXTURE_2D, t->name);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    } else
        glBindTexture(GL_TEXTURE_2D, tex_name);
    glDrawElements(GL_TRIANGLES, (int)(count * 3), type,
                   (const char *)tris
                       + (size_t)first * 3 * (type == GL_UNSIGNED_INT ? 4 : 2));
}

/* each part's textures, loaded on its first draw in that colour and look */
static void load_parts(Mats *m)
{
    int i;
    for (i = 0; i < m->n; i++) {
        Part *pt = &m->p[i];
        if (pt->name[0] && !pt->tried[0][g_ice]) {
            char nm[112];
            pt->tried[0][g_ice] = 1;
            if (g_ice)
                iced(pt->name, nm, sizeof nm);
            else
                snprintf(nm, sizeof nm, "%s", pt->name);
            pt->tex[0][g_ice] = limeLoadTexture(nm, 0, 0);
            if (!pt->tex[0][g_ice])
                printf("skin_mats: %s not found\n", nm);
        }
        /* COLOR 2: its own sheet (texture2, else <texture>2), else the
         * part's */
        if (g_col && pt->name[0] && !pt->tried[1][g_ice]) {
            char two[112], nm[120];
            const char *dot = strrchr(pt->name, '.');
            pt->tried[1][g_ice] = 1;
            if (pt->name2[0])
                snprintf(two, sizeof two, "%s", pt->name2);
            else
                snprintf(two, sizeof two, "%.*s2%s",
                         dot ? (int)(dot - pt->name) : (int)strlen(pt->name),
                         pt->name, dot ? dot : "");
            if (g_ice)
                iced(two, nm, sizeof nm);
            else
                snprintf(nm, sizeof nm, "%s", two);
            pt->tex[1][g_ice] = limeLoadTexture(nm, 0, 0);
            if (!pt->tex[1][g_ice]) {
                if (pt->name2[0])
                    printf("skin_mats: %s not found\n", nm);
                pt->tex[1][g_ice] = pt->tex[0][g_ice];
            }
        }
    }
}

/* Hair is cards with strands painted on them, see-through between (Mortal
 * Kombat X's HairTranslucent). What is nearly solid is drawn first and hides
 * what is behind; the rest is blended over it and hides nothing, or one card's
 * faint edge cut the ones under it and the ends came out as a block. */
#define HAIR_SOLID 0.75f

int port_skin_mats_draw_runs(const void *tris, unsigned type, umk3_long nfaces,
                             unsigned tex_name, port_mats_map map, void *ctx)
{
    Mats *m = (Mats *)g_use;
    int i, pass, any = 0;

    if (!m || !m->n)
        return 0;
    load_parts(m);
    g_lit = !g_ice && !map && type == GL_UNSIGNED_SHORT
            && port_mkx_begin(m->skin, (const unsigned short *)tris, (long)nfaces);
    /* the opaque parts, then the ones that see through */
    for (pass = 0; pass < 3; pass++) {
        if (pass == 1) {
            if (!any)
                break;
            glEnable(GL_ALPHA_TEST);
            glAlphaFunc(GL_GREATER, HAIR_SOLID);
            limeEnableAlphaBlending_Basic();
            rgl_strands = 1;
        } else if (pass == 2) {         /* the strands' soft edges: they hide nothing behind them */
            glAlphaFunc(GL_LEQUAL, HAIR_SOLID);
            glDepthMask(GL_FALSE);
        }
        for (i = 0; i < m->n; i++) {
            const Part *pt = &m->p[i];
            long first = pt->first, count = pt->count;
            if (pt->alpha != (pass > 0)) {
                any |= pt->alpha;
                continue;
            }
            if (pt->cap && xmas_hat_on(m->skin))
                continue;
            if (map && !map(ctx, first, count, &first, &count))
                continue;
            part(pt, tris, type, first, count, (long)nfaces, tex_name);
        }
    }
    if (any) {
        rgl_strands = 0;
        glDepthMask(GL_TRUE);
        limeDisableAlphaBlending();
        glDisable(GL_ALPHA_TEST);
    }
    if (g_lit)
        port_mkx_end();
    g_lit = 0;
    if (!g_ice && !map && type == GL_UNSIGNED_SHORT)
        glow_draw(m->skin, (const unsigned short *)tris, (long)nfaces);
    glBindTexture(GL_TEXTURE_2D, tex_name);
    return 1;
}

int port_skin_mats_draw(const unsigned short *indices, umk3_long nfaces,
                        unsigned tex_name)
{
    return port_skin_mats_draw_runs(indices, GL_UNSIGNED_SHORT, nfaces, tex_name,
                                    NULL, NULL);
}


/* ------------------------------------------------- the proportion trick
 *
 * A model brought in with KEEP PROPORTIONS (launcher modelin.js) has, beside
 * its skin, `<skin>.bones` -- text:
 *
 *      rooty <scale>           the animations' root height times this
 *      <bone> <x> <y> <z>      that bone's offset from its parent
 *
 * The offsets are the .bones file's own words (BONE x, y, z), which the
 * animations turn but never change: with the model's in their place the
 * game's moves play on its lengths. Read when the fighter's bones are
 * (LoadAnimatedCharacter), the scale given to the palette's root
 * (CreateMatrixPaletteForGeneratingMesh) and forgotten with the bones.
 * Not in an online fight: the lengths move the fighter, and the other
 * machine, without the mod, ran another fight (78 desyncs a fight, Mary's
 * log of 2026-10-30; none without it). The model itself still shows. A
 * fighter loaded before (the menu's) gets the game's lengths back when the
 * fight starts (port_skin_bones_online, from mods_online) -- the game's
 * offsets are kept for that. */
#define BONES_MAX 8
static struct { const void *bones; float rooty; float *game; int n; } g_rooty[BONES_MAX];

void port_skin_bones_loaded(void *bones, const char *skinfile)
{
    char rel[160], path[1024], line[160];
    BONESINFO *info = (BONESINFO *)bones;
    FILE *f;
    int n = 0, i, b, slot = -1;
    float rooty = 1.0f, *game = NULL;

    if (!info || !skinfile)
        return;
    snprintf(rel, sizeof rel, "%s.bones", skinfile);
    if (!mods_find(rel, path, sizeof path))
        return;
    if (rb_active()) {
        printf("skin_mats: %s left out, an online fight\n", rel);
        return;
    }
    if (!(f = fopen(path, "r")))
        return;
    for (i = 0; i < BONES_MAX && g_rooty[i].bones; i++)
        ;
    if (i < BONES_MAX && (game = malloc(sizeof(float) * 3 * (size_t)info->numBones)) != NULL) {
        for (b = 0; b < info->numBones; b++) {
            game[b * 3] = info->bones[b].x;
            game[b * 3 + 1] = info->bones[b].y;
            game[b * 3 + 2] = info->bones[b].z;
        }
        g_rooty[i].bones = bones;
        g_rooty[i].game = game;
        g_rooty[i].n = (int)info->numBones;
        slot = i;
    }
    while (fgets(line, sizeof line, f)) {
        float x, y, z;
        if (line[0] == '#')
            continue;
        if (sscanf(line, "rooty %f", &x) == 1) {
            if (x > 0.1f && x < 10.0f)
                rooty = x;
        } else if (sscanf(line, "%d %f %f %f", &b, &x, &y, &z) == 4
                   && b >= 0 && b < info->numBones) {
            info->bones[b].x = x;
            info->bones[b].y = y;
            info->bones[b].z = z;
            n++;
        }
    }
    fclose(f);
    if (slot >= 0)
        g_rooty[slot].rooty = rooty;
    printf("skin_mats: %s, %d bone offsets, root height x%.3f\n", rel, n,
           (double)rooty);
}

float port_skin_root_y(const void *bones)
{
    int i;
    for (i = 0; i < BONES_MAX; i++)
        if (g_rooty[i].bones == bones)
            return g_rooty[i].rooty;
    return 1.0f;
}

void port_skin_bones_forget(const void *bones)
{
    int i;
    for (i = 0; i < BONES_MAX; i++)
        if (g_rooty[i].bones == bones) {
            free(g_rooty[i].game);
            g_rooty[i].game = NULL;
            g_rooty[i].bones = NULL;
        }
}

/* An online fight starts: every fighter loaded with a model's lengths gets
 * the game's back, and the root its height. A later load reads them again. */
void port_skin_bones_online(void)
{
    int i, b, n = 0;
    for (i = 0; i < BONES_MAX; i++) {
        BONESINFO *info = (BONESINFO *)g_rooty[i].bones;
        if (!info)
            continue;
        for (b = 0; b < g_rooty[i].n && b < info->numBones; b++) {
            info->bones[b].x = g_rooty[i].game[b * 3];
            info->bones[b].y = g_rooty[i].game[b * 3 + 1];
            info->bones[b].z = g_rooty[i].game[b * 3 + 2];
        }
        free(g_rooty[i].game);
        g_rooty[i].game = NULL;
        g_rooty[i].bones = NULL;
        n++;
    }
    if (n)
        printf("skin_mats: online, the game's bone lengths back on %d fighters\n", n);
}
