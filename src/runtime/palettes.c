/* palettes.c -- colours 3 to 6 from a fighter's own sheets. Port, not in the
 * binary. See palettes.h.
 *
 * aditional textures/palettes.ini, one section a fighter by its sheets'
 * name (PlayerDefs texBase):
 *
 *     [KUNGLAO]
 *     base = 2            the sheet the colours start from: 1 or 2
 *     hue = 196           the clothes' hue in it, in degrees
 *     pick = 26           how far from that hue a pixel still changes
 *     sat_min = 0.30      below this saturation a pixel stays (skin, greys)
 *     3 = 118 1.00 1.30   colour 3: its hue, saturation x, value x
 *     6 = -1 0.00 1.05    -1 keeps the hue (a grey has none)
 *
 * Clothes with no colour (Human Smoke's grey) cannot be turned: `grey =
 * 0.15` picks the pixels less saturated than that instead, and each
 * colour's saturation is then the one they get (a tint), not a factor.
 *
 * A pixel's hue moves by (new hue - hue), as a turn of the hue wheel does
 * in a paint program's Hue / Saturation / Value, so the cloth's shading and
 * its small changes of hue stay; the pixels at the edge of the picked hues
 * and saturations change less, so there is no hard line around them. */
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "palettes.h"
#include "custom_palettes.h"
#include "hd_tints.h"

const char *lime_platform_asset_root(void);
int port_tex_exists(const char *stem);  /* draw_gl.c: a sheet by that name */

#define PAL_BOXES 96

typedef struct {
    char  name[32];
    int   base;
    float hue, pick, sat_min;
    float grey;                         /* >0: the greys are what changes */
    int   has[PAL_MAX + 1];
    float col[PAL_MAX + 1][3];          /* hue (-1 keep), sat x, value x */
    /* the player's palettes only (custom_palettes.h): a second part --
     * Kabal's jacket, the ninjas' hair -- by its hue (hue2/pick2/sat_min2)
     * or, a dark or grey one, by its greyness (grey2), only where the sheet
     * has it (rect2) and no lighter than vmax2; and boxes never touched
     * (keep: lips, eyes). name1/name2 the studio's words, "ES|EN" */
    float hue2, pick2, sat_min2, grey2, vmax2;
    float rect2[4];
    int   nkeep, nkeep2;
    float keep[8][4], keep2[8][4];
    float spread;
    float flat, flat_s;                 /* the cloth's saturation drawn to flat_s by flat (0..1) */                       /* how much of the cloth's own hue changes is kept (1) */
    float vmin2;                        /* the second part only brighter than this (white hair) */
    int   part;                         /* 2: the whole sheet is its fighter's second part (Sindel's hair) */
    int   ext2;                         /* the second part is on a sheet of its own */
    int   nsoft2;
    float soft2[4][5];                  /* centre u v, radii u v, feather: the second part fades out in it */      /* never touched; the second part not here (hair) */
    char  name1[40], name2[40];
    /* a third part (Mary 2026-12-19, WHITE HOOD: hood, shirt, trousers):
     * the dark or grey pixels (grey3) inside its boxes (box3); there it is
     * neither the second part. vmin: the first part only brighter than it
     * (WHITE HOOD's white) */
    float grey3, vmin;
    char  name3[40];
    /* a fourth (WHITE HOOD's shoes, Mary 2026-12-19): grey4 inside box4,
     * which then is none of the others */
    float grey4;
    char  name4[40];
    /* boxes on the sheet each part is kept to (box1, box2, box3): an added
     * skin's single sheet holds every piece, found from the rip's objects
     * (MK4, LIGHT BLACK: mask or skull, top, trousers). No box1 / box2: the
     * whole sheet, as before */
    int   nbox[4];
    float box[4][PAL_BOXES][5];         /* u0 v0 u1 v1, and the least light taken there (0 any) */
} PalDef;

#define PAL_DEFS 64
static PalDef g_def[PAL_DEFS];
static int    g_ndef, g_read;

