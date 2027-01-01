/*
 * draw_gl.c -- the windowed half of the platform layer.
 *
 * `lime_platform.c` and `lime_menu.c` answer every draw call by counting it.
 * That is what lets `tests/test_menu_boot.c` exercise the front end with no
 * window, and it is the right default: it tests the transcription rather than
 * the renderer. This file is the other half. Build with `-DUMK3_REAL_GL` and
 * those blocks compile out, opengl32 supplies the `gl*` entry points, and the
 * lime draw calls land on the screen.
 *
 * ## What the front end asks for
 *
 * Two primitives and a mode:
 *
 *     limeSet2DDrawing()                     an orthographic 480x320, Y down
 *     limeDrawSprite(tex, x, y, w, h, u, v, du, dv, colour)
 *     limeFillRect(x, y, w, h, r, g, b, a)
 *
 * and text, which is not a third primitive: `limeDrawFONT` in
 * `decomp/lime/limeFont.c` walks the glyphs and draws each through
 * `limeDrawSprite`, so a sprite that works gives text for free.
 *
 * The UV pair after `u, v` is an EXTENT, not a second corner. `limeDrawFONT`
 * computes `du = glyphWidth / atlasWidth`, which is a width; and a negative
 * extent mirrors, which is how the front end flips a sprite without a second
 * texture.
 *
 * ## Coordinates
 *
 * The game draws in a 480x320 space with the origin at the top left -- the
 * iPhone's, in landscape. `limeScreenWidth` and `limeScreenHeight` say so, and
 * the front end scales its own layout against them through FE_X and FE_Y. So
 * the projection is that rectangle exactly, and the window stretches to it
 * through the viewport rather than the game knowing the window's size.
 *
 * ## Fixed-function GL, deliberately
 *
 * `glBegin`/`glEnd` and the fixed pipeline, because that is what the Windows
 * opengl32 exports without an extension loader and because the whole of this
 * file is quads. The 3D path -- the rotating character models on the select
 * screen -- goes through `glDrawElements` and the matrix stack, which come
 * from opengl32 unchanged.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mods.h"
#include "palettes.h"
#include "custom_palettes.h"
#include "platform/gl.h"
#include "platform/platform.h"
#include "lime/png.h"
#include <stddef.h>
#include "lime/pvr.h"
#include "lime/par.h"
#include "tex_ahead.h"
int godot_breathe(void);               /* platform/godot_host.c */

#include "../decomp/lime/lime.h"

/* The texture cache's entries: the game keeps a TEXTURE's address in 32-bit
 * words, so in the 64-bit build they come from below 4 GB (savestate.c);
 * the C library's heap is above 4 GB on some runs, and every texture of
 * such a run drew white. */
#if defined(_WIN32) && defined(UMK3_LOW32)
void *umk3_alloc_low(size_t n);
#define tex_entry_alloc(n) umk3_alloc_low(n)
#else
#define tex_entry_alloc(n) malloc(n)
#endif
int rb_nodraw(void);                    /* runtime/rollback.c, port */

const char *lime_platform_asset_root(void);

/* Multitexture is GL 1.3 and Windows' opengl32 stops at 1.1, so these two are
 * ours rather than the driver's. Nothing here uses a second unit: the menus
 * draw one textured quad at a time. */
void glClientActiveTexture(unsigned u) { (void)u; }
void glActiveTexture(unsigned u)       { (void)u; }


/* ----------------------------------------------------------------- state */

static long g_sprites, g_fills;
static int  g_screen_w = 480, g_screen_h = 320;

/* `lime_platform_draw_calls` and `..._draw_indices` stay in lime_platform.c:
 * they count glDrawElements, and with a real GL that call is the driver's, so
 * there is nothing here to count it from. The sprite and fill counters are
 * ours because the calls that raise them are. */
long lime_platform_sprite_count(void) { return g_sprites; }
long lime_gl_fill_count(void)         { return g_fills; }

void lime_gl_set_screen(int w, int h)
{
    g_screen_w = w;
    g_screen_h = h;
}


/* --------------------------------------------------------------- textures
 *
 * The bundle stores a sheet as .PNG or as .PVR and the game asks for it by the
 * name in the data, extension included. Both decoders are already here, so the
 * loader tries the name as given and then the other extension -- which is what
 * the device's own loader did, since the exporter wrote a literal ".???" into
 * meshes and the real extension was supplied at load time.
 *
 * Every distinct path is loaded once and kept. The menus re-request the same
 * sheets every frame and a texture upload per frame would be visible.
 */
typedef struct TexEntry {
    struct TexEntry *next;
    char            *path;
    TEXTURE          tex;       /* `name` is the GL object; lime.h states it */
    int              w, h;
    struct TexEntry *hnext;     /* the same bucket of g_tex_hash */
    int              ahead;     /* loaded before the game asked (lime_tex_ahead) */
    int              used;      /* the last fight's load it was asked for in (g_tex_fight) */
    int              gone;      /* let go of (lime_tex_trim): one pixel, until asked for */
    int              bc;        /* compressed (bc7_read) */
} TexEntry;

static TexEntry *g_textures;

/* Found by a hash of the path. The menus' button pictures, the hints and
 * the move list ask for theirs every frame, and the list was searched from
 * the start with strcmp: it grows with every stage and fighter a session
 * visits, and so did the cost of every frame (Mary: lag after the game has
 * been open a long time). */
#define TEX_BUCKETS 2048
static TexEntry *g_tex_hash[TEX_BUCKETS];

/* How many textures are loaded and their pixels (the log's memory line). */
int lime_texture_count(long *pixels)
{
    const TexEntry *e;
    int n = 0;
    long px = 0;
    for (e = g_textures; e; e = e->next) {
        n++;
        px += (long)e->w * e->h;
    }
    if (pixels)
        *pixels = px;
    return n;
}

static unsigned tex_hash(const char *path)
{
    unsigned h = 2166136261u;
    while (*path)
        h = (h ^ (unsigned char)*path++) * 16777619u;
    return h & (TEX_BUCKETS - 1);
}

static void tex_add(TexEntry *e)
{
    unsigned b = tex_hash(e->path);
    e->hnext = g_tex_hash[b];
    g_tex_hash[b] = e;
    e->next = g_textures;
    g_textures = e;
}

/* The launcher's texture quality (umk3.ini texture_quality=), port only:
 *
 *      0  IPHONE  the device's own: at 480 wide the game loads the _LOW
 *                 sheets (SetupFEScale's UseLOWAssets)
 *      1  IPAD    the full sheets a wider screen gets (FrontEnd.c)
 *      2  MAX     the full sheets, a sheet's lossless .png before its PVRTC
 *                 .pvr when the bundle has both, mipmaps and the card's
 *                 largest anisotropic filtering
 *
 * The .pvr data is compressed in the .ipa itself; nothing here can undo that,
 * MAX is the best those files give. */
int PortTextureQuality;

static TexEntry *tex_find(const char *path)
{
    TexEntry *e;
    for (e = g_tex_hash[tex_hash(path)]; e; e = e->hnext)
        if (strcmp(e->path, path) == 0)
            return e;
    return NULL;
}

/* **The HD fighters' pictures compressed beforehand** (godot/bc7.gd): the file
 * of <game>/bc7 made from `full`, if there is one and `full` is still what it
 * was made from. Only where the caller sends them to the card and nothing
 * else (g_bc7_may): whoever wants the pixels gets the picture itself. */
static __thread int g_bc7_may;

#ifdef UMK3_GODOT
#include <sys/stat.h>
extern char rgl_dir[1024];
extern int rgl_bc7_ok;                  /* render/rgl_vk.c */
int rgl_tex_bc7(int w, int h, int n, const unsigned char *px, float bump, const float avg[3]);     /* rgl_ff.c */

static int bc7_read(const char *full, LimeImage *out)
{
    unsigned char head[64];
    unsigned long long h = 14695981039346656037ull;
    long long size, time, bytes = 0;
    const char *q = full + strlen(full);
    char file[1200];
    struct _stat64 st;
    int k, w, hh, n, lw, lh;
    unsigned mark;
    FILE *f;

    for (k = 0; q > full; q--)          /* its folder and its name */
        if ((q[-1] == '/' || q[-1] == '\\') && ++k == 2)
            break;
    if (k < 1)
        return 0;
    for (; *q; q++) {
        unsigned char c = *q == '\\' ? '/' : (unsigned char)*q;
        if (c >= 'A' && c <= 'Z')
            c += 32;
        h = (h ^ c) * 1099511628211ull;
    }
    snprintf(file, sizeof file, "%sbc7/%016llx.bc7", rgl_dir, h);
    f = fopen(file, "rb");
    if (!f)
        return 0;
    if (fread(head, 1, sizeof head, f) != sizeof head)
        goto no;
    memcpy(&mark, head, 4);
    memcpy(&w, head + 4, 4);
    memcpy(&hh, head + 8, 4);
    memcpy(&n, head + 12, 4);
    memcpy(&size, head + 16, 8);
    memcpy(&time, head + 24, 8);
    if (mark != 0x31374255u || n < 1 || n > 16 || w < 4 || hh < 4 || w > 16384 || hh > 16384
        || _stat64(full, &st) || st.st_size != size || (long long)st.st_mtime != time)
        goto no;
    for (k = 0, lw = w, lh = hh; k < n; k++) {
        bytes += (long long)((lw + 3) / 4) * ((lh + 3) / 4) * 16;
        lw = lw > 1 ? lw / 2 : 1;
        lh = lh > 1 ? lh / 2 : 1;
    }
    out->rgba = (uint8_t *)malloc((size_t)bytes);
    if (!out->rgba || fread(out->rgba, 1, (size_t)bytes, f) != (size_t)bytes) {
        free(out->rgba);
        out->rgba = NULL;
        goto no;
    }
    fclose(f);
    out->width = w;
    out->height = hh;
    out->bc = n;
    memcpy(&out->bump, head + 32, 4);
    memcpy(out->avg, head + 36, 12);
    return 1;
no:
    fclose(f);
    return 0;
}
#endif

static int try_one(const char *full, LimeImage *out)
{
    uint8_t *px = NULL;
    int w = 0, h = 0;

    out->bc = 0;
#ifdef UMK3_GODOT
    if (g_bc7_may && rgl_bc7_ok && bc7_read(full, out))
        return 1;
#endif
    if (lime_pvr_load(full, out))
        return 1;
    if (lime_png_load(full, &px, &w, &h)) {
        out->rgba = px;
        out->width = w;
        out->height = h;
        return 1;
    }
    return 0;
}

static int fit_twin(LimeImage *img, int cw, int ch, int dw, int dh);

static int load_rgba_file(const char *path, LimeImage *out);

/* Port: "@P<n>@NAME" is NAME recoloured as colour n (palettes.c) */
static int read_picture_key(const char *key, LimeImage *img);
static int load_rgba(const char *path, LimeImage *out)
{
    const char *rest;
    int n;

    if (strncmp(path, "extra:", 6) == 0)    /* load_picture's */
        return read_picture_key(path, out);
    n = pal_strip(path, &rest);

    if (!n)
        return load_rgba_file(path, out);
    /* a picture of that colour beside the sheet (written at build time,
     * maybe painted over since): taken as it is */
    {
        char stem[256], file[300];
        const char *dot = strrchr(rest, '.');
        size_t k = dot ? (size_t)(dot - rest) : strlen(rest);

        if (k < sizeof stem) {
            memcpy(stem, rest, k);
            stem[k] = 0;
            {
                /* a mod with the full-size colour but not this smaller copy
                 * (the HD CHARACTERS pack ships no _LITE / _LOW colours, they
                 * are the same pictures): its full one, not the game's small
                 * one from res/Textures */
                char got[1200], full[256];
                int skip = 0;

                if (pal_file_name(stem, n, file, sizeof file - 5) && !mods_find_texture(file, got, sizeof got)
                    && (strstr(stem, "_LITE") || strstr(stem, "_LOW"))) {
                    char *q;
                    snprintf(full, sizeof full, "%s", stem);
                    q = strstr(full, "_LITE");
                    if (!q)
                        q = strstr(full, "_LOW");
                    {
                        size_t qn = strcspn(q + 1, "_") + 1;
                        char last = q[qn - 1];
                        memmove(q, q + qn, strlen(q + qn) + 1);
                        if (last == '2' && !strstr(full, "2"))
                            strcat(full, "2");
                    }
                    if (pal_file_name(full, n, got, sizeof got - 5) && mods_find_texture(got, file, sizeof file))
                        skip = 1;       /* the next block finds the mod's full one */
                }
                if (!skip && pal_file_name(stem, n, file, sizeof file - 5)) {
                    strcat(file, ".png");
                    if (load_rgba_file(file, out))
                        return 1;
                }
            }
            /* a smaller copy (_LITE, _LOW) the player did not make: the
             * full-size colour, which the card scales */
            {
                char *q = strstr(stem, "_LITE");
                if (!q)
                    q = strstr(stem, "_LOW");
                if (q) {
                    size_t qn = strcspn(q + 1, "_") + 1;    /* "_LITE2" / "_LOW" */
                    char last = q[qn - 1];
                    memmove(q, q + qn, strlen(q + qn) + 1);
                    if (last == '2' && !strstr(stem, "2")) /* DIFFUSE_LITE2 -> DIFFUSE2 */
                        strcat(stem, "2");
                    if (pal_file_name(stem, n, file, sizeof file - 5)) {
                        strcat(file, ".png");
                        if (load_rgba_file(file, out))
                            return 1;
                    }
                }
            }
        }
    }
    {
        int may = g_bc7_may, got;
        g_bc7_may = 0;                  /* its pixels are recoloured */
        got = load_rgba_file(rest, out);
        g_bc7_may = may;
        if (!got)
            return 0;
    }
    if (!pal_apply(rest, n, out->rgba, out->width, out->height))
        printf("palettes: nothing says how to make colour %d of %s\n", n, rest);
    return 1;
}

