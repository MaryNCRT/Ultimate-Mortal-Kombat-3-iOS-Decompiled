/* hd_tints.c -- HD MODELS: a sheet's other colours. Port, not in the binary.
 *
 * Mortal Kombat X keeps one sheet a costume and makes the second player's
 * from it: a mask parts the sheet in zones, and each zone has its colour
 * taken away by so much and is multiplied by a tint. The launcher (lib/mods/
 * hdtints.js) writes that down, for this game's colours 2 to 6, beside the
 * sheet:
 *
 *     <sheet>.tints
 *         zones <zones.png>       red the zone (0 none), green how much
 *         main <zone>             one the player's own palettes turn
 *         tint <zone> <colour> <r> <g> <b> <taken away 0..1>   linear light
 *
 * and it is done here once, as the sheet loads (palettes.c pal_apply). */
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "custom_palettes.h"
#include "hd_tints.h"
#include "mods.h"

int port_image_load(const char *path, unsigned char **rgba, int *w, int *h);   /* draw_gl.c */

#define ZONES 32

/* "res/Textures/@S8@X_M1.png" -> the file beside it, its path */
static int beside(const char *name, const char *end, char *path, size_t n)
{
    char rel[300];
    const char *a = strrchr(name, '/'), *b = strrchr(name, '\\');

    if (b > a)
        a = b;
    snprintf(rel, sizeof rel, "%s%s", a ? a + 1 : name, end);
    return mods_find(rel, path, n);
}

int port_hd_tinted(const char *name)
{
    static struct { char name[112]; int has; } memo[128];
    static int n, next;
    char path[1024];
    int i;

    if (!name || !name[0])
        return 0;
    for (i = 0; i < n; i++)
        if (strcmp(memo[i].name, name) == 0)
            return memo[i].has;
    i = next;
    next = (next + 1) % 128;
    if (n < 128)
        n++;
    snprintf(memo[i].name, sizeof memo[i].name, "%s", name);
    return memo[i].has = beside(name, ".tints", path, sizeof path);
}

static float toe(float x)               /* what goes over white bends to it */
{
    return x < 0.6f ? x : 0.6f + 0.4f * tanhf((x - 0.6f) / 0.4f);
}

int port_hd_tints(const char *name, int n, unsigned char *rgba, int w, int h)
{
    static float lin[256];
    static unsigned char out[4097];
    float tint[ZONES][4], own[CP_N];
    int has[ZONES] = { 0 }, zw, zh, x, y, z, i, any = 0, mine;
    char path[1024], line[256], zones[128] = "", stem[300];
    unsigned char *map = NULL;
    const char *at, *b;
    FILE *f;

    if (!name || !rgba || !beside(name, ".tints", path, sizeof path) || !(f = fopen(path, "r")))
        return 0;
    if (!out[4096]) {
        for (i = 0; i < 256; i++)
            lin[i] = powf(i / 255.0f, 2.2f);
        for (i = 0; i <= 4096; i++)
            out[i] = (unsigned char)(powf(i / 4096.0f, 1 / 2.2f) * 255.0f + 0.5f);
    }
    mine = cp_colour(n, own);
    while (fgets(line, sizeof line, f)) {
        float t[4];
        int c;

        if (sscanf(line, "zones %127s", zones) == 1)
            continue;
        if (sscanf(line, "tint %d %d %f %f %f %f", &z, &c, &t[0], &t[1], &t[2], &t[3]) == 6) {
            if (c == n && z > 0 && z < ZONES) {
                memcpy(tint[z], t, sizeof t);
                has[z] = any = 1;
            }
        } else if (mine && own[0] >= 0 && sscanf(line, "main %d", &z) == 1 && z > 0 && z < ZONES) {
            /* his own palette: its hue, as light as the cloth is */
            float s = 0.85f * own[1], y_;

            s = s < 0 ? 0 : s > 1 ? 1 : s;
            for (i = 0; i < 3; i++) {
                float k = fmodf(own[0] / 60.0f + (i == 0 ? 5 : i == 1 ? 3 : 1), 6.0f);
                float q = k < 4 - k ? k : 4 - k;
                q = q < 0 ? 0 : q > 1 ? 1 : q;
                tint[z][i] = powf(1 - s * q, 2.2f);
            }
            y_ = 0.2126f * tint[z][0] + 0.7152f * tint[z][1] + 0.0722f * tint[z][2];
            for (i = 0; i < 3; i++)
                tint[z][i] *= own[2] / (y_ > 0.15f ? y_ : 0.15f);
            tint[z][3] = 1;
            has[z] = any = 1;
        }
    }
    fclose(f);
    if (!any || !zones[0])
        return 1;                       /* it has no more than this one */
    /* the mark of an added skin ("@S8@") goes before the zones' name too */
    at = strrchr(name, '/');
    b = strrchr(name, '\\');
    at = b > at ? b + 1 : at ? at + 1 : name;
    snprintf(stem, sizeof stem, "%.*s%s", (int)(mods_real_name(at) - at), at, zones);
    if (!mods_find(stem, path, sizeof path) || !port_image_load(path, &map, &zw, &zh)) {
        printf("hd_tints: %s not found\n", stem);
        return 1;
    }
    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++) {
            const unsigned char *m = map + ((size_t)(y * zh / h) * zw + (size_t)(x * zw / w)) * 4;
            unsigned char *p = rgba + ((size_t)y * w + x) * 4;
            float c[3], l, u;

            z = m[0];
            if (z >= ZONES || !has[z] || !m[1])
                continue;
            u = m[1] / 255.0f;
            for (i = 0; i < 3; i++)
                c[i] = lin[p[i]];
            l = 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2];
            for (i = 0; i < 3; i++) {
                float t = toe((c[i] + (l - c[i]) * tint[z][3]) * tint[z][i]);

                p[i] = out[(int)((c[i] + (t - c[i]) * u) * 4096.0f)];
            }
        }
    free(map);
    return 1;
}