static char *trim(char *s)
{
    char *e;

    while (*s == ' ' || *s == '\t')
        s++;
    e = s + strlen(s);
    while (e > s && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r' || e[-1] == '\n'))
        *--e = 0;
    return s;
}

static void read_file(const char *path)
{
    FILE *f = fopen(path, "r");
    char line[256];
    PalDef *d = NULL;

    if (!f)
        return;
    while (fgets(line, sizeof line, f)) {
        char *s = trim(line), *eq, *c;

        if ((c = strchr(s, ';')) != NULL || (c = strchr(s, '#')) != NULL)
            *c = 0;
        s = trim(s);
        if (!*s)
            continue;
        if (*s == '[') {
            char *z = strchr(s, ']');
            int i;

            if (!z)
                continue;
            *z = 0;
            d = NULL;
            for (i = 0; i < g_ndef; i++)        /* a later file adds to it */
                if (_stricmp(g_def[i].name, s + 1) == 0)
                    d = &g_def[i];
            if (!d && g_ndef < PAL_DEFS) {
                d = &g_def[g_ndef++];
                memset(d, 0, sizeof *d);
                snprintf(d->name, sizeof d->name, "%s", s + 1);
                for (i = 0; d->name[i]; i++)
                    d->name[i] = (char)toupper((unsigned char)d->name[i]);
                d->base = 2;
                d->hue = -1.0f;
                d->pick = 25.0f;
                d->sat_min = 0.3f;
                d->hue2 = -1.0f;
                d->pick2 = 20.0f;
                d->sat_min2 = 0.2f;
                d->rect2[2] = d->rect2[3] = 1.0f;
                d->spread = 1.0f;
            }
            continue;
        }
        if (!d || (eq = strchr(s, '=')) == NULL)
            continue;
        *eq = 0;
        c = trim(s);
        s = trim(eq + 1);
        if (_stricmp(c, "base") == 0)
            d->base = atoi(s) == 1 ? 1 : 2;
        else if (_stricmp(c, "hue") == 0)
            d->hue = (float)atof(s);
        else if (_stricmp(c, "pick") == 0)
            d->pick = (float)atof(s);
        else if (_stricmp(c, "sat_min") == 0)
            d->sat_min = (float)atof(s);
        else if (_stricmp(c, "grey") == 0)
            d->grey = (float)atof(s);
        else if (_stricmp(c, "hue2") == 0)
            d->hue2 = (float)atof(s);
        else if (_stricmp(c, "pick2") == 0)
            d->pick2 = (float)atof(s);
        else if (_stricmp(c, "sat_min2") == 0)
            d->sat_min2 = (float)atof(s);
        else if (_stricmp(c, "grey2") == 0)
            d->grey2 = (float)atof(s);
        else if (_stricmp(c, "vmax2") == 0)
            d->vmax2 = (float)atof(s);
        else if (_stricmp(c, "rect2") == 0)
            sscanf(s, "%f %f %f %f", &d->rect2[0], &d->rect2[1], &d->rect2[2], &d->rect2[3]);
        else if (_stricmp(c, "keep") == 0 && d->nkeep < 8) {
            float *k = d->keep[d->nkeep];
            if (sscanf(s, "%f %f %f %f", &k[0], &k[1], &k[2], &k[3]) == 4)
                d->nkeep++;
        }
        else if (_stricmp(c, "flat") == 0)
            sscanf(s, "%f %f", &d->flat, &d->flat_s);
        else if (_stricmp(c, "spread") == 0)
            d->spread = (float)atof(s);
        else if (_stricmp(c, "vmin2") == 0)
            d->vmin2 = (float)atof(s);
        else if (_stricmp(c, "part") == 0)
            d->part = atoi(s);
        else if (_stricmp(c, "part2_sheet") == 0)
            d->ext2 = atoi(s);
        else if (_stricmp(c, "soft2") == 0 && d->nsoft2 < 4) {
            float *k = d->soft2[d->nsoft2];
            if (sscanf(s, "%f %f %f %f %f", &k[0], &k[1], &k[2], &k[3], &k[4]) == 5)
                d->nsoft2++;
        }
        else if (_stricmp(c, "keep2") == 0 && d->nkeep2 < 8) {
            float *k = d->keep2[d->nkeep2];
            if (sscanf(s, "%f %f %f %f", &k[0], &k[1], &k[2], &k[3]) == 4)
                d->nkeep2++;
        }
        else if (_stricmp(c, "name1") == 0)
            snprintf(d->name1, sizeof d->name1, "%s", s);
        else if (_stricmp(c, "name2") == 0)
            snprintf(d->name2, sizeof d->name2, "%s", s);
        else if (_stricmp(c, "name3") == 0)
            snprintf(d->name3, sizeof d->name3, "%s", s);
        else if (_stricmp(c, "grey3") == 0)
            d->grey3 = (float)atof(s);
        else if (_stricmp(c, "name4") == 0)
            snprintf(d->name4, sizeof d->name4, "%s", s);
        else if (_stricmp(c, "grey4") == 0)
            d->grey4 = (float)atof(s);
        else if (_stricmp(c, "vmin") == 0)
            d->vmin = (float)atof(s);
        else if (_strnicmp(c, "box", 3) == 0 && c[3] >= '1' && c[3] <= '4' && c[4] == 0) {
            int z = c[3] - '1';
            if (d->nbox[z] < PAL_BOXES) {
                float *k = d->box[z][d->nbox[z]];
                k[4] = 0.0f;            /* a fifth: the least light (MK4's mask, not his hood) */
                if (sscanf(s, "%f %f %f %f %f", &k[0], &k[1], &k[2], &k[3], &k[4]) >= 4)
                    d->nbox[z]++;
            }
        }
        else if (c[0] >= '3' && c[0] <= '0' + PAL_MAX && c[1] == 0) {
            int n = c[0] - '0';
            float h = -1, sx = 1, vx = 1;

            if (sscanf(s, "%f %f %f", &h, &sx, &vx) >= 1) {
                d->has[n] = 1;
                d->col[n][0] = h;
                d->col[n][1] = sx;
                d->col[n][2] = vx;
            }
        }
    }
    fclose(f);
}

static void load(void)
{
    char path[1200];
    const char *root;

    if (g_read)
        return;
    g_read = 1;
    root = lime_platform_asset_root();
    if (!root)
        return;
    snprintf(path, sizeof path, "%s/../aditional textures/palettes.ini", root);
#ifdef UMK3_GODOT
    {
        const char *godot_base(const char *, char *, size_t);
        FILE *f = fopen(path, "r");
        if (f)
            fclose(f);
        else                            /* the one built into the game */
            godot_base("textures/palettes.ini", path, sizeof path);
    }
#endif
    read_file(path);
    /* the player's own, beside umk3.ini: over the shipped one */
    snprintf(path, sizeof path, "%s/../palettes.ini", root);
    read_file(path);
    if (g_ndef)
        printf("palettes: %d fighters with colours past 2\n", g_ndef);
}

/* the section for a sheet or a fighter: the longest name `name` starts with */
static const PalDef *find(const char *name)
{
    const PalDef *best = NULL;
    size_t bl = 0;
    int i;

    load();
    if (!name)
        return NULL;
    {
        const char *b = name + strlen(name);
        while (b > name && b[-1] != '/' && b[-1] != '\\')
            b--;
        name = b;
    }
    while (name[0] == '@') {            /* past any virtual marks */
        const char *z = strchr(name + 1, '@');
        if (!z)
            break;
        name = z + 1;
    }
    for (i = 0; i < g_ndef; i++) {
        size_t l = strlen(g_def[i].name);
        if (l > bl && _strnicmp(name, g_def[i].name, l) == 0) {
            best = &g_def[i];
            bl = l;
        }
    }
    return best;
}

/* Mary: six colours a fighter once their pictures are there -- palettes.ini
 * makes them, and a fighter it does not name has as many as the files
 * <texBase>_DIFFUSE3.. the player put in (the CHARACTER VIEWER's COLOR
 * slots), in a mod or res/Textures. Looked for once a fighter. */
int pal_count(const char *texBase)
{
    static struct { char name[32]; int n; } memo[40];
    static int nmemo;
    const PalDef *d = find(texBase);
    int n = 2, i;

    if (!texBase)
        return 2;
    if (d && (d->hue >= 0.0f || d->grey > 0.0f))
        while (n < PAL_MAX && d->has[n + 1])
            n++;
    for (i = 0; i < nmemo; i++)
        if (_stricmp(memo[i].name, texBase) == 0)
            return memo[i].n > n ? memo[i].n : n;
    {
        int f = 2;
        char stem[64];

        while (f < PAL_MAX) {
            snprintf(stem, sizeof stem, "%s_DIFFUSE%d", texBase, f + 1);
            if (!port_tex_exists(stem))
                break;
            f++;
        }
        if (nmemo < 40) {
            snprintf(memo[nmemo].name, sizeof memo[nmemo].name, "%s", texBase);
            memo[nmemo++].n = f;
        }
        return f > n ? f : n;
    }
}

/* 1 when palettes.ini has a section of this very name */
int pal_known(const char *name)
{
    const PalDef *d = find(name);
    return d && name && _stricmp(d->name, name) == 0;
}

int pal_base(const char *texBase)
{
    const PalDef *d = find(texBase);
    return d ? d->base : 2;
}

int pal_strip(const char *name, const char **rest)
{
    int n = 0, i = 2;

    *rest = name;
    if (!name || name[0] != '@' || name[1] != 'P')
        return 0;
    /* "@P3@" .. "@P6@", and the player's own: "@P9@", "@P13@" (custom_palettes.h) */
    while (name[i] >= '0' && name[i] <= '9' && i < 8)
        n = n * 10 + (name[i++] - '0');
    if (i == 2 || name[i] != '@' || n < 2 || (n > PAL_MAX && n < CP_LIVE))
        return 0;
    *rest = name + i + 1;
    return n;
}

/* 1 when palettes.ini says which part of the fighter's sheet changes: the
 * player's own colours can be made for it */
int pal_recolourable(const char *texBase)
{
    const PalDef *d = find(texBase);
    return d && (d->hue >= 0.0f || d->grey > 0.0f);
}

void pal_prefix(int n, char *out, size_t size)
{
    snprintf(out, size, "@P%d@", n);
}

static void rgb_hsv(float r, float g, float b, float *h, float *s, float *v)
{
    float mx = r > g ? (r > b ? r : b) : (g > b ? g : b);
    float mn = r < g ? (r < b ? r : b) : (g < b ? g : b);
    float d = mx - mn;

    *v = mx;
    *s = mx > 0.0f ? d / mx : 0.0f;
    if (d <= 0.0f)
        *h = 0.0f;
    else if (mx == r)
        *h = 60.0f * fmodf((g - b) / d + 6.0f, 6.0f);
    else if (mx == g)
        *h = 60.0f * ((b - r) / d + 2.0f);
    else
        *h = 60.0f * ((r - g) / d + 4.0f);
}

static void hsv_rgb(float h, float s, float v, float *r, float *g, float *b)
{
    float c = v * s, hp = fmodf(h / 60.0f + 6.0f, 6.0f);
    float x = c * (1.0f - fabsf(fmodf(hp, 2.0f) - 1.0f)), m = v - c;
    float R = 0, G = 0, B = 0;

    if (hp < 1)      { R = c; G = x; }
    else if (hp < 2) { R = x; G = c; }
    else if (hp < 3) { G = c; B = x; }
    else if (hp < 4) { G = x; B = c; }
    else if (hp < 5) { R = x; B = c; }
    else             { R = c; B = x; }
    *r = R + m;
    *g = G + m;
    *b = B + m;
}

#define CP_GREY_SAT 0.55f               /* a grey cloth's tint, the player's hue */

static float smooth(float e0, float e1, float x)
{
    float t = (x - e0) / (e1 - e0);

    t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
    return t * t * (3.0f - 2.0f * t);
}

/* how much of a pixel the fighter's colours change, 0..1 */
static float cloth_weight(const PalDef *d, float H, float S, float V)
{
    /* a part kept to boxes (a skin's pieces) takes its darkest pixels too:
     * left out they were black holes in the colour (Mary 2026-12-19, MK4) */
    if (d->grey > 0.0f)
        return (1.0f - smooth(d->grey, d->grey * 1.6f, S))
             * (d->nbox[0] ? smooth(0.0f, 0.01f, V) : smooth(0.03f, 0.08f, V))
             * (d->vmin > 0.0f ? smooth(d->vmin - 0.08f, d->vmin, V) : 1.0f);
    return (1.0f - smooth(d->pick, d->pick + 10.0f, fabsf(fmodf(H - d->hue + 540.0f, 360.0f) - 180.0f)))
         * smooth(d->sat_min * 0.6f, d->sat_min, S);
}

/* the player's palettes: how much of pixel i (of a w-wide sheet, h high) is
 * the first part and the second; 0 in a keep box */
static int zone2_on(const PalDef *d)
{
    return d->hue2 >= 0.0f || d->grey2 > 0.0f || d->ext2;
}

/* pixel i in one of the boxes no colour touches */
static int in_keep(const PalDef *d, size_t i, int w, int h)
{
    float u = (float)(i % (size_t)w) / (float)w, v = (float)(i / (size_t)w) / (float)h;
    int k;

    for (k = 0; k < d->nkeep; k++)
        if (u >= d->keep[k][0] && u < d->keep[k][2] && v >= d->keep[k][1] && v < d->keep[k][3])
            return 1;
    return 0;
}

static int zone3_on(const PalDef *d)
{
    return d->grey3 > 0.0f && d->nbox[2] > 0;
}

static int zone4_on(const PalDef *d)
{
    return d->grey4 > 0.0f && d->nbox[3] > 0;
}

/* pixel (u, v) of light V in part z's boxes; 1 when the part has none */
static int in_boxes(const PalDef *d, int z, float u, float v, float V)
{
    int k;

    if (!d->nbox[z])
        return 1;
    for (k = 0; k < d->nbox[z]; k++)
        if (u >= d->box[z][k][0] && u < d->box[z][k][2] && v >= d->box[z][k][1] && v < d->box[z][k][3]
            && V >= d->box[z][k][4])
            return 1;
    return 0;
}

static void zone_weights12(const PalDef *d, size_t i, int w, int h, float H, float S, float V,
                           float *w1, float *w2)
{
    float u = (float)(i % (size_t)w) / (float)w, v = (float)(i / (size_t)w) / (float)h, fade = 1.0f;
    int k;

    *w1 = *w2 = 0.0f;
    if (in_keep(d, i, w, h))
        return;
    *w1 = d->part == 2 || !in_boxes(d, 0, u, v, V) ? 0.0f : cloth_weight(d, H, S, V);
    if (d->ext2)
        return;                         /* its second part: another sheet's */
    if (!zone2_on(d) || u < d->rect2[0] || u >= d->rect2[2] || v < d->rect2[1] || v >= d->rect2[3])
        return;
    for (k = 0; k < d->nkeep2; k++)
        if (u >= d->keep2[k][0] && u < d->keep2[k][2] && v >= d->keep2[k][1] && v < d->keep2[k][3])
            return;
    for (k = 0; k < d->nsoft2; k++) {   /* the face: nothing inside, a fade by its edge (Mary) */
        const float *e = d->soft2[k];
        float du = (u - e[0]) / e[2], dv = (v - e[1]) / e[3], r = sqrtf(du * du + dv * dv);
        if (r < 1.0f + e[4])
            fade *= smooth(1.0f, 1.0f + e[4], r);
    }
    if (fade <= 0.0f)
        return;
    if (d->grey2 > 0.0f)
        *w2 = (1.0f - smooth(d->grey2, d->grey2 * 1.6f, S)) * smooth(0.01f, 0.04f, V);
    else
        *w2 = (1.0f - smooth(d->pick2, d->pick2 + 10.0f, fabsf(fmodf(H - d->hue2 + 540.0f, 360.0f) - 180.0f)))
            * smooth(d->sat_min2 * 0.6f, d->sat_min2, S);
    if (d->vmax2 > 0.0f)
        *w2 *= 1.0f - smooth(d->vmax2, d->vmax2 + 0.06f, V);
    if (d->vmin2 > 0.0f)
        *w2 *= smooth(d->vmin2 - 0.08f, d->vmin2, V);
    *w2 *= (1.0f - *w1) * fade;
    if (!in_boxes(d, 1, u, v, V))
        *w2 = 0.0f;
}

/* the parts' weights: the third, inside its boxes, takes the place of the
 * second there; the fourth, inside its own, of the second and third */
static void zone_weights(const PalDef *d, size_t i, int w, int h, float H, float S, float V,
                         float *w1, float *w2, float *w3, float *w4)
{
    float u = (float)(i % (size_t)w) / (float)w, v = (float)(i / (size_t)w) / (float)h;

    zone_weights12(d, i, w, h, H, S, V, w1, w2);
    *w3 = *w4 = 0.0f;
    if (in_keep(d, i, w, h))
        return;
    if (zone4_on(d) && in_boxes(d, 3, u, v, V)) {
        *w4 = (1.0f - smooth(d->grey4, d->grey4 * 1.6f, S)) * smooth(0.0f, 0.01f, V) * (1.0f - *w1);
        *w2 = 0.0f;
        return;
    }
    if (!zone3_on(d) || !in_boxes(d, 2, u, v, V))
        return;
    *w3 = (1.0f - smooth(d->grey3, d->grey3 * 1.6f, S)) * smooth(0.0f, 0.01f, V) * (1.0f - *w1);
    *w2 = 0.0f;
}

/* a pixel recoloured by the player's colour own (custom_palettes.h: hue,
 * saturation x, light x; the second part's the same): the first part's hue
 * turned to own[0], the second's to own[3] (-1: left), a grey part tinted;
 * ADVANCED's saturation and light, each part's own, multiply it */
static void cp_pixel(const PalDef *d, const float *own, float H, float S, float V,
                     float w1, float w2, float w3, float w4, float *R, float *G, float *B, float *wt)
{
    float sx = own[1], vx = own[2], f = own[6];   /* each part its own (Mary) */

    *wt = 0.0f;
    if (w1 > 0.0f && d->grey > 0.0f && own[0] < 0.0f)
        w1 = 0.0f;                      /* a grey cloth with no hue chosen: as it is */
    if (w1 > 0.0f) {
        if (d->grey > 0.0f) {
            H = own[0];
            S = CP_GREY_SAT * sx;
            V = 0.18f + V * 0.9f;
        } else {
            /* spread < 1: the cloth's own shades of hue drawn together, so
             * a sheet painted in two cyans is not yellow and orange (Sindel's HD) */
            float dh = fmodf(H - d->hue + 540.0f, 360.0f) - 180.0f;
            H = fmodf(own[0] + dh * d->spread + 720.0f, 360.0f);
            if (d->flat > 0.0f)         /* patches of another saturation not shown as shapes (Sindel's chest) */
                S += (d->flat_s - S) * d->flat;
            S *= sx;
        }
        *wt = w1;
    } else if (w3 > 0.0f || w4 > 0.0f) {   /* the third or fourth part: a grey one, tinted */
        const float *o = own + (w4 > 0.0f ? 12 : 8);
        if (o[0] < 0.0f && o[1] == 1.0f && o[2] == 1.0f && o[3] <= 0.0f)
            return;
        sx = o[1];
        vx = o[2];
        f = o[3];
        if (o[0] < 0.0f)
            S = S * sx;
        else {
            H = o[0];
            S = CP_GREY_SAT * sx;
            V = 0.18f + V * 0.9f;
        }
        *wt = w4 > 0.0f ? w4 : w3;
    } else if (w2 > 0.0f && (own[3] >= 0.0f || own[4] != 1.0f || own[5] != 1.0f || own[7] > 0.0f)) {
        sx = own[4];
        vx = own[5];
        f = own[7];
        if (own[3] < 0.0f && d->grey2 <= 0.0f)
            ;                           /* the hue left, its light or saturation not */
        else if (own[3] < 0.0f)
            S = S * sx;                 /* a grey part, untinted: as it is */
        else if (d->grey2 > 0.0f) {     /* black or grey: tinted, lifted to show it */
            H = own[3];
            S = CP_GREY_SAT * sx;
            V = 0.18f + V * 0.9f;
        } else {
            H = fmodf(H + (own[3] - d->hue2) + 720.0f, 360.0f);
            S *= sx;
        }
        *wt = w2;
    } else
        return;
    if (f > 0.0f) {                     /* INTENSITY: the colour takes more, the shading kept */
        S += (1.0f - S) * f * 0.85f;
        V += (0.85f - V) * f * 0.55f * (V < 0.85f);
    }
    V *= vx;
    S = S > 1.0f ? 1.0f : S;
    V = V > 1.0f ? 1.0f : V;
    hsv_rgb(H, S, V, R, G, B);
}

/* The cloth's own colour on this sheet: its hue (palettes.ini's), and the
 * mean saturation and value of the pixels that change, by how much they do */
static void cloth_ref(const PalDef *d, const uint8_t *rgba, size_t count, float ref[3])
{
    double ws = 0.0, ss = 0.0, vs = 0.0;
    size_t i, step = count > 262144 ? 4 : 1;

    for (i = 0; i < count; i += step) {
        const uint8_t *p = rgba + i * 4;
        float H, S, V, wt;
        rgb_hsv(p[0] / 255.0f, p[1] / 255.0f, p[2] / 255.0f, &H, &S, &V);
        wt = cloth_weight(d, H, S, V);
        if (wt <= 0.0f || p[3] < 8)
            continue;
        ws += wt;
        ss += wt * S;
        vs += wt * V;
    }
    ref[0] = d->hue >= 0.0f ? d->hue : 0.0f;
    ref[1] = ws > 0.0 ? (float)(ss / ws) : 0.5f;
    ref[2] = ws > 0.0 ? (float)(vs / ws) : 0.5f;
    if (d->grey > 0.0f)
        ref[1] = 0.0f;
}

/* the second part's own colour, as cloth_ref the first's */
static void cloth_ref2(const PalDef *d, const uint8_t *rgba, int w, int h, float ref[3])
{
    double ws = 0.0, ss = 0.0, vs = 0.0;
    size_t i, count = (size_t)w * (size_t)h, step = count > 262144 ? 4 : 1;

    for (i = 0; i < count; i += step) {
        const uint8_t *p = rgba + i * 4;
        float H, S, V, w1, w2, w3, w4;
        rgb_hsv(p[0] / 255.0f, p[1] / 255.0f, p[2] / 255.0f, &H, &S, &V);
        zone_weights(d, i, w, h, H, S, V, &w1, &w2, &w3, &w4);
        if (w2 <= 0.0f || p[3] < 8)
            continue;
        ws += w2;
        ss += w2 * S;
        vs += w2 * V;
    }
    ref[0] = d->hue2 >= 0.0f ? d->hue2 : 0.0f;
    ref[1] = d->grey2 > 0.0f ? 0.0f : ws > 0.0 ? (float)(ss / ws) : 0.5f;
    ref[2] = ws > 0.0 ? (float)(vs / ws) : 0.5f;
}

/* the third part's own (a grey one: no hue, its mean light); z 4 the fourth's */
static void cloth_ref34(const PalDef *d, const uint8_t *rgba, int w, int h, float ref[3], int z)
{
    double ws = 0.0, vs = 0.0;
    size_t i, count = (size_t)w * (size_t)h, step = count > 262144 ? 4 : 1;

    for (i = 0; i < count; i += step) {
        const uint8_t *p = rgba + i * 4;
        float H, S, V, w1, w2, w3, w4;
        rgb_hsv(p[0] / 255.0f, p[1] / 255.0f, p[2] / 255.0f, &H, &S, &V);
        zone_weights(d, i, w, h, H, S, V, &w1, &w2, &w3, &w4);
        if (z == 4)
            w3 = w4;
        if (w3 <= 0.0f || p[3] < 8)
            continue;
        ws += w3;
        vs += w3 * V;
    }
    ref[0] = 0.0f;
    ref[1] = 0.0f;
    ref[2] = ws > 0.0 ? (float)(vs / ws) : 0.5f;
}

int pal_apply(const char *name, int n, uint8_t *rgba, int w, int h)
{
    const PalDef *d = find(name);
    float nh, sx, vx, feather = 10.0f;
    size_t i, count = (size_t)w * (size_t)h;
    float own[CP_N];

    if (port_hd_tints(name, n, rgba, w, h))      /* HD MODELS */
        return 1;
    if (!d || !rgba || (d->hue < 0.0f && d->grey <= 0.0f && d->part != 2))
        return 0;
    if (cp_colour(n, own)) {
        /* the player's colour (custom_palettes.h): the cloth's hue turned to
         * it and nothing else -- its saturation and light as the sheet has
         * them, so no sheet burns out or goes flat (Mary, after Sindel's
         * sheet: hue only). A grey cloth has no hue to turn: tinted */
        float ref[3];
        cloth_ref(d, rgba, count, ref);
        if (n == CP_LIVE && cp_is_live_sheet(name)) {  /* the studio's ORIGINAL */
            if (d->part != 2) {
                memcpy(cp_ref, ref, sizeof ref);
                cp_ref_known = 1;
            }
            if (!d->ext2)
                cloth_ref2(d, rgba, w, h, cp_ref2);
            cloth_ref34(d, rgba, w, h, cp_ref3, 3);
            cloth_ref34(d, rgba, w, h, cp_ref4, 4);
        }
        for (i = 0; i < count; i++) {
            uint8_t *p = rgba + i * 4;
            float r = p[0] / 255.0f, g = p[1] / 255.0f, b = p[2] / 255.0f;
            float H, S, V, w1, w2, w3, w4, wt, R, G, B;

            rgb_hsv(r, g, b, &H, &S, &V);
            zone_weights(d, i, w, h, H, S, V, &w1, &w2, &w3, &w4);
            cp_pixel(d, own, H, S, V, w1, w2, w3, w4, &R, &G, &B, &wt);
            if (wt <= 0.0f)
                continue;
            p[0] = (uint8_t)((r + (R - r) * wt) * 255.0f + 0.5f);
            p[1] = (uint8_t)((g + (G - g) * wt) * 255.0f + 0.5f);
            p[2] = (uint8_t)((b + (B - b) * wt) * 255.0f + 0.5f);
        }
        return 1;
    } else {
        if (n < 3 || n > PAL_MAX || !d->has[n])
            return 0;
        nh = d->col[n][0];
        sx = d->col[n][1];
        vx = d->col[n][2];
    }
    for (i = 0; i < count; i++) {
        uint8_t *p = rgba + i * 4;
        float r = p[0] / 255.0f, g = p[1] / 255.0f, b = p[2] / 255.0f;
        float H, S, V, dh, wt, R, G, B;

        if (in_keep(d, i, w, h))        /* lips, eyes: never (Mary) */
            continue;
        rgb_hsv(r, g, b, &H, &S, &V);
        if (d->grey > 0.0f) {           /* a tint of the greys */
            wt = (1.0f - smooth(d->grey, d->grey * 1.6f, S)) * smooth(0.03f, 0.08f, V);
            if (wt <= 0.0f)
                continue;
            H = nh >= 0.0f ? nh : 0.0f;
            S = nh >= 0.0f ? sx : 0.0f;
            V = V * vx;
            S = S > 1.0f ? 1.0f : S;
            V = V > 1.0f ? 1.0f : V;
            hsv_rgb(H, S, V, &R, &G, &B);
            p[0] = (uint8_t)((r + (R - r) * wt) * 255.0f + 0.5f);
            p[1] = (uint8_t)((g + (G - g) * wt) * 255.0f + 0.5f);
            p[2] = (uint8_t)((b + (B - b) * wt) * 255.0f + 0.5f);
            continue;
        }
        dh = fabsf(fmodf(H - d->hue + 540.0f, 360.0f) - 180.0f);
        wt = (1.0f - smooth(d->pick, d->pick + feather, dh))
           * smooth(d->sat_min * 0.6f, d->sat_min, S);
        if (wt <= 0.0f)
            continue;
        if (nh >= 0.0f)
            H = fmodf(H + (nh - d->hue) + 720.0f, 360.0f);
        S = S * sx;
        V = V * vx;
        S = S > 1.0f ? 1.0f : S;
        V = V > 1.0f ? 1.0f : V;
        hsv_rgb(H, S, V, &R, &G, &B);
        p[0] = (uint8_t)((r + (R - r) * wt) * 255.0f + 0.5f);
        p[1] = (uint8_t)((g + (G - g) * wt) * 255.0f + 0.5f);
        p[2] = (uint8_t)((b + (B - b) * wt) * 255.0f + 0.5f);
    }
    return 1;
}

/* ------------------------------------------------ the studio, live
 *
 * The PALETTE STUDIO recolours as the colour moves: the whole sheet run
 * through pal_apply each time was a lag Mary saw (2026-12-18). The pixels
 * that change, and by how much, depend on the sheet alone, so they are
 * found once; each new colour then touches only them. */
struct PalLive {
    const PalDef *d;
    size_t n;
    uint32_t *idx;                      /* where, in pixels */
    float *hsvw;                        /* their H, S, V and the three parts' weights */
    float ref[3], ref2[3], ref3[3], ref4[3];   /* the parts' own colours */
};

PalLive *pal_live_make(const char *name, const uint8_t *rgba, int w, int h)
{
    const PalDef *d = find(name);
    size_t i, count = (size_t)w * (size_t)h, n = 0;
    PalLive *L;

    if (!d || !rgba || (d->hue < 0.0f && d->grey <= 0.0f && d->part != 2))
        return NULL;
    L = (PalLive *)calloc(1, sizeof *L);
    if (!L)
        return NULL;
    L->d = d;
    cloth_ref(d, rgba, count, L->ref);
    cloth_ref2(d, rgba, w, h, L->ref2);
    cloth_ref34(d, rgba, w, h, L->ref3, 3);
    cloth_ref34(d, rgba, w, h, L->ref4, 4);
    for (i = 0; i < count; i++) {       /* how many, then them */
        const uint8_t *p = rgba + i * 4;
        float H, S, V, w1, w2, w3, w4;
        rgb_hsv(p[0] / 255.0f, p[1] / 255.0f, p[2] / 255.0f, &H, &S, &V);
        zone_weights(d, i, w, h, H, S, V, &w1, &w2, &w3, &w4);
        if (w1 > 0.0f || w2 > 0.0f || w3 > 0.0f || w4 > 0.0f)
            n++;
    }
    L->idx = (uint32_t *)malloc((n ? n : 1) * sizeof *L->idx);
    L->hsvw = (float *)malloc((n ? n : 1) * 7 * sizeof *L->hsvw);
    if (!L->idx || !L->hsvw) {
        pal_live_free(L);
        return NULL;
    }
    for (i = 0; i < count && L->n < n; i++) {
        const uint8_t *p = rgba + i * 4;
        float H, S, V, w1, w2, w3, w4, *q;
        rgb_hsv(p[0] / 255.0f, p[1] / 255.0f, p[2] / 255.0f, &H, &S, &V);
        zone_weights(d, i, w, h, H, S, V, &w1, &w2, &w3, &w4);
        if (w1 <= 0.0f && w2 <= 0.0f && w3 <= 0.0f && w4 <= 0.0f)
            continue;
        L->idx[L->n] = (uint32_t)i;
        q = L->hsvw + L->n * 7;
        q[0] = H;
        q[1] = S;
        q[2] = V;
        q[3] = w1;
        q[4] = w2;
        q[5] = w3;
        q[6] = w4;
        L->n++;
    }
    return L;
}

void pal_live_ref3(const PalLive *L, float ref3[3], float ref4[3])
{
    memcpy(ref3, L->ref3, sizeof L->ref3);
    memcpy(ref4, L->ref4, sizeof L->ref4);
}

/* 1 when it gave the first part's own (not a sheet that is all second part) */
int pal_live_ref(const PalLive *L, float ref[3], float ref2[3])
{
    if (!L->d->ext2)
        memcpy(ref2, L->ref2, sizeof L->ref2);
    if (L->d->part == 2)
        return 0;
    memcpy(ref, L->ref, sizeof L->ref);
    return 1;
}

/* colour own (hue, saturation, light) onto `out`, a copy of `base` */
/* one slice of the pixels (pal_live_apply's, on several threads) */
typedef struct {
    const PalLive *L;
    const float *own;
    const uint8_t *base;
    uint8_t *out;
    size_t from, to;
} LiveSlice;

static void live_slice(const LiveSlice *c)
{
    const PalLive *L = c->L;
    size_t k;

    for (k = c->from; k < c->to; k++) {
        size_t i = L->idx[k];
        const uint8_t *b = c->base + i * 4;
        uint8_t *p = c->out + i * 4;
        const float *q = L->hsvw + k * 7;
        float r = b[0] / 255.0f, g = b[1] / 255.0f, bl = b[2] / 255.0f, R, G, B, wt;

        cp_pixel(L->d, c->own, q[0], q[1], q[2], q[3], q[4], q[5], q[6], &R, &G, &B, &wt);
        if (wt <= 0.0f) {               /* the second part left: as the sheet */
            p[0] = b[0];
            p[1] = b[1];
            p[2] = b[2];
            continue;
        }
        p[0] = (uint8_t)((r + (R - r) * wt) * 255.0f + 0.5f);
        p[1] = (uint8_t)((g + (G - g) * wt) * 255.0f + 0.5f);
        p[2] = (uint8_t)((bl + (B - bl) * wt) * 255.0f + 0.5f);
    }
}

#ifdef _WIN32
static unsigned long __stdcall live_thread(void *arg)
{
    live_slice((const LiveSlice *)arg);
    return 0;
}
#endif

/* Mary: no lag while the colour moves -- an HD sheet has a million pixels
 * to turn, so they are shared out among the processor's cores */
void pal_live_apply(const PalLive *L, const float *own, const uint8_t *base, uint8_t *out)
{
    LiveSlice c[8];
    int t, nt = 1;

#ifdef _WIN32
    {
        SYSTEM_INFO si;
        GetSystemInfo(&si);
        nt = (int)si.dwNumberOfProcessors;
        nt = nt < 1 ? 1 : nt > 8 ? 8 : nt;
        if (L->n < 65536)
            nt = 1;
    }
#endif
    for (t = 0; t < nt; t++) {
        c[t].L = L;
        c[t].own = own;
        c[t].base = base;
        c[t].out = out;
        c[t].from = L->n * (size_t)t / (size_t)nt;
        c[t].to = L->n * (size_t)(t + 1) / (size_t)nt;
    }
#ifdef _WIN32
    if (nt > 1) {
        HANDLE h[8];
        int n = 0;
        for (t = 1; t < nt; t++) {
            h[n] = CreateThread(NULL, 0, live_thread, &c[t], 0, NULL);
            if (h[n])
                n++;
            else
                live_slice(&c[t]);
        }
        live_slice(&c[0]);
        WaitForMultipleObjects((DWORD)n, h, TRUE, INFINITE);
        for (t = 0; t < n; t++)
            CloseHandle(h[t]);
        return;
    }
#endif
    live_slice(&c[0]);
}

/* colour n of the fighter as palettes.ini makes it (hue, saturation x,
 * light x; hue -1 a grey): 1 when it has it */
int pal_preset(const char *texBase, int n, float out[3])
{
    const PalDef *d = find(texBase);

    if (!d || n < 3 || n > PAL_MAX || !d->has[n])
        return 0;
    memcpy(out, d->col[n], 3 * sizeof(float));
    return 1;
}

/* 1 when the fighter's cloth is found by greyness (Noob's black), so any
 * colour's own sheet can be its start */
int pal_is_grey(const char *texBase)
{
    const PalDef *d = find(texBase);
    return d && d->grey > 0.0f;
}

/* which parts' colours this sheet takes: 1 the first, 2 the second */
int pal_live_parts(const PalLive *L)
{
    if (L->d->part == 2)
        return 2;
    return (zone2_on(L->d) && !L->d->ext2 ? 3 : 1) | (zone3_on(L->d) ? 4 : 0) | (zone4_on(L->d) ? 8 : 0);
}

/* the studio's words for the two parts, "ES|EN" (palettes.ini name1/name2);
 * 1 when the fighter has a second */
int pal_zones(const char *name, char *n1, char *n2, size_t size)
{
    const PalDef *d = find(name);

    snprintf(n1, size, "%s", d && d->name1[0] ? d->name1 : "");
    snprintf(n2, size, "%s", d && d->name2[0] ? d->name2 : "");
    return d && zone2_on(d);
}

int pal_zone3(const char *name, char *n3, size_t size)
{
    const PalDef *d = find(name);

    snprintf(n3, size, "%s", d && d->name3[0] ? d->name3 : "");
    return d && zone3_on(d);
}

int pal_zone4(const char *name, char *n4, size_t size)
{
    const PalDef *d = find(name);

    snprintf(n4, size, "%s", d && d->name4[0] ? d->name4 : "");
    return d && zone4_on(d);
}

void pal_live_free(PalLive *L)
{
    if (!L)
        return;
    free(L->idx);
    free(L->hsvw);
    free(L);
}

/* ------------------------------------------------- the colours as files
 *
 * Mary: once the game is built, colours 3..6 are also written out as
 * pictures beside the sheets they come from (the game's res/Textures, a
 * texture mod's folder), so whoever wants can paint over them; a picture
 * there is taken as it is and nothing is recoloured (draw_gl.c). */

int pal_fighters(void)
{
    load();
    return g_ndef;
}

const char *pal_fighter(int i)
{
    load();
    return i >= 0 && i < g_ndef ? g_def[i].name : NULL;
}

/* "KUNGLAO_DIFFUSE2" as colour 3: "KUNGLAO_DIFFUSE3" -- the sheet's "2" is
 * the colour's number (DIFFUSE2_LOW -> DIFFUSE3_LOW, DIFFUSE_LITE2 ->
 * DIFFUSE_LITE3, VERSUS2 -> VERSUS3, KUNGLAOBABY2 -> KUNGLAOBABY3); a
 * colour-1 sheet gets the number after DIFFUSE / VERSUS / BABY. 0 when the
 * name is none of those. `stem` has no extension. */
int pal_file_name(const char *stem, int n, char *out, size_t size)
{
    static const char *const tok[] = { "DIFFUSE", "VERSUS", "BABILITY", "BABY" };
    char up[256];
    size_t L = strlen(stem), i;

    if (L + 2 >= sizeof up || L + 2 >= size || n < 3 || n > PAL_MAX)
        return 0;
    for (i = 0; i <= L; i++)
        up[i] = (char)toupper((unsigned char)stem[i]);
    snprintf(out, size, "%s", stem);
    if ((L >= 5 && strcmp(up + L - 5, "LITE2") == 0)
        || (L >= 4 && strcmp(up + L - 4, "LOW2") == 0)) {
        out[L - 1] = (char)('0' + n);
        return 1;
    }
    for (i = 0; i < 4; i++) {
        const char *p = strstr(up, tok[i]);
        size_t at;

        if (!p)
            continue;
        at = (size_t)(p - up) + strlen(tok[i]);
        if (up[at] == '2')
            out[at] = (char)('0' + n);
        else {
            memmove(out + at + 1, out + at, L - at + 1);
            out[at] = (char)('0' + n);
        }
        return 1;
    }
    return 0;
}

/* A small PNG writer: rows filtered by Sub, deflate with LZ77 and the fixed
 * Huffman codes, zlib's wrapper. Not as small as zlib's best, a fraction of
 * the raw size. */
typedef struct { uint8_t *p; size_t n, cap; uint32_t bits; int nb; } Out;

static int out_grow(Out *o, size_t more)
{
    if (o->n + more <= o->cap)
        return 1;
    {
        size_t c = o->cap ? o->cap * 2 : (size_t)1 << 16;
        uint8_t *q;
        while (c < o->n + more)
            c *= 2;
        q = (uint8_t *)realloc(o->p, c);
        if (!q)
            return 0;
        o->p = q;
        o->cap = c;
    }
    return 1;
}

static void put_bits(Out *o, uint32_t v, int n)    /* LSB first */
{
    o->bits |= v << o->nb;
    o->nb += n;
    while (o->nb >= 8) {
        if (out_grow(o, 1))
            o->p[o->n++] = (uint8_t)o->bits;
        o->bits >>= 8;
        o->nb -= 8;
    }
}

static void put_huff(Out *o, uint32_t code, int len) /* MSB first */
{
    uint32_t r = 0;
    int i;

    for (i = 0; i < len; i++)
        r |= ((code >> i) & 1u) << (len - 1 - i);
    put_bits(o, r, len);
}

static void put_lit(Out *o, int c)
{
    if (c < 144)      put_huff(o, (uint32_t)(0x30 + c), 8);
    else if (c < 256) put_huff(o, (uint32_t)(0x190 + c - 144), 9);
    else if (c < 280) put_huff(o, (uint32_t)(c - 256), 7);
    else              put_huff(o, (uint32_t)(0xc0 + c - 280), 8);
}

static void put_match(Out *o, int len, int dist)
{
    static const int lb[29] = { 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,
                                67,83,99,115,131,163,195,227,258 };
    static const int le[29] = { 0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0 };
    static const int db[30] = { 1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,
                                1025,1537,2049,3073,4097,6145,8193,12289,16385,24577 };
    static const int de[30] = { 0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13 };
    int i = 28, j = 29;

    while (lb[i] > len)
        i--;
    put_lit(o, 257 + i);
    if (le[i])
        put_bits(o, (uint32_t)(len - lb[i]), le[i]);
    while (db[j] > dist)
        j--;
    put_huff(o, (uint32_t)j, 5);
    if (de[j])
        put_bits(o, (uint32_t)(dist - db[j]), de[j]);
}

#define WBITS 15
#define WSIZE (1 << WBITS)
#define HBITS 15
#define HASH3(p) ((((uint32_t)(p)[0] << 16 | (uint32_t)(p)[1] << 8 | (p)[2]) * 2654435761u) >> (32 - HBITS))

static int deflate_fixed(const uint8_t *in, size_t n, Out *o)
{
    int32_t *head = (int32_t *)malloc(sizeof(int32_t) << HBITS);
    int32_t *prev = (int32_t *)malloc(sizeof(int32_t) * WSIZE);
    size_t i = 0;

    if (!head || !prev) {
        free(head);
        free(prev);
        return 0;
    }
    memset(head, 0xff, sizeof(int32_t) << HBITS);
    put_bits(o, 1, 1);                  /* the last block */
    put_bits(o, 1, 2);                  /* fixed Huffman */
    while (i < n) {
        int best = 0, bd = 0;

        if (i + 3 <= n) {
            uint32_t h = HASH3(in + i);
            int32_t c = head[h];
            int chain = 48;

            while (c >= 0 && i - (size_t)c <= WSIZE - 1 && chain-- > 0) {
                size_t k = 0, lim = n - i < 258 ? n - i : 258;
                while (k < lim && in[(size_t)c + k] == in[i + k])
                    k++;
                if ((int)k > best) {
                    best = (int)k;
                    bd = (int)(i - (size_t)c);
                    if (k == lim)
                        break;
                }
                c = prev[c & (WSIZE - 1)];
            }
            prev[i & (WSIZE - 1)] = head[h];
            head[h] = (int32_t)i;
        }
        if (best >= 3) {
            size_t e = i + (size_t)best, k;
            put_match(o, best, bd);
            for (k = i + 1; k < e && k + 3 <= n; k++) {   /* the hash keeps up */
                uint32_t h = HASH3(in + k);
                prev[k & (WSIZE - 1)] = head[h];
                head[h] = (int32_t)k;
            }
            i = e;
        } else
            put_lit(o, in[i++]);
    }
    put_lit(o, 256);
    if (o->nb)
        put_bits(o, 0, 8 - o->nb);
    free(head);
    free(prev);
    return 1;
}

static uint32_t crc_of(const uint8_t *p, size_t n, uint32_t c)
{
    static uint32_t t[256];
    size_t i;

    if (!t[1]) {
        uint32_t k, v;
        int b;
        for (k = 0; k < 256; k++) {
            v = k;
            for (b = 0; b < 8; b++)
                v = (v & 1) ? 0xedb88320u ^ (v >> 1) : v >> 1;
            t[k] = v;
        }
    }
    c = ~c;
    for (i = 0; i < n; i++)
        c = t[(c ^ p[i]) & 255] ^ (c >> 8);
    return ~c;
}

static void be32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);  p[3] = (uint8_t)v;
}