static int load_rgba_file(const char *path, LimeImage *out)
{
    /* Where the bundle keeps sheets, in the order that finds them soonest:
     * Textures/ holds 1,620 of them and res/ itself almost none. Nothing is
     * looked for outside res/. */
    static const char *const dirs[] = { "Textures/", "" };
    /* The name as asked, then the same stem under each real extension. The
     * data says ".PNG" for files that are .pvr on disk -- the exporter wrote
     * one extension and the device supplied another. */
    static const char *const exts[] = { ".pvr", ".PVR", NULL, ".png", ".PNG" };
    static const char *const exts_max[] = { ".png", ".PNG", NULL, ".pvr", ".PVR" };
    /* Port, not in the binary: from IPAD up, a sheet the bundle also ships
     * as uncompressed PNG with the SAME layout is taken from the PNG, not
     * the PVRTC: FE_MAINLOGO_*, LIGHTNING, VORTEX1/2 (mean difference under
     * 2/255 against the decoded PVR). The other twins are different art:
     * FE_METAL_BG's PNG is the 480x320 picture padded with white where the
     * PVR is stretched over the sheet, the *_VERSUS PNGs are laid out
     * differently, and MYBLOOD1/2 differ too -- the PNG drew a half-white
     * Lost Treasure screen and stats page. */
    static const char *const twins[] = {
        "FE_MAINLOGO_", "LIGHTNING", "VORTEX1", "VORTEX2", NULL };
    const char *const *ext = exts;

    const char *root = lime_platform_asset_root();
    char full[1200];
    char stem[256];
    const char *dot;
    size_t n;
    int d, e;

    dot = strrchr(path, '.');
    n = dot ? (size_t)(dot - path) : strlen(path);
    if (n >= sizeof(stem))
        return 0;
    memcpy(stem, path, n);
    stem[n] = 0;

    /* Port: a mod's picture of the same name, .png or .pvr (mods.c) */
    if (mods_find_texture(stem, full, sizeof(full)) && try_one(full, out))
        return 1;
    /* an added skin's sheet it does not have: the game's (mods.c) */
    if (mods_real_name(path) != path) {
        path = mods_real_name(path);
        n = strlen(path);
        dot = strrchr(path, '.');
        n = dot ? (size_t)(dot - path) : n;
        memcpy(stem, path, n);
        stem[n] = 0;
    }

    if (PortTextureQuality >= 1) {
        const char *base = strrchr(stem, '/') ? strrchr(stem, '/') + 1 : stem;
        int t;

        for (t = 0; twins[t]; t++)
            if (twins[t][strlen(twins[t]) - 1] == '_'
                    ? _strnicmp(base, twins[t], strlen(twins[t])) == 0
                    : _stricmp(base, twins[t]) == 0)
                ext = exts_max;
    }

    /* Port, not in the binary: from IPAD up, a sheet the bundle also has
     * at twice the size under an _IPAD name is taken from there -- the game
     * font (MKFONT_0/1 -> MKFONT_IPAD_0/1, 2048 square, the grid its
     * mkfont_ipad.ft2 is laid out on). The iPhone binary does not load it;
     * the iPad build's Task_LoadGeneralData does. BUTTONS_TPAGE_IPAD is not
     * swapped in here: the iPad build loads it for the fight only
     * (GameInit_LoadABit) and keeps BUTTONS_TPAGE in the menus
     * (FEInit_LoadABit), whose sample button draws the pressed cell --
     * a glow on the iPad sheet. See GameInit_LoadABit, case 26. */
    /* Port, not in the binary: FE_METAL_BG's PNG twin is the same picture
     * uncompressed but laid out differently -- 480x320 at the top left of
     * the sheet, white below and right -- where the PVR is that picture
     * stretched over all 512x512. From IPAD up the PNG is taken, cropped to
     * its 480x320 and stretched the same way, so the menus' coordinates land
     * where they do on the PVR. (The *_VERSUS PNG twins are not this: they
     * are other, smaller pictures -- 256 square, an orange backdrop -- and
     * the PVR's 512 art is kept.) */
    if (PortTextureQuality >= 1) {
        const char *base = strrchr(stem, '/') ? strrchr(stem, '/') + 1 : stem;

        if (_stricmp(base, "FE_METAL_BG") == 0) {
            for (e = 0; e < 2; e++) {
                snprintf(full, sizeof(full), "%s/Textures/%s%s", root, base,
                         e ? ".PNG" : ".png");
                if (try_one(full, out)) {
                    if (out->width >= 480 && out->height >= 320
                        && fit_twin(out, 480, 320, 512, 512))
                        return 1;
                    free(out->rgba);
                    memset(out, 0, sizeof(*out));
                }
            }
        }
    }

    if (PortTextureQuality >= 1 && strncmp(stem, "MKFONT_", 7) == 0) {
        char big[300];
        size_t k = strlen(stem);

        if (k >= 2 && stem[k - 2] == '_' && stem[k - 1] >= '0' && stem[k - 1] <= '9')
            snprintf(big, sizeof(big), "%.*s_IPAD%s", (int)(k - 2), stem, stem + k - 2);
        else
            snprintf(big, sizeof(big), "%s_IPAD", stem);
        for (e = 0; e < 2; e++) {
            snprintf(full, sizeof(full), "%s/Textures/%s%s", root, big,
                     e ? ".png" : ".PNG");
            if (try_one(full, out))
                return 1;
        }
    }

    for (e = 0; e < (int)(sizeof(exts) / sizeof(exts[0])); e++) {
        for (d = 0; d < (int)(sizeof(dirs) / sizeof(dirs[0])); d++) {
            if (ext[e] == NULL)
                snprintf(full, sizeof(full), "%s/%s%s", root, dirs[d], path);
            else
                snprintf(full, sizeof(full), "%s/%s%s%s",
                         root, dirs[d], stem, ext[e]);
            if (try_one(full, out))
                return 1;
        }
    }
    return 0;
}

/* Port, not in the binary: SIN LIMITE's upscale of the small sheets.
 *
 * The HUD is drawn from tiny sheets -- DANGER.PNG is 64x16, the timer's
 * COUNTDOWNFONT 128 square, NAMES_FONT and HUD_TPAGE (the bars, the round
 * medallion) 256 -- uncompressed, with nothing bigger in either bundle (the
 * iPad .ipa's textures are byte-for-byte the iPhone's). Magnified by the
 * card's bilinear filter they go soft and blocky. So a sheet of at most 256
 * on its longer side is enlarged four times here, once, at load: Catmull-Rom
 * bicubic on premultiplied colour, and where the alpha is mostly hard
 * (text, bars, icons -- not smoke or glows) the edge is tightened back to
 * the width of a source pixel. The coordinates are 0..1, so nothing else
 * changes. */
static float cubic_w(float t)
{
    t = t < 0.0f ? -t : t;
    if (t < 1.0f) return 1.5f * t * t * t - 2.5f * t * t + 1.0f;
    if (t < 2.0f) return -0.5f * t * t * t + 2.5f * t * t - 4.0f * t + 2.0f;
    return 0.0f;
}

static int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

/* The top-left cw x ch of img, resampled to dw x dh (Catmull-Rom, edges
 * clamped, straight colour: the sheets this serves are opaque). 0 on no
 * memory, img untouched. */
static int fit_twin(LimeImage *img, int cw, int ch, int dw, int dh)
{
    float *tmp = (float *)malloc((size_t)dw * ch * 4 * sizeof(float));
    uint8_t *out = (uint8_t *)malloc((size_t)dw * dh * 4);
    const int sw = img->width;
    int x, y, c, k;

    if (!tmp || !out) { free(tmp); free(out); return 0; }
    for (y = 0; y < ch; y++)
        for (x = 0; x < dw; x++) {
            float sx = (x + 0.5f) * cw / dw - 0.5f, acc[4] = { 0, 0, 0, 0 };
            int x0 = (int)(sx < 0 ? sx - 1 : sx);
            for (k = -1; k <= 2; k++) {
                float wt = cubic_w(sx - (float)(x0 + k));
                const uint8_t *q = img->rgba + ((size_t)y * sw + clampi(x0 + k, 0, cw - 1)) * 4;
                for (c = 0; c < 4; c++) acc[c] += q[c] * wt;
            }
            for (c = 0; c < 4; c++) tmp[((size_t)y * dw + x) * 4 + c] = acc[c];
        }
    for (y = 0; y < dh; y++) {
        float sy = (y + 0.5f) * ch / dh - 0.5f;
        int y0 = (int)(sy < 0 ? sy - 1 : sy);
        for (x = 0; x < dw; x++) {
            float acc[4] = { 0, 0, 0, 0 };
            for (k = -1; k <= 2; k++) {
                float wt = cubic_w(sy - (float)(y0 + k));
                const float *q = tmp + ((size_t)clampi(y0 + k, 0, ch - 1) * dw + x) * 4;
                for (c = 0; c < 4; c++) acc[c] += q[c] * wt;
            }
            for (c = 0; c < 4; c++)
                out[((size_t)y * dw + x) * 4 + c] = (uint8_t)(acc[c] < 0.0f ? 0.0f
                    : (acc[c] > 255.0f ? 255.0f : acc[c] + 0.5f));
        }
    }
    free(tmp);
    free(img->rgba);
    img->rgba = out;
    img->width = dw;
    img->height = dh;
    return 1;
}

/* The two passes work on rows, each writing only its own, so they go to
 * every core (runtime/lime/par.c) with the same result as one thread. */
typedef struct {
    const float *pm;
    float *tmp;
    uint8_t *out;
    int w, h, W, S, sharpen;
} Upscale;

static void upscale_across(void *vctx, int lo, int hi)
{
    const Upscale *U = (const Upscale *)vctx;
    int x, y, c, k;

    for (y = lo; y < hi; y++)
        for (x = 0; x < U->W; x++) {
            float sx = (x + 0.5f) / U->S - 0.5f, acc[4] = { 0, 0, 0, 0 };
            int x0 = (int)(sx < 0 ? sx - 1 : sx);
            for (k = -1; k <= 2; k++) {
                float wt = cubic_w(sx - (float)(x0 + k));
                const float *q = U->pm + ((size_t)y * U->w + clampi(x0 + k, 0, U->w - 1)) * 4;
                for (c = 0; c < 4; c++) acc[c] += q[c] * wt;
            }
            for (c = 0; c < 4; c++) U->tmp[((size_t)y * U->W + x) * 4 + c] = acc[c];
        }
}

static void upscale_down(void *vctx, int lo, int hi)
{
    const Upscale *U = (const Upscale *)vctx;
    int x, y, c, k;

    for (y = lo; y < hi; y++) {
        float sy = (y + 0.5f) / U->S - 0.5f;
        int y0 = (int)(sy < 0 ? sy - 1 : sy);
        for (x = 0; x < U->W; x++) {
            float acc[4] = { 0, 0, 0, 0 }, a;
            uint8_t *o = U->out + ((size_t)y * U->W + x) * 4;
            for (k = -1; k <= 2; k++) {
                float wt = cubic_w(sy - (float)(y0 + k));
                const float *q = U->tmp + ((size_t)clampi(y0 + k, 0, U->h - 1) * U->W + x) * 4;
                for (c = 0; c < 4; c++) acc[c] += q[c] * wt;
            }
            a = acc[3];
            if (U->sharpen) {            /* a source pixel's ramp -> a quarter of it */
                a = (a - 127.5f) * 2.5f + 127.5f;
            }
            a = a < 0.0f ? 0.0f : (a > 255.0f ? 255.0f : a);
            for (c = 0; c < 3; c++) {
                float v = acc[3] > 0.5f ? acc[c] / (acc[3] / 255.0f) : 0.0f;
                o[c] = (uint8_t)(v < 0.0f ? 0.0f : (v > 255.0f ? 255.0f : v + 0.5f));
            }
            o[3] = (uint8_t)(a + 0.5f);
        }
    }
}

static void upscale_small(LimeImage *img)
{
    const int S = 4, w = img->width, h = img->height;
    const int W = w * S, H = h * S;
    float *pm, *tmp;
    uint8_t *out;
    long hard = 0, n = (long)w * h;
    int c, k, sharpen;
    Upscale U;

    if (w <= 0 || h <= 0 || (w > 256 || h > 256) || (w < 8 && h < 8))
        return;
    for (k = 0; k < n; k++) {
        uint8_t a = img->rgba[k * 4 + 3];
        hard += (a < 24 || a > 231);
    }
    sharpen = hard * 10 >= n * 9;        /* 90% of the pixels hard */

    pm  = (float *)malloc((size_t)n * 4 * sizeof(float));
    tmp = (float *)malloc((size_t)W * h * 4 * sizeof(float));
    out = (uint8_t *)malloc((size_t)W * H * 4);
    if (!pm || !tmp || !out) { free(pm); free(tmp); free(out); return; }

    for (k = 0; k < n; k++) {
        float a = img->rgba[k * 4 + 3] / 255.0f;
        for (c = 0; c < 3; c++) pm[k * 4 + c] = img->rgba[k * 4 + c] * a;
        pm[k * 4 + 3] = img->rgba[k * 4 + 3];
    }
    /* across, then down; samples at pixel centres, edges clamped */
    U.pm = pm; U.tmp = tmp; U.out = out;
    U.w = w; U.h = h; U.W = W; U.S = S; U.sharpen = sharpen;
    lime_par_for(h, upscale_across, &U);
    lime_par_for(H, upscale_down, &U);
    free(pm); free(tmp); free(img->rgba);
    img->rgba = out;
    img->width = W;
    img->height = H;
}

/* Port, not in the binary: the loading screens' budget. The device ran one
 * step of FEInit_LoadABit / GameInit_LoadABit a frame (52 for a fight), so a
 * load took at least 52 frames however fast the steps were. The port runs
 * steps until 100 ms of the frame are spent -- the loading screen still
 * moves, at 10 frames a second or better -- and then draws. At 50 ms the
 * draw and the wait for the screen's refresh took a fifth of every load;
 * at 100 ms about a tenth. lime_port_load_more(1) starts the frame's clock;
 * (0) says whether another step fits. */
static double g_load_start;              /* 0 = no load running */

int lime_port_load_more(int first)
{
    static double t0;

    if (first) {
        t0 = plat_time();
        if (g_load_start == 0.0)
            g_load_start = t0;
        return 1;
    }
#ifdef UMK3_GODOT
    {   /* there is no loading screen to move there: the load goes on to its
         * end, but in short pieces behind the first screen, which is alive */
        extern int godot_booted, godot_hold;
        return godot_booted || !godot_hold || plat_time() - t0 < 0.012;
    }
#endif
    return plat_time() - t0 < 0.100;
}

/* The end of a load: its time goes to the log ("loading: fight 1.23 s"). */
void lime_port_load_done(const char *what)
{
    if (g_load_start != 0.0)
        printf("loading: %s %.2f s\n", what, plat_time() - g_load_start);
    g_load_start = 0.0;
}

/* armv7 0x000670a0 keeps the texture's own name in its first 0x40 bytes:
 * sprintf("res/Textures/%s"), the last three characters replaced by "pvr"
 * (the PNG branch puts "pvr" back before the copy too), then
 *
 *      tex->field50 = IsTextureFullBrightPath(tex)        0x67226
 *
 * which is the flag LIME_RenderMeshSingle reads to skip the vertex lighting.
 * It used to stay 0, so every full-bright texture was lit. The binary's
 * strcpy has no bound; this one stops at the field. */
int IsTextureFullBrightPath(const char *path);       /* RenderMesh.c */

static void tex_set_name(TEXTURE *t, const char *path)
{
    char buf[0x80];
    size_t n;

    snprintf(buf, sizeof buf, "res/Textures/%s", path);
    n = strlen(buf);
    if (n >= 3)
        memcpy(buf + n - 3, "pvr", 3);
    snprintf((char *)t->_pad00, sizeof t->_pad00, "%s", buf);
    t->field50 = IsTextureFullBrightPath((const char *)t->_pad00);
}

#ifdef _WIN32
#define MIP_API __stdcall
#else
#define MIP_API
#endif
/* An image into GL object `name`, at the quality set now. */
static void tex_upload(GLuint name, LimeImage *img)
{
    static int mip_tried;
    static void (MIP_API *gen_mip)(GLenum);

    glBindTexture(GL_TEXTURE_2D, name);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    /* No wrap mode, on purpose. Every glTexParameteri in the binary (PVRTexture
     * createGLTexture, Texture2D initWithData, seven calls in all) sets the
     * filters or GENERATE_MIPMAP and none sets GL_TEXTURE_WRAP_S/T, so every
     * texture keeps the default GL_REPEAT -- and the font depends on it: a
     * glyph on the second atlas page has a V past 1.0 (J is at 2504 of 2048),
     * which REPEAT folds onto the second sheet. This used to set GL_CLAMP,
     * and J, Á and Ñ drew as nothing: "UGAR" for JUGAR. */
    if (PortTextureQuality >= 2) {
        /* MAX: mipmaps (GL_GENERATE_MIPMAP, GL 1.4) and the largest
         * anisotropy the card offers (EXT_texture_filter_anisotropic) */
        static float aniso = -1.0f;

        if (aniso < 0.0f) {
            const char *x = (const char *)glGetString(GL_EXTENSIONS);
            aniso = 0.0f;
            if (x && strstr(x, "GL_EXT_texture_filter_anisotropic"))
                glGetFloatv(0x84FF, &aniso);   /* MAX_TEXTURE_MAX_ANISOTROPY */
        }
        /* the card builds them (glGenerateMipmap, GL 3.0, after the
         * upload, below); without it the driver's GENERATE_MIPMAP, which
         * some drivers do on the CPU -- a second of every SIN LIMITE load */
        if (!mip_tried) {
            mip_tried = 1;
            gen_mip = (void (MIP_API *)(GLenum))plat_gl_proc("glGenerateMipmap");
        }
        if (!gen_mip)
            glTexParameteri(GL_TEXTURE_2D, 0x8191, GL_TRUE);  /* GENERATE_MIPMAP */
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                        GL_LINEAR_MIPMAP_LINEAR);
        if (aniso > 1.0f)
            glTexParameterf(GL_TEXTURE_2D, 0x84FE, aniso);  /* MAX_ANISOTROPY */
    } else {                            /* a texture MAX made, again lower */
        glTexParameteri(GL_TEXTURE_2D, 0x8191, GL_FALSE);
        glTexParameterf(GL_TEXTURE_2D, 0x84FE, 1.0f);
    }
#ifdef UMK3_GODOT
    if (img->bc) {
        rgl_tex_bc7(img->width, img->height, img->bc, img->rgba, img->bump, img->avg);
        return;
    }
#endif
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, img->width, img->height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, img->rgba);
    if (PortTextureQuality >= 2 && gen_mip)
        gen_mip(GL_TEXTURE_2D);
}

/* ------------------------------------------------ textures read ahead
 *
 * Port, not in the binary. The boot loads every fighter's sheets for the
 * select screen, one after another on the game's thread: 35-370 ms each,
 * about five seconds (measured 2026-11-05). The sheets a boot took long
 * over are written to umk3-preload.txt beside the game; the next boot reads
 * and decodes them on threads of their own from its first moment, in the
 * order it will ask for them, and load_texture takes each one ready, only
 * the upload left to do. A list that no longer matches costs nothing but
 * the reading: what is not asked for is freed once the menus are up. */
#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#include <sched.h>
#include <unistd.h>
#endif

/* 0.5.2: 160 filled with the HD mods' sheets (a boot asks for over a
 * thousand), and the rest were read on the game's thread again. The
 * threads keep at most PF_AHEAD pictures ahead of the last one taken and
 * at most PF_BYTES of pixels read and not taken (a 4096x4096 HD sheet is
 * 64 MB), so a long list does not hold gigabytes at once. */
#define PF_MAX 1024
#define PF_AHEAD 128
#ifdef UMK3_GODOT
#define PF_SLOW 0.001                   /* most of a boot is hundreds of small ones */
#else
#define PF_SLOW 0.015
#endif
#define PF_BYTES ((long long)768 << 20)
static struct pf {
    char      path[96];
    LimeImage img;
    int       ok;
    volatile int state;                 /* 0 waiting, 1 reading, 2 done, 3 taken */
} g_pf[PF_MAX];
static int g_pf_n, g_pf_on;
static volatile int g_pf_next;
static volatile int g_pf_taken = -1;   /* the furthest one taken */
static volatile int g_pf_stop;
static volatile long long g_pf_bytes;  /* read ahead, not taken yet */
static char g_pf_file[1200];
static char g_pf_seen[PF_MAX][96];      /* this boot's slow ones, to write */
static int g_pf_seen_n, g_pf_recording;

void st_heap_this_thread(void);        /* savestate.c */

static void pf_work(void)
{
    st_heap_this_thread();              /* the pixels are no state */
    for (;;) {
        int i = __atomic_fetch_add(&g_pf_next, 1, __ATOMIC_SEQ_CST);
        struct pf *p;

        if (i >= g_pf_n)
            return;
        while ((i > __atomic_load_n(&g_pf_taken, __ATOMIC_ACQUIRE) + PF_AHEAD
                || (__atomic_load_n(&g_pf_bytes, __ATOMIC_ACQUIRE) > PF_BYTES
                    && i > __atomic_load_n(&g_pf_taken, __ATOMIC_ACQUIRE) + 1))
               && !__atomic_load_n(&g_pf_stop, __ATOMIC_ACQUIRE)) {
#ifdef _WIN32
            Sleep(2);
#else
            usleep(2000);
#endif
        }
        if (__atomic_load_n(&g_pf_stop, __ATOMIC_ACQUIRE))
            return;
        p = &g_pf[i];
        {   /* the game's thread may have taken it to read itself */
            int want = 0;
            if (!__atomic_compare_exchange_n(&p->state, &want, 1, 0,
                                             __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST))
                continue;
        }
        memset(&p->img, 0, sizeof p->img);
        g_bc7_may = 1;
        p->ok = load_rgba(p->path, &p->img);
        g_bc7_may = 0;
        if (p->ok && !p->img.bc && PortTextureQuality >= 2 && strncmp(p->path, "extra:", 6) != 0)
            upscale_small(&p->img);
        if (p->ok)
            __atomic_fetch_add(&g_pf_bytes, (long long)p->img.width * p->img.height * 4,
                               __ATOMIC_SEQ_CST);
        __atomic_store_n(&p->state, 2, __ATOMIC_RELEASE);
    }
}

#ifdef _WIN32
static DWORD WINAPI pf_thread(LPVOID a)
{
    (void)a;
#ifdef UMK3_GODOT                       /* its screens move meanwhile */
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
#endif
    pf_work();
    return 0;
}
#else
static void *pf_thread(void *a) { (void)a; pf_work(); return NULL; }
#endif

/* the list read and the threads started; `dir` is the game's folder */
void lime_tex_prefetch_start(const char *dir)
{
    char line[128];
    FILE *f;
    int i, n;

    snprintf(g_pf_file, sizeof g_pf_file, "%sumk3-preload.txt", dir ? dir : "");
    g_pf_recording = 1;
    if ((f = fopen(g_pf_file, "r")) == NULL)
        return;
    while (g_pf_n < PF_MAX && fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        if (line[0])
            snprintf(g_pf[g_pf_n++].path, sizeof g_pf[0].path, "%s", line);
    }
    fclose(f);
    if (!g_pf_n)
        return;
    g_pf_on = 1;
#ifdef _WIN32
    {
        SYSTEM_INFO si;
        GetSystemInfo(&si);
        n = (int)si.dwNumberOfProcessors - 1;
    }
#else
    n = (int)sysconf(_SC_NPROCESSORS_ONLN) - 1;
#endif
#ifdef UMK3_GODOT
    n = n / 3;                          /* more of them and Godot's own frames wait for memory */
    if (n > 12) n = 12;
#else
    if (n > 8) n = 8;
#endif
    if (n < 1) n = 1;
    for (i = 0; i < n; i++) {
#ifdef _WIN32
        HANDLE t = CreateThread(NULL, 1 << 20, pf_thread, NULL, 0, NULL);
        if (t) CloseHandle(t);
#else
        pthread_t t;
        if (pthread_create(&t, NULL, pf_thread, NULL) == 0)
            pthread_detach(t);
#endif
    }
    printf("textures: %d read ahead on %d threads\n", g_pf_n, n);
}

/* 1 and the image when `path` was read ahead (waiting for it if a thread
 * has it now) */