static int chunk(FILE *f, const char *type, const uint8_t *d, size_t n)
{
    uint8_t h[8], c[4];
    uint32_t crc;

    be32(h, (uint32_t)n);
    memcpy(h + 4, type, 4);
    crc = crc_of(h + 4, 4, 0);
    if (n)
        crc = crc_of(d, n, crc);
    be32(c, crc);
    return fwrite(h, 1, 8, f) == 8 && (n == 0 || fwrite(d, 1, n, f) == n)
           && fwrite(c, 1, 4, f) == 4;
}

int pal_png_write(const char *path, const uint8_t *rgba, int w, int h)
{
    static const uint8_t sig[8] = { 0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a };
    size_t row = (size_t)w * 4 + 1, n = row * (size_t)h, i;
    uint8_t *raw, ihdr[13];
    Out o;
    uint32_t a = 1, b = 0;
    FILE *f;
    int ok;

    if (w <= 0 || h <= 0 || (raw = (uint8_t *)malloc(n)) == NULL)
        return 0;
    for (i = 0; i < (size_t)h; i++) {   /* filter Sub */
        const uint8_t *s = rgba + i * (size_t)w * 4;
        uint8_t *d = raw + i * row;
        size_t x;
        d[0] = 1;
        for (x = 0; x < (size_t)w * 4; x++)
            d[1 + x] = (uint8_t)(s[x] - (x >= 4 ? s[x - 4] : 0));
    }
    memset(&o, 0, sizeof o);
    if (!out_grow(&o, 2)) {
        free(raw);
        return 0;
    }
    o.p[o.n++] = 0x78;
    o.p[o.n++] = 0x01;
    if (!deflate_fixed(raw, n, &o)) {
        free(raw);
        free(o.p);
        return 0;
    }
    for (i = 0; i < n; i++) {           /* adler-32 */
        a = (a + raw[i]) % 65521u;
        b = (b + a) % 65521u;
    }
    free(raw);
    if (!out_grow(&o, 4)) {
        free(o.p);
        return 0;
    }
    be32(o.p + o.n, (b << 16) | a);
    o.n += 4;
    be32(ihdr, (uint32_t)w);
    be32(ihdr + 4, (uint32_t)h);
    ihdr[8] = 8; ihdr[9] = 6; ihdr[10] = 0; ihdr[11] = 0; ihdr[12] = 0;
    f = fopen(path, "wb");
    if (!f) {
        free(o.p);
        return 0;
    }
    ok = fwrite(sig, 1, 8, f) == 8 && chunk(f, "IHDR", ihdr, 13)
         && chunk(f, "IDAT", o.p, o.n) && chunk(f, "IEND", NULL, 0);
    ok = (fclose(f) == 0) && ok;
    free(o.p);
    return ok;
}