static int pf_take(const char *path, LimeImage *img, int *ok)
{
    int i;

    if (!g_pf_on)
        return 0;
    for (i = 0; i < g_pf_n; i++)
        if (g_pf[i].state != 3 && strcmp(g_pf[i].path, path) == 0)
            break;
    if (i == g_pf_n)
        return 0;
    while (__atomic_load_n(&g_pf[i].state, __ATOMIC_ACQUIRE) != 2) {
        {
            /* not started (or a thread holds it back, PF_AHEAD): this
             * thread reads it, and the threads skip it */
            int want = 0;
            if (__atomic_compare_exchange_n(&g_pf[i].state, &want, 1, 0,
                                            __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) {
                if (i > g_pf_taken)     /* the threads may go on past it */
                    __atomic_store_n(&g_pf_taken, i, __ATOMIC_RELEASE);
                return 0;
            }
        }
#ifdef UMK3_GODOT
        if (godot_breathe())
            continue;
#endif
#ifdef _WIN32
        Sleep(0);
#else
        sched_yield();
#endif
    }
    *img = g_pf[i].img;
    *ok = g_pf[i].ok;
    if (*ok)
        __atomic_fetch_sub(&g_pf_bytes, (long long)img->width * img->height * 4,
                           __ATOMIC_SEQ_CST);
    g_pf[i].state = 3;
    if (i > g_pf_taken)
        __atomic_store_n(&g_pf_taken, i, __ATOMIC_RELEASE);
    return 1;
}

/* a texture this boot took long over: on the list for the next */
static void pf_note(const char *path)
{
    int i;

    if (!g_pf_recording || !path || strlen(path) >= sizeof g_pf_seen[0]
            || path[0] == '@')          /* an added skin's: its number changes */
        return;
    for (i = 0; i < g_pf_seen_n; i++)
        if (strcmp(g_pf_seen[i], path) == 0)
            return;
    if (g_pf_seen_n < PF_MAX)
        snprintf(g_pf_seen[g_pf_seen_n++], sizeof g_pf_seen[0], "%s", path);
}

/* The menus are up: the list written for the next boot, and what was read
 * ahead and not asked for freed (once the threads are done with it). */
void lime_tex_prefetch_end(void)
{
    FILE *f;
    int i, same = g_pf_seen_n == g_pf_n;

    if (!g_pf_recording)
        return;
    g_pf_recording = 0;
    __atomic_store_n(&g_pf_stop, 1, __ATOMIC_RELEASE);
    for (i = 0; same && i < g_pf_n; i++)
        same = strcmp(g_pf_seen[i], g_pf[i].path) == 0;
    if (!same && g_pf_seen_n && (f = fopen(g_pf_file, "w")) != NULL) {
        for (i = 0; i < g_pf_seen_n; i++)
            fprintf(f, "%s\n", g_pf_seen[i]);
        fclose(f);
    }
    for (i = 0; i < g_pf_n; i++) {
        int s = __atomic_load_n(&g_pf[i].state, __ATOMIC_ACQUIRE);
        if (s == 2) {
            free(g_pf[i].img.rgba);
            g_pf[i].state = 3;
        }
    }
    g_pf_on = 0;
}

int lime_tex_read(const char *path, LimeImage *img)
{
    int ok;

    g_bc7_may = 1;                      /* tex_ahead.c's alone, for load_texture */
    ok = load_rgba(path, img);
    g_bc7_may = 0;
    if (!ok)
        return 0;
    if (PortTextureQuality >= 2 && !img->bc)
        upscale_small(img);
    return 1;
}

int lime_tex_have(const char *path)
{
    const TexEntry *e = tex_find(path);
    const char *dot = strrchr(path, '.');
    const size_t n = dot ? (size_t)(dot - path) : strlen(path);

    if (e)
        return !e->gone;
    /* or under the game's own spelling of it (tex_adopt): read again, it was
     * a second copy on the card, or a reading nobody took */
    for (e = path[0] == '@' ? g_textures : NULL; e; e = e->next)
        if (!e->gone && _strnicmp(e->path, path, n) == 0 && (e->path[n] == '.' || !e->path[n]))
            return 1;
    return 0;
}

/* **The skins' sheets are not kept for ever.** One of 4096x4096 is 85 MB of
 * the card's memory with its smaller copies, a fighter has several, and every
 * fight brought two more: a long session filled the card. After each fight's
 * load the sheets of skins not in it go, the oldest first, while all of them
 * take more than two fifths of the card (UMK3_TEX_MB says another figure, in
 * tests). The game may still hold the TEXTURE, so the entry and its name stay,
 * with one pixel; load_texture brings the picture back. */
static int g_tex_fight = 1;
static int g_ahead_n;                   /* loaded ahead and not asked for yet */

static long long tex_bytes(const TexEntry *e) { return (long long)e->w * e->h * (e->bc ? 4 : 16) / 3; }

#ifdef UMK3_GODOT
long long rgl_vk_card_bytes(void);      /* render/rgl_vk.c */
#else
static long long rgl_vk_card_bytes(void) { return 0; }  /* no limit: as it was */
#endif

void lime_tex_trim(void)
{
    const char *mb = getenv("UMK3_TEX_MB");
    long long all = 0, most = mb ? (long long)atoi(mb) << 20 : rgl_vk_card_bytes() * 2 / 5;
    int n = 0, count = 0;
    TexEntry *e, *old;

    for (e = g_textures; e; e = e->next, count++)
        all += tex_bytes(e);
    while (most > 0 && all > most) {
        for (e = g_textures, old = NULL; e; e = e->next)
            if (!e->gone && e->path[0] == '@' && e->path[1] == 'S' && e->used < g_tex_fight
                && (long long)e->w * e->h >= 256 * 256 && (!old || e->used < old->used))
                old = e;
        if (!old)
            break;
        {
            uint8_t clear[4] = { 0, 0, 0, 0 };
            LimeImage one;
            memset(&one, 0, sizeof one);
            one.width = one.height = 1;
            one.rgba = clear;
            all -= tex_bytes(old);
            tex_upload(old->tex.name, &one);
            old->w = old->h = 1;
            old->gone = 1;
            if (old->ahead) {
                old->ahead = 0;
                g_ahead_n--;
            }
            n++;
        }
    }
    printf("textures: %d, %lld MB of the card's %lld, %d let go\n", count, all >> 20, rgl_vk_card_bytes() >> 20, n);
    g_tex_fight++;
}

/* one let go of, under this name whatever its extension */
static TexEntry *tex_gone(const char *path)
{
    const char *dot = strrchr(path, '.');
    const size_t n = dot ? (size_t)(dot - path) : strlen(path);
    TexEntry *e;

    for (e = g_textures; e; e = e->next)
        if (e->gone && _strnicmp(e->path, path, n) == 0 && (e->path[n] == '.' || !e->path[n]))
            return e;
    return NULL;
}

/* tex_ahead.c: loaded under the name its list has. An added skin's sheets are
 * listed by their files (lower case, .png), so the game's first request for
 * one takes it over under its own name (tex_adopt). */

void lime_tex_ahead(const char *path)
{
    TexEntry *e;

    if (path[0] == '@' && (e = tex_gone(path)) != NULL) {
        limeLoadTexture(e->path, 0, 0);
        return;
    }
    if (!limeLoadTexture(path, 0, 0) || !(e = tex_find(path)) || e->ahead || path[0] != '@')
        return;
    e->ahead = 1;
    g_ahead_n++;
}

static TexEntry *tex_adopt(const char *path)
{
    const char *dot = strrchr(path, '.');
    const size_t n = dot ? (size_t)(dot - path) : strlen(path);
    TexEntry *e, **at;
    char *own;

    for (e = g_ahead_n > 0 ? g_textures : NULL; e; e = e->next) {
        const char *d = e->ahead ? strrchr(e->path, '.') : NULL;
        if (d && (size_t)(d - e->path) == n && _strnicmp(e->path, path, n) == 0)
            break;
    }
    if (!e || !(own = _strdup(path)))
        return NULL;
    for (at = &g_tex_hash[tex_hash(e->path)]; *at != e; at = &(*at)->hnext)
        ;
    *at = e->hnext;
    free(e->path);
    e->path = own;
    tex_set_name(&e->tex, path);
    e->hnext = g_tex_hash[tex_hash(path)];
    g_tex_hash[tex_hash(path)] = e;
    e->ahead = 0;
    g_ahead_n--;
    return e;
}

static TEXTURE *load_texture(const char *path, int a, int b)
{
    TexEntry *e;
    LimeImage img;
    GLuint name = 0;
    const double t_in = plat_time();

    (void)a; (void)b;
    if (path == NULL || *path == 0)
        return NULL;

    e = tex_find(path);
    if (!e)
        e = tex_adopt(path);
    if (e) {
        e->used = g_tex_fight;
        if (!e->gone)
            return &e->tex;
    }

#ifdef UMK3_GODOT
    godot_breathe();                    /* a load is hundreds of these */
#endif
    memset(&img, 0, sizeof(img));
    {
        int ok = 0;
        double t0 = plat_time();

        if (pf_take(path, &img, &ok)) {  /* read ahead (above) */
            if (!ok)
                return NULL;
            pf_note(path);
        } else if (tex_ahead_take(path, &img, &ok)) {   /* a fight's */
            if (!ok)
                return NULL;
        } else {
            int got;
            g_bc7_may = 1;
            got = load_rgba(path, &img);
            g_bc7_may = 0;
            if (!got) {
                if (getenv("LIME_TRACE_TEX"))
                    fprintf(stderr, "[tex] %s MISSING\n", path);
                return NULL;            /* the failure branch the engine has */
            }
            if (PortTextureQuality >= 2 && !img.bc)
                upscale_small(&img);
            if (plat_time() - t0 > PF_SLOW)
                pf_note(path);
            tex_ahead_missed(path, plat_time() - t0);
        }
    }
    if (getenv("LIME_TRACE_TEX"))
        fprintf(stderr, "[tex] %s %dx%d%s %.0f ms\n", path, img.width, img.height, img.bc ? " bc7" : "", (plat_time() - t_in) * 1000.0);

    if (e) {                            /* let go of, and wanted again */
        tex_upload(e->tex.name, &img);
        free(img.rgba);
        e->w = img.width;
        e->h = img.height;
        e->bc = img.bc;
        e->gone = 0;
        return &e->tex;
    }
    glGenTextures(1, &name);
    tex_upload(name, &img);
    free(img.rgba);

    /* The TEXTURE handed back is stored in 32-bit words of the binary's
     * layout -- a fighter's skin at +0x528 -- so it must be below 4 GB, as
     * any i686 block is. Not from limeMalloc's arena: a save state loaded
     * must not take the cache back (savestate.h); nor from the C library's
     * heap, above 4 GB on some 64-bit runs (tex_entry_alloc). Never freed;
     * see limeDeleteTexture. */
    e = (TexEntry *)tex_entry_alloc(sizeof(*e));
    if (e == NULL)
        return NULL;
    memset(e, 0, sizeof(*e));
    e->path = _strdup(path);
    e->tex.name = name;
    tex_set_name(&e->tex, path);
    e->w = img.width;
    e->h = img.height;
    e->bc = img.bc;
    e->used = g_tex_fight;
    tex_add(e);
    return &e->tex;
}

/* Port, not in the binary: a texture made in memory (the ONLINE screen's
 * metals, stone and ornaments, FrontEnd.c), kept under `key` as a file's
 * would be. `rgba` is copied; a second call with the same key returns the
 * first. A requality (below) finds no file by that name and leaves it. */
TEXTURE *limeTextureFromRGBA(const char *key, const unsigned char *rgba, int w, int h)
{
    TexEntry *e;
    LimeImage img;
    GLuint name = 0;

    if (key == NULL || rgba == NULL || w <= 0 || h <= 0)
        return NULL;
    e = tex_find(key);
    if (e)
        return &e->tex;
    memset(&img, 0, sizeof img);
    img.width = w;
    img.height = h;
    img.rgba = (uint8_t *)malloc((size_t)w * h * 4);
    if (img.rgba == NULL)
        return NULL;
    memcpy(img.rgba, rgba, (size_t)w * h * 4);
    glGenTextures(1, &name);
    tex_upload(name, &img);
    free(img.rgba);
    e = (TexEntry *)tex_entry_alloc(sizeof(*e));
    if (e == NULL)
        return NULL;
    memset(e, 0, sizeof(*e));
    e->path = _strdup(key);
    e->tex.name = name;
    e->w = w;
    e->h = h;
    tex_add(e);
    return &e->tex;
}

/* Port, not in the binary: a soft shadow under a key or button picture
 * (glyphs/), so it does not melt into the background. In its own canvas:
 * the picture a little smaller and up, the shadow below and right of it,
 * blurred. The game's own textures are left alone. */
void lime_glyph_shadow(uint8_t *px, int w, int h)
{
    const float s = 0.86f;
    int cw = (int)(w * s), ch = (int)(h * s);
    int ox = (w - cw) / 2 - w / 50, oy = (h - ch) / 2 - h / 30;
    int dx = w * 3 / 100 + 1, dy = h * 5 / 100 + 1, r = w * 3 / 100 + 1;
    float *src = (float *)calloc((size_t)w * h * 4, sizeof(float));
    float *sa = (float *)calloc((size_t)w * h, sizeof(float));
    float *tb = (float *)calloc((size_t)w * h, sizeof(float));
    int x, y, i, pass;

    if (!src || !sa || !tb || cw <= 0 || ch <= 0) {
        free(src); free(sa); free(tb);
        return;
    }
    /* The picture scaled into place, premultiplied, bilinear. */
    for (y = 0; y < ch; y++)
        for (x = 0; x < cw; x++) {
            float fx = (x + 0.5f) * w / cw - 0.5f, fy = (y + 0.5f) * h / ch - 0.5f;
            int x0 = (int)fx, y0 = (int)fy, X = x + ox, Y = y + oy, c;
            float ax = fx - x0, ay = fy - y0, acc[4] = { 0, 0, 0, 0 };

            if (fx < 0) { x0 = 0; ax = 0; }
            if (fy < 0) { y0 = 0; ay = 0; }
            if (X < 0 || X >= w || Y < 0 || Y >= h)
                continue;
            for (i = 0; i < 4; i++) {
                int u = x0 + (i & 1), v = y0 + (i >> 1);
                float wt = ((i & 1) ? ax : 1 - ax) * ((i >> 1) ? ay : 1 - ay);
                const uint8_t *p;
                if (u >= w) u = w - 1;
                if (v >= h) v = h - 1;
                p = px + ((size_t)v * w + u) * 4;
                for (c = 0; c < 3; c++)
                    acc[c] += wt * p[c] * p[3] / (255.0f * 255.0f);
                acc[3] += wt * p[3] / 255.0f;
            }
            memcpy(src + ((size_t)Y * w + X) * 4, acc, sizeof acc);
        }
    /* Its alpha moved down and right, then a box blur three times. */
    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++) {
            int X = x - dx, Y = y - dy;
            sa[y * w + x] = X >= 0 && Y >= 0 ? src[((size_t)Y * w + X) * 4 + 3] : 0;
        }
    for (pass = 0; pass < 3; pass++) {
        for (y = 0; y < h; y++)
            for (x = 0; x < w; x++) {
                float t = 0;
                for (i = -r; i <= r; i++)
                    t += (x + i >= 0 && x + i < w) ? sa[y * w + x + i] : 0;
                tb[y * w + x] = t / (2 * r + 1);
            }
        for (y = 0; y < h; y++)
            for (x = 0; x < w; x++) {
                float t = 0;
                for (i = -r; i <= r; i++)
                    t += (y + i >= 0 && y + i < h) ? tb[(y + i) * w + x] : 0;
                sa[y * w + x] = t / (2 * r + 1);
            }
    }
    /* The picture over a black shadow. */
    for (i = 0; i < w * h; i++) {
        const float *p = src + (size_t)i * 4;
        float sh = sa[i] * 0.8f * (1 - p[3]), a = p[3] + sh;
        uint8_t *o = px + (size_t)i * 4;
        o[0] = (uint8_t)(a > 0 ? p[0] / a * 255.0f + 0.5f : 0);
        o[1] = (uint8_t)(a > 0 ? p[1] / a * 255.0f + 0.5f : 0);
        o[2] = (uint8_t)(a > 0 ? p[2] / a * 255.0f + 0.5f : 0);
        o[3] = (uint8_t)(a * 255.0f + 0.5f);
    }
    free(src); free(sa); free(tb);
}

/* Port, not in the binary: a picture the player added for the wide screens
 * (FrontEnd.c, the continue screens), from "aditional textures" beside the
 * game's res folder. Loaded once and kept, as the game's own. NULL when it
 * is not there. */
#ifdef UMK3_GODOT
const char *godot_base(const char *rel, char *out, size_t n);   /* platform/godot_host.c */
void godot_yield(void);
#endif

/* the file behind load_picture, decoded: on any thread */
static int read_picture(const char *file, const char *dir, LimeImage *img, char *full, size_t fulln)
{
    /* one of the game's own sheets: a mod's picture of the same name first,
     * as limeLoadTexture takes it (load_rgba) -- the moves list's portrait
     * is the select screen's, texture pack and all (Mary) */
    {
        char stem[256];
        const char *dot = strrchr(file, '.');
        size_t n = dot ? (size_t)(dot - file) : strlen(file);
        int got = 0;

        if (strcmp(dir, "Textures/") == 0 && n < sizeof stem) {
            memcpy(stem, file, n);
            stem[n] = 0;
            got = mods_find_texture(stem, full, fulln) && try_one(full, img);
        }
        /* a player's picture under "aditional textures" from a mod too, by
         * its path with '_' for '/': ESSENTIALS's noob_disabler_a0.png for
         * noob_disabler/a0.png, Noob Saibot's Disabler (Mary) */
        if (!got && strcmp(dir, "../aditional textures/") == 0 && n < sizeof stem) {
            size_t i;

            memcpy(stem, file, n);
            stem[n] = 0;
            for (i = 0; i < n; i++)
                if (stem[i] == '/' || stem[i] == '\\')
                    stem[i] = '_';
            got = strchr(file, '/') && mods_find_texture(stem, full, fulln) && try_one(full, img);
        }
#ifdef UMK3_GODOT
        if (!got && strncmp(file, "glyphs/", 7) == 0) {
            char rel[300];              /* this version's own buttons (tools/godot/glyphs.py) */
            snprintf(rel, sizeof rel, "../ui/%s", file);
            got = try_one(godot_base(rel, full, fulln), img);
        }
#endif
        if (!got) {
            snprintf(full, fulln, "%s/%s%s", lime_platform_asset_root(), dir, file);
            got = try_one(full, img);
        }
#ifdef UMK3_GODOT
        if (!got && strcmp(dir, "../aditional textures/") == 0) {
            char rel[300];              /* the one built into the game */
            snprintf(rel, sizeof rel, "textures/%s", file);
            got = try_one(godot_base(rel, full, fulln), img);
        }
#endif
        if (!got)
            return 0;
    }
    if (strncmp(file, "glyphs/", 7) == 0)
        lime_glyph_shadow(img->rgba, img->width, img->height);
    return 1;
}

/* "extra:<dir><file>", as the lists of what to read ahead keep it */
static int read_picture_key(const char *key, LimeImage *img)
{
    static const char *const dirs[] = { "../aditional textures/", "Textures/" };
    char full[1200];
    size_t i;

    for (i = 0; i < 2; i++)
        if (strncmp(key + 6, dirs[i], strlen(dirs[i])) == 0)
            return read_picture(key + 6 + strlen(dirs[i]), dirs[i], img, full, sizeof full);
    return 0;
}

static TEXTURE *load_picture(const char *file, const char *dir)
{
    char key[300], full[1200];
    TexEntry *e;
    LimeImage img;
    GLuint name = 0;

    snprintf(key, sizeof key, "extra:%s%s", dir, file);
    e = tex_find(key);
    if (e)
        return &e->tex;
    memset(&img, 0, sizeof(img));
    {
        int ok = 0;
        const double t0 = plat_time();

        full[0] = 0;
        if (pf_take(key, &img, &ok) || tex_ahead_take(key, &img, &ok)) {
            if (!ok)
                return NULL;
            pf_note(key);
        } else {
            if (!read_picture(file, dir, &img, full, sizeof full))
                return NULL;
            if (plat_time() - t0 > PF_SLOW)
                pf_note(key);
        }
    }
    glGenTextures(1, &name);
    tex_upload(name, &img);
    free(img.rgba);
    e = (TexEntry *)tex_entry_alloc(sizeof(*e));
    if (e == NULL)
        return NULL;
    memset(e, 0, sizeof(*e));
    e->path = _strdup(key);
    e->tex.name = name;
    tex_set_name(&e->tex, file);
    e->w = img.width;
    e->h = img.height;
    tex_add(e);
    printf("extra texture: %s (%dx%d)\n", full[0] ? full : key, img.width, img.height);
    return &e->tex;
}

TEXTURE *lime_load_extra_texture(const char *file)
{
    return load_picture(file, "../aditional textures/");
}

/* Port: a picture under "aditional textures" read again from its file --
 * one the game itself wrote over (EXTRAS > PALETAS PERSONALIZADAS' photos,
 * custom_palettes.c) -- into the same texture; loaded as new when it was
 * not. NULL when there is no such file. */
TEXTURE *lime_extra_texture_reload(const char *file)
{
    char key[300], full[1200];
    TexEntry *e;
    LimeImage img;

    snprintf(key, sizeof key, "extra:../aditional textures/%s", file);
    e = tex_find(key);
    if (!e)
        return load_picture(file, "../aditional textures/");
    memset(&img, 0, sizeof img);
    snprintf(full, sizeof full, "%s/../aditional textures/%s", lime_platform_asset_root(), file);
    if (!try_one(full, &img))
        return &e->tex;
    tex_upload(e->tex.name, &img);
    e->w = img.width;
    e->h = img.height;
    free(img.rgba);
    return &e->tex;
}

/* Port: one of the game's own pictures (res/Textures), kept the same way --
 * outside the game's memory, so loading it mid-fight changes nothing a
 * rollback snapshot holds (the moves list's portrait, GameCode.c). */
TEXTURE *lime_load_res_picture(const char *file)
{
    return load_picture(file, "Textures/");
}

/* Port, EXTRAS > MODS (FrontEnd.c): a mod's picture, as the launcher's
 * card shows it -- cover.png in its folder (preview.png before), NULL
 * when it has none */
TEXTURE *lime_load_mod_picture(const char *folder)
{
    static const char *const names[] = { "cover.png", "preview.png" };
    char dir[300];
    int i;

    if (!folder || strstr(folder, "..") || strchr(folder, '/') || strchr(folder, '\\'))
        return NULL;
    snprintf(dir, sizeof dir, "../mods/%s/", folder);
    for (i = 0; i < 2; i++) {
        TEXTURE *t = load_picture(names[i], dir);
        if (t)
            return t;
    }
    return NULL;
}

/* A texture lime_load_extra_texture gave: its picture's size. */
void lime_extra_texture_size(const TEXTURE *t, int *w, int *h)
{
    const TexEntry *e = (const TexEntry *)((const char *)t - offsetof(TexEntry, tex));

    *w = t ? e->w : 0;
    *h = t ? e->h : 0;
}

/* Port, not in the binary: the settings menu's TEXTURES (settings_menu.c).
 * Every texture loaded so far is loaded again at the quality set now, into
 * the same GL object, so what the game holds stays valid. Where the game
 * picks a file by quality (UseLOWAssets' _LOW sheets, the fighters'
 * _DIFFUSE_LITE skins, Players.c port_load_lite), the other file is taken:
 * `use_low` is UseLOWAssets as SetupFEScale now sets it. A _LOW sheet
 * becomes its full one and back; a LITE skin becomes the full one (and stays
 * so until the next start, as at load time going down is not undone). */
void lime_textures_requality(int use_low)
{
    static const char *const from[3] = { "_DIFFUSE2_LITE.", "_DIFFUSE_LITE2.",
                                         "_DIFFUSE_LITE." };
    static const char *const to[3]   = { "_DIFFUSE2.", "_DIFFUSE2.",
                                         "_DIFFUSE." };
    TexEntry *e;
    int n = 0;

    for (e = g_textures; e; e = e->next) {
        char file[300], *low, *dot;
        LimeImage img;
        int i, got = 0;

        memset(&img, 0, sizeof(img));
        snprintf(file, sizeof file, "%s", e->path);
        low = strstr(file, "_LOW.");
        if (!use_low) {
            if (low)                        /* _LOW sheet -> the full one */
                memmove(low, low + 4, strlen(low + 4) + 1);
            for (i = 0; i < 3 && PortTextureQuality > 0; i++) {
                char *hit = strstr(file, from[i]);
                if (hit) {
                    char big[300];
                    snprintf(big, sizeof big, "%.*s%s%s", (int)(hit - file),
                             file, to[i], hit + strlen(from[i]));
                    got = load_rgba(big, &img);
                    break;
                }
            }
        } else if (!low && (dot = strrchr(file, '.')) != NULL
                   && strlen(file) + 5 < sizeof file) {
            char lo[300];                   /* the full sheet -> its _LOW */
            snprintf(lo, sizeof lo, "%.*s_LOW%s", (int)(dot - file), file, dot);
            got = load_rgba(lo, &img);
        }
        if (!got && !load_rgba(file, &img))
            continue;
        if (PortTextureQuality >= 2)
            upscale_small(&img);
        tex_upload(e->tex.name, &img);
        e->w = img.width;
        e->h = img.height;
        free(img.rgba);
        n++;
    }
    printf("textures: %d loaded again at quality %d\n", n, PortTextureQuality);
}

void limeDeleteTexture(TEXTURE *tex)
{
    /* Kept: the menus delete and reload the same sheets between screens, and
     * dropping the GL object each time would undo the cache above. The whole
     * set goes when the process does. */
    (void)tex;
}


/* ------------------------------------------------------------ blend state */

void limeEnableAlphaBlending_Additive(void)
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
}

void limeEnableAlphaBlending_Basic(void)
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void limeDisableAlphaBlending(void)
{
    glDisable(GL_BLEND);
}


/* ------------------------------------------------------------------- 2D */

void limeSet2DDrawing(void)
{
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    /* Y increases downward: the origin is the top-left corner, which is where
     * the front end puts (0,0) -- FE_Y(24) is 24 pixels below the top. */
    glOrtho(0.0, (double)g_screen_w, (double)g_screen_h, 0.0, -1.0, 1.0);

    /* **MODULATE, explicitly.** The front end colours its text by handing the
     * sprite call a row of `mmfontcol` and letting it multiply against a white
     * glyph -- that is how "More Games" comes out red while the other four are
     * white, and how a held entry turns yellow. Under GL_REPLACE the texture
     * wins, the vertex colour is discarded, and every string draws white,
     * which is exactly what this was doing.
     *
     * The spec's default is MODULATE, which is why this looked unnecessary. It
     * is not: nothing says what the last thing to touch the texture unit left
     * behind. The original does not rely on the default either -- Particles.c
     * sets it by hand, and so does runtime/main.c. This was the one draw path
     * that assumed. */
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    /* The rest of armv7 0x00066da0: cull off, modelview reset -- and nothing
     * else. The binary does NOT touch the depth test, texturing or blending
     * here; this used to disable the first and enable the other two. Each
     * sprite enables texturing for itself (below), and the callers set
     * blending and depth as they want them -- FE_Task_Main_Menu, for one,
     * calls limeEnableAlphaBlending_Basic just before this. */
    glDisable(GL_CULL_FACE);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

/* --------------------------------------------------------------------- 3D */

extern float limeSidewaysMat[16];

/* **The port's stand-in for holding the phone sideways.** Not in the binary.
 *
 * On the iPhone GL draws onto the PORTRAIT panel and the game turns itself onto
 * it: the binary's limeSet2DDrawing is `limeSidewaysMat * glOrthof(0, 480,
 * 320, 0)`, and LIMEDS_Set3dMode is `perspective * limeSidewaysMat`, with
 * limeSidewaysMat = RotMatrixZ(-pi/2) from limeBegin.
 *
 * This window is already landscape, so limeSet2DDrawing above draws the ortho
 * with no rotation at all -- which is the iPhone's image with the panel's
 * rotation undone. The 3D path has to undo the same rotation, or the 0.6
 * aspect lands on the wrong axis. LIMEDS_Set3dMode calls this right after its
 * projection glLoadIdentity, so the stack becomes
 *
 *      inverse(limeSidewaysMat) * perspective * limeSidewaysMat
 *
 * A rotation's inverse is its transpose. limeSidewaysMat is the identity when
 * the device is not sideways, and then this is a no-op. */
void limePortDisplayRotation(void)
{
    const float *s = limeSidewaysMat;
    float t[16] = {
        s[0], s[4], s[8],  0.0f,
        s[1], s[5], s[9],  0.0f,
        s[2], s[6], s[10], 0.0f,
        0.0f, 0.0f, 0.0f,  1.0f,
    };

    glMultMatrixf(t);
}

/* armv7 0x00065e54 / 0x00065e60 / 0x0006699c. */
void limeEnableDepthWrites(void)  { glDepthMask(GL_TRUE); }
void limeDisableDepthWrites(void) { glDepthMask(GL_FALSE); }
void limeGetCurrentModelMatrix(float *out)
{
    glGetFloatv(GL_MODELVIEW_MATRIX, out);
}

void limeEnableDepthTest(void)  { glEnable(GL_DEPTH_TEST); }
void limeDisableDepthTest(void) { glDisable(GL_DEPTH_TEST); }
void limeClearDepthBuffer(void) { glClear(GL_DEPTH_BUFFER_BIT); }

/* armv7 0x00066e68: glColorMask on the four arguments, each `uxtb`-narrowed.
 * The game calls it as (1, 1, 1, 0) -- colour on, ALPHA off -- around the
 * passes that must not disturb destination alpha. It used to take one int and
 * force alpha on, so that call wrote alpha. */
void limeSetColourMask(long r, long g, long b, long a)
{
    glColorMask((GLboolean)(unsigned char)r, (GLboolean)(unsigned char)g,
                (GLboolean)(unsigned char)b, (GLboolean)(unsigned char)a);
}


/* --------------------------------------------------------------- sprites */

/* Port, not in the binary: the edge clamp.
 *
 * Every texture keeps GL_REPEAT, as in the binary (see limeLoadTexture), and
 * with linear filtering a draw that reaches a texture's edge then blends in
 * the OPPOSITE edge. Art with a transparent or black margin -- a select-screen
 * portrait is u 0..1 with its right part empty -- shows that as a 1-pixel
 * light line along the edge at PC resolutions. A draw whose texture
 * coordinates all stay inside 0..1 never needs REPEAT, so it is drawn with
 * CLAMP_TO_EDGE and REPEAT is put back after; a draw that runs past 1.0 (the
 * font's second sheet, a tiled stage floor) keeps REPEAT untouched.
 *
 * `uv` is the first U, `stride` the distance between vertices in floats;
 * `idx` the indices drawn, or NULL for vertices 0..n-1. Returns whether it
 * clamped, for lime_port_edge_restore. */
#define EDGE_EPS 0.0001f

static int edge_clamp_if_inside(float u0, float u1, float v0, float v1)
{
    if (u0 < -EDGE_EPS || u1 > 1.0f + EDGE_EPS ||
        v0 < -EDGE_EPS || v1 > 1.0f + EDGE_EPS)
        return 0;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, 0x812F);  /* CLAMP_TO_EDGE */
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, 0x812F);
    return 1;
}

int lime_port_edge_clamp(const float *uv, int stride,
                         const unsigned short *idx, int n)
{
    float u0 = 1e30f, u1 = -1e30f, v0 = 1e30f, v1 = -1e30f;
    int i;

    if (uv == NULL || n <= 0)
        return 0;
    for (i = 0; i < n; i++) {
        const float *t = uv + (size_t)(idx ? idx[i] : i) * (size_t)stride;
        if (t[0] < u0) u0 = t[0];
        if (t[0] > u1) u1 = t[0];
        if (t[1] < v0) v0 = t[1];
        if (t[1] > v1) v1 = t[1];
    }
    return edge_clamp_if_inside(u0, u1, v0, v1);
}

void lime_port_edge_restore(int clamped)
{
    if (!clamped)
        return;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
}

static void quad(TEXTURE *page, float x, float y, float w, float h,
                 float u, float v, float du, float dv,
                 const float *colour, float angle)
{
    const float r = colour ? colour[0] : 1.0f;
    const float g = colour ? colour[1] : 1.0f;
    const float b = colour ? colour[2] : 1.0f;
    const float a = colour ? colour[3] : 1.0f;

    if (page == NULL)
        return;

    /* armv7 0x00065e7c: depth writes off for the quad and back on after,
     * texturing switched on by the sprite itself. */
    glDepthMask(GL_FALSE);
    glEnable(GL_TEXTURE_2D);
    glColor4f(r, g, b, a);
    glBindTexture(GL_TEXTURE_2D, (GLuint)page->name);

    if (angle != 0.0f) {
        glPushMatrix();
        glTranslatef(x, y, 0.0f);
        glRotatef(angle, 0.0f, 0.0f, 1.0f);
        glTranslatef(-x, -y, 0.0f);
    }

    /* `du`/`dv` are extents, and a negative one mirrors -- the front end flips
     * a sprite that way rather than carrying a second texture. Adding the
     * extent to the origin handles both signs without a branch. */
    /* edge clamp, see lime_port_edge_clamp */
    const int clamp = edge_clamp_if_inside(du < 0.0f ? u + du : u,
                                           du < 0.0f ? u : u + du,
                                           dv < 0.0f ? v + dv : v,
                                           dv < 0.0f ? v : v + dv);
    glBegin(GL_QUADS);
        glTexCoord2f(u,      v);       glVertex2f(x,     y);
        glTexCoord2f(u + du, v);       glVertex2f(x + w, y);
        glTexCoord2f(u + du, v + dv);  glVertex2f(x + w, y + h);
        glTexCoord2f(u,      v + dv);  glVertex2f(x,     y + h);
    glEnd();

    lime_port_edge_restore(clamp);

    if (angle != 0.0f)
        glPopMatrix();

    glDepthMask(GL_TRUE);
    g_sprites++;
}

void limeDrawSprite(TEXTURE *page, float x, float y, float w, float h,
                    float u, float v, float du, float dv,
                    const float *colour)
{
    quad(page, x, y, w, h, u, v, du, dv, colour, 0.0f);
}

void limeDrawRotSpriteFromTopLeft(TEXTURE *page, float x, float y,
                                  float w, float h, float u, float v,
                                  float du, float dv, float angle,
                                  const float *colour)
{
    quad(page, x, y, w, h, u, v, du, dv, colour, angle);
}

void lime_platform_last_sprite(float *out8)
{
    /* The headless build records the last sprite so a test can inspect it.
     * Here the screen is the record. */
    memset(out8, 0, 8 * sizeof(float));
}

void limeFillRect(float x, float y, float w, float h,
                  float r, float g, float b, float a)
{
    /* armv7 0x000666ac: depth writes off, texturing off -- and LEFT off, the
     * next sprite turns it back on -- then depth writes back on. */
    glDepthMask(GL_FALSE);
    glColor4f(r, g, b, a);
    glDisable(GL_TEXTURE_2D);
    glBegin(GL_QUADS);
        glVertex2f(x,     y);
        glVertex2f(x + w, y);
        glVertex2f(x + w, y + h);
        glVertex2f(x,     y + h);
    glEnd();
    glDepthMask(GL_TRUE);
    g_fills++;
}

/* Port, not in the binary: limeFillRect with a colour at each corner -- top
 * left, top right, bottom right, bottom left, four floats each -- for the
 * ONLINE screen's gradients (FrontEnd.c). The same state as limeFillRect. */
void limeFillRectGrad(float x, float y, float w, float h, const float *c)
{
    glDepthMask(GL_FALSE);
    glDisable(GL_TEXTURE_2D);
    glBegin(GL_QUADS);
        glColor4f(c[0], c[1], c[2], c[3]);     glVertex2f(x,     y);
        glColor4f(c[4], c[5], c[6], c[7]);     glVertex2f(x + w, y);
        glColor4f(c[8], c[9], c[10], c[11]);   glVertex2f(x + w, y + h);
        glColor4f(c[12], c[13], c[14], c[15]); glVertex2f(x,     y + h);
    glEnd();
    glDepthMask(GL_TRUE);
    g_fills++;
}


/* Port: a four-cornered shape, its corners (x, y pairs) in the order drawn
 * and a colour at each -- the select screen's slanted list bars. */
void limeFillQuadGrad(const float *xy, const float *c)
{
    int i;

    glDepthMask(GL_FALSE);
    glDisable(GL_TEXTURE_2D);
    glBegin(GL_QUADS);
    for (i = 0; i < 4; i++) {
        glColor4f(c[i * 4], c[i * 4 + 1], c[i * 4 + 2], c[i * 4 + 3]);
        glVertex2f(xy[i * 2], xy[i * 2 + 1]);
    }
    glEnd();
    glDepthMask(GL_TRUE);
    g_fills++;
}

/* Port: the same with a picture in it, `uv` its corners' places there -- the
 * bars' fire and eyes (hud_bars.c). */
void limeTexQuadGrad(TEXTURE *t, const float *xy, const float *uv, const float *c)
{
    int i;

    if (t == NULL)
        return;
    glDepthMask(GL_FALSE);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, (GLuint)t->name);
    glBegin(GL_QUADS);
    for (i = 0; i < 4; i++) {
        glColor4f(c[i * 4], c[i * 4 + 1], c[i * 4 + 2], c[i * 4 + 3]);
        glTexCoord2f(uv[i * 2], uv[i * 2 + 1]);
        glVertex2f(xy[i * 2], xy[i * 2 + 1]);
    }
    glEnd();
    glDepthMask(GL_TRUE);
}


/* The character models on the select screen go through the array pointers and
 * `glDrawElements`, all of which opengl32 provides unchanged. Nothing to add
 * here. */


/* ------------------------------------------------------- face-me sprites
 *
 * Billboards for the fight: blood drops, blood pools and Scorpion's spear.
 * Transcribed from the binary (`python tools/cd.py limeDrawFaceMeSprite
 * limeDrawFaceUpSprite limeDrawFaceMeSpriteWH`); the arithmetic is 2-lane
 * NEON there and is written out per lane here.
 *
 * `m` is FaceMeMatrix, the camera's rotation, so an offset run through
 * RotVector(m, ...) lies in the screen plane: the quad faces the viewer.
 *
 *   FaceMe / FaceUp (tex, m, x, y, z, u0, v0, du, dv, size, r, g, b, a)
 *     h      = size / 2
 *     base   = (x, y + h, z) for all four corners -- the quad sits ON the
 *              point, not around it
 *     corner = base + RotVector(m, offset), offsets in strip order
 *              FaceMe: (-h,-h,0) (+h,-h,0) (-h,+h,0) (+h,+h,0)
 *              FaceUp: (-h,-h,0) (+h,0,-h) (-h,0,+h) (+h,0,+h)
 *              -- FaceUp's first corner really is FaceMe's: the binary
 *              differs from FaceMe only in the last three offsets. Kept.
 *     uv     = (u0, 1-v0) (u0+du, 1-v0) (u0, 1-(v0+dv)) (u0+du, 1-(v0+dv))
 *     colour = rgba * 255 as bytes, the same for every corner
 *
 *   FaceMeWH (tex, m, x, y, z, u0, v0, du, dv, w, h, r, g, b, a, -, -)
 *     corner = (x, y, z) + RotVector(m, (0,0,0) (w,0,0) (0,h,0) (w,h,0))
 *              -- anchored at a corner, not centred
 *     uv     as above; colour as four FLOATS
 *     The two trailing arguments are stored by the one caller
 *     (RenderExtras) and never read.
 *
 * All three bind tex->name, enable GL_TEXTURE_2D, draw a 4-vertex
 * GL_TRIANGLE_STRIP from client arrays and disable GL_TEXTURE_2D; WH also
 * disables GL_VERTEX_ARRAY. The other client arrays are left enabled, as
 * on device.
 */
static void face_corner(const float *m, const float *base, float ox, float oy,
                        float oz, float *out)
{
    limeVECTOR3 in, r;

    in.x = ox; in.y = oy; in.z = oz;
    RotVector(m, &in, &r);
    out[0] = base[0] + r.x;
    out[1] = base[1] + r.y;
    out[2] = base[2] + r.z;
}

static void face_uv(float *uv, float u0, float v0, float du, float dv)
{
    uv[0] = u0;      uv[1] = 1.0f - v0;
    uv[2] = u0 + du; uv[3] = 1.0f - v0;
    uv[4] = u0;      uv[5] = 1.0f - (v0 + dv);
    uv[6] = u0 + du; uv[7] = 1.0f - (v0 + dv);
}

static void face_draw(TEXTURE *tex, const float *xyz, const float *uv,
                      const void *colour, GLenum colour_type)
{
    glBindTexture(GL_TEXTURE_2D, (GLuint)tex->name);
    glEnable(GL_TEXTURE_2D);
    glColorPointer(4, colour_type, 0, colour);
    glEnableClientState(GL_COLOR_ARRAY);
    glVertexPointer(3, GL_FLOAT, 0, xyz);
    glEnableClientState(GL_VERTEX_ARRAY);
    glTexCoordPointer(2, GL_FLOAT, 0, uv);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    {
        const int clamp = lime_port_edge_clamp(uv, 2, NULL, 4);
        if (!rb_nodraw())               /* a frame run again (rollback.c) */
            glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        lime_port_edge_restore(clamp);
    }
    glDisable(GL_TEXTURE_2D);
}

static void face_sprite(int up, TEXTURE *tex, const float *m,
                        float x, float y, float z,
                        float u0, float v0, float du, float dv, float size,
                        float r, float g, float b, float a)
{
    float h = size * 0.5f, base[3], xyz[12], uv[8];
    unsigned char rgba[16];
    int i;

    base[0] = x; base[1] = y + h; base[2] = z;
    face_corner(m, base, -h, -h, 0.0f, xyz + 0);
    if (up) {
        face_corner(m, base,  h, 0.0f, -h, xyz + 3);
        face_corner(m, base, -h, 0.0f,  h, xyz + 6);
        face_corner(m, base,  h, 0.0f,  h, xyz + 9);
    } else {
        face_corner(m, base,  h, -h, 0.0f, xyz + 3);
        face_corner(m, base, -h,  h, 0.0f, xyz + 6);
        face_corner(m, base,  h,  h, 0.0f, xyz + 9);
    }
    face_uv(uv, u0, v0, du, dv);

    /* vcvt.u32.f32: truncation toward zero, saturating at 0 */
    for (i = 0; i < 4; i++) {
        float c[4];
        int k;
        c[0] = r * 255.0f; c[1] = g * 255.0f; c[2] = b * 255.0f; c[3] = a * 255.0f;
        for (k = 0; k < 4; k++)
            rgba[i * 4 + k] = (unsigned char)(c[k] > 0.0f ? (unsigned)c[k] : 0u);
    }
    face_draw(tex, xyz, uv, rgba, GL_UNSIGNED_BYTE);
}

void limeDrawFaceMeSprite(TEXTURE *tex, const float *m, float x, float y, float z,
                          float u0, float v0, float du, float dv, float size,
                          float r, float g, float b, float a)
{
    face_sprite(0, tex, m, x, y, z, u0, v0, du, dv, size, r, g, b, a);
}

void limeDrawFaceUpSprite(TEXTURE *tex, const float *m, float x, float y, float z,
                          float u0, float v0, float du, float dv, float size,
                          float r, float g, float b, float a)
{
    face_sprite(1, tex, m, x, y, z, u0, v0, du, dv, size, r, g, b, a);
}

void limeDrawFaceMeSpriteWH(TEXTURE *tex, const float *m, float x, float y, float z,
                            float u0, float v0, float du, float dv,
                            float w, float h, float r, float g, float b, float a,
                            float unused0, float unused1)
{
    float base[3], xyz[12], uv[8], rgba[16];
    int i;

    (void)unused0; (void)unused1;
    base[0] = x; base[1] = y; base[2] = z;
    xyz[0] = x; xyz[1] = y; xyz[2] = z;
    face_corner(m, base, w,    0.0f, 0.0f, xyz + 3);
    face_corner(m, base, 0.0f, h,    0.0f, xyz + 6);
    face_corner(m, base, w,    h,    0.0f, xyz + 9);
    face_uv(uv, u0, v0, du, dv);
    for (i = 0; i < 4; i++) {
        rgba[i * 4 + 0] = r; rgba[i * 4 + 1] = g;
        rgba[i * 4 + 2] = b; rgba[i * 4 + 3] = a;
    }
    face_draw(tex, xyz, uv, rgba, GL_FLOAT);
    glDisableClientState(GL_VERTEX_ARRAY);
}

/* Port (palettes.c): a sheet of that stem in a mod or the game's files */
int port_tex_exists(const char *stem)
{
    static const char *const ext[] = { ".png", ".PNG", ".pvr", ".PVR", NULL };
    char full[1200];
    int e;

    if (mods_find_texture(stem, full, sizeof full))
        return 1;
    for (e = 0; ext[e]; e++) {
        FILE *f;
        snprintf(full, sizeof full, "%s/Textures/%s%s", lime_platform_asset_root(), stem, ext[e]);
        if ((f = fopen(full, "rb")) != NULL) {
            fclose(f);
            return 1;
        }
    }
    return 0;
}

/* Port: Rain's own sheets, when no mod brings them (docs/research/RAIN.md):
 * classic Sub-Zero's from the player's copy, his blue turned into Rain's six
 * purples (tools/mods/rain_colors.py, the same sums). Written once beside the
 * game's own; a file already there is kept. */
static float rain_smooth(float a, float b, float x)
{
    float t = (x - a) / (b - a);
    t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
    return t * t * (3.0f - 2.0f * t);
}

static void rain_recolour(uint8_t *px, int count, int n)
{
    static const unsigned char ramp[6][3][3] = {
        { { 71, 12, 40 }, { 116, 47, 79 }, { 152, 81, 115 } },
        { { 80, 29, 74 }, { 133, 68, 125 }, { 194, 122, 185 } },
        { { 57, 35, 88 }, { 112, 78, 156 }, { 164, 125, 216 } },
        { { 70, 31, 57 }, { 94, 54, 94 }, { 113, 77, 100 } },
        { { 87, 47, 67 }, { 159, 86, 123 }, { 236, 122, 176 } },
        { { 53, 27, 72 }, { 79, 48, 100 }, { 115, 88, 133 } },
    };
    int pass, i, k, seen[256] = { 0 }, total = 0, lo = 0, hi = 255;

    for (pass = 0; pass < 2; pass++) {
        for (i = 0; i < count; i++) {
            uint8_t *p = px + i * 4;
            int mx = p[0] > p[1] ? (p[0] > p[2] ? p[0] : p[2]) : (p[1] > p[2] ? p[1] : p[2]);
            int mn = p[0] < p[1] ? (p[0] < p[2] ? p[0] : p[2]) : (p[1] < p[2] ? p[1] : p[2]);
            float d = (float)(mx - mn), h, w;

            if (mx == mn)
                continue;
            h = mx == p[0] ? (p[1] - p[2]) / d + (p[1] < p[2] ? 6.0f : 0.0f)
              : mx == p[1] ? (p[2] - p[0]) / d + 2.0f : (p[0] - p[1]) / d + 4.0f;
            h *= 60.0f;
            w = rain_smooth(179.0f, 185.0f, h) * (1.0f - rain_smooth(235.0f, 241.0f, h))
              * rain_smooth(0.17f, 0.29f, d / mx);
            if (pass == 0) {
                if (w > 0.5f) {
                    seen[mx]++;
                    total++;
                }
            } else if (w > 0.0f) {
                float t = (float)(mx - lo) / (float)(hi > lo ? hi - lo : 1);
                t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
                for (k = 0; k < 3; k++) {
                    const unsigned char (*r)[3] = ramp[n - 1];
                    float c = t < 0.5f ? r[0][k] + (r[1][k] - r[0][k]) * t * 2.0f
                                       : r[1][k] + (r[2][k] - r[1][k]) * (t * 2.0f - 1.0f);
                    p[k] = (uint8_t)(p[k] * (1.0f - w) + c * w + 0.5f);
                }
            }
        }
        if (pass == 0) {
            int sum = 0;
            if (!total)
                return;
            for (i = 0; i < 256 && sum + seen[i] < total * 8 / 100; i++)
                sum += seen[i];
            lo = i;
            for (sum = 0, i = 255; i > 0 && sum + seen[i] < total * 8 / 100; i--)
                sum += seen[i];
            hi = i;
        }
    }
}

static int rain_make_files(const char *root)
{
    /* from, to, how many colours, what its smaller copies add */
    static const struct { const char *from, *to; int colours; const char *more[2]; } list[] = {
        { "OLDSUBZERO_DIFFUSE.pvr", "RAIN_DIFFUSE", 6, { "_LITE", "_LOW" } },
        { "OLDSUBZERO_DIFFUSE_ICE.pvr", "RAIN_DIFFUSE_ICE", 0, { NULL, NULL } },
        { "OLDSUBZEROBABY.pvr", "RAINBABY", 6, { NULL, NULL } },
        { "SUBZERO_VERSUS.PNG", "RAIN_VERSUS", 6, { "_LOW", NULL } },
        { "IPADOLDSUBZEROPORTRAIT.PNG", "IPADRAINPORTRAIT", 1, { NULL, NULL } },
        { "OLDSUBZEROPORTRAIT.PNG", "RAINPORTRAIT", 1, { NULL, NULL } },
    };
    int i, n, s, made = 0;

    for (i = 0; i < (int)(sizeof list / sizeof list[0]); i++) {
        char path[1400];
        LimeImage img;

        memset(&img, 0, sizeof img);
        for (n = 1; n <= (list[i].colours ? list[i].colours : 1); n++) {
            uint8_t *px = NULL;
            for (s = -1; s < 2; s++) {
                char num[8] = "";
                FILE *t;

                if (s >= 0 && !list[i].more[s])
                    continue;
                if (n > 1)
                    snprintf(num, sizeof num, "%d", n);
                snprintf(path, sizeof path, "%s/Textures/%s%s%s.png", root, list[i].to, num, s < 0 ? "" : list[i].more[s]);
                if ((t = fopen(path, "rb")) != NULL) {
                    fclose(t);
                    continue;
                }
                if (!img.rgba) {
                    char from[1400];
                    snprintf(from, sizeof from, "%s/Textures/%s", root, list[i].from);
                    if (!try_one(from, &img))
                        break;
                }
                if (!px) {
                    size_t sz = (size_t)img.width * img.height * 4;
                    if ((px = (uint8_t *)malloc(sz)) == NULL)
                        break;
                    memcpy(px, img.rgba, sz);
                    if (list[i].colours)
                        rain_recolour(px, img.width * img.height, n);
                }
                made += pal_png_write(path, px, img.width, img.height) != 0;
            }
            free(px);
#ifdef UMK3_GODOT
            godot_yield();
#endif
        }
        free(img.rgba);
    }
    return made;
}

/* Port (palettes.c), umk3-game --make-colors after a build: colours 3..6
 * of every palettes.ini fighter written out as PNG beside the sheet each
 * comes from -- the game's res/Textures, and the texture mod that has the
 * sheet (an HD pack) in its own folder. A file already there is kept: the
 * player may have painted it. Returns how many were written. */
int port_pal_make_files(void)
{
    static const char *const two[] = {
        "_DIFFUSE2", "_DIFFUSE2_LOW", "_DIFFUSE2_LITE", "_DIFFUSE_LITE2",
        "_DIFFUSE_LOW2", "_VERSUS2", "_VERSUS2_LOW", "BABY2", "BABILITY2", NULL };
    static const char *const one[] = {
        "_DIFFUSE", "_DIFFUSE_LOW", "_DIFFUSE_LITE", "_VERSUS", "_VERSUS_LOW",
        "BABY", NULL };
    static const char *const ext[] = { ".pvr", ".PVR", ".png", ".PNG", NULL };
    const char *root = lime_platform_asset_root();
    int f, made = rain_make_files(root);

    for (f = 0; f < pal_fighters(); f++) {
        const char *who = pal_fighter(f);
        int count = pal_count(who), n, s;
        const char *const *list = pal_base(who) == 1 ? one : two;

        for (s = 0; list[s]; s++) {
            char stem[128], src[2][1200], dir[2][1200];
            int where, e;

            snprintf(stem, sizeof stem, "%s%s", who, list[s]);
            src[0][0] = src[1][0] = 0;
            /* the game's own */
            for (e = 0; ext[e] && !src[0][0]; e++) {
                FILE *t;
                snprintf(src[0], sizeof src[0], "%s/Textures/%s%s", root, stem, ext[e]);
                if ((t = fopen(src[0], "rb")) != NULL)
                    fclose(t);
                else
                    src[0][0] = 0;
            }
            snprintf(dir[0], sizeof dir[0], "%s/Textures", root);
            /* a mod's (mods.c: the one that wins) */
            if (mods_find_texture(stem, src[1], sizeof src[1])) {
                char *sl = strrchr(src[1], '/'), *bs = strrchr(src[1], '\\');
                if (bs > sl)
                    sl = bs;
                snprintf(dir[1], sizeof dir[1], "%.*s", sl ? (int)(sl - src[1]) : 0, src[1]);
            } else
                src[1][0] = 0;
            for (where = 0; where < 2; where++) {
                LimeImage img;

                if (!src[where][0])
                    continue;
                memset(&img, 0, sizeof img);
                for (n = 3; n <= count; n++) {
                    char name[160], out[1400];
                    FILE *t;

                    if (!pal_file_name(stem, n, name, sizeof name))
                        continue;
                    snprintf(out, sizeof out, "%s/%s.png", dir[where], name);
                    if ((t = fopen(out, "rb")) != NULL) {
                        fclose(t);      /* already there: kept */
                        continue;
                    }
                    if (!img.rgba && !try_one(src[where], &img))
                        break;
                    {
                        size_t sz = (size_t)img.width * img.height * 4;
                        uint8_t *px = (uint8_t *)malloc(sz);
                        if (!px)
                            break;
                        memcpy(px, img.rgba, sz);
                        pal_apply(stem, n, px, img.width, img.height);
                        if (pal_png_write(out, px, img.width, img.height)) {
                            printf("colours: wrote %s\n", out);
                            made++;
                        } else
                            printf("colours: could not write %s\n", out);
                        free(px);
#ifdef UMK3_GODOT
                        godot_yield();  /* the window stays alive meanwhile */
#endif
                    }
                }
                free(img.rgba);
            }
        }
    }
    printf("colours: %d pictures written\n", made);
    return made;
}

/* Port (palettes.c): texture t as colour n -- the same sheet recoloured,
 * loaded once under "@P<n>@" and its name and kept. t itself for n below 3
 * or a texture this cache did not load. */
TEXTURE *port_pal_texture(TEXTURE *t, int n)
{
    static struct { TEXTURE *t, *r; int n; } memo[64];
    static int next;
    TexEntry *e;
    char name[600];
    int i;

    if (!t || n < 2)
        return t;
    for (i = 0; i < 64; i++)
        if (memo[i].t == t && memo[i].n == n)
            return memo[i].r;
    for (e = g_textures; e; e = e->next)
        if (&e->tex == t)
            break;
    if (!e || !e->path)
        return t;
    {
        const char *rest;
        pal_strip(e->path, &rest);      /* never twice */
        pal_prefix(n, name, sizeof name);
        strncat(name, rest, sizeof name - strlen(name) - 1);
    }
    memo[next].t = t;
    memo[next].n = n;
    memo[next].r = load_texture(name, 0, 0);
    if (!memo[next].r)
        memo[next].r = t;
    t = memo[next].r;
    next = (next + 1) % 64;
    return t;
}

/* xmas_hat.c: a picture's pixels, pixels into a GL texture, and the colour
 * number a sheet was loaded as (0 the game's own) */
int port_image_load(const char *path, unsigned char **rgba, int *w, int *h)
{
    LimeImage img;

    memset(&img, 0, sizeof img);
    if (!try_one(path, &img))
        return 0;
    *rgba = img.rgba;
    *w = img.width;
    *h = img.height;
    return 1;
}

void port_image_to_gl(unsigned name, unsigned char *rgba, int w, int h)
{
    LimeImage img;

    memset(&img, 0, sizeof img);
    img.rgba = rgba;
    img.width = w;
    img.height = h;
    tex_upload(name, &img);
    glBindTexture(GL_TEXTURE_2D, 0);
}

int port_pal_of_texture(const void *tex)
{
    static struct { const void *t; int n; } memo[16];
    static int next;
    TexEntry *e;
    const char *rest;
    int i;

    for (i = 0; i < 16; i++)
        if (memo[i].t == tex)
            return memo[i].n;
    for (e = g_textures; e; e = e->next)
        if ((const void *)&e->tex == tex)
            break;
    i = next++ % 16;
    memo[i].t = tex;
    memo[i].n = e && e->path ? pal_strip(e->path, &rest) : 0;
    return memo[i].n;
}

/* Port (custom_palettes.h): every sheet loaded as colour n made again --
 * the studio's colour (CP_LIVE) each time the player moves it, a saved
 * palette once it is saved over. The sheet before the colour is kept for
 * CP_LIVE, so a move costs the recolouring and the upload, not the file. */
int port_pal_fast;                      /* the studio's colour moving: small sheets not upscaled */

/* half a sheet (2x2 averaged): the studio's big sheets while the colour moves */
static int half_image(const LimeImage *a, LimeImage *o)
{
    int x, y, c, w = a->width / 2, h = a->height / 2;

    o->width = w;
    o->height = h;
    o->rgba = w > 0 && h > 0 ? (uint8_t *)malloc((size_t)w * h * 4) : NULL;
    if (!o->rgba)
        return 0;
    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++) {
            const uint8_t *p = a->rgba + ((size_t)(y * 2) * a->width + x * 2) * 4, *q = p + (size_t)a->width * 4;
            uint8_t *d = o->rgba + ((size_t)y * w + x) * 4;
            for (c = 0; c < 4; c++)
                d[c] = (uint8_t)((p[c] + p[c + 4] + q[c] + q[c + 4] + 2) / 4);
        }
    return 1;
}

void port_pal_refresh(int n)
{
    /* the studio's sheets: the base, the copy recoloured, and its changing
     * pixels (palettes.c pal_live_make) -- only those touched as the colour
     * moves; six kept, the oldest given up for a seventh */
    static struct { char *path; LimeImage base, work, hbase, hwork; PalLive *live, *hlive; float last[CP_N]; int done, rough; } keep[6];
    static int keep_n, keep_next;
    TexEntry *e;

    for (e = g_textures; e; e = e->next) {
        const char *rest;
        LimeImage img;
        int k;

        if (!e->path || pal_strip(e->path, &rest) != n)
            continue;
        if (n == CP_LIVE && !cp_is_live_sheet(rest))
            continue;                   /* another fighter's, from before */
        memset(&img, 0, sizeof img);
        if (n == CP_LIVE) {
            float own[CP_N];

            for (k = 0; k < keep_n; k++)
                if (strcmp(keep[k].path, rest) == 0)
                    break;
            if (k == keep_n) {
                LimeImage b;
                if (!load_rgba_file(rest, &b))
                    continue;
                if (keep_n < 6)
                    k = keep_n++;
                else {
                    k = keep_next;
                    keep_next = (keep_next + 1) % 6;
                    free(keep[k].path);
                    free(keep[k].base.rgba);
                    free(keep[k].work.rgba);
                    pal_live_free(keep[k].live);
                    free(keep[k].hbase.rgba);
                    free(keep[k].hwork.rgba);
                    if (keep[k].hlive)
                        pal_live_free(keep[k].hlive);
                }
                memset(&keep[k], 0, sizeof keep[k]);
                keep[k].base = b;
                keep[k].work = b;
                keep[k].work.rgba = (uint8_t *)malloc((size_t)b.width * b.height * 4);
                keep[k].path = _strdup(rest);
                keep[k].live = pal_live_make(rest, b.rgba, b.width, b.height);
                if (keep[k].work.rgba)
                    memcpy(keep[k].work.rgba, b.rgba, (size_t)b.width * b.height * 4);
            }
            if (!keep[k].work.rgba || !keep[k].live)
                continue;
            if (!cp_ref_known)          /* the studio's ORIGINAL */
                cp_ref_known = pal_live_ref(keep[k].live, cp_ref, cp_ref2);
            else
                pal_live_ref(keep[k].live, (float[3]){ 0 }, cp_ref2);
            pal_live_ref3(keep[k].live, cp_ref3, cp_ref4);
            cp_colour(CP_LIVE, own);
            {
                /* only a sheet whose part changed (Mary: the lag): Sindel's
                 * hair's sheet not as her suit moves */
                static const int idx[4][4] = { { 0, 1, 2, 6 }, { 3, 4, 5, 7 }, { 8, 9, 10, 11 },
                                               { 12, 13, 14, 15 } };
                int parts = pal_live_parts(keep[k].live), z, i, same = keep[k].done;
                for (z = 0; z < 4 && same; z++)
                    if (parts & (1 << z))
                        for (i = 0; i < 4; i++)
                            if (keep[k].last[idx[z][i]] != own[idx[z][i]])
                                same = 0;
                if (same && !(keep[k].rough && !port_pal_fast))
                    continue;
                memcpy(keep[k].last, own, sizeof keep[k].last);
                keep[k].done = 1;
            }
            if (port_pal_fast && keep[k].work.width > 1024 && keep[k].work.height > 1024) {
                /* a big sheet while the colour moves (Mary: the lag): turned
                 * and sent at half its size, whole again once it stops */
                if (!keep[k].hlive && half_image(&keep[k].base, &keep[k].hbase)) {
                    keep[k].hwork = keep[k].hbase;
                    keep[k].hwork.rgba = (uint8_t *)malloc((size_t)keep[k].hbase.width * keep[k].hbase.height * 4);
                    if (keep[k].hwork.rgba)
                        memcpy(keep[k].hwork.rgba, keep[k].hbase.rgba,
                               (size_t)keep[k].hbase.width * keep[k].hbase.height * 4);
                    keep[k].hlive = pal_live_make(rest, keep[k].hbase.rgba, keep[k].hbase.width,
                                                  keep[k].hbase.height);
                }
                if (keep[k].hlive && keep[k].hwork.rgba) {
                    pal_live_apply(keep[k].hlive, own, keep[k].hbase.rgba, keep[k].hwork.rgba);
                    tex_upload(e->tex.name, &keep[k].hwork);
                    keep[k].rough = 1;
                    continue;
                }
            }
            {
                double plat_time(void), t0 = plat_time();
                pal_live_apply(keep[k].live, own, keep[k].base.rgba, keep[k].work.rgba);
                if (getenv("UMK3_CP_TIME"))
                    printf("  live %s %dx%d: colour %.1f ms\n", rest, keep[k].work.width, keep[k].work.height,
                           (plat_time() - t0) * 1000.0);
            }
            keep[k].rough = 0;
            if (PortTextureQuality >= 2 && keep[k].work.width <= 256 && keep[k].work.height <= 256
                && port_pal_fast) {
                /* moving: as it is, the upscaling once it stops */
                tex_upload(e->tex.name, &keep[k].work);
                keep[k].rough = 1;
                continue;
            }
            if (PortTextureQuality >= 2 && keep[k].work.width <= 256 && keep[k].work.height <= 256) {
                img = keep[k].work;     /* a small sheet: upscaled, as loaded */
                img.rgba = (uint8_t *)malloc((size_t)img.width * img.height * 4);
                if (!img.rgba)
                    continue;
                memcpy(img.rgba, keep[k].work.rgba, (size_t)img.width * img.height * 4);
                upscale_small(&img);
            } else {
                double plat_time(void), t0 = plat_time();
                tex_upload(e->tex.name, &keep[k].work);
                if (getenv("UMK3_CP_TIME")) {
                    glFinish();
                    printf("  live %s: upload %.1f ms\n", rest, (plat_time() - t0) * 1000.0);
                }
                e->w = keep[k].work.width;
                e->h = keep[k].work.height;
                continue;
            }
        } else if (!load_rgba(e->path, &img))
            continue;
        else if (PortTextureQuality >= 2)
            upscale_small(&img);
        tex_upload(e->tex.name, &img);
        e->w = img.width;
        e->h = img.height;
        free(img.rgba);
    }
}

/* port: its time, for the slow-frame line (rgl_front.c) */
TEXTURE *limeLoadTexture(const char *path, int a, int b)
{
    extern double port_prof_ms[5];
    double plat_time(void);
    double t0 = plat_time();
    TEXTURE *r = load_texture(path, a, b);
    if (plat_time() - t0 > (getenv("UMK3_LOG_LOADS") ? atof(getenv("UMK3_LOG_LOADS")) / 1000.0 : 0.1))  /* the slow ones (UMK3_LOG_LOADS=<ms>: every one slower) */
        printf("load: texture %s %.0f ms\n", path ? path : "", (plat_time() - t0) * 1000.0);
    port_prof_ms[2] += (plat_time() - t0) * 1000.0;
    return r;
}
