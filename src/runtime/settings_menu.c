/*
 * settings_menu.c -- the in-game settings menu (Esc). Port, not in the
 * binary: the iPhone game has no keyboard, no window and no launcher.
 *
 * What the launcher's GRAPHICS and CONTROLS sections set, changed while the
 * game runs, without starting it again. Esc (umk3.ini can rebind it as
 * key_settings=) opens it over the game, which freezes underneath as under
 * the debug menu (debug_menu.c, whose box it shares); Esc again, the pad's
 * east button (circle / B) or CLOSE closes it. Arrows or W/S move,
 * left/right change a value, Enter picks, Q / E or L1 / R1 change the tab;
 * the mouse works as in the debug menu, and its wheel moves the cursor (in
 * an open list too). Every change is written to umk3.ini
 * at once with the launcher's own names, so the launcher shows it (it reads
 * the ini again when it comes to the front) and the next start keeps it;
 * the ini's other lines are kept as they were.
 *
 *     VIDEO, GRAPHICS, TEXTURES and GAME (four categories since 0.1.18):
 *                DISPLAY (window, borderless, fullscreen) and RESOLUTION,
 *                both taken by APPLY DISPLAY; 3D RESOLUTION, ANTIALIASING,
 *                RENDERER (OpenGL, Vulkan, DirectX 12: written for the
 *                next start, render/rgl.h), TEXTURES, ASPECT, LANGUAGE,
 *                INTERFACE and ON-SCREEN
 *                CONTROLS at once; LANGUAGE loads the game's texts again
 *                (port_language_set). TEXTURES loads every texture again at the new
 *                quality (draw_gl.c, lime_textures_requality).
 *     KEYBOARD   PLAYER 1 / 2, LAYOUT 6 / 5 buttons (buttons=), then each
 *                key: Enter on it and press the new key (Esc cancels).
 *     GAMEPAD    PLAYER 1 / 2, the pad (AUTO, OFF, XINPUT, or the one the
 *                ini named), then each action's button: Enter on it and
 *                press the button on that player's pad (Esc cancels).
 *     PROFILE    the player's profile (profiles.c, shared with the
 *                launcher): the name (Enter, then type; Enter keeps it, Esc
 *                cancels), the icon (a fighter's bio art) and its colour,
 *                the installation's id, and RESET DATA (twice: the id
 *                stays). The icon shows above the box.
 *     Every tab ends in RESET (on KEYBOARD and GAMEPAD), CLOSE and
 *     QUIT GAME.
 */

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "platform/platform.h"
#include "debug_menu.h"
#include "settings_menu.h"
#include "mkx_light.h"
#include "mods.h"                       /* HD MODELS */
#include "profiles.h"
#include "render/rgl.h"
#include "gfx_preset.h"
#include "neural_mod.h"

extern char Language[10];

static const char *tx(const char *es, const char *en)
{
    return Language[0] == 'E' && Language[1] == 'S' ? es : en;
}

/* The launcher's lists (launcher/app/lib/ini.js RES, renderer.js AA). */
static const struct { int w, h; } k_res[] = {     /* smallest to largest */
    { 480, 320 }, { 960, 640 }, { 1024, 768 }, { 1280, 720 },
    { 1440, 960 }, { 1600, 900 }, { 1600, 1200 }, { 1920, 1080 },
    { 1920, 1280 }, { 2048, 1536 }, { 2400, 1600 }, { 2560, 1080 },
    { 2560, 1440 }, { 2880, 1920 }, { 3440, 1440 }, { 3840, 2160 },
    { 3840, 2560 },
};
#define N_RES (int)(sizeof k_res / sizeof k_res[0])
static const int k_aa[] = { 0, 2, 4, 8, 16 };
static const char *const k_aspect[] = { "3:2", "4:3", "16:9", "21:9" };
/* The languages Info.plist maps (LANGUAGE_TEXT_xx, the launcher's ini.js
 * LANGS); "" follows the system. */
static const struct { const char *code, *es, *en; } k_lang[] = {
    { "", "EL DEL SISTEMA", "THE SYSTEM'S" }, { "EN", "ENGLISH", "ENGLISH" },
    { "ES", "ESPANOL", "ESPANOL" }, { "FR", "FRANCAIS", "FRANCAIS" },
    { "DE", "DEUTSCH", "DEUTSCH" }, { "IT", "ITALIANO", "ITALIANO" },
    { "KO", "COREANO", "KOREAN" }, { "ZH", "CHINO", "CHINESE" },
};
#define N_LANG (int)(sizeof k_lang / sizeof k_lang[0])

/* RGL_OPENGL, RGL_VULKAN and, on Windows, RGL_D3D12, in that order */
#ifdef _WIN32
#define N_REND 3
#else
#define N_REND 2
#endif
static const char *rend_name(int r)
{
    return r == RGL_VULKAN ? "VULKAN" : r == RGL_D3D12 ? "DIRECTX 12" : "OPENGL";
}

static int lang_index(void)
{
    const char *c = port_language();
    int i;

    for (i = 1; i < N_LANG; i++)
        if ((c[0] | 32) == (k_lang[i].code[0] | 32) && (c[1] | 32) == (k_lang[i].code[1] | 32))
            return i;
    return 0;
}
static const char *const k_pb[PB_COUNT] = {
    "SOUTH", "EAST", "WEST", "NORTH", "L1", "R1", "L2", "R2",
    "SELECT", "START", "L3", "R3", "HOME",
};

/* The categories down the side panel: VIDEO, GRAPHICS, TEXTURES, GAME (the
 * interface and what changes the game), CONTROLS (the KEYBOARD and the
 * GAMEPAD) and PROFILE. The game's own video panel (g_framed) shows the
 * first three and the interface on one page, as before. */
/* Mary (0.4.2): PROFILE is no longer a page of this menu -- the launcher's
 * PROFILE edits it; the player's icon stays under the categories. Its page
 * is kept past N_PAGES, out of reach, for the code that names it. */
enum { PAGE_VIDEO, PAGE_GFX, PAGE_TEX, PAGE_AUDIO, PAGE_GAME, PAGE_CTL, N_PAGES, PAGE_PROF = N_PAGES };

enum {
    R_DISPLAY, R_MONITOR, R_RES, R_APPLY, R_RRES, R_AA, R_TEXQ, R_ASPECT, R_UI, R_HIDE, R_LANG, R_REND, R_SMOOTH, R_SMODEL,
    R_HDMODEL,                          /* HD MODELS (mods.c mods_skin_hd) */
    R_MKXLIGHT,                         /* MKX LIGHTING (mkx_light.c) */
    R_VSYNC,                            /* VSYNC (render/rgl.h rgl_vsync) */
    R_LOWLAT,                           /* LOW LATENCY (rgl_low_latency) */
    R_PLAYER, R_LAYOUT, R_KEY, R_KRESET, R_DEVICE, R_PICONS, R_PADB, R_PRESET,
    R_PNAME, R_PICON, R_PCOLOR, R_PSHADE, R_PCOLOR2, R_PID, R_PRESET2,
    R_CLOSE, R_QUIT, R_HEAD, R_CSUB,
    R_SHARPA, R_SHARPS,                 /* SMOOTH MODELS' sharp edges */
    R_RTSHADOW,                         /* ENHANCED LIGHTING: REAL-TIME SHADOWS and relief (render/rgl.h) */
    R_AO,                               /* AMBIENT OCCLUSION's technique (render/rgl.h rgl_ao) */
    R_AODBG,                            /* and its debug views (rgl_ao_debug) */
    R_PALT, R_PGRAD,                    /* the outfit; the gradient picker */
    R_NOOB,                             /* NOOB SAIBOT ON THE ROSTER (FrontEnd.c) */
    R_HSMOKE,                           /* HUMAN SMOKE: a cell, or the secret */
    R_XMAS,                             /* CHRISTMAS HAT: off, on, by the date (xmas_hat.c) */
    R_TAGREGEN, R_TAGTIME,              /* TAG TEAM (logic/port_tag.c) */
    R_CORNER,                           /* the fight's INFO and PAUSE buttons (GameCode.c) */
    R_CLICKS,                           /* AUDIO: the menus' click sound (lime_menu.c) */
    R_SLIDE,                            /* KOMBO SLIDE (mkreact.c t_ccp3) */
    R_MUSIC, R_SFX,                     /* AUDIO's bars (lime_menu.c) */
    R_AUDIODEV, R_GPU,                  /* SOUND OUTPUT, GRAPHICS CARD: at the next start */
    R_GQ,                               /* GRAPHICS QUALITY's preset (gfx_preset.c) */
    R_CONTACT, R_BLOOM, R_TONEMAP,      /* and three of the switches it sets */
    R_RTX,                              /* RTX: the sun's shadows ray traced (next start) */
    R_DLSS5,                            /* DLSS 5 at the next start (neural_mod.c) */
    R_DLSS5_STAGE, R_DLSS5_FIGHT,       /* its layers: the stage, the fighters */
    R_DLSS5_PRESET,                     /* its preset: the model and strengths */
    R_DLSS5_NR,                         /* its neural rendering on/off (DLSS/DLAA alone) */
    R_DLSS5_SCALE                       /* its scaling: DLAA, quality, balanced, performance */
};

/* BLOOM's steps, percent (gfx_preset.h gfx_bloom): ENHANCED sets the third */
static const int k_bloom[4] = { 0, 15, 30, 50 };
static int bloom_index(void)
{
    int i, b = 0;
    for (i = 1; i < 4; i++)
        if (abs(k_bloom[i] - gfx_bloom) < abs(k_bloom[b] - gfx_bloom))
            b = i;
    return b;
}
/* the line under DLSS 5: what it needs, or that it is on (neural_mod.h) */
static const char *dlss5_note(int st)
{
    switch (st) {
    case NEURAL_ACTIVE:
        return tx("  EN USO (PROCESAMIENTO NEURONAL)", "  RUNNING (NEURAL RENDERING)");
    case NEURAL_READY:
        return neural_dlss5 ? tx("  AL REINICIAR", "  AT THE NEXT START")
                            : tx("  LISTO: NVIDIA RTX 50", "  READY: NVIDIA RTX 50");
    case NEURAL_NEED_D3D12:
        return tx("  NECESITA RENDERIZADOR DIRECT3D 12", "  NEEDS RENDERER DIRECT3D 12");
    case NEURAL_NEED_NVIDIA_GPU:
        return tx("  NECESITA UNA TARJETA NVIDIA RTX 50", "  NEEDS AN NVIDIA RTX 50 CARD");
    case NEURAL_CONFLICT:
        return tx("  HAY OTRO RESHADE JUNTO AL JUEGO", "  ANOTHER RESHADE IS BESIDE THE GAME");
    case NEURAL_READY_DLAA:
        return tx("  SOLO DLAA: FALTA NVNGX_DLSSNR.DLL (NEURONAL)", "  DLAA ONLY: NVNGX_DLSSNR.DLL (NEURAL) MISSING");
    case NEURAL_NOT_INSTALLED:
        return tx("  NO INSTALADO: REPARAR EN EL LAUNCHER", "  NOT INSTALLED: REPAIR IN THE LAUNCHER");
    }
    return tx("  FALTAN ARCHIVOS DE NVIDIA: LAUNCHER > VIDEO", "  NVIDIA FILES MISSING: LAUNCHER > VIDEO");
}

static const char *bloom_name(int i)
{
    static const char *const es[4] = { "DESACTIVADO", "BAJO", "MEDIO", "ALTO" };
    static const char *const en[4] = { "OFF", "LOW", "MEDIUM", "HIGH" };
    return tx(es[i], en[i]);
}
static const char *gq_name(int p)
{
    return p == GFX_ORIGINAL ? tx("ORIGINAL", "ORIGINAL")
         : p == GFX_ENHANCED ? tx("MEJORADA", "ENHANCED")
         : tx("PERSONALIZADA", "CUSTOM");
}

/* The bars: a value 0..1 shown as a slider (ui_alert.c), set by a click or
 * a drag along it and by left / right a step at a time */
static char g_bar_txt[24];              /* a bar's text, while its row is made */

static int is_bar(int kind)
{
    return kind == R_MUSIC || kind == R_SFX || kind == R_SHARPA || kind == R_SHARPS;
}

/* SOUND OUTPUT and GRAPHICS CARD: the system's, read once; 0 is AUTO */
extern int port_music_pct, port_sfx_pct;   /* lime_menu.c */
void port_volume_apply(void);
static char g_auds[16][64], g_gpus[8][128];
static int  g_naud = -1, g_ngpu = -1;

static void devices_read(void)
{
    if (g_naud < 0)
        g_naud = plat_audio_names(g_auds, 16);
    if (g_ngpu < 0)
        g_ngpu = rgl_gpu_names(g_gpus, 8);
}

static int aud_index(void)
{
    const char *w = plat_audio_device_name();
    int i;

    for (i = 0; w && w[0] && i < g_naud; i++)
        if (strncmp(g_auds[i], w, strlen(g_auds[i])) == 0)
            return i + 1;
    return 0;
}

static int gpu_index(void)
{
    int i;

    for (i = 0; i < g_ngpu; i++)
        if (rgl_gpu_match(g_gpus[i]))
            return i + 1;
    return 0;
}

/* PROFILE's gradient picker (plat_ui_gradient, the launcher's
 * GradientPicker.svelte): open over the menu, the control the keys and the
 * pad have (0 the dial, 1 FROM, 2 TO, 3 the presets, 4 COPY, 5 CLEAR), the
 * preset under the cursor, a drag on the dial, where its controls went. */
static int g_gp, g_gp_focus, g_gp_cursor, g_gp_drag;
static struct plat_grad_hit g_gp_hit;
static void gp_state(struct plat_grad *g);
static void gp_set(unsigned from, unsigned to, int angle);
static void gp_turn(int d);

/* The launcher's presets (GradientPicker.svelte PRESETS), the same colours
 * and angles: "to bottom" is 180, a single colour is both ends. */
static const struct { unsigned from, to; int angle; } k_gp_pre[PLAT_GRAD_PRESETS] = {
    { 0x600020, 0x200010, 180 }, { 0x7a1f45, 0x1d0c17, 180 }, { 0x5c0931, 0x0a0509, 180 },
    { 0xff2f8f, 0x5c0931, 180 }, { 0xff5fa8, 0x3d1224, 180 }, { 0xb3001b, 0x2a0f1e, 135 },
    { 0xff0040, 0x08040a, 135 }, { 0x0b1030, 0x08040a, 180 }, { 0x4d6fd1, 0x1a2340, 135 },
    { 0x000000, 0x5c0931, 180 },
    { 0x000000, 0x000000, 180 }, { 0x1a0c13, 0x1a0c13, 180 }, { 0x3d1224, 0x3d1224, 180 },
    { 0x5c0931, 0x5c0931, 180 }, { 0x7a1f45, 0x7a1f45, 180 }, { 0xff2f8f, 0xff2f8f, 180 },
    { 0xff5fa8, 0xff5fa8, 180 }, { 0xffffff, 0xffffff, 180 },
};

/* The profile icons' names, in CharacterNames order. */
static const char *const k_fighter_es[PROF_ICONS] = {
    "KANO", "SONYA", "JAX", "NIGHTWOLF", "SUB-ZERO (SIN MASCARA)", "STRYKER",
    "SINDEL", "SEKTOR", "CYRAX", "KUNG LAO", "KABAL", "SHEEVA", "SHANG TSUNG",
    "LIU KANG", "SMOKE", "KITANA", "JADE", "MILEENA", "SCORPION", "REPTILE",
    "ERMAC", "SUB-ZERO", "SMOKE (HUMANO)", "NOOB SAIBOT",
};
static const char *const k_fighter_en[PROF_ICONS] = {
    "KANO", "SONYA", "JAX", "NIGHTWOLF", "SUB-ZERO (UNMASKED)", "STRYKER",
    "SINDEL", "SEKTOR", "CYRAX", "KUNG LAO", "KABAL", "SHEEVA", "SHANG TSUNG",
    "LIU KANG", "SMOKE", "KITANA", "JADE", "MILEENA", "SCORPION", "REPTILE",
    "ERMAC", "SUB-ZERO", "SMOKE (HUMAN)", "NOOB SAIBOT",
};
/* The launcher's swatches (renderer.js PROF_COLORS), with their names. */
static const struct { unsigned rgb; const char *es, *en; } k_pcol[] = {
    { 0xE2423B, "ROJO", "RED" }, { 0xB0171F, "CARMESI", "CRIMSON" },
    { 0x6E0B12, "SANGRE", "BLOOD" }, { 0xF28A2E, "NARANJA", "ORANGE" },
    { 0xF2C230, "DORADO", "GOLD" }, { 0xFFE45C, "AMARILLO", "YELLOW" },
    { 0x8CCB2E, "LIMA", "LIME" }, { 0x3DBE5B, "VERDE", "GREEN" },
    { 0x1E7A3C, "BOSQUE", "FOREST" }, { 0x3AC7A8, "TURQUESA", "TEAL" },
    { 0x1FB5C9, "AGUAMARINA", "AQUA" }, { 0x3A8EE6, "AZUL CIELO", "SKY BLUE" },
    { 0x1D4FB8, "AZUL REY", "ROYAL BLUE" }, { 0x16245E, "MARINO", "NAVY" },
    { 0x5A2A9C, "INDIGO", "INDIGO" }, { 0x8A55D8, "MORADO", "PURPLE" },
    { 0xC34FE0, "VIOLETA", "VIOLET" }, { 0xE2509B, "ROSA", "PINK" },
    { 0xFF9DC0, "ROSA PALIDO", "ROSE" }, { 0x8B5A2B, "CAFE", "BROWN" },
    { 0xD9C39A, "ARENA", "SAND" }, { 0xFFFFFF, "BLANCO", "WHITE" },
    { 0x8A97A8, "PLATA", "SILVER" }, { 0x2A2F38, "GRAFITO", "GRAPHITE" },
    { 0x000000, "NEGRO", "BLACK" },
};
#define N_PCOL (int)(sizeof k_pcol / sizeof k_pcol[0])

static char g_edit[PROF_NAME_MAX * 4 + 1];     /* the name being typed */
static int  g_del_armed;
static int  g_icon_key = -1;                    /* icon and colour shown */

#define MAX_ROWS 48
#define VIS_ROWS 30                     /* CONTROLS: two columns of 15 */
#define FR_VIS   12                     /* rows in sight in the game's own panel, over the help */
static struct {
    int  kind, arg;
    char label[40], value[192];
    int  en;
} g_rows[MAX_ROWS];
static int g_n;
static int g_ln;                        /* the list's rows: g_n less BACK and QUIT, the bar's */

static int g_open, g_want, g_page, g_sel, g_first, g_player, g_dirty;
/* Opened as the game's button setup (set_menu_open_controls): the CONTROLS
 * page alone, in the game's own panel (PortControlsPanel, FrontEnd.c). */
static int g_framed;
static int g_fsub;                      /* CONTROLS' page: 0 the keys, 1 the pad */
void PortControlsPanel(const char *title, const char *const *label,
                       const char *const *value, const int *enabled, int rows,
                       int sel, const char *footer, int split, float *bx,
                       float *top, float *bw, float *rowh, float *colw,
                       float *gap, const char *const *tabs, int ntabs, int tab,
                       const char *help, int first, int total, float *tabx);
extern int limeScreenHeight;
static struct port_gfx g_gfx;           /* the menu's */
static int g_disp_mode, g_disp_w, g_disp_h;   /* the window as applied */
static int g_disp_mon;
static int g_capture;                   /* 1 a key, 2 a pad button */
static int g_armed;                     /* nothing held since it began */
static struct ui_geo g_geo;
static float g_ftab[8];                 /* the game's own panel: its tabs' edges, in menu units */
static float g_ftab_y0, g_ftab_y1;
static float g_mx, g_my;
static int   g_mdown, g_mouse_was;
static PLAT_PAD g_pad[2], g_pad_was[2];
static int   g_esc_was;

/* The list a row with values opens (Enter, or a click on it), as the
 * launcher's drop-downs: its row, the options, the current one and the one
 * under the cursor. The icons and colours open a grid of pictures. */
#define MAX_DROP 128
#define VIS_DROP 13
static int  g_drop, g_drop_kind, g_drop_n, g_drop_cur, g_drop_sel, g_drop_first;
static char g_drop_lab[MAX_DROP][48];
static char g_drop_title[40];
static unsigned char *g_drop_cell[MAX_DROP];   /* the grid's pictures */
static struct ui_geo g_dgeo;
static struct ui_grid_geo g_ggeo;

/* The colour grid, the launcher's picker in the game: 15 hues across, a
 * grey column, seven shades from light to dark -- any colour, not only the
 * named ones. */
#define PAL_COLS 16
#define PAL_ROWS 7
static unsigned g_pal[PAL_COLS * PAL_ROWS];

static unsigned hsl(float h, float s, float l)
{
    float c = (1 - fabsf(2 * l - 1)) * s, x = c * (1 - fabsf(fmodf(h / 60.0f, 2) - 1));
    float m = l - c / 2, r = 0, g = 0, b = 0;

    if (h < 60)       { r = c; g = x; }
    else if (h < 120) { r = x; g = c; }
    else if (h < 180) { g = c; b = x; }
    else if (h < 240) { g = x; b = c; }
    else if (h < 300) { r = x; b = c; }
    else              { r = c; b = x; }
    return (unsigned)((r + m) * 255 + 0.5f) << 16 | (unsigned)((g + m) * 255 + 0.5f) << 8
         | (unsigned)((b + m) * 255 + 0.5f);
}

static void pal_make(void)
{
    static const float L[PAL_ROWS] = { 0.88f, 0.76f, 0.64f, 0.52f, 0.40f, 0.28f, 0.16f };
    static const unsigned grey[PAL_ROWS] = { 0xFFFFFF, 0xD4D4D4, 0xAAAAAA, 0x808080,
                                             0x555555, 0x2B2B2B, 0x000000 };
    int r, c;

    for (r = 0; r < PAL_ROWS; r++) {
        for (c = 0; c < PAL_COLS - 1; c++)
            g_pal[r * PAL_COLS + c] = hsl(c * 24.0f, 0.85f, L[r]);
        g_pal[r * PAL_COLS + PAL_COLS - 1] = grey[r];
    }
}

int set_menu_is_open(void) { return g_open; }

/* The keys as game_main.c reads them: a scripted test's (UMK3_KEYS) too. */
int (*set_menu_key)(int code) = plat_key;
#define plat_key(code) set_menu_key(code)

static void save_ini(void);
void set_menu_save(void) { save_ini(); }

static void close_menu(void)
{
    g_open = 0;
    g_framed = 0;
    g_capture = 0;
    if (g_dirty)
        save_ini();
    g_dirty = 0;
    printf("settings menu: closed\n");
}

/* Not online (Mary): the menu changes what both machines must agree on --
 * the buttons, the fight's speed, KOMBO SLIDE -- and stops this one's
 * frames while the other plays on. */
static int online_now(void)
{
    extern umk3_long GameMode;
    int mpnet_session_exists(void);
    return GameMode == 1 || mpnet_session_exists();
}

void set_menu_toggle(void)
{
    if (g_open)
        close_menu();
    else if (online_now())
        return;
    else {
        g_want = 1;                     /* opened after the next frame */
        g_framed = 0;
    }
}

void set_menu_open_controls(void)
{
    if (g_open || g_want || online_now())
        return;
    g_want = 1;
    g_framed = 1;
    g_page = PAGE_CTL;
    g_fsub = 0;
    g_sel = 0;
    g_first = 0;
}

/* The game's SETTINGS screen's AUDIO SETTINGS (FrontEnd.c, in place of
 * the original's MUSIC VOL. and EFFECTS VOL. tiles, Mary): the same panel
 * as VIDEO SETTINGS with the AUDIO rows alone -- the two bars and the
 * sound output. */
void set_menu_open_audio(void)
{
    if (g_open || g_want || online_now())
        return;
    g_want = 1;
    g_framed = 1;
    g_page = PAGE_AUDIO;
    g_sel = 1;                          /* under the AUDIO heading */
    g_first = 0;
}

void set_menu_open_video(void)
{
    if (g_open || g_want || online_now())
        return;
    g_want = 1;
    g_framed = 1;
    g_page = PAGE_VIDEO;
    g_sel = 1;                          /* under the VIDEO heading */
    g_first = 0;
}

void set_menu_after_frame(int vx, int vy, int vw, int vh)
{
    if (!g_want)
        return;
    g_want = 0;
    ui_grab(vx, vy, vw, vh);
    port_gfx_get(&g_gfx);
    g_disp_mode = g_gfx.mode;
    g_disp_w = g_gfx.w;
    g_disp_h = g_gfx.h;
    g_disp_mon = g_gfx.monitor;
    prof_load(port_ini_path(), tx("JUGADOR", "PLAYER"));    /* the launcher may have changed it */
    g_icon_key = -1;
    g_del_armed = 0;
    g_open = 1;
    g_mouse_was = 1;
    g_esc_was = 1;                      /* the press that opened it */
    plat_mouse_wheel();                 /* turns made while it was shut */
    memcpy(g_pad_was, g_pad, sizeof g_pad_was);
    printf("settings menu: open\n");
}

void set_menu_mouse(float x, float y, int down)
{
    g_mx = x * (g_geo.ow > 0 ? g_geo.ow : 480.0f);
    g_my = y * 320.0f;
    g_mdown = down;
}

/* The footer shows the pictures of what the player is using: 0 the
 * keyboard (and mouse), 1 player one's pad, 2 player two's. */
static int g_using;

static int pad_busy(const PLAT_PAD *p)
{
    return p->connected && (p->buttons || p->up || p->down || p->left || p->right);
}

void set_menu_pads(const PLAT_PAD *p1, const PLAT_PAD *p2)
{
    if (pad_busy(p1))
        g_using = 1;
    else if (pad_busy(p2))
        g_using = 2;
    else if (plat_key_any() || (g_using == 1 && !p1->connected)
             || (g_using == 2 && !p2->connected))
        g_using = 0;
    g_pad[0] = *p1;
    g_pad[1] = *p2;
}

/* ---------------------------------------------------------------- keys */

struct kdef { int code; const char *es, *en; };

static const struct kdef k_dirs[4] = {
    { PK_UP, "ARRIBA", "UP" }, { PK_DOWN, "ABAJO", "DOWN" },
    { PK_LEFT, "IZQUIERDA", "LEFT" }, { PK_RIGHT, "DERECHA", "RIGHT" },
};
static const struct kdef k_six[6] = {
    { PK_HP, "PUNO ALTO", "HIGH PUNCH" }, { PK_LP, "PUNO BAJO", "LOW PUNCH" },
    { PK_BL, "BLOQUEO", "BLOCK" }, { PK_HK, "PATADA ALTA", "HIGH KICK" },
    { PK_LK, "PATADA BAJA", "LOW KICK" }, { PK_RUN, "CORRER", "RUN" },
};
static const struct kdef k_five[4] = {
    { PK_5_P, "PUNO", "PUNCH" }, { PK_5_B, "BLOQUEO", "BLOCK" },
    { PK_5_K, "PATADA", "KICK" }, { PK_5_R, "CORRER", "RUN" },
};

/* Player one's code for a key, as player two's. */
static int p2_code(int code)
{
    if (code >= PK_UP && code <= PK_RUN)
        return code - PK_UP + PK_P2_UP;
    if (code >= PK_5_P && code <= PK_5_R)
        return code - PK_5_P + PK_P2_5_P;
    if (code == PK_SPECIAL)
        return PK_P2_SPECIAL;
    if (code == PK_PAUSE || code == PK_MOVES)
        return code - PK_PAUSE + PK_P2_PAUSE;
    if (code == PK_OK)
        return PK_P2_OK;
    if (code == PK_TAG || code == PK_ASSIST)
        return code - PK_TAG + PK_P2_TAG;
    return code;
}

/* The launcher's defaults (Windows virtual-key codes). */
static void reset_keys(int player)
{
    static const int p1[10] = { 'W', 'S', 'A', 'D', 'U', 'I', 'O', 'J', 'K', 'L' };
    static const int p2[10] = { 38, 40, 37, 39, 103, 104, 105, 100, 101, 102 };
    static const int p1_5[4] = { 'U', 'O', 'J', 'L' };
    static const int p2_5[4] = { 103, 105, 100, 102 };
    int i;

    for (i = 0; i < 10; i++)
        plat_bind_key((player ? PK_P2_UP : PK_UP) + i, player ? p2[i] : p1[i]);
    for (i = 0; i < 4; i++)
        plat_bind_key((player ? PK_P2_5_P : PK_5_P) + i,
                      player ? p2_5[i] : p1_5[i]);
    plat_bind_key(player ? PK_P2_SPECIAL : PK_SPECIAL, player ? 96 : 'H');
    plat_bind_key(player ? PK_P2_TAG : PK_TAG, player ? 0x63 : 'Y');    /* keypad 3 */
    plat_bind_key(player ? PK_P2_ASSIST : PK_ASSIST, player ? 0x62 : 'G');
    if (!player) {
        plat_bind_key(PK_PAUSE, 'P');
        plat_bind_key(PK_MOVES, 'M');
        plat_bind_key(PK_RULES, 'R');
        plat_bind_key(PK_OUTFIT, 'T');
        plat_bind_key(PK_COLOR, 'C');
    } else {
        plat_bind_key(PK_P2_PAUSE, 0x6f);   /* the keypad's / * 1 */
        plat_bind_key(PK_P2_MOVES, 0x6a);
        plat_bind_key(PK_P2_OK, 0x61);
    }
}

/* ----------------------------------------------------------------- pad */

#define B(x) (1u << PB_##x)
static const unsigned k_pad_def[20] = {
    B(WEST), B(SOUTH), B(R1), B(NORTH), B(EAST), B(L1) | B(L2), B(R2),
    B(WEST) | B(NORTH), 0, B(R1), B(SOUTH) | B(EAST), 0, B(L1) | B(L2), B(R2),
    B(START), B(SELECT), B(HOME), B(SELECT), B(L3), B(R3),
};

static void reset_pad(int player)
{
    int i;

    for (i = 0; i < 20; i++)
        *port_pad_action(player, i) = k_pad_def[i];
}

/* Which pad's pictures: the one connected, else the one the ini names. */
static int pad_kind(int pl)
{
    const char *dev = port_pad_device(pl);

    if (plat_pad_glyph_style(pl, -1))
        return plat_pad_glyph_style(pl, -1);
    if (g_pad[pl].connected)
        return g_pad[pl].kind;
    if (strncmp(dev, "054c", 4) == 0 || strncmp(dev, "054C", 4) == 0)
        return plat_pad_sony_kind((unsigned)strtoul(dev + 5, NULL, 16));
    if (strncmp(dev, "057e", 4) == 0 || strncmp(dev, "057E", 4) == 0)
        return 3;
    return 1;
}

/* A combination as umk3.ini writes it: the buttons' names joined by "+". */
static void mask_names(unsigned m, char *out, size_t n)
{
    size_t k = 0;
    int i;

    out[0] = 0;
    for (i = 0; i < PB_COUNT; i++)
        if (m & (1u << i))
            k += (size_t)snprintf(out + k, n > k ? n - k : 0, "%s%s",
                                  k ? "+" : "", k_pb[i]);
}

/* The same as pictures, for the menu. */
static void mask_text(unsigned m, char *out, size_t n)
{
    size_t k = 0;
    char g[96];
    int i;

    out[0] = 0;
    for (i = 0; i < PB_COUNT; i++)
        if (m & (1u << i)) {
            plat_pad_glyph(pad_kind(g_player), i, g, sizeof g);
            k += (size_t)snprintf(out + k, n > k ? n - k : 0, "%s%s",
                                  k ? "+" : "", g);
        }
}

/* The pad rows: the action's index for port_pad_action, with the labels. */
static const struct kdef k_pad6[13] = {
    { 0, "PUNO ALTO", "HIGH PUNCH" }, { 1, "PUNO BAJO", "LOW PUNCH" },
    { 2, "BLOQUEO", "BLOCK" }, { 3, "PATADA ALTA", "HIGH KICK" },
    { 4, "PATADA BAJA", "LOW KICK" }, { 5, "CORRER", "RUN" },
    { 6, "ESPECIAL", "SPECIAL" }, { 14, "PAUSA", "PAUSE" },
    { 15, "LISTA DE MOVIMIENTOS", "MOVES LIST" },
    { 16, "ABRIR AJUSTES", "OPEN SETTINGS" },
    { 17, "REGLAS DEL VERSUS", "VERSUS RULES" },
    { 18, "TAG TEAM: CAMBIAR", "TAG TEAM: SWITCH" },
    { 19, "TAG TEAM: ASISTENCIA", "TAG TEAM: ASSIST" },
};
static const struct kdef k_pad5[11] = {
    { 7, "PUNO", "PUNCH" }, { 9, "BLOQUEO", "BLOCK" },
    { 10, "PATADA", "KICK" }, { 12, "CORRER", "RUN" },
    { 6, "ESPECIAL", "SPECIAL" }, { 14, "PAUSA", "PAUSE" },
    { 15, "LISTA DE MOVIMIENTOS", "MOVES LIST" },
    { 16, "ABRIR AJUSTES", "OPEN SETTINGS" },
    { 17, "REGLAS DEL VERSUS", "VERSUS RULES" },
    { 18, "TAG TEAM: CAMBIAR", "TAG TEAM: SWITCH" },
    { 19, "TAG TEAM: ASISTENCIA", "TAG TEAM: ASSIST" },
};

static const char *const k_dev[3] = { "auto", "off", "xinput" };

/* ---------------------------------------------------------------- rows */

static void add(int kind, int arg, const char *label, const char *fmt, ...)
{
    va_list ap;

    if (g_n >= MAX_ROWS)
        return;
    g_rows[g_n].kind = kind;
    g_rows[g_n].arg = arg;
    g_rows[g_n].en = 1;
    snprintf(g_rows[g_n].label, sizeof g_rows[g_n].label, "%s", label);
    va_start(ap, fmt);
    vsnprintf(g_rows[g_n].value, sizeof g_rows[g_n].value, fmt, ap);
    va_end(ap);
    g_n++;
}

/* A section's heading: shown, never chosen (plat_ui_menu draws "\002"). */
static void head(const char *name)
{
    add(R_HEAD, 0, "", "");
    snprintf(g_rows[g_n - 1].label, sizeof g_rows[0].label, "\002%s", name);
    g_rows[g_n - 1].en = 0;
}

/* an on / off row's value: a switch, drawn (Mary 2026-12-24) */
static const char *sw(int on) { return on ? UI_SWITCH_ON : UI_SWITCH_OFF; }

static int res_index(int w, int h)
{
    int i;

    for (i = 0; i < N_RES; i++)
        if (k_res[i].w == w && k_res[i].h == h)
            return i;
    return -1;
}

static const char *player_text(void)
{
    return g_player ? tx("< JUGADOR 2 (DUELO) >", "< PLAYER 2 (DUEL) >")
                    : tx("< JUGADOR 1 >", "< PLAYER 1 >");
}

static void key_row(int code)
{
    char k[96];
    const struct kdef *d = NULL;
    int i;

    for (i = 0; i < 4; i++) if (k_dirs[i].code == code) d = &k_dirs[i];
    for (i = 0; i < 6; i++) if (k_six[i].code == code) d = &k_six[i];
    for (i = 0; i < 4; i++) if (k_five[i].code == code) d = &k_five[i];
    if (g_player)
        code = p2_code(code);
    if (g_capture == 1 && g_n == g_sel)
        snprintf(k, sizeof k, "%s", tx("PULSA UNA TECLA...", "PRESS A KEY..."));
    else
        plat_key_glyph(code, k, sizeof k);
    if (d)
        add(R_KEY, code, tx(d->es, d->en), "%s", k);
    else if (code == PK_SPECIAL || code == PK_P2_SPECIAL)
        add(R_KEY, code, tx("ESPECIAL", "SPECIAL"), "%s", k);
    else if (code == PK_PAUSE || code == PK_P2_PAUSE)
        add(R_KEY, code, tx("PAUSA", "PAUSE"), "%s", k);
    else if (code == PK_P2_OK)
        add(R_KEY, code, tx("ACEPTAR", "ACCEPT"), "%s", k);
    else if (code == PK_RULES)
        add(R_KEY, code, tx("REGLAS DEL VERSUS", "VERSUS RULES"), "%s", k);
    else if (code == PK_OUTFIT)
        add(R_KEY, code, tx("TRAJE (SELECCION)", "OUTFIT (SELECT)"), "%s", k);
    else if (code == PK_COLOR)
        add(R_KEY, code, tx("COLOR (SELECCION)", "COLOR (SELECT)"), "%s", k);
    else if (code == PK_TAG || code == PK_P2_TAG)
        add(R_KEY, code, tx("TAG TEAM: CAMBIAR", "TAG TEAM: SWITCH"), "%s", k);
    else if (code == PK_ASSIST || code == PK_P2_ASSIST)
        add(R_KEY, code, tx("TAG TEAM: ASISTENCIA", "TAG TEAM: ASSIST"), "%s", k);
    else
        add(R_KEY, code, tx("LISTA DE MOVIMIENTOS", "MOVES LIST"), "%s", k);
}

extern int PortTagRegen, PortTagTimeTeam;   /* logic/port_tag.c, TAG TEAM */

extern int port_noob_saibot;
extern int port_xmas_hat;               /* xmas_hat.c: 0 off, 1 on, 2 on December 24 and 25 */
extern int port_human_smoke_cell;       /* FrontEnd.c: HUMAN SMOKE, a cell or the secret */
static int g_dlss_st = -1;              /* neural_dlss5_status, read now and then */

/* What the chosen row does and when it takes effect: the line under the
 * list (Mary 2026-12-24: the notes were rows among the settings). */
static const char *row_help(int kind)
{
    static char b[320];

    switch (kind) {
    case R_DISPLAY: return tx("VENTANA, SIN BORDES O PANTALLA COMPLETA. SE CAMBIA CON APLICAR PANTALLA.",
                              "WINDOW, BORDERLESS OR FULLSCREEN. APPLY DISPLAY MAKES THE CHANGE.");
    case R_MONITOR: return tx("EN QUE MONITOR SE ABRE EL JUEGO. SE CAMBIA CON APLICAR PANTALLA.",
                              "THE MONITOR THE GAME OPENS ON. APPLY DISPLAY MAKES THE CHANGE.");
    case R_RES:     return g_gfx.mode == 1
                         ? tx("SIN BORDES USA SIEMPRE EL TAMANO DEL MONITOR.", "BORDERLESS ALWAYS HAS THE MONITOR'S SIZE.")
                         : tx("EL TAMANO DE LA VENTANA. SE CAMBIA CON APLICAR PANTALLA.",
                              "THE WINDOW'S SIZE. APPLY DISPLAY MAKES THE CHANGE.");
    case R_APPLY:   return tx("APLICA EL MODO, EL MONITOR Y LA RESOLUCION ELEGIDOS.",
                              "APPLIES THE MODE, MONITOR AND RESOLUTION CHOSEN.");
    case R_RRES:    return tx("A QUE TAMANO SE DIBUJA LA PELEA. MENOS RESOLUCION, MAS FOTOGRAMAS.",
                              "THE SIZE THE FIGHT IS DRAWN AT. LOWER IS FASTER.");
    case R_REND:    return port_renderer() != rgl_renderer
                         ? tx("PENDIENTE: SE USARA AL REINICIAR EL JUEGO.", "PENDING: USED FROM THE NEXT START.")
                         : tx("CON QUE SE DIBUJA EL JUEGO. EL CAMBIO SE VE AL REINICIAR.",
                              "WHAT DRAWS THE GAME. A CHANGE SHOWS AT THE NEXT START.");
    case R_VSYNC:   return tx("SIN CORTES EN LA IMAGEN, CON ALGO MAS DE RETRASO EN LOS BOTONES.",
                              "NO TEARING, WITH A LITTLE MORE DELAY ON THE BUTTONS.");
    case R_LOWLAT:  return tx("LOS BOTONES RESPONDEN ANTES.", "THE BUTTONS ANSWER SOONER.");
    case R_GQ:      return tx("ORIGINAL O MEJORADA CAMBIAN DE GOLPE TODO LO DE ABAJO. PERSONALIZADA: LO TUYO.",
                              "ORIGINAL OR ENHANCED SETS EVERYTHING BELOW. CUSTOM IS YOUR OWN MIX.");
    case R_AA:      return tx("SUAVIZA LOS BORDES DE LOS LUCHADORES Y EL ESCENARIO.",
                              "SMOOTHS THE EDGES OF THE FIGHTERS AND THE STAGE.");
    case R_SMOOTH:  return tx("PASOS INTERMEDIOS ENTRE LOS FOTOGRAMAS ORIGINALES.",
                              "STEPS BETWEEN THE ORIGINAL ANIMATION'S FRAMES.");
    case R_GPU:     return tx("QUE TARJETA DIBUJA EL JUEGO (VULKAN Y DIRECT3D 12). CAMBIA AL REINICIAR.",
                              "THE CARD THAT DRAWS THE GAME (VULKAN, DIRECT3D 12). CHANGES AT THE NEXT START.");
    case R_HDMODEL: return mods_skin_hd_count()
                        ? tx("LUCHADORES DE MORTAL KOMBAT X. DESDE LA PROXIMA PELEA.",
                             "FIGHTERS FROM MORTAL KOMBAT X. FROM THE NEXT FIGHT.")
                        : tx("SIN MODELOS: NECESITA MORTAL KOMBAT X INSTALADO.",
                             "NO MODELS: IT NEEDS MORTAL KOMBAT X INSTALLED.");
    case R_MKXLIGHT: return tx("LUCES, MATERIALES Y TONOS DE MORTAL KOMBAT X EN LUCHADORES Y ESCENARIOS.",
                               "MORTAL KOMBAT X'S LIGHTS, MATERIALS AND TONES, ON FIGHTERS AND STAGES.");
    case R_SMODEL:  return tx("REDONDEA LOS MODELOS. EL NIVEL 2 PONE MAS POLIGONOS.",
                              "ROUNDS THE MODELS. LEVEL 2 ADDS MORE POLYGONS.");
    case R_SHARPA:  return port_smooth_models ? tx("DESDE QUE ANGULO SE RESPETA UN BORDE AL SUAVIZAR.",
                                                   "FROM WHAT ANGLE AN EDGE IS KEPT WHEN SMOOTHING.")
                                              : tx("ACTIVA SUAVIZAR MODELOS PARA USARLO.", "TURN ON SMOOTH MODELS TO USE IT.");
    case R_SHARPS:  return port_smooth_models ? tx("CUANTO SE CONSERVAN ESOS BORDES.", "HOW MUCH THOSE EDGES ARE KEPT.")
                                              : tx("ACTIVA SUAVIZAR MODELOS PARA USARLO.", "TURN ON SMOOTH MODELS TO USE IT.");
    case R_RTSHADOW: return rgl_renderer == RGL_OPENGL
                         ? tx("NECESITA VULKAN O DIRECT3D 12 (VIDEO, RENDERIZADOR).", "NEEDS VULKAN OR DIRECT3D 12 (VIDEO, RENDERER).")
                         : tx("EXPERIMENTAL. SOMBRAS REALES Y RELIEVE EN LUCHADORES Y ESCENARIOS.",
                              "EXPERIMENTAL. REAL SHADOWS AND RELIEF ON FIGHTERS AND STAGES.");
    case R_AO:      return rgl_shadows ? tx("EXPERIMENTAL. OSCURECE LOS RINCONES DONDE LLEGA MENOS LUZ.",
                                            "EXPERIMENTAL. DARKENS THE CORNERS LESS LIGHT REACHES.")
                                       : tx("ACTIVA ILUMINACION MEJORADA PARA USARLA.", "TURN ON ENHANCED LIGHTING TO USE IT.");
    case R_CONTACT: return rgl_shadows && rgl_ao
                         ? tx("EXPERIMENTAL. SOMBRAS PEQUENAS DONDE DOS COSAS SE TOCAN.",
                              "EXPERIMENTAL. SMALL SHADOWS WHERE THINGS TOUCH.")
                         : tx("NECESITA ILUMINACION MEJORADA Y OCLUSION AMBIENTAL.", "NEEDS ENHANCED LIGHTING AND AMBIENT OCCLUSION.");
    case R_RTX:     return !rgl_shadows ? tx("ACTIVA ILUMINACION MEJORADA PARA USARLO.", "TURN ON ENHANCED LIGHTING TO USE IT.")
                         : rgl_renderer != RGL_D3D12 ? tx("SOMBRAS CON RAY TRACING. SOLO CON DIRECT3D 12 (VIDEO, RENDERIZADOR).",
                                                          "RAY-TRACED SHADOWS. DIRECT3D 12 ONLY (VIDEO, RENDERER).")
                         : rgl_rt_tier < 0xb ? tx("ESTA TARJETA GRAFICA NO TIENE DXR 1.1.", "THIS GRAPHICS CARD HAS NO DXR 1.1.")
                         : rgl_rt && !rgl_rt_live ? tx("PENDIENTE: SE USARA AL REINICIAR EL JUEGO.", "PENDING: USED FROM THE NEXT START.")
                         : tx("EXPERIMENTAL. SOMBRAS CON RAY TRACING. CAMBIA AL REINICIAR.",
                              "EXPERIMENTAL. RAY-TRACED SHADOWS. CHANGES AT THE NEXT START.");
    case R_BLOOM: case R_TONEMAP:
        if (!rgl_post_available())
            return tx("NO DISPONIBLE CON ESTE CONTROLADOR GRAFICO.", "NOT AVAILABLE WITH THIS GRAPHICS DRIVER.");
        return kind == R_BLOOM ? tx("RESPLANDOR EN LAS PARTES BRILLANTES DE LA PELEA.", "A GLOW ROUND THE FIGHT'S BRIGHT PARTS.")
                               : tx("REPARTE MEJOR LAS LUCES FUERTES Y LAS SOMBRAS.", "BALANCES BRIGHT LIGHTS AND SHADOWS.");
    case R_DLSS5: {
        const char *n = dlss5_note(g_dlss_st);
        while (*n == ' ')
            n++;
        snprintf(b, sizeof b, "%s %s.", tx("CAMBIA AL REINICIAR. ESTADO:", "CHANGES AT THE NEXT START. STATUS:"), n);
        return b;
    }
    case R_DLSS5_NR: case R_DLSS5_SCALE: case R_DLSS5_PRESET: case R_DLSS5_STAGE: case R_DLSS5_FIGHT:
        if (!neural_dlss5)
            return tx("ACTIVA DLSS 5 PARA USARLO.", "TURN ON DLSS 5 TO USE IT.");
        return kind == R_DLSS5_NR ? tx("LA IMAGEN REHECHA POR LA RED NEURONAL, O SOLO EL ANTIALIASING DLAA.",
                                       "THE PICTURE REDONE BY THE NEURAL NETWORK, OR DLAA'S ANTIALIASING ALONE.")
             : kind == R_DLSS5_SCALE ? tx("DIBUJA MAS PEQUENO Y AMPLIA: MAS FOTOGRAMAS.", "DRAWS SMALLER AND SCALES UP: FASTER.")
             : kind == R_DLSS5_PRESET ? tx("EL ESTILO QUE BUSCA LA RED NEURONAL.", "THE LOOK THE NEURAL NETWORK GOES FOR.")
             : !neural_layers ? tx("NECESITA LAS CAPAS DE DLSS 5 (NEURAL_LAYERS EN UMK3.INI).", "NEEDS DLSS 5'S LAYERS (NEURAL_LAYERS IN UMK3.INI).")
             : kind == R_DLSS5_STAGE ? tx("CUANTO DEL EFECTO RECIBE EL ESCENARIO.", "HOW MUCH OF IT THE STAGE GETS.")
             : tx("CUANTO DEL EFECTO RECIBEN LOS LUCHADORES.", "HOW MUCH OF IT THE FIGHTERS GET.");
    case R_TEXQ:    return tx("TAMANO MAXIMO DE LAS TEXTURAS. SIN LIMITE USA LAS HD DE LOS MODS.",
                              "THE LARGEST TEXTURES USED. NO LIMIT TAKES THE MODS' HD ONES.");
    case R_MUSIC:   return tx("VOLUMEN DE LA MUSICA.", "THE MUSIC'S VOLUME.");
    case R_SFX:     return tx("VOLUMEN DE LOS GOLPES, LAS VOCES Y EL PUBLICO.", "THE VOLUME OF HITS, VOICES AND CROWD.");
    case R_CLICKS:  return tx("EL SONIDO DE CADA PULSACION EN LOS MENUS.", "THE SOUND OF EACH PRESS IN THE MENUS.");
    case R_AUDIODEV: return tx("POR DONDE SUENA EL JUEGO. CAMBIA AL REINICIAR.", "WHERE THE SOUND COMES OUT. CHANGES AT THE NEXT START.");
    case R_LANG:    return tx("EL IDIOMA DE LOS TEXTOS DEL JUEGO.", "THE LANGUAGE OF THE GAME'S TEXT.");
    case R_ASPECT:  return tx("LA FORMA DE LA IMAGEN: PANTALLA ANCHA O LA DEL IPHONE.", "THE PICTURE'S SHAPE: WIDESCREEN OR THE IPHONE'S.");
    case R_UI:      return tx("EL TAMANO DE LAS BARRAS Y LOS TEXTOS DE LA PELEA.", "THE SIZE OF THE FIGHT'S BARS AND TEXT.");
    case R_HIDE:    return tx("LOS BOTONES TACTILES DEL IPHONE SOBRE LA PELEA.", "THE IPHONE'S TOUCH BUTTONS OVER THE FIGHT.");
    case R_CORNER:  return tx("LOS DOS BOTONES DE LAS ESQUINAS DURANTE LA PELEA.", "THE TWO BUTTONS IN THE FIGHT'S CORNERS.");
    case R_HSMOKE:  return tx("COMO SE ELIGE A HUMAN SMOKE. SOLO SIN CONEXION: EN LINEA NO CAMBIA NADA.",
                              "HOW HUMAN SMOKE IS PICKED. OFFLINE ONLY: ONLINE FIGHTS KEEP THEIR OWN RULE.");
    case R_SLIDE:   return tx("EL DESLIZAMIENTO DEL IPHONE AL HACER KOMBOS. SOLO SIN CONEXION.",
                              "THE IPHONE GAME'S SLIDE DURING KOMBOS. OFFLINE ONLY.");
    case R_XMAS:    return tx("EL GORRO DE LOS LUCHADORES. SOLO EN NAVIDAD: EL 24 Y 25 DE DICIEMBRE.",
                              "THE FIGHTERS' HAT. ONLY AT CHRISTMAS: DECEMBER 24 AND 25.");
    case R_TAGREGEN: return tx("EL COMPANERO QUE ESPERA RECUPERA LA PARTE ROJA DE SU VIDA.",
                               "THE PARTNER WAITING HEALS THE RED PART OF THEIR LIFE.");
    case R_TAGTIME: return tx("QUIEN GANA LA RONDA DE TAG TEAM CUANDO EL RELOJ LLEGA A CERO.",
                              "WHO WINS A TAG TEAM ROUND WHEN THE CLOCK REACHES ZERO.");
    case R_CSUB:    return tx("LAS TECLAS O LOS BOTONES DEL MANDO.", "THE KEYBOARD'S KEYS OR THE GAMEPAD'S BUTTONS.");
    case R_PLAYER:  return tx("DE QUE JUGADOR SON LOS CONTROLES DE ABAJO.", "WHOSE CONTROLS ARE BELOW.");
    case R_LAYOUT:  return tx("5 BOTONES COMO EN EL IPHONE, O 6 COMO EN ARCADE.", "5 BUTTONS AS ON THE IPHONE, OR 6 AS IN THE ARCADE.");
    case R_KEY:     return tx("ELIGE Y PULSA LA TECLA NUEVA.", "PICK IT, THEN PRESS THE NEW KEY.");
    case R_PADB:    return tx("ELIGE Y PULSA EL BOTON NUEVO.", "PICK IT, THEN PRESS THE NEW BUTTON.");
    case R_KRESET: case R_PRESET:
        return tx("VUELVE A LOS CONTROLES DE FABRICA DE ESTE JUGADOR.", "THIS PLAYER'S CONTROLS AS THEY CAME.");
    case R_DEVICE:  return tx("QUE MANDO USA ESTE JUGADOR.", "THE GAMEPAD THIS PLAYER USES.");
    case R_PICONS:  return tx("QUE DIBUJOS DE BOTONES SE MUESTRAN.", "WHICH BUTTON PICTURES ARE SHOWN.");
    case R_CLOSE:   return tx("CIERRA LOS AJUSTES. LOS CAMBIOS YA ESTAN GUARDADOS.", "CLOSES THE SETTINGS. THE CHANGES ARE ALREADY SAVED.");
    case R_QUIT:    return tx("CIERRA EL JUEGO Y VUELVE AL ESCRITORIO.", "CLOSES THE GAME, BACK TO THE DESKTOP.");
    }
    return "";
}

static void build(void)
{
    char v[64];
    int i;

    g_n = 0;
    switch (g_page) {
    case PAGE_VIDEO: case PAGE_GFX: case PAGE_TEX: case PAGE_AUDIO: case PAGE_GAME: {
        static const char *mode_es[3] = { "VENTANA", "SIN BORDES", "PANTALLA COMPLETA" };
        static const char *mode_en[3] = { "WINDOW", "BORDERLESS", "FULLSCREEN" };
        static const char *tq_es[3] = { "IPHONE", "IPAD", "SIN LIMITE" };
        static const char *tq_en[3] = { "IPHONE", "IPAD", "NO LIMIT" };

        if (g_page == PAGE_VIDEO) {
        head(tx("PANTALLA", "DISPLAY"));
        add(R_DISPLAY, 0, tx("MODO DE PANTALLA", "DISPLAY MODE"), "< %s >",
            tx(mode_es[g_gfx.mode], mode_en[g_gfx.mode]));
        if (g_gfx.monitor) {
            plat_monitor_name(g_gfx.monitor, v, sizeof v);
            add(R_MONITOR, 0, "MONITOR", "< %s >", v);
        } else
            add(R_MONITOR, 0, "MONITOR", "< %s >", tx("AUTOMATICO", "AUTOMATIC"));
        add(R_RES, 0, tx("RESOLUCION", "RESOLUTION"), "< %dx%d >", g_gfx.w, g_gfx.h);
        if (g_gfx.mode == 1)
            g_rows[g_n - 1].en = 0;     /* borderless is the monitor's size */
        add(R_APPLY, 0, tx("APLICAR PANTALLA", "APPLY DISPLAY"), "%s",
            g_gfx.mode != g_disp_mode || g_gfx.monitor != g_disp_mon
            || (g_gfx.mode != 1 && (g_gfx.w != g_disp_w || g_gfx.h != g_disp_h))
            ? tx("PENDIENTE", "PENDING") : "");
        g_rows[g_n - 1].en = g_rows[g_n - 1].value[0] != 0;
        if (g_gfx.rw > 0)
            add(R_RRES, 0, tx("RESOLUCION 3D", "3D RESOLUTION"), "< %dx%d >",
                g_gfx.rw, g_gfx.rh);
        else
            add(R_RRES, 0, tx("RESOLUCION 3D", "3D RESOLUTION"), "< %s >",
                tx("LA DE LA VENTANA", "THE WINDOW'S"));
        head(tx("RENDIMIENTO", "PERFORMANCE"));
        add(R_REND, 0, tx("RENDERIZADOR", "RENDERER"), "< %s >",
            rend_name(port_renderer()));
        add(R_VSYNC, 0, "VSYNC", "%s", sw(rgl_vsync));
        add(R_LOWLAT, 0, tx("BAJA LATENCIA", "LOW LATENCY"), "%s", sw(rgl_low_latency));
        }
        if (g_page == PAGE_GFX) {
        head(tx("CALIDAD", "QUALITY"));
        /* GRAPHICS QUALITY (gfx_preset.c): ORIGINAL or ENHANCED sets the
         * switches below; moving one by hand shows CUSTOM */
        add(R_GQ, 0, tx("CALIDAD GRAFICA", "GRAPHICS QUALITY"), "< %s >", gq_name(gfx_preset()));
        if (g_gfx.aa)
            add(R_AA, 0, "ANTIALIASING", "< X%d >", g_gfx.aa);
        else
            add(R_AA, 0, "ANTIALIASING", "< %s >", tx("DESACTIVADO", "OFF"));
        add(R_SMOOTH, 0, tx("ANIMACIONES SUAVES", "SMOOTH ANIMATIONS"), "%s", sw(port_smooth_anims));
        devices_read();
        add(R_GPU, 0, tx("TARJETA GRAFICA", "GRAPHICS CARD"), "< %s >",
            gpu_index() ? g_gpus[gpu_index() - 1] : tx("AUTOMATICA (LA MAS POTENTE)", "AUTOMATIC (THE MOST POWERFUL)"));
        head(tx("MODELOS", "MODELS"));
        add(R_HDMODEL, 0, tx("MODELOS HD", "HD MODELS"), "%s", sw(port_hd_models && mods_skin_hd_count()));
        g_rows[g_n - 1].en = mods_skin_hd_count() != 0;
        if (mods_skin_hd_count() && port_mkx_has()) {   /* only with that game's files here */
            add(R_MKXLIGHT, 0, tx("ILUMINACION MKX", "MKX LIGHTING"), "%s", sw(port_mkx_light && port_hd_models));
            g_rows[g_n - 1].en = port_hd_models != 0;
        }
        /* the HD models need no smoothing: the option goes while they are on
         * (the setting is kept for when they are off) */
        if (!(port_hd_models && mods_skin_hd_count())) {
            if (port_smooth_models)
                add(R_SMODEL, 0, tx("SUAVIZAR MODELOS", "SMOOTH MODELS"), "< %s %d >",
                    tx("NIVEL", "LEVEL"), port_smooth_models);
            else
                add(R_SMODEL, 0, tx("SUAVIZAR MODELOS", "SMOOTH MODELS"), "< %s >",
                    tx("DESACTIVADO", "OFF"));
            /* GRAPHICS' two sliders in the launcher (SharpSliders.svelte): which
             * edges the smoothing keeps, and how much; off with the smoothing */
            add(R_SHARPA, 0, tx("ANGULO DE BORDES AFILADOS", "SHARP EDGE ANGLE"), "%s",
                ui_bar_value(v, sizeof v, port_sharp_angle / 180.0f,
                             (snprintf(g_bar_txt, sizeof g_bar_txt, "%d\xc2\xb0", (int)(port_sharp_angle + 0.5f)), g_bar_txt)));
            g_rows[g_n - 1].en = port_smooth_models != 0;
            add(R_SHARPS, 0, tx("CONSERVACION DE BORDES AFILADOS", "SHARP EDGE PRESERVATION"), "%s",
                ui_bar_value(v, sizeof v, port_sharp_strength,
                             (snprintf(g_bar_txt, sizeof g_bar_txt, "%d%%", (int)(port_sharp_strength * 100.0f + 0.5f)), g_bar_txt)));
            g_rows[g_n - 1].en = port_smooth_models != 0;
        }
        /* REAL-TIME SHADOWS, experimental: drawn with Vulkan and Direct3D
         * 12; with them on the flattened shadow under a fighter goes */
        head(tx("LUZ Y SOMBRAS", "LIGHT AND SHADOWS"));
        add(R_RTSHADOW, 0, tx("ILUMINACION MEJORADA", "ENHANCED LIGHTING"), "%s", sw(rgl_shadows));
        /* AMBIENT OCCLUSION, a part of it: off with it. On or off only
         * (Mary); on is HBAO, ao= in umk3.ini can still pick another */
        add(R_AO, 0, tx("OCLUSION AMBIENTAL", "AMBIENT OCCLUSION"), "%s", sw(rgl_ao));
        g_rows[g_n - 1].en = rgl_shadows != 0;
        /* CONTACT SHADOWS march through the occlusion's distances: on
         * with both (render/rgl.h rgl_contact_shadows) */
        add(R_CONTACT, 0, tx("SOMBRAS DE CONTACTO", "CONTACT SHADOWS"), "%s", sw(rgl_contact_shadows));
        g_rows[g_n - 1].en = rgl_shadows && rgl_ao;
        /* RTX (render/rgl.h rgl_rt): the sun's shadows ray traced, Direct3D
         * 12 with DXR 1.1; at the next start, the shaders differ */
        add(R_RTX, 0, tx("RTX: SOMBRAS POR TRAZADO", "RTX: RAY-TRACED SHADOWS"), "%s", sw(rgl_rt));
        g_rows[g_n - 1].en = rgl_shadows != 0;
        /* its debug views are in the debug menu (debug_menu.c ROW_AODBG) */
        head(tx("EFECTOS", "EFFECTS"));
        /* the picture's pass over the fight, the HUD left out: every
         * renderer (gfx_preset.c gfx_scene_post) */
        add(R_BLOOM, 0, "BLOOM", "< %s >", bloom_name(bloom_index()));
        add(R_TONEMAP, 0, tx("MAPEO DE TONOS", "TONEMAPPING"), "%s", sw(gfx_tonemap));
        if (!rgl_post_available())
            g_rows[g_n - 1].en = g_rows[g_n - 2].en = 0;
        /* DLSS 5 (neural_mod.c): at the next start; what stands in its way
         * said under it, read quietly from graphics\dlss5 */
        {
            /* the check enumerates the adapters and verifies signatures:
             * once a second or so, and when the renderer changes, not
             * every time the rows are laid out */
            static int st_rend = -1;
            static unsigned st_age;
            if (g_dlss_st < 0 || st_rend != port_renderer() || ++st_age % 60 == 0) {
                st_rend = port_renderer();
                g_dlss_st = neural_dlss5_status(rgl_dir, st_rend == RGL_D3D12);
            }
            head("DLSS 5");
            add(R_DLSS5, 0, "DLSS 5", "%s", sw(neural_dlss5));
            /* its layers (DLSS5_AIO_Feed.fx): how much of the neural
             * pass each gets; the HUD and menus never any */
            add(R_DLSS5_NR, 0, tx("RENDERIZADO NEURONAL", "NEURAL RENDERING"), "%s", sw(neural_nr));
            g_rows[g_n - 1].en = neural_dlss5;
            {
                static const char *const sc_es[4] = { "DLAA (NATIVO)", "CALIDAD", "EQUILIBRADO", "RENDIMIENTO" };
                static const char *const sc_en[4] = { "DLAA (NATIVE)", "QUALITY", "BALANCED", "PERFORMANCE" };
                add(R_DLSS5_SCALE, 0, tx("ESCALADO", "SCALING"), "< %s >",
                    tx(sc_es[neural_scale & 3], sc_en[neural_scale & 3]));
                g_rows[g_n - 1].en = neural_dlss5;
            }
            add(R_DLSS5_PRESET, 0, tx("PRESET", "PRESET"), "< %s >",
                tx(neural_presets[neural_preset_index].es, neural_presets[neural_preset_index].en));
            g_rows[g_n - 1].en = neural_dlss5;
            add(R_DLSS5_STAGE, 0, tx("ESCENARIO", "STAGE"), "< %d%% >",
                (int)(neural_stage * 100.0f + 0.5f));
            g_rows[g_n - 1].en = neural_dlss5 && neural_layers;
            add(R_DLSS5_FIGHT, 0, tx("LUCHADORES", "FIGHTERS"), "< %d%% >",
                (int)(neural_fighters * 100.0f + 0.5f));
            g_rows[g_n - 1].en = neural_dlss5 && neural_layers;
        }
        }
        if (g_page == PAGE_TEX) {
        head(tx("TEXTURAS", "TEXTURES"));
        add(R_TEXQ, 0, tx("CALIDAD", "QUALITY"), "< %s >",
            tx(tq_es[g_gfx.texq], tq_en[g_gfx.texq]));
        }
        if (g_page == PAGE_AUDIO) {     /* VIDEO SETTINGS' next page (Mary) */
        char pc[12];
        devices_read();
        head(tx("VOLUMEN", "VOLUME"));
        snprintf(pc, sizeof pc, "%d%%", port_music_pct);
        add(R_MUSIC, 0, tx("MUSICA", "MUSIC"), "%s",
            ui_bar_value(v, sizeof v, port_music_pct / 100.0f, pc));
        snprintf(pc, sizeof pc, "%d%%", port_sfx_pct);
        add(R_SFX, 0, tx("EFECTOS Y VOCES", "EFFECTS AND VOICES"), "%s",
            ui_bar_value(v, sizeof v, port_sfx_pct / 100.0f, pc));
        head(tx("SONIDO", "SOUND"));
        /* Mary: a press in the menus can be silenced */
        add(R_CLICKS, 0, tx("SONIDO AL PULSAR EN MENUS", "MENU CLICK SOUND"), "%s", sw(port_menu_clicks));
        add(R_AUDIODEV, 0, tx("SALIDA DE SONIDO", "SOUND OUTPUT"), "< %s >",
            aud_index() ? g_auds[aud_index() - 1] : tx("LA DEL SISTEMA", "THE SYSTEM'S"));
        }
        if (g_page != PAGE_GAME)
            break;
        head(tx("INTERFAZ", "INTERFACE"));
        add(R_LANG, 0, tx("IDIOMA", "LANGUAGE"), "< %s >",
            tx(k_lang[lang_index()].es, k_lang[lang_index()].en));
        add(R_ASPECT, 0, tx("RELACION DE ASPECTO", "ASPECT RATIO"), "< %s >",
            g_gfx.aspect);
        add(R_UI, 0, tx("TAMANO DE LA INTERFAZ", "INTERFACE SIZE"), "< %s >",
            g_gfx.ui ? "IPAD" : "IPHONE");
        add(R_HIDE, 0, tx("CONTROLES EN PANTALLA", "ON-SCREEN CONTROLS"), "%s", sw(!g_gfx.hidectl));
        add(R_CORNER, 0, tx("BOTONES DE INFO Y PAUSA", "INFO AND PAUSE BUTTONS"), "%s", sw(port_corner_buttons));
        /* what changes the game: offline only, an online fight keeps the
         * game as it ships whatever is set here */
        head(tx("JUEGO", "GAME"));
        /* NOOB SAIBOT ON THE ROSTER is gone: he is part of the game
         * (FrontEnd.c drawCharacterSelection) */
#if !defined(UMK3_GODOT) || defined(UMK3_LEGACY)       /* the new version keeps every fighter */
        add(R_HSMOKE, 0, tx("HUMAN SMOKE", "HUMAN SMOKE"), "< %s >",
            port_human_smoke_cell ? tx("CASILLA PROPIA", "OWN CELL")
                                  : tx("SECRETO (MANTENER SMOKE)", "SECRET (HOLD SMOKE)"));
#endif
        add(R_SLIDE, 0, tx("DESLIZAMIENTO EN KOMBOS", "KOMBO SLIDE"), "%s", sw(port_kombo_slide));
        add(R_XMAS, 0, tx("GORRO DE NAVIDAD", "CHRISTMAS HAT"), "< %s >",
            port_xmas_hat == 0 ? tx("NO", "OFF") : port_xmas_hat == 1 ? tx("SI", "ON")
                               : tx("SOLO EN NAVIDAD", "ONLY AT CHRISTMAS"));
        head("TAG TEAM");
        add(R_TAGREGEN, 0, tx("RECUPERAR VIDA EN EL BANQUILLO", "BENCH HEALS RED LIFE"), "%s", sw(PortTagRegen));
        add(R_TAGTIME, 0, tx("SI SE ACABA EL TIEMPO", "WHEN TIME RUNS OUT"), "< %s >",
            PortTagTimeTeam ? tx("GANA EL EQUIPO CON MAS VIDA", "THE HEALTHIER TEAM WINS")
                            : tx("GANA EL LUCHADOR CON MAS VIDA", "THE HEALTHIER FIGHTER WINS"));
        g_rows[g_n - 1].en = 0;
        break;
    }
    case PAGE_CTL: {
        int five = port_buttons() == 5;
        const struct kdef *d = five ? k_pad5 : k_pad6;
        int nd = five ? 11 : 13, nf, j;
        const char *dev = port_pad_device(g_player);
        const PLAT_PAD *p = &g_pad[g_player];

        /* the keys and the pad on pages of their own */
        add(R_CSUB, 0, tx("SECCION", "SECTION"), "< %s >",
            g_fsub ? tx("MANDO", "GAMEPAD") : tx("TECLADO", "KEYBOARD"));
        add(R_PLAYER, 0, tx("JUGADOR", "PLAYER"), "%s", player_text());
        add(R_LAYOUT, 0, tx("BOTONES", "LAYOUT"), "< %d %s >", five ? 5 : 6,
            tx("BOTONES", "BUTTONS"));
        if (g_fsub)                     /* the pad's page */
            goto pad;
        /* the fight's keys and the menus' under headings of their own,
         * so each keeps to one column */
        head(tx("TECLADO - MENU", "KEYBOARD - MENU"));
        key_row(PK_PAUSE);              /* player two's too */
        key_row(PK_MOVES);
        if (g_player)
            key_row(PK_OK);             /* player one's is Enter */
        else
        {
            key_row(PK_RULES);          /* one for both: the select screen's */
            key_row(PK_OUTFIT);         /* its OUTFIT and COLOR lists */
            key_row(PK_COLOR);
        }
        add(R_KRESET, 0, tx("RESTABLECER TECLAS", "RESET KEYS"), "");
        head(tx("TECLADO - PELEA", "KEYBOARD - FIGHT"));
        for (i = 0; i < 4; i++)
            key_row(k_dirs[i].code);
        if (five)
            for (i = 0; i < 4; i++)
                key_row(k_five[i].code);
        else
            for (i = 0; i < 6; i++)
                key_row(k_six[i].code);
        key_row(PK_SPECIAL);
        key_row(PK_TAG);                /* TAG TEAM's two */
        key_row(PK_ASSIST);
        break;                          /* the keys' page ends here */
pad:
        head(tx("MANDO", "GAMEPAD"));
        snprintf(v, sizeof v, "%s", dev);
        for (i = 0; v[i]; i++)
            if (v[i] >= 'a' && v[i] <= 'z')
                v[i] = (char)(v[i] - 32);
        if (strcmp(dev, "off") == 0)
            add(R_DEVICE, 0, tx("MANDO", "GAMEPAD"), "< %s >", tx("NINGUNO", "NONE"));
        else
            add(R_DEVICE, 0, tx("MANDO", "GAMEPAD"), "< %s > %.24s", v,
                p->connected ? p->name : tx("(NO CONECTADO)", "(NOT CONNECTED)"));
        {
            static const char *const st_es[6] = { "AUTO (LAS DEL MANDO)", "XBOX", "PLAYSTATION 5", "NINTENDO", "PLAYSTATION 4", "SEGA DREAMCAST" };
            static const char *const st_en[6] = { "AUTO (THE PAD'S OWN)", "XBOX", "PLAYSTATION 5", "NINTENDO", "PLAYSTATION 4", "SEGA DREAMCAST" };
            int st = plat_pad_glyph_style(g_player, -1);
            add(R_PICONS, 0, tx("ICONOS DE BOTONES", "BUTTON ICONS"), "< %s >",
                tx(st_es[st], st_en[st]));
        }
        /* the menus' rows first (from PAUSE, 14, on), under the pad's own;
         * then the fight's, a column to themselves */
        for (i = 0; i < nd && d[i].code != 14; i++)
            ;
        nf = i;
        for (j = nf; j < nd + nf; j++) {
            i = j < nd ? j : j - nd;
            if (j == nf && nf < nd)
                head(tx("MANDO - MENU", "GAMEPAD - MENU"));
            if (j == nd) {
                add(R_PRESET, 0, tx("RESTABLECER MANDO", "RESET GAMEPAD"), "");
                head(tx("MANDO - PELEA", "GAMEPAD - FIGHT"));
            }
            if (g_capture == 2 && g_sel == g_n)
                snprintf(v, sizeof v, "%s",
                         tx("PULSA UN BOTON...", "PRESS A BUTTON..."));
            else {
                mask_text(*port_pad_action(g_player, d[i].code), v, sizeof v);
                if (!v[0])
                    snprintf(v, sizeof v, "-");
            }
            add(R_PADB, d[i].code, tx(d[i].es, d[i].en), "%s", v);
        }
        break;
    }
    case PAGE_PROF: {
        struct profile *p = prof_get();

        if (p) {
            if (g_capture == 3)
                add(R_PNAME, 0, tx("NOMBRE", "NAME"), "%s_", g_edit);
            else
                add(R_PNAME, 0, tx("NOMBRE", "NAME"), "%s", p->name[0] ? p->name : "-");
            add(R_PICON, 0, tx("ICONO", "ICON"), "< %s >",
                tx(k_fighter_es[p->icon], k_fighter_en[p->icon]));
            /* the launcher's OUTFIT 1 / OUTFIT 2 (SecProfile.svelte) */
            add(R_PALT, 0, tx("COLOR", "COLOUR"), "< %d >", p->alt + 1);
            /* the background: the launcher's gradient picker, opened */
            {
                struct plat_grad g;
                gp_state(&g);
                add(R_PGRAD, 0, tx("FONDO DEL PERFIL", "PROFILE BACKGROUND"), "%s",
                    g.empty ? tx("SIN FONDO", "NO BACKGROUND") : g.css);
            }
            add(R_PID, 0, tx("ID DE JUGADOR", "PLAYER ID"), "%s", p->id);
            g_rows[g_n - 1].en = 0;     /* shown, not chosen */
            add(R_PRESET2, 0, tx("REINICIAR DATOS", "RESET DATA"), "%s",
                g_del_armed ? tx("PULSA OTRA VEZ", "PRESS AGAIN") : "");
        }
        break;
    }
    }
    g_ln = g_n;
    if (g_framed)                       /* the button setup: BACK leaves */
        return;
    /* the bar of actions under the list, of no category (set_menu_draw) */
    add(R_CLOSE, 0, tx("VOLVER AL JUEGO", "BACK TO THE GAME"), "");
    add(R_QUIT, 0, tx("SALIR DEL JUEGO", "QUIT THE GAME"), "");
}

extern int PortTagRegen, PortTagTimeTeam;   /* logic/port_tag.c, TAG TEAM */

static int has_value(int kind)
{
    switch (kind) {
    case R_DISPLAY: case R_MONITOR: case R_RES: case R_RRES: case R_AA: case R_TEXQ:
    case R_ASPECT: case R_UI: case R_HIDE: case R_LANG: case R_REND: case R_SMOOTH: case R_SMODEL: case R_HDMODEL: case R_MKXLIGHT: case R_VSYNC: case R_LOWLAT: case R_NOOB: case R_HSMOKE: case R_XMAS: case R_TAGREGEN: case R_TAGTIME: case R_CORNER: case R_CLICKS: case R_SLIDE: case R_AUDIODEV: case R_GPU: case R_PLAYER: case R_LAYOUT:
    case R_GQ: case R_CONTACT: case R_RTX: case R_BLOOM: case R_TONEMAP: case R_DLSS5: case R_DLSS5_STAGE: case R_DLSS5_FIGHT: case R_DLSS5_PRESET: case R_DLSS5_NR: case R_DLSS5_SCALE:
    case R_RTSHADOW: case R_AO: case R_AODBG: case R_DEVICE: case R_PICON: case R_PCOLOR: case R_PSHADE: case R_PCOLOR2:
    case R_PICONS:
        return 1;
    }
    return 0;
}

static int wrap(int v, int n) { return (v % n + n) % n; }

/* ----------------------------------------------------- gradient picker */

/* The profile as the picker shows it, as the launcher's PROFILE page does
 * (SecProfile.svelte gradCss): a custom gradient with an angle as it is;
 * an older one -- light, dark, custom without an angle -- as the straight
 * gradient nearest to it, top to bottom. */
static void gp_state(struct plat_grad *g)
{
    const struct profile *p = prof_get();
    static char css[96];
    int i;

    memset(g, 0, sizeof *g);
    g->active = -1;
    g->focus = g_gp ? g_gp_focus : -1;
    g->cursor = g_gp_cursor;
    g->npre = PLAT_GRAD_PRESETS;
    for (i = 0; i < PLAT_GRAD_PRESETS; i++) {
        g->pfrom[i] = k_gp_pre[i].from;
        g->pto[i] = k_gp_pre[i].to;
        g->pangle[i] = k_gp_pre[i].angle;
    }
    g->label = tx("FONDO DEL PERFIL", "PROFILE BACKGROUND");
    g->none = tx("Sin fondo", "No background");
    g->lfrom = tx("Desde", "From");
    g->lto = tx("Hasta", "To");
    g->copy = tx("Copiar", "Copy");
    g->clear = tx("Quitar", "Clear");
    g->css = css;
    if (!p) {
        g->empty = 1;
        css[0] = 0;
        return;
    }
    if (p->dark == 2 && p->angle >= 0) {
        g->from = p->color;
        g->to = p->color2;
        g->angle = p->angle;
    } else {
        g->from = p->dark == 0 ? p->color2 : p->color;
        g->to = p->dark == 0 ? p->color : p->color2;
        g->angle = 180;
    }
    if (g->from == g->to)
        snprintf(css, sizeof css, "#%06x", g->from & 0xffffff);
    else
        snprintf(css, sizeof css, "linear-gradient(%ddeg, #%06x, #%06x)", g->angle,
                 g->from & 0xffffff, g->to & 0xffffff);
    if (p->dark == 2 && p->angle >= 0)
        for (i = 0; i < PLAT_GRAD_PRESETS; i++)
            if (k_gp_pre[i].from == g->from && k_gp_pre[i].to == g->to
                && (g->from == g->to || k_gp_pre[i].angle == g->angle))
                g->active = i;
}

/* The picker's change into the profile, as the launcher's setGradient: a
 * custom gradient, the two colours and the angle; saved at once. */
static void gp_set(unsigned from, unsigned to, int angle)
{
    struct profile *p = prof_get();

    if (!p)
        return;
    p->dark = 2;
    p->color = from & 0xffffff;
    p->color2 = to & 0xffffff;
    p->angle = wrap(angle, 360);
    prof_save();
}

static void gp_turn(int d)
{
    struct plat_grad g;
    gp_state(&g);
    gp_set(g.from, g.to, g.angle + d);
}

/* QUITAR / CLEAR: the launcher's default, the light gradient of blue */
static void gp_clear(void)
{
    struct profile *p = prof_get();

    if (!p)
        return;
    p->dark = 0;
    p->color = 0x3A8EE6;
    p->color2 = prof_shade_default(0);
    p->angle = -1;
    prof_save();
}

static void gp_copy(void)
{
    struct plat_grad g;
    gp_state(&g);
    if (g.css && g.css[0])
        plat_clipboard_set(g.css);
}

/* The dial under the mouse: the angle from its centre, 0 up, clockwise
 * (the launcher's dialAngle) */
static void gp_dial_at(float x, float y)
{
    struct plat_grad g;
    float dx = x - g_gp_hit.dial[0], dy = y - g_gp_hit.dial[1];
    int a = (int)floorf(atan2f(dx, -dy) * 180.0f / 3.14159265f + 360.0f + 0.5f) % 360;

    gp_state(&g);
    gp_set(g.from, g.to, a);
}

static int gp_in(const float *b, float x, float y)
{
    return x >= b[0] && x < b[2] && y >= b[1] && y < b[3];
}

/* a bar set from the pointer, 0..1 along it */
static void bar_set(int kind, float f)
{
    int was;

    switch (kind) {
    case R_MUSIC:
        was = port_music_pct;
        port_music_pct = (int)(f * 20.0f + 0.5f) * 5;
        if (was != port_music_pct)
            port_volume_apply();
        g_dirty |= was != port_music_pct;
        break;
    case R_SFX:
        was = port_sfx_pct;
        port_sfx_pct = (int)(f * 20.0f + 0.5f) * 5;
        g_dirty |= was != port_sfx_pct;
        break;
    case R_SHARPA:
        port_sharp_angle = (float)((int)(f * 36.0f + 0.5f) * 5);
        g_dirty = 1;
        break;
    case R_SHARPS:
        port_sharp_strength = (float)(int)(f * 20.0f + 0.5f) * 0.05f;
        g_dirty = 1;
        break;
    }
}

static void change(int kind, int d)
{
    int i;

    switch (kind) {
    case R_CSUB:
        g_fsub ^= 1;
        return;
    case R_DISPLAY:
        g_gfx.mode = wrap(g_gfx.mode + d, 3);
        return;
    case R_MONITOR:                     /* applied with APPLY DISPLAY */
        g_gfx.monitor = wrap(g_gfx.monitor + d, plat_monitor_count() + 1);
        return;
    case R_RES:
        i = res_index(g_gfx.w, g_gfx.h);
        i = i < 0 ? 0 : wrap(i + d, N_RES);
        g_gfx.w = k_res[i].w;
        g_gfx.h = k_res[i].h;
        return;
    case R_PLAYER:
        g_player = !g_player;
        return;
    case R_LAYOUT:
        port_buttons_set(port_buttons() == 5 ? 6 : 5);
        g_dirty = 1;
        return;
    case R_DEVICE: {
        const char *dev = port_pad_device(g_player);
        static char other[2][32];       /* a vvvv:pppp the ini named */
        int n = 3;

        for (i = 0; i < 3 && strcmp(dev, k_dev[i]) != 0; i++)
            ;
        if (i == 3) {
            snprintf(other[g_player], sizeof other[0], "%s", dev);
            n = 4;
        } else if (other[g_player][0])
            n = 4;
        i = wrap(i + d, n);
        port_pad_device_set(g_player, i < 3 ? k_dev[i] : other[g_player]);
        g_dirty = 1;
        return;
    }
    case R_PICONS:
        {
            /* in the order the row shows them: auto, Xbox, PS5, PS4, Nintendo, Dreamcast */
            static const int order[6] = { 0, 1, 2, 4, 3, 5 };
            int st = plat_pad_glyph_style(g_player, -1), at = 0;
            for (i = 0; i < 6; i++)
                if (order[i] == st)
                    at = i;
            plat_pad_glyph_style(g_player, order[wrap(at + d, 6)]);
        }
        g_dirty = 1;
        return;
    case R_PICON:
        if (prof_get()) {
            prof_get()->icon = wrap(prof_get()->icon + d, PROF_ICONS);
            prof_save();
        }
        return;
    case R_PSHADE:
        if (prof_get()) {
            struct profile *p = prof_get();

            p->dark = wrap(p->dark + d, 3);
            p->color2 = prof_shade_default(p->dark);
            prof_save();
        }
        return;
    case R_PCOLOR: case R_PCOLOR2: {
        struct profile *p = prof_get();
        unsigned *c;

        if (!p)
            return;
        c = kind == R_PCOLOR ? &p->color : &p->color2;
        for (i = 0; i < N_PCOL && k_pcol[i].rgb != *c; i++)
            ;
        i = i < N_PCOL ? wrap(i + d, N_PCOL) : (d > 0 ? 0 : N_PCOL - 1);
        *c = k_pcol[i].rgb;
        prof_save();
        return;
    }
    case R_RRES:
        i = g_gfx.rw > 0 ? res_index(g_gfx.rw, g_gfx.rh) + 1 : 0;
        i = wrap(i + d, N_RES + 1);
        g_gfx.rw = i ? k_res[i - 1].w : 0;
        g_gfx.rh = i ? k_res[i - 1].h : 0;
        break;
    case R_AA:
        for (i = 0; i < 5 && k_aa[i] != g_gfx.aa; i++)
            ;
        g_gfx.aa = k_aa[wrap((i < 5 ? i : 0) + d, 5)];
        break;
    case R_TEXQ:   g_gfx.texq = wrap(g_gfx.texq + d, 3); break;
    case R_UI:     g_gfx.ui = !g_gfx.ui; break;
    case R_HIDE:   g_gfx.hidectl = !g_gfx.hidectl; break;
    case R_REND:                        /* umk3.ini, for the next start */
        port_renderer_set(wrap(port_renderer() + d, N_REND));
        g_dirty = 1;
        return;
    case R_VSYNC:                       /* at once, from the next present */
        rgl_vsync = !rgl_vsync;
        g_dirty = 1;
        return;
    case R_LOWLAT:                      /* at once, from the next present */
        rgl_low_latency = !rgl_low_latency;
        g_dirty = 1;
        return;
    case R_SMOOTH:                      /* at once (GameCode.c) */
        port_smooth_anims = !port_smooth_anims;
        g_dirty = 1;
        return;
    case R_NOOB:                        /* at the next select screen */
        port_noob_saibot = !port_noob_saibot;
        g_dirty = 1;
        return;
    case R_HSMOKE:                      /* at the next select screen */
        port_human_smoke_cell = !port_human_smoke_cell;
        g_dirty = 1;
        return;
    case R_XMAS:                        /* at once */
        port_xmas_hat = ((port_xmas_hat + d) % 3 + 3) % 3;
        g_dirty = 1;
        return;
    case R_TAGREGEN:                    /* TAG TEAM, at once */
        PortTagRegen = !PortTagRegen;
        g_dirty = 1;
        return;
    case R_TAGTIME:
        PortTagTimeTeam = !PortTagTimeTeam;
        g_dirty = 1;
        return;
    case R_CORNER:                      /* at once (GameCode.c DrawHUD) */
        port_corner_buttons = !port_corner_buttons;
        g_dirty = 1;
        return;
    case R_CLICKS:                      /* at once (lime_menu.c limePlaySound) */
        port_menu_clicks = !port_menu_clicks;
        g_dirty = 1;
        return;
    case R_SLIDE:                       /* at once (mkreact.c) */
        port_kombo_slide = !port_kombo_slide;
        g_dirty = 1;
        return;
    case R_MUSIC:                       /* at once, 5 a step */
        port_music_pct += 5 * d;
        port_music_pct = port_music_pct < 0 ? 0 : port_music_pct > 100 ? 100 : port_music_pct;
        port_volume_apply();
        g_dirty = 1;
        return;
    case R_SFX:
        port_sfx_pct += 5 * d;
        port_sfx_pct = port_sfx_pct < 0 ? 0 : port_sfx_pct > 100 ? 100 : port_sfx_pct;
        g_dirty = 1;
        return;
    case R_AUDIODEV:                    /* at the next start */
        i = wrap(aud_index() + d, g_naud + 1);
        plat_audio_device(i ? g_auds[i - 1] : "auto");
        g_dirty = 1;
        return;
    case R_GPU:
        i = wrap(gpu_index() + d, g_ngpu + 1);
        snprintf(rgl_gpu, sizeof rgl_gpu, "%s", i ? g_gpus[i - 1] : "auto");
        g_dirty = 1;
        return;
    case R_HDMODEL:                     /* from the next load (Players.c) */
        if (mods_skin_hd_count()) {
            port_hd_models = !port_hd_models;
            g_dirty = 1;
        }
        return;
    case R_MKXLIGHT:                    /* at once, from the next frame */
        if (port_hd_models) {
            port_mkx_light = !port_mkx_light;
            g_dirty = 1;
        }
        return;
    case R_SMODEL:                      /* at once (smooth_models.c) */
        port_smooth_models = wrap(port_smooth_models + d, 3);
        g_dirty = 1;
        return;
    case R_RTSHADOW:                    /* at once, from the next frame */
        rgl_shadows = !rgl_shadows;
        g_dirty = 1;
        return;
    case R_AO:                          /* at once, from the next frame */
        rgl_ao = rgl_ao ? 0 : 2;        /* on: HBAO */
        g_dirty = 1;
        return;
    case R_AODBG:                       /* at once; not saved: a look, not a setting */
        rgl_ao_debug = wrap(rgl_ao_debug + d, 6);
        return;
    case R_DLSS5:                       /* umk3.ini, for the next start */
        neural_dlss5 = !neural_dlss5;
        g_dirty = 1;
        return;
    case R_DLSS5_NR:                    /* umk3.ini, for the next start */
        neural_nr = !neural_nr;
        g_dirty = 1;
        return;
    case R_DLSS5_SCALE:                 /* umk3.ini, for the next start */
        neural_scale = wrap(neural_scale + d, 4);
        g_dirty = 1;
        return;
    case R_DLSS5_PRESET:                /* umk3.ini, for the next start */
        neural_preset_index = wrap(neural_preset_index + d, NEURAL_PRESETS);
        g_dirty = 1;
        return;
    case R_DLSS5_STAGE:                 /* umk3.ini, for the next start: 0..100% in fifths */
    case R_DLSS5_FIGHT: {
        float *f = kind == R_DLSS5_STAGE ? &neural_stage : &neural_fighters;
        *f = (float)wrap((int)(*f * 4.0f + 0.5f) + d, 5) / 4.0f;
        g_dirty = 1;
        return;
    }
    case R_GQ:                          /* at once: ORIGINAL / ENHANCED (CUSTOM from the first) */
        i = gfx_preset();
        gfx_preset_set(wrap((i == GFX_ENHANCED ? 1 : 0) + d, 2) ? GFX_ENHANCED : GFX_ORIGINAL);
        g_dirty = 1;
        return;
    case R_CONTACT:
        rgl_contact_shadows = !rgl_contact_shadows;
        g_dirty = 1;
        return;
    case R_RTX:                         /* umk3.ini, for the next start */
        rgl_rt = !rgl_rt;
        g_dirty = 1;
        return;
    case R_BLOOM:
        gfx_bloom = k_bloom[wrap(bloom_index() + d, 4)];
        g_dirty = 1;
        return;
    case R_TONEMAP:
        gfx_tonemap = !gfx_tonemap;
        g_dirty = 1;
        return;
    case R_SHARPA:                      /* at once, at the next frame drawn */
        port_sharp_angle += 5.0f * (float)d;
        port_sharp_angle = port_sharp_angle < 0 ? 0 : port_sharp_angle > 180 ? 180 : port_sharp_angle;
        g_dirty = 1;
        return;
    case R_SHARPS:
        port_sharp_strength += 0.05f * (float)d;
        port_sharp_strength = port_sharp_strength < 0 ? 0 : port_sharp_strength > 1 ? 1 : port_sharp_strength;
        port_sharp_strength = floorf(port_sharp_strength * 100.0f + 0.5f) / 100.0f;
        g_dirty = 1;
        return;
    case R_PALT:
        if (prof_get()) {
            prof_get()->alt = wrap(prof_get()->alt + (d ? d : 1), PROF_ALTS);
            prof_save();
        }
        return;
    case R_PGRAD:                       /* the dial, 5 degrees a press */
        gp_turn(5 * d);
        return;
    case R_LANG:                        /* at once, texts and menus */
        port_language_set(k_lang[wrap(lang_index() + d, N_LANG)].code);
        g_dirty = 1;
        return;
    case R_ASPECT:
        for (i = 0; i < 4 && strcmp(k_aspect[i], g_gfx.aspect) != 0; i++)
            ;
        snprintf(g_gfx.aspect, sizeof g_gfx.aspect, "%s",
                 k_aspect[wrap((i < 4 ? i : 0) + d, 4)]);
        break;
    default:
        return;
    }
    port_gfx_set(&g_gfx, 0);            /* the ones that take at once */
    g_dirty = 1;
}

/* ------------------------------------------------------------ lists */

static int drop_grid(int kind)
{
    return kind == R_PICON || kind == R_PCOLOR || kind == R_PCOLOR2;
}

static void drop_free(void)
{
    int i;

    for (i = 0; i < MAX_DROP; i++) {
        free(g_drop_cell[i]);
        g_drop_cell[i] = NULL;
    }
}

/* A colour's swatch for the grid: a glossy disc with a white rim. */
static unsigned char *swatch(unsigned rgb, int S)
{
    unsigned char *o = (unsigned char *)malloc((size_t)S * S * 4);
    float c[3] = { (float)((rgb >> 16) & 255), (float)((rgb >> 8) & 255),
                   (float)(rgb & 255) }, R = S * 0.46f;
    int x, y, i;

    if (!o)
        return NULL;
    for (y = 0; y < S; y++)
        for (x = 0; x < S; x++) {
            float dx = x + 0.5f - S * 0.5f, dy = y + 0.5f - S * 0.5f;
            float d = sqrtf(dx * dx + dy * dy), a = R + 0.5f - d, rim, g;
            unsigned char *p = o + ((size_t)y * S + x) * 4;

            a = a < 0 ? 0 : a > 1 ? 1 : a;
            rim = d > R - S * 0.06f ? 1.0f : 0.0f;
            g = dy < 0 ? 0.4f * (-dy / R) : 0;          /* the gloss */
            for (i = 0; i < 3; i++) {
                float v = rim ? 235 : c[i] + (255 - c[i]) * g;
                p[i] = (unsigned char)(v > 255 ? 255 : v);
            }
            p[3] = (unsigned char)(a * 255);
        }
    return o;
}

/* The options of a row, the current one in g_drop_cur (-1: none of them). */
static int drop_fill(int kind)
{
    static const char *mode_es[3] = { "VENTANA", "SIN BORDES", "PANTALLA COMPLETA" };
    static const char *mode_en[3] = { "WINDOW", "BORDERLESS", "FULLSCREEN" };
    static const char *tq_es[3] = { "IPHONE", "IPAD", "SIN LIMITE" };
    static const char *tq_en[3] = { "IPHONE", "IPAD", "NO LIMIT" };
    static const char *ic_es[6] = { "AUTO (LAS DEL MANDO)", "XBOX", "PLAYSTATION 5", "PLAYSTATION 4", "NINTENDO", "SEGA DREAMCAST" };
    static const char *ic_en[6] = { "AUTO (THE PAD'S OWN)", "XBOX", "PLAYSTATION 5", "PLAYSTATION 4", "NINTENDO", "SEGA DREAMCAST" };
    static const int ic_order[6] = { 0, 1, 2, 4, 3, 5 };
    struct profile *p = prof_get();
    char (*L)[48] = g_drop_lab;
    int n = 0, i;

    g_drop_cur = -1;
    switch (kind) {
    case R_DISPLAY:
        for (n = 0; n < 3; n++)
            snprintf(L[n], 48, "%s", tx(mode_es[n], mode_en[n]));
        g_drop_cur = g_gfx.mode;
        break;
    case R_MONITOR:
        snprintf(L[0], 48, "%s", tx("AUTOMATICO", "AUTOMATIC"));
        for (n = 1; n <= plat_monitor_count() && n < MAX_DROP; n++)
            plat_monitor_name(n, L[n], 48);
        g_drop_cur = g_gfx.monitor;
        break;
    case R_RES:
        for (n = 0; n < N_RES; n++)
            snprintf(L[n], 48, "%d x %d", k_res[n].w, k_res[n].h);
        g_drop_cur = res_index(g_gfx.w, g_gfx.h);
        break;
    case R_RRES:
        snprintf(L[0], 48, "%s", tx("LA DE LA VENTANA", "THE WINDOW'S"));
        for (n = 1; n <= N_RES; n++)
            snprintf(L[n], 48, "%d x %d", k_res[n - 1].w, k_res[n - 1].h);
        g_drop_cur = g_gfx.rw > 0 ? res_index(g_gfx.rw, g_gfx.rh) + 1 : 0;
        break;
    case R_AA:
        for (n = 0; n < 5; n++) {
            if (k_aa[n])
                snprintf(L[n], 48, "X%d", k_aa[n]);
            else
                snprintf(L[n], 48, "%s", tx("DESACTIVADO", "OFF"));
            if (k_aa[n] == g_gfx.aa)
                g_drop_cur = n;
        }
        break;
    case R_TEXQ:
        for (n = 0; n < 3; n++)
            snprintf(L[n], 48, "%s", tx(tq_es[n], tq_en[n]));
        g_drop_cur = g_gfx.texq;
        break;
    case R_ASPECT:
        for (n = 0; n < 4; n++) {
            snprintf(L[n], 48, "%s", k_aspect[n]);
            if (strcmp(k_aspect[n], g_gfx.aspect) == 0)
                g_drop_cur = n;
        }
        break;
    case R_UI:
        snprintf(L[0], 48, "IPHONE");
        snprintf(L[1], 48, "IPAD");
        n = 2;
        g_drop_cur = g_gfx.ui ? 1 : 0;
        break;
    case R_HIDE:
        snprintf(L[0], 48, "%s", tx("VISIBLES", "SHOWN"));
        snprintf(L[1], 48, "%s", tx("OCULTOS", "HIDDEN"));
        n = 2;
        g_drop_cur = g_gfx.hidectl ? 1 : 0;
        break;
    case R_REND:
        for (n = 0; n < N_REND; n++)
            snprintf(L[n], 48, "%s", rend_name(n));
        g_drop_cur = port_renderer();
        break;
    case R_VSYNC:
        snprintf(L[0], 48, "%s", tx("DESACTIVADO", "OFF"));
        snprintf(L[1], 48, "%s", tx("ACTIVADO", "ON"));
        n = 2;
        g_drop_cur = rgl_vsync ? 1 : 0;
        break;
    case R_LOWLAT:
        snprintf(L[0], 48, "%s", tx("DESACTIVADA", "OFF"));
        snprintf(L[1], 48, "%s", tx("ACTIVADA", "ON"));
        n = 2;
        g_drop_cur = rgl_low_latency ? 1 : 0;
        break;
    case R_SMOOTH:
        snprintf(L[0], 48, "%s", tx("DESACTIVADAS", "OFF"));
        snprintf(L[1], 48, "%s", tx("ACTIVADAS", "ON"));
        n = 2;
        g_drop_cur = port_smooth_anims ? 1 : 0;
        break;
    case R_NOOB:
        snprintf(L[0], 48, "%s", tx("DESACTIVADO", "OFF"));
        snprintf(L[1], 48, "%s", tx("ACTIVADO", "ON"));
        n = 2;
        g_drop_cur = port_noob_saibot ? 1 : 0;
        break;
    case R_HSMOKE:
        snprintf(L[0], 48, "%s", tx("SECRETO (MANTENER SMOKE)", "SECRET (HOLD SMOKE)"));
        snprintf(L[1], 48, "%s", tx("CASILLA PROPIA", "OWN CELL"));
        n = 2;
        g_drop_cur = port_human_smoke_cell ? 1 : 0;
        break;
    case R_XMAS:
        snprintf(L[0], 48, "%s", tx("NO", "OFF"));
        snprintf(L[1], 48, "%s", tx("SI", "ON"));
        snprintf(L[2], 48, "%s", tx("SOLO EN NAVIDAD", "ONLY AT CHRISTMAS"));
        n = 3;
        g_drop_cur = port_xmas_hat;
        break;
    case R_TAGREGEN:
        snprintf(L[0], 48, "%s", tx("NO", "OFF"));
        snprintf(L[1], 48, "%s", tx("SI", "ON"));
        n = 2;
        g_drop_cur = PortTagRegen ? 1 : 0;
        break;
    case R_TAGTIME:
        snprintf(L[0], 48, "%s", tx("GANA EL LUCHADOR CON MAS VIDA", "THE HEALTHIER FIGHTER WINS"));
        snprintf(L[1], 48, "%s", tx("GANA EL EQUIPO CON MAS VIDA", "THE HEALTHIER TEAM WINS"));
        n = 2;
        g_drop_cur = PortTagTimeTeam ? 1 : 0;
        break;
    case R_CORNER:
        snprintf(L[0], 48, "%s", tx("OCULTOS", "HIDDEN"));
        snprintf(L[1], 48, "%s", tx("VISIBLES", "SHOWN"));
        n = 2;
        g_drop_cur = port_corner_buttons ? 1 : 0;
        break;
    case R_CLICKS:
        snprintf(L[0], 48, "%s", tx("SILENCIADO", "MUTED"));
        snprintf(L[1], 48, "%s", tx("ACTIVADO", "ON"));
        n = 2;
        g_drop_cur = port_menu_clicks ? 1 : 0;
        break;
    case R_AUDIODEV:
        snprintf(L[0], 48, "%s", tx("LA DEL SISTEMA", "THE SYSTEM'S"));
        for (n = 1; n <= g_naud && n < 17; n++)
            snprintf(L[n], 48, "%s", g_auds[n - 1]);
        g_drop_cur = aud_index();
        break;
    case R_GPU:
        snprintf(L[0], 48, "%s", tx("AUTOMATICA (LA MAS POTENTE)", "AUTOMATIC (THE MOST POWERFUL)"));
        for (n = 1; n <= g_ngpu && n < 9; n++)
            snprintf(L[n], 48, "%s", g_gpus[n - 1]);
        g_drop_cur = gpu_index();
        break;
    case R_SLIDE:
        snprintf(L[0], 48, "%s", tx("NO", "OFF"));
        snprintf(L[1], 48, "%s", tx("EL ORIGINAL", "THE ORIGINAL'S"));
        n = 2;
        g_drop_cur = port_kombo_slide ? 1 : 0;
        break;
    case R_HDMODEL:
        snprintf(L[0], 48, "%s", tx("DESACTIVADOS", "OFF"));
        snprintf(L[1], 48, "%s", tx("ACTIVADOS", "ON"));
        n = 2;
        g_drop_cur = port_hd_models ? 1 : 0;
        break;
    case R_MKXLIGHT:
        snprintf(L[0], 48, "%s", tx("DESACTIVADA", "OFF"));
        snprintf(L[1], 48, "%s", tx("ACTIVADA", "ON"));
        n = 2;
        g_drop_cur = port_mkx_light ? 1 : 0;
        break;
    case R_SMODEL:
        snprintf(L[0], 48, "%s", tx("DESACTIVADO", "OFF"));
        snprintf(L[1], 48, "%s 1", tx("NIVEL", "LEVEL"));
        snprintf(L[2], 48, "%s 2", tx("NIVEL", "LEVEL"));
        n = 3;
        g_drop_cur = port_smooth_models;
        break;
    case R_RTSHADOW:
        snprintf(L[0], 48, "%s", tx("DESACTIVADAS", "OFF"));
        snprintf(L[1], 48, "%s", tx("ACTIVADAS", "ON"));
        n = 2;
        g_drop_cur = rgl_shadows ? 1 : 0;
        break;
    case R_AO:
        snprintf(L[0], 48, "%s", tx("DESACTIVADA", "OFF"));
        snprintf(L[1], 48, "%s", tx("ACTIVADA", "ON"));
        n = 2;
        g_drop_cur = rgl_ao ? 1 : 0;
        break;
    case R_GQ:                          /* CUSTOM is none of them */
        snprintf(L[0], 48, "%s", gq_name(GFX_ORIGINAL));
        snprintf(L[1], 48, "%s", gq_name(GFX_ENHANCED));
        n = 2;
        g_drop_cur = gfx_preset() == GFX_ORIGINAL ? 0 : gfx_preset() == GFX_ENHANCED ? 1 : -1;
        break;
    case R_CONTACT:
        snprintf(L[0], 48, "%s", tx("DESACTIVADAS", "OFF"));
        snprintf(L[1], 48, "%s", tx("ACTIVADAS", "ON"));
        n = 2;
        g_drop_cur = rgl_contact_shadows ? 1 : 0;
        break;
    case R_RTX:
        snprintf(L[0], 48, "%s", tx("DESACTIVADAS", "OFF"));
        snprintf(L[1], 48, "%s", tx("ACTIVADAS", "ON"));
        n = 2;
        g_drop_cur = rgl_rt ? 1 : 0;
        break;
    case R_DLSS5:
        snprintf(L[0], 48, "%s", tx("DESACTIVADO", "OFF"));
        snprintf(L[1], 48, "%s", tx("ACTIVADO", "ON"));
        n = 2;
        g_drop_cur = neural_dlss5 ? 1 : 0;
        break;
    case R_DLSS5_NR:
        snprintf(L[0], 48, "%s", tx("DESACTIVADO", "OFF"));
        snprintf(L[1], 48, "%s", tx("ACTIVADO", "ON"));
        n = 2;
        g_drop_cur = neural_nr ? 1 : 0;
        break;
    case R_DLSS5_SCALE:
        snprintf(L[0], 48, "%s", tx("DLAA (NATIVO)", "DLAA (NATIVE)"));
        snprintf(L[1], 48, "%s", tx("CALIDAD", "QUALITY"));
        snprintf(L[2], 48, "%s", tx("EQUILIBRADO", "BALANCED"));
        snprintf(L[3], 48, "%s", tx("RENDIMIENTO", "PERFORMANCE"));
        n = 4;
        g_drop_cur = neural_scale & 3;
        break;
    case R_DLSS5_PRESET:
        for (n = 0; n < NEURAL_PRESETS; n++)
            snprintf(L[n], 48, "%s", tx(neural_presets[n].es, neural_presets[n].en));
        g_drop_cur = neural_preset_index;
        break;
    case R_DLSS5_STAGE:
    case R_DLSS5_FIGHT:
        for (n = 0; n < 5; n++)
            snprintf(L[n], 48, "%d%%", n * 25);
        g_drop_cur = (int)((kind == R_DLSS5_STAGE ? neural_stage : neural_fighters) * 4.0f + 0.5f);
        break;
    case R_BLOOM:
        for (n = 0; n < 4; n++)
            snprintf(L[n], 48, "%s", bloom_name(n));
        g_drop_cur = bloom_index();
        break;
    case R_TONEMAP:
        snprintf(L[0], 48, "%s", tx("DESACTIVADO", "OFF"));
        snprintf(L[1], 48, "%s", tx("ACTIVADO", "ON"));
        n = 2;
        g_drop_cur = gfx_tonemap ? 1 : 0;
        break;
    case R_AODBG:
        snprintf(L[0], 48, "%s", tx("DESACTIVADA", "OFF"));
        snprintf(L[1], 48, "%s", tx("AO (TRAS EL DESENFOQUE)", "AO (AFTER THE BLUR)"));
        snprintf(L[2], 48, "%s", tx("AO (SIN DESENFOQUE)", "AO (BEFORE THE BLUR)"));
        snprintf(L[3], 48, "%s", tx("PROFUNDIDAD", "DEPTH"));
        snprintf(L[4], 48, "%s", tx("NORMALES", "NORMALS"));
        snprintf(L[5], 48, "%s", tx("CONTRIBUCION FINAL", "FINAL CONTRIBUTION"));
        n = 6;
        g_drop_cur = rgl_ao_debug;
        break;
    case R_LANG:
        for (n = 0; n < N_LANG; n++)
            snprintf(L[n], 48, "%s", tx(k_lang[n].es, k_lang[n].en));
        g_drop_cur = lang_index();
        break;
    case R_PLAYER:
        snprintf(L[0], 48, "%s", tx("JUGADOR 1", "PLAYER 1"));
        snprintf(L[1], 48, "%s", tx("JUGADOR 2 (DUELO)", "PLAYER 2 (DUEL)"));
        n = 2;
        g_drop_cur = g_player;
        break;
    case R_LAYOUT:
        snprintf(L[0], 48, "6 %s", tx("BOTONES", "BUTTONS"));
        snprintf(L[1], 48, "5 %s", tx("BOTONES", "BUTTONS"));
        n = 2;
        g_drop_cur = port_buttons() == 5 ? 1 : 0;
        break;
    case R_DEVICE: {
        const char *dev = port_pad_device(g_player);

        snprintf(L[0], 48, "AUTO");
        snprintf(L[1], 48, "%s", tx("NINGUNO", "NONE"));
        snprintf(L[2], 48, "XINPUT (XBOX)");
        n = 3;
        for (i = 0; i < 3 && strcmp(dev, k_dev[i]) != 0; i++)
            ;
        if (i == 3) {                   /* the vvvv:pppp the ini names */
            snprintf(L[3], 48, "%s", g_pad[g_player].connected ? g_pad[g_player].name : dev);
            n = 4;
        }
        g_drop_cur = i;
        break;
    }
    case R_PICONS: {
        int st = plat_pad_glyph_style(g_player, -1);
        for (n = 0; n < 6; n++) {
            snprintf(L[n], 48, "%s", tx(ic_es[n], ic_en[n]));
            if (ic_order[n] == st)
                g_drop_cur = n;
        }
        break;
    }
    case R_PSHADE:
        snprintf(L[0], 48, "%s", tx("CLARO", "LIGHT"));
        snprintf(L[1], 48, "%s", tx("OSCURO", "DARK"));
        snprintf(L[2], 48, "%s", tx("PERSONALIZADO", "CUSTOM"));
        n = 3;
        g_drop_cur = p ? p->dark : 0;
        break;
    case R_PICON:
        if (!p)
            return 0;
        for (n = 0; n < PROF_ICONS; n++) {
            snprintf(L[n], 48, "%s", tx(k_fighter_es[n], k_fighter_en[n]));
            g_drop_cell[n] = prof_icon_rgba(n, p->alt, p->color, p->dark, p->color2, p->angle, 96);
        }
        g_drop_cur = p->icon;
        break;
    case R_PCOLOR: case R_PCOLOR2: {
        unsigned have;

        if (!p)
            return 0;
        have = kind == R_PCOLOR ? p->color : p->color2;
        pal_make();
        for (n = 0; n < PAL_COLS * PAL_ROWS; n++) {
            for (i = 0; i < N_PCOL && k_pcol[i].rgb != g_pal[n]; i++)
                ;
            if (i < N_PCOL)
                snprintf(L[n], 48, "%s", tx(k_pcol[i].es, k_pcol[i].en));
            else
                snprintf(L[n], 48, "#%06X", g_pal[n]);
            g_drop_cell[n] = swatch(g_pal[n], 64);
            if (g_pal[n] == have)
                g_drop_cur = n;
        }
        break;
    }
    }
    return n;
}

static void drop_open(int kind)
{
    int i;

    drop_free();
    g_drop_n = drop_fill(kind);
    if (g_drop_n <= 0)
        return;
    for (i = 0; i < g_n && g_rows[i].kind != kind; i++)
        ;
    snprintf(g_drop_title, sizeof g_drop_title, "%s", i < g_n ? g_rows[i].label : "");
    g_drop = 1;
    g_drop_kind = kind;
    g_drop_sel = g_drop_cur >= 0 ? g_drop_cur : 0;
    g_drop_first = 0;
}

static void drop_close(void)
{
    g_drop = 0;
    drop_free();
}

/* Choose option i of the open list: the row's own step does it, so
 * everything that follows a change (applied at once, umk3.ini) follows. */
static void drop_apply(int i)
{
    int kind = g_drop_kind, cur = g_drop_cur;
    struct profile *p = prof_get();

    if (kind == R_RES) {
        g_gfx.w = k_res[i].w;
        g_gfx.h = k_res[i].h;
    } else if (kind == R_PCOLOR || kind == R_PCOLOR2) {
        if (p) {
            struct plat_grad g;
            gp_state(&g);               /* what the picker shows, then the pick */
            if (kind == R_PCOLOR)
                g.from = g_pal[i];
            else
                g.to = g_pal[i];
            gp_set(g.from, g.to, g.angle);
        }
    } else if (kind == R_PICON) {
        if (p) {
            p->icon = i;
            prof_save();
        }
    } else if (i != cur)
        change(kind, i - (cur < 0 ? 0 : cur));
    drop_close();
}

/* The open list's turn: arrows (a grid's go across too), Enter picks, Esc
 * or the pad's east button goes back, a click picks or, outside, goes back. */
static void drop_tick(int up, int down, int left, int right, int ok, int back,
                      int click, int wheel)
{
    int grid = drop_grid(g_drop_kind), cols = grid ? g_ggeo.cols : 1;

    if (wheel) {                        /* a row of the grid a notch; no wrap */
        g_drop_sel -= wheel * (cols > 0 ? cols : 1);
        while (g_drop_sel < 0)
            g_drop_sel += cols > 1 ? cols : 1;
        while (g_drop_sel > g_drop_n - 1)
            g_drop_sel -= cols > 1 ? cols : 1;
        if (g_drop_sel < 0)
            g_drop_sel = 0;
    }

    if (back) {
        drop_close();
        return;
    }
    if (grid && cols > 0) {
        if (left)  g_drop_sel = wrap(g_drop_sel - 1, g_drop_n);
        if (right) g_drop_sel = wrap(g_drop_sel + 1, g_drop_n);
        if (up && g_drop_sel - cols >= 0) g_drop_sel -= cols;
        if (down && g_drop_sel + cols < g_drop_n) g_drop_sel += cols;
    } else {
        if (up)   g_drop_sel = wrap(g_drop_sel - 1, g_drop_n);
        if (down) g_drop_sel = wrap(g_drop_sel + 1, g_drop_n);
    }
    if (click) {
        int i = -1;

        if (grid && g_ggeo.step > 0) {
            float fx = (g_mx - g_ggeo.x0) / g_ggeo.step, fy = (g_my - g_ggeo.y0) / g_ggeo.step;
            int cx = (int)floorf(fx), cy = (int)floorf(fy);
            if (fx >= 0 && fy >= 0 && cx < g_ggeo.cols
                && fx - cx < g_ggeo.cell / g_ggeo.step && fy - cy < g_ggeo.cell / g_ggeo.step)
                i = cy * g_ggeo.cols + cx;
        } else if (g_dgeo.rowh > 0 && g_mx >= g_dgeo.bx && g_mx < g_dgeo.bx + g_dgeo.bw
                   && g_my >= g_dgeo.top) {
            i = g_drop_first + (int)((g_my - g_dgeo.top) / g_dgeo.rowh);
            if (i - g_drop_first >= VIS_DROP)
                i = -1;
        }
        if (i >= 0 && i < g_drop_n) {
            drop_apply(i);
            return;
        }
        drop_close();
        return;
    }
    if (ok)
        drop_apply(g_drop_sel);
}

/* The picker's turn, over the menu: up and down go from control to control
 * (through the presets' rows), left and right turn the dial 5 degrees -- the
 * launcher's arrow keys -- or move along FROM / TO, the presets, COPY /
 * CLEAR; Enter opens FROM's or TO's colours, applies the preset, copies or
 * clears; Esc or the pad's east button closes it. The mouse: the dial is
 * dragged, a colour opens its list, a preset applies, outside closes. */
static void gp_tick(int up, int down, int left, int right, int ok, int back, int click)
{
    struct plat_grad g;

    if (back) {
        g_gp = 0;
        return;
    }
    if (g_gp_drag) {                    /* held on the dial */
        if (g_mdown)
            gp_dial_at(g_mx, g_my);
        else
            g_gp_drag = 0;
        return;
    }
    if (click) {
        int i;

        if (!gp_in(g_gp_hit.panel, g_mx, g_my)) {
            g_gp = 0;
            return;
        }
        if ((g_mx - g_gp_hit.dial[0]) * (g_mx - g_gp_hit.dial[0])
            + (g_my - g_gp_hit.dial[1]) * (g_my - g_gp_hit.dial[1])
            <= g_gp_hit.dial[2] * g_gp_hit.dial[2]) {
            g_gp_focus = 0;
            g_gp_drag = 1;
            gp_dial_at(g_mx, g_my);
            return;
        }
        for (i = 0; i < 2; i++)
            if (gp_in(g_gp_hit.field[i], g_mx, g_my)) {
                g_gp_focus = 1 + i;
                drop_open(i ? R_PCOLOR2 : R_PCOLOR);
                return;
            }
        for (i = 0; i < PLAT_GRAD_PRESETS; i++)
            if (gp_in(g_gp_hit.swatch[i], g_mx, g_my)) {
                g_gp_focus = 3;
                g_gp_cursor = i;
                gp_set(k_gp_pre[i].from, k_gp_pre[i].to, k_gp_pre[i].angle);
                return;
            }
        if (gp_in(g_gp_hit.button[0], g_mx, g_my)) {
            g_gp_focus = 4;
            gp_copy();
        } else if (gp_in(g_gp_hit.button[1], g_mx, g_my)) {
            g_gp_focus = 5;
            gp_clear();
        }
        return;
    }
    if (up || down) {
        if (g_gp_focus == 3 && up && g_gp_cursor >= 8)
            g_gp_cursor -= 8;           /* the presets' rows first */
        else if (g_gp_focus == 3 && down && g_gp_cursor + 8 < PLAT_GRAD_PRESETS)
            g_gp_cursor += 8;
        else {
            static const int order_down[6] = { 1, 3, 3, 4, 0, 0 }, order_up[6] = { 4, 0, 0, 1, 3, 3 };
            g_gp_focus = up ? order_up[g_gp_focus] : order_down[g_gp_focus];
        }
    }
    if (left || right) {
        int d = right ? 1 : -1;
        switch (g_gp_focus) {
        case 0: gp_turn(5 * d); break;
        case 1: case 2: g_gp_focus = g_gp_focus == 1 ? 2 : 1; break;
        case 3: g_gp_cursor = wrap(g_gp_cursor + d, PLAT_GRAD_PRESETS); break;
        default: g_gp_focus = g_gp_focus == 4 ? 5 : 4; break;
        }
    }
    if (ok) {
        switch (g_gp_focus) {
        case 1: drop_open(R_PCOLOR); break;
        case 2: drop_open(R_PCOLOR2); break;
        case 3:
            gp_set(k_gp_pre[g_gp_cursor].from, k_gp_pre[g_gp_cursor].to,
                   k_gp_pre[g_gp_cursor].angle);
            break;
        case 4: gp_copy(); break;
        case 5: gp_clear(); break;
        }
    }
    (void)g;
}

static void pick(int kind)
{
    switch (kind) {
    case R_CSUB:
        g_fsub ^= 1;
        break;
    case R_APPLY:
        port_gfx_set(&g_gfx, 1);
        port_gfx_get(&g_gfx);
        g_disp_mode = g_gfx.mode;
        g_disp_w = g_gfx.w;
        g_disp_h = g_gfx.h;
        g_disp_mon = g_gfx.monitor;
        g_dirty = 1;
        break;
    case R_KEY:
        g_capture = 1;
        g_armed = 0;
        break;
    case R_PADB:
        g_capture = 2;
        g_armed = 0;
        break;
    case R_KRESET:
        reset_keys(g_player);
        g_dirty = 1;
        break;
    case R_PRESET:
        reset_pad(g_player);
        g_dirty = 1;
        break;
    case R_PNAME:
        if (prof_get()) {
            snprintf(g_edit, sizeof g_edit, "%s", prof_get()->name);
            plat_text_clear();
            g_capture = 3;
        }
        break;
    case R_PGRAD:
        g_gp = 1;
        g_gp_focus = 0;
        g_gp_drag = 0;
        {
            struct plat_grad g;
            gp_state(&g);
            g_gp_cursor = g.active >= 0 ? g.active : 0;
        }
        break;
    case R_PRESET2:
        if (!g_del_armed) {
            g_del_armed = 1;
            break;
        }
        g_del_armed = 0;
        prof_reset(tx("JUGADOR", "PLAYER"));
        break;
    case R_CLOSE:
        close_menu();
        break;
    case R_QUIT:
        close_menu();
        plat_quit();
        break;
    default:
        if (has_value(kind))
            drop_open(kind);
    }
}

/* ---------------------------------------------------------------- tick */

static int edge(int k, int *was)
{
    int down = plat_key(k), hit = down && !*was;
    *was = down;
    return hit;
}

#define PAD_EDGE(f)  ((g_pad[0].f && !g_pad_was[0].f) || (g_pad[1].f && !g_pad_was[1].f))
#define PAD_HIT(b)   ((((g_pad[0].buttons & ~g_pad_was[0].buttons) \
                       | (g_pad[1].buttons & ~g_pad_was[1].buttons)) & (1u << (b))) != 0)

/* Rebinding: wait for every key (or the player's pad buttons) to be let go,
 * then take the first one pressed. The settings key cancels. */
static void capture(void)
{
    int row = g_rows[g_sel].kind == (g_capture == 1 ? R_KEY
                                     : g_capture == 2 ? R_PADB : R_PNAME);
    int esc = plat_key(PK_SETTINGS);

    if (g_capture == 3) {                /* typing the profile's name */
        char ch[8];
        struct profile *p = prof_get();

        while (p && plat_text_take(ch, sizeof ch) > 0) {
            unsigned char c = (unsigned char)ch[0];
            size_t n = strlen(g_edit);

            if (c == 13) {              /* Enter: keep it (empty: the default) */
                snprintf(p->name, sizeof p->name, "%s",
                         strspn(g_edit, " ") == n ? tx("JUGADOR", "PLAYER") : g_edit);
                prof_save();
                g_capture = 0;
                g_esc_was = 1;
                return;
            }
            if (c == 27) {              /* Esc: as it was */
                g_capture = 0;
                g_esc_was = 1;
                return;
            }
            if (c == 8) {               /* Backspace: one character */
                while (n > 0 && ((unsigned char)g_edit[n - 1] & 0xc0) == 0x80)
                    n--;
                if (n > 0)
                    n--;
                g_edit[n] = 0;
            } else if (c >= 32 && c != '|' && c != 127
                       && prof_name_len(g_edit) < PROF_NAME_MAX
                       && n + strlen(ch) < sizeof g_edit)
                strcat(g_edit, ch);
        }
        if (!p)
            g_capture = 0;
        return;
    }
    if (!row) {
        g_capture = 0;
        return;
    }
    if (g_capture == 1) {
        int k = plat_key_any();
        if (!g_armed) {
            g_armed = k == 0;
            return;
        }
        if (!k)
            return;
        if (k != plat_key_bound(PK_SETTINGS)) {
            plat_bind_key(g_rows[g_sel].arg, k);
            g_dirty = 1;
        }
        g_capture = 0;
        g_esc_was = 1;                  /* that Esc does not close the menu */
        return;
    }
    {
        const PLAT_PAD *p = &g_pad[g_player];
        int i;

        if (esc) {
            g_capture = 0;
            g_esc_was = 1;
            return;
        }
        if (!g_armed) {
            g_armed = p->buttons == 0;
            return;
        }
        for (i = 0; i < PB_COUNT; i++)
            if (p->buttons & (1u << i)) {
                int a = g_rows[g_sel].arg;
                *port_pad_action(g_player, a) = 1u << i;
                if (a == 6)             /* one special button for both */
                    *port_pad_action(g_player, 13) = 1u << i;
                g_dirty = 1;
                g_capture = 0;
                break;
            }
    }
}

static void turn_page(int d)
{
    if (g_framed && g_page != PAGE_CTL) {   /* the settings' categories, the controls apart */
        g_page = wrap(g_page + d, PAGE_CTL);
        g_first = 0;
        build();
        for (g_sel = 0; g_sel < g_n - 1 && !g_rows[g_sel].en; )
            g_sel++;
        return;
    }
    if (g_framed) {                     /* the button setup: keys, pad */
        g_fsub ^= 1;
        g_sel = 0;
        g_first = 0;
        build();
        return;
    }
    g_page = wrap(g_page + d, N_PAGES);
    g_sel = 0;
    g_first = 0;
    build();
    while (g_sel < g_n - 1 && !g_rows[g_sel].en)
        g_sel++;
}

void set_menu_tick(void)
{
    static int was[10];
    int up, down, left, right, ok, prev, next, esc, click, back, wheel;

    build();
    if (g_sel >= g_n)
        g_sel = g_n - 1;
    while (g_sel < g_n - 1 && g_rows[g_sel].kind == R_HEAD)
        g_sel++;                        /* a heading is never the one chosen */
    if (g_capture) {
        capture();
        plat_mouse_wheel();             /* the wheel waits too */
        memcpy(g_pad_was, g_pad, sizeof g_pad_was);
        g_mouse_was = g_mdown;
        {                               /* swallow the edges meanwhile */
            int i, k[] = { PK_UP, PK_P2_UP, PK_DOWN, PK_P2_DOWN, PK_LEFT,
                           PK_P2_LEFT, PK_RIGHT, PK_P2_RIGHT, PK_OK };
            for (i = 0; i < 9; i++)
                was[i] = plat_key(k[i]);
        }
        build();
        return;
    }
    up    = edge(PK_UP, &was[0])    | edge(PK_P2_UP, &was[1])    | PAD_EDGE(up);
    down  = edge(PK_DOWN, &was[2])  | edge(PK_P2_DOWN, &was[3])  | PAD_EDGE(down);
    left  = edge(PK_LEFT, &was[4])  | edge(PK_P2_LEFT, &was[5])  | PAD_EDGE(left);
    right = edge(PK_RIGHT, &was[6]) | edge(PK_P2_RIGHT, &was[7]) | PAD_EDGE(right);
    ok    = edge(PK_OK, &was[8]) | PAD_HIT(PB_SOUTH);
    prev  = edge(PK_DBG_PAGE_PREV, &was[9]) | PAD_HIT(PB_L1);
    next  = PAD_HIT(PB_R1);
    {
        static int was_next;
        next |= edge(PK_DBG_PAGE_NEXT, &was_next);
    }
    esc   = edge(PK_SETTINGS, &g_esc_was);
    back  = PAD_HIT(PB_EAST);
    memcpy(g_pad_was, g_pad, sizeof g_pad_was);
    click = g_mdown && !g_mouse_was;
    g_mouse_was = g_mdown;
    wheel = plat_mouse_wheel();

    if (g_drop) {
        drop_tick(up, down, left, right, ok, esc || back, click, wheel);
        if (g_dirty) {
            save_ini();
            g_dirty = 0;
        }
        build();
        return;
    }
    if (g_gp) {                         /* PROFILE's gradient picker, open */
        gp_tick(up, down, left, right, ok, esc || back, click);
        build();
        return;
    }
    if (esc || back) {
        close_menu();
        return;
    }
    if (prev || next) {
        turn_page(next ? 1 : -1);
        build();
    }

    /* a bar: clicked or dragged along, the value where the pointer is */
    if (g_mdown && ui_geo_bar(&g_geo, g_mx, g_my, VIS_ROWS) >= 0) {
        int i = g_first + ui_geo_row(&g_geo, g_mx, g_my, VIS_ROWS);
        float f = ui_geo_bar(&g_geo, g_mx, g_my, VIS_ROWS);
        if (i < g_ln && g_rows[i].en && is_bar(g_rows[i].kind)) {
            g_sel = i;
            bar_set(g_rows[i].kind, f);
            click = 0;
        }
    }
    if (click && g_geo.srow > 0 && g_mx >= g_geo.sx && g_mx < g_geo.sx + g_geo.sw
        && g_my >= g_geo.stop && g_my < g_geo.stop + N_PAGES * g_geo.srow) {
        int t = (int)((g_my - g_geo.stop) / g_geo.srow);   /* a category */
        if (t != g_page) {
            turn_page(t - g_page);
            build();
        }
    } else if (click && g_framed && g_page != PAGE_CTL && g_my >= g_ftab_y0 && g_my < g_ftab_y1) {
        int t;
        for (t = 0; t < PAGE_CTL; t++)  /* the game's own panel: a tab */
            if (g_mx >= g_ftab[t] && g_mx < g_ftab[t + 1] && t != g_page) {
                turn_page(t - g_page);
                break;
            }
    } else if (click && !g_framed && ui_geo_act(&g_geo, g_mx, g_my) >= 0) {
        g_sel = g_ln + ui_geo_act(&g_geo, g_mx, g_my);  /* BACK, QUIT */
        ok = 1;
    } else if (click && ui_geo_row(&g_geo, g_mx, g_my, VIS_ROWS) >= 0) {
        int i = g_first + ui_geo_row(&g_geo, g_mx, g_my, VIS_ROWS);
        if (i < g_ln && g_rows[i].en) {
            g_sel = i;
            ok = 1;                     /* a row with values opens its list */
        }
    }

    if ((left || right) && g_sel >= g_ln) {     /* along the bar of actions */
        if (g_n - g_ln > 1)
            g_sel = g_ln + (right != 0);
        left = right = 0;
    }
    if ((up || down) && g_sel >= g_ln && g_ln > 0)  /* and off it, to the list's end or top */
        g_sel = up ? g_ln : g_n - 1;
    if (up || down) {
        int i;
        for (i = 0; i < g_n; i++) {     /* skip the greyed rows */
            g_sel = wrap(g_sel + (up ? -1 : 1), g_n);
            if (g_rows[g_sel].en)
                break;
        }
        if (up && g_sel > g_ln)         /* up from the top: BACK, not QUIT */
            g_sel = g_ln;
    }
    for (; wheel; wheel += wheel > 0 ? -1 : 1) {    /* no wrap at the ends */
        int i, d = wheel > 0 ? -1 : 1;
        for (i = g_sel + d; i >= 0 && i < g_ln && !g_rows[i].en; i += d)
            ;
        if (i >= 0 && i < g_ln)
            g_sel = i;
    }
    if (left || right)
        change(g_rows[g_sel].kind, right ? 1 : -1);
    if (ok && g_rows[g_sel].en) {
        if (g_rows[g_sel].value[0] == 4)
            change(g_rows[g_sel].kind, 1);      /* a switch: no list */
        else
            pick(g_rows[g_sel].kind);
    }
    if (g_dirty) {                      /* umk3.ini at once: a window */
        save_ini();                     /* closed now loses nothing */
        g_dirty = 0;
    }
    if (g_open)
        build();
}

/* The game's own panel (g_framed): columns of at most FR_COL rows, each
 * starting at a category's heading (Mary: a category split over two
 * columns looked wrong; a category longer than a column is cut). Two shown
 * at a time, the pair with the selection; cs[] the columns' first rows.
 * Returns the number of columns. */
#define FR_COL 15
static int framed_columns(int *cs, int max)
{
    int n = 0, i = 0;

    while (i < g_n && n < max) {
        int start = i, used = 0;

        cs[n++] = start;
        while (i < g_n) {
            int j = i + 1;
            while (j < g_n && g_rows[j].label[0] != 2)
                j++;                    /* i..j-1: one category */
            if (used && used + (j - i) > FR_COL)
                break;
            if (j - i > FR_COL - used)  /* longer than a column: cut */
                j = i + (FR_COL - used);
            used += j - i;
            i = j;
            if (used >= FR_COL)
                break;
        }
    }
    cs[n] = g_n;
    return n;
}

void limeFillRect(float x, float y, float w, float h, float r, float g, float b, float a);

void set_menu_draw(void)
{
    const char *tabs[N_PAGES], *lp[VIS_ROWS], *vp[VIS_ROWS];
    int en[VIS_ROWS], i, rows, vis;
    char footer[384], k[96], ok[96], pa[96], pb[96], ta[96], tb[96];

    /* the list's window: CONTROLS in two columns, whole; the rest one
     * column, the chosen row and its heading in sight */
    vis = g_page == PAGE_CTL ? VIS_ROWS : g_framed ? FR_VIS : UI_VIS;
    if (g_sel < g_ln) {
        if (g_sel < g_first)
            g_first = g_sel;
        if (g_first > 0 && g_first == g_sel && g_rows[g_sel - 1].kind == R_HEAD)
            g_first--;                  /* a row's heading stays in sight */
        if (g_sel >= g_first + vis)
            g_first = g_sel - vis + 1;
    }
    if (g_first > g_ln - vis)
        g_first = g_ln - vis > 0 ? g_ln - vis : 0;
    rows = g_ln - g_first < vis ? g_ln - g_first : vis;
    tabs[PAGE_VIDEO] = "VIDEO";
    tabs[PAGE_GFX] = tx("GRAFICOS", "GRAPHICS");
    tabs[PAGE_TEX] = tx("TEXTURAS", "TEXTURES");
    tabs[PAGE_AUDIO] = "AUDIO";
    tabs[PAGE_GAME] = tx("INTERFAZ", "INTERFACE");     /* the launcher's name; GAME is its second part */
    tabs[PAGE_CTL] = tx("CONTROLES", "CONTROLS");
    for (i = 0; i < rows; i++) {
        lp[i] = g_rows[g_first + i].label;
        vp[i] = g_rows[g_first + i].value;
        en[i] = g_rows[g_first + i].en;
    }
    if (g_using && g_capture != 3) {  /* only the pad's pictures */
        int kind = pad_kind(g_using - 1);
        plat_pad_glyph(kind, PB_SOUTH, ok, sizeof ok);
        plat_pad_glyph(kind, PB_EAST, k, sizeof k);
        plat_pad_glyph(kind, PB_L1, ta, sizeof ta);
        plat_pad_glyph(kind, PB_R1, tb, sizeof tb);
    } else {                            /* only the keyboard's */
        plat_key_glyph(PK_SETTINGS, k, sizeof k);
        plat_key_glyph(PK_OK, ok, sizeof ok);
        plat_key_glyph(PK_DBG_PAGE_PREV, ta, sizeof ta);
        plat_key_glyph(PK_DBG_PAGE_NEXT, tb, sizeof tb);
    }
    (void)pa;
    (void)pb;
    if (g_capture == 3)
        snprintf(footer, sizeof footer, "%s %s   %s %s",
                 ok, tx("GUARDA", "KEEPS IT"), k, tx("CANCELA", "CANCELS"));
    else if (g_capture)
        snprintf(footer, sizeof footer, "%s %s", k, tx("CANCELA", "CANCELS"));
    else
        snprintf(footer, sizeof footer, "%s%s %s   %s %s   %s %s",
                 ta, tb, tx("CATEGORIA", "CATEGORY"), ok, tx("ELIGE", "PICK"),
                 k, tx("CIERRA", "CLOSES"));
    {
        if (g_framed) {                 /* the game's own panel */
            float bx, top, bw, rh, cw, gap, km = 320.0f / (float)limeScreenHeight;
            int split, cs[64], nc = framed_columns(cs, 63), c = 0, left;
            char ff[384];

            left = 0;
            split = rows;               /* a category: one column, its window above */
            if (g_page == PAGE_CTL) {
                while (c + 1 < nc && cs[c + 1] <= g_sel)
                    c++;
                left = c & ~1;          /* the pair (0 1), (2 3), ... */
                g_first = cs[left];
                split = cs[left + 1 <= nc ? left + 1 : nc] - g_first;
                rows = cs[left + 2 <= nc ? left + 2 : nc] - g_first;
                if (rows > VIS_ROWS)
                    rows = VIS_ROWS;
            } else
                nc = 1;
            for (i = 0; i < rows; i++) {
                lp[i] = g_rows[g_first + i].label;
                vp[i] = g_rows[g_first + i].value;
                en[i] = g_rows[g_first + i].en;
            }

            char ft[64];

            if (g_capture)
                snprintf(ff, sizeof ff, "%s", footer);
            else if (g_page != PAGE_CTL)
                snprintf(ff, sizeof ff, "%s%s %s   %s %s   %s %s", ta, tb,
                         tx("CATEGORIA", "CATEGORY"),
                         ok, tx("ELIGE", "PICK"), k, tx("VUELVE", "BACK"));
            else
                snprintf(ff, sizeof ff, "%s%s %s   %s %s   %s %s", ta, tb,
                         g_fsub ? tx("TECLADO", "KEYBOARD") : tx("MANDO", "GAMEPAD"),
                         ok, tx("ELIGE", "PICK"), k, tx("VUELVE", "BACK"));
            if (g_page != PAGE_CTL)
                snprintf(ft, sizeof ft, "%s", tx("AJUSTES", "SETTINGS"));
            else
                snprintf(ft, sizeof ft, "%s - %s", tx("CONFIG. BOTONES", "BUTTON SETUP"),
                         g_fsub ? tx("MANDO", "GAMEPAD") : tx("TECLADO", "KEYBOARD"));
            PortControlsPanel(ft, lp, vp, en, rows, g_sel - g_first, ff, split,
                              &bx, &top, &bw, &rh, &cw, &gap, tabs,
                              g_page == PAGE_CTL ? 0 : PAGE_CTL, g_page,
                              g_page == PAGE_CTL ? NULL : row_help(g_rows[g_sel].kind),
                              g_first, g_page == PAGE_CTL ? rows : g_ln, g_ftab);
            for (i = 0; i <= PAGE_CTL; i++)
                g_ftab[i] *= km;
            g_ftab_y0 = (top - rh * 1.4f) * km;
            g_ftab_y1 = top * km;
            g_geo.bx = bx * km;          /* the mouse's rows, in menu units */
            g_geo.bw = bw * km;
            g_geo.top = top * km;
            g_geo.rowh = rh * km;
            g_geo.cw = cw * km;
            g_geo.gap = gap * km;
            g_geo.split = split;
            g_geo.srow = 0;
            if (nc > 2) {               /* the scroll bar, at the frame's right */
                float x = bx + bw + 10.0f / km, h = rh * FR_COL;
                float y0 = top + h * (float)left / (float)nc;
                float y1 = top + h * (float)(left + 2 < nc ? left + 2 : nc) / (float)nc;
                limeFillRect(x, top, 3.0f / km, h, 0.0f, 0.0f, 0.0f, 0.6f);
                limeFillRect(x, y0, 3.0f / km, y1 - y0, 1.0f, 0.85f, 0.2f, 0.95f);
            }
            goto drop;
        }
        /* the categories down the side panel, and under them the player's
         * banner, as the game shows it now (Mary, 0.4.2) */
        {
            struct ui_extra ex;

            ex.first = g_first;
            ex.total = g_ln;
            ex.help = row_help(g_rows[g_sel].kind);
            for (i = 0; i < 2; i++)
                ex.act[i] = g_ln + i < g_n ? g_rows[g_ln + i].label : NULL;
            ex.actsel = g_sel >= g_ln ? g_sel - g_ln : -1;
            ui_menu_extra = &ex;
            ui_menu_cols = g_page == PAGE_CTL ? 2 : 1;
            ui_menu_show(tx("AJUSTES", "SETTINGS"), tabs, -N_PAGES, g_page, lp, vp,
                         en, rows, g_sel < g_ln ? g_sel - g_first : -1, footer, &g_geo);
            ui_menu_cols = 1;
            ui_menu_extra = NULL;
        }
        if (prof_get() && g_geo.srow > 0)
            ui_profile_banner(g_geo.sx + 4.0f, g_geo.stop + N_PAGES * g_geo.srow + 22.0f,
                              g_geo.sw - 8.0f, 26.0f);
    }
drop:
    if (g_gp && g_page == PAGE_PROF) {  /* the gradient picker, over the menu */
        struct plat_grad g;
        unsigned key = 2166136261u;
        const char *c;

        gp_state(&g);
        for (c = g.css; *c; c++)
            key = (key ^ (unsigned char)*c) * 16777619u;
        for (c = g.lfrom; *c; c++)      /* the language */
            key = (key ^ (unsigned char)*c) * 16777619u;
        key = (key ^ (unsigned)(g.focus + 1)) * 16777619u;
        key = (key ^ (unsigned)g.cursor) * 16777619u;
        key = (key ^ (unsigned)(g.active + 1)) * 16777619u;
        key = (key ^ (unsigned)g.empty) * 16777619u;
        ui_gradient_show(&g, key, &g_gp_hit);
    }
    if (g_drop) {                       /* the open list, over the menu */
        char df[384];

        snprintf(df, sizeof df, "%s %s   %s %s", ok, tx("ELIGE", "PICK"),
                 k, tx("VUELVE", "BACK"));
        if (drop_grid(g_drop_kind)) {
            const unsigned char *cells[MAX_DROP];
            const struct profile *p = prof_get();
            unsigned key = (unsigned)g_drop_kind * 2654435761u ^ (p ? prof_look_key(p) : 0);
            char t[96];

            for (i = 0; i < g_drop_n; i++)
                cells[i] = g_drop_cell[i];
            /* the title names the one under the cursor */
            snprintf(t, sizeof t, "%s: %s", g_drop_title, g_drop_lab[g_drop_sel]);
            for (i = 0; t[i]; i++)
                key = (key ^ (unsigned char)t[i]) * 16777619u;
            if (g_drop_kind == R_PICON)
                ui_grid_show(t, cells, g_drop_n, 8, 96, 34, g_drop_sel, df, key, &g_ggeo);
            else
                ui_grid_show(t, cells, g_drop_n, PAL_COLS, 64, 22, g_drop_sel, df,
                             key, &g_ggeo);
        } else {
            const char *dl[VIS_DROP], *dv[VIS_DROP];
            int de[VIS_DROP], dn;

            if (g_drop_sel < g_drop_first)
                g_drop_first = g_drop_sel;
            if (g_drop_sel >= g_drop_first + VIS_DROP)
                g_drop_first = g_drop_sel - VIS_DROP + 1;
            dn = g_drop_n - g_drop_first < VIS_DROP ? g_drop_n - g_drop_first : VIS_DROP;
            for (i = 0; i < dn; i++) {
                dl[i] = g_drop_lab[g_drop_first + i];
                dv[i] = g_drop_first + i == g_drop_cur ? tx("ACTUAL", "CURRENT") : "";
                de[i] = 1;
            }
            ui_menu_layer = 1;
            ui_menu_show(g_drop_title, NULL, 0, 0, dl, dv, de, dn,
                         g_drop_sel - g_drop_first, df, &g_dgeo);
            ui_menu_layer = 0;
        }
    }
}

/* The player's badge on the main menu (game_main.c calls it after the
 * frame): the profile's icon and name, bottom right. */
void set_menu_badge(void)
{
    static unsigned char *icon;
    static int icon_key = -1;
    const struct profile *p = prof_get();
    unsigned key = 2166136261u;
    const char *c;
    int k;

    if (!p)
        return;
    k = (int)prof_look_key(p);
    if (k != icon_key || !icon) {
        free(icon);
        icon = prof_icon_rgba(p->icon, p->alt, p->color, p->dark, p->color2, p->angle, 96);
        icon_key = k;
    }
    for (c = p->name; *c; c++)
        key = (key ^ (unsigned char)*c) * 16777619u;
    ui_badge(p->name, icon, 96, key ^ (unsigned)k);
}

/* ---------------------------------------------------------------- save
 *
 * umk3.ini rewritten in place: the launcher's lines this menu sets get the
 * new value, the rest stay as they were, and those missing go at the end.
 * A value of NULL removes the line (render_width= when the 3D resolution
 * follows the window, as the launcher leaves it out). */

#define MAX_KV 96
static struct { char k[24]; char v[48]; int del, done; } g_kv[MAX_KV];
static int g_nkv;

static void put(const char *k, const char *fmt, ...)
{
    va_list ap;

    if (g_nkv >= MAX_KV)
        return;
    snprintf(g_kv[g_nkv].k, sizeof g_kv[0].k, "%s", k);
    g_kv[g_nkv].del = fmt == NULL;
    g_kv[g_nkv].done = 0;
    g_kv[g_nkv].v[0] = 0;
    if (fmt) {
        va_start(ap, fmt);
        vsnprintf(g_kv[g_nkv].v, sizeof g_kv[0].v, fmt, ap);
        va_end(ap);
    }
    g_nkv++;
}

static void put_pad(const char *pre, int player)
{
    static const char *const n6[13] = {
        "hp", "lp", "block", "hk", "lk", "run", "special", "pause", "moves",
        "settings", "rules", "tag", "assist"
    };
    static const int a6[13] = { 0, 1, 2, 3, 4, 5, 6, 14, 15, 16, 17, 18, 19 };
    static const char *const n5[4] = { "p", "b", "k", "r" };
    static const int a5[4] = { 7, 9, 10, 12 };
    char k[24], v[48];
    int i;

    snprintf(k, sizeof k, "%s", pre);
    put(k, "%s", port_pad_device(player));
    for (i = 0; i < 13; i++) {
        snprintf(k, sizeof k, "%s_%s", pre, n6[i]);
        mask_names(*port_pad_action(player, a6[i]), v, sizeof v);
        put(k, "%s", v);
    }
    for (i = 0; i < 4; i++) {
        snprintf(k, sizeof k, "%s5_%s", pre, n5[i]);
        mask_names(*port_pad_action(player, a5[i]), v, sizeof v);
        put(k, "%s", v);
    }
}

static void write_kv(const char *path);

/* Port: TAG TEAM's two buttons for the moves list (GameCode.c MovesList):
 * the combination, the key and the pad button bound, "HP+HK / Y / L3" */
void port_tag_controls_text(int player, int assist, char *out, int n)
{
    char key[32], pad[48];
    int i;

    plat_key_label(player ? (assist ? PK_P2_ASSIST : PK_P2_TAG)
                          : (assist ? PK_ASSIST : PK_TAG), key, sizeof key);
    mask_names(*port_pad_action(player, assist ? 19 : 18), pad, sizeof pad);
    for (i = 0; pad[i]; i++)
        if (pad[i] >= 'a' && pad[i] <= 'z')
            pad[i] = (char)(pad[i] - 32);
    for (i = 0; key[i]; i++)
        if (key[i] >= 'a' && key[i] <= 'z')
            key[i] = (char)(key[i] - 32);
    snprintf(out, (size_t)n, "%s / %s%s%s", assist ? "LP+LK" : "HP+HK",
             key[0] ? key : "-", pad[0] ? " / " : "", pad);
}

/* One key of umk3.ini, the others kept (the local versus's rules window,
 * debug_menu.c: vs_rules=). */
void set_menu_put_key(const char *k, const char *v)
{
    const char *path = port_ini_path();

    if (!path || !path[0])
        return;
    g_nkv = 0;
    put(k, "%s", v);
    write_kv(path);
}

static void save_ini(void)
{
    static const char *const kn[10] = {
        "up", "down", "left", "right", "hp", "lp", "block", "hk", "lk", "run"
    };
    static const char *const n5[4] = { "p", "b", "k", "r" };
    static const char *const tq[3] = { "iphone", "ipad", "max" };
    const char *path = port_ini_path();
    struct port_gfx g;
    char k[24];
    int i;

    if (!path || !path[0])
        return;
    port_gfx_get(&g);
    g_nkv = 0;
    put("width", "%d", g.w);
    put("height", "%d", g.h);
    put("fullscreen", "%d", g.mode == 2);
    put("borderless", "%d", g.mode == 1);
    put("monitor", "%d", g.monitor);
    put("antialiasing", "%d", g.aa);
    if (g.rw > 0) {
        put("render_width", "%d", g.rw);
        put("render_height", "%d", g.rh);
    } else {
        put("render_width", NULL);
        put("render_height", NULL);
    }
    put("aspect", "%s", g.aspect);
    put("ui_size", "%s", g.ui ? "ipad" : "iphone");
    put("texture_quality", "%s", tq[g.texq]);
    put("hide_controls", "%d", g.hidectl);
    put("language", "%s", port_language());
    put("renderer", "%s", port_renderer() == RGL_VULKAN ? "vulkan"
                        : port_renderer() == RGL_D3D12 ? "d3d12" : "opengl");
    put("smooth_anims", "%d", port_smooth_anims);
    put("noob_saibot", "%d", port_noob_saibot);
    put("human_smoke_cell", "%d", port_human_smoke_cell);
    put("xmas_hat", "%d", port_xmas_hat);
    put("tag_regen", "%d", PortTagRegen);
    put("tag_time_team", "%d", PortTagTimeTeam);
    put("corner_buttons", "%d", port_corner_buttons);
    put("menu_clicks", "%d", port_menu_clicks);
    put("kombo_slide", "%d", port_kombo_slide);
    put("music_volume", "%d", port_music_pct);
    put("sfx_volume", "%d", port_sfx_pct);
    put("gpu", "%s", rgl_gpu[0] ? rgl_gpu : "auto");
    put("audio_device", "%s", plat_audio_device_name()[0] ? plat_audio_device_name() : "auto");
    put("vsync", "%d", rgl_vsync);
    put("low_latency", "%d", rgl_low_latency);
    put("hd_models", "%d", port_hd_models);
    put("mkx_light", "%d", port_mkx_light);
    put("smooth_models", "%d", port_smooth_models);
    put("sharp_edge_angle", "%d", (int)(port_sharp_angle + 0.5f));
    put("sharp_edge_strength", "%d", (int)(port_sharp_strength * 100.0f + 0.5f));
    put("rt_shadows", "%d", rgl_shadows);
    put("ao", "%d", rgl_ao);
    put("contact_shadows", "%d", rgl_contact_shadows);
    put("rt", "%d", rgl_rt);
    put("bloom", "%d", gfx_bloom);
    put("tonemap", "%d", gfx_tonemap);
    put("graphics_preset", "%s", gfx_preset_key(gfx_preset()));
    put("dlss5", "%d", neural_dlss5);
    put("dlss5_preset", "%s", neural_presets[neural_preset_index].key);
    put("dlss5_hud_layer", "%d", neural_layers);
    put("dlss5_neural", "%d", neural_nr);
    put("dlss5_scale", "%d", neural_scale);
    put("dlss5_stage", "%.2f", neural_stage);
    put("dlss5_fighters", "%.2f", neural_fighters);
    put("replay_scale", "%d", dbg_replay_pct);
    put("buttons", "%d", port_buttons());
    {
        static const char *const st[6] = { "auto", "xbox", "ps5", "nintendo", "ps4", "dreamcast" };
        put("pad_icons", "%s", st[plat_pad_glyph_style(0, -1)]);
        put("p2pad_icons", "%s", st[plat_pad_glyph_style(1, -1)]);
    }
    for (i = 0; i < 10; i++) {
        snprintf(k, sizeof k, "key_%s", kn[i]);
        put(k, "%d", plat_key_bound(PK_UP + i));
        snprintf(k, sizeof k, "p2key_%s", kn[i]);
        put(k, "%d", plat_key_bound(PK_P2_UP + i));
    }
    put("key_special", "%d", plat_key_bound(PK_SPECIAL));
    put("key_pause", "%d", plat_key_bound(PK_PAUSE));
    put("key_moves", "%d", plat_key_bound(PK_MOVES));
    put("key_rules", "%d", plat_key_bound(PK_RULES));
    put("key_outfit", "%d", plat_key_bound(PK_OUTFIT));
    put("key_color", "%d", plat_key_bound(PK_COLOR));
    put("p2key_special", "%d", plat_key_bound(PK_P2_SPECIAL));
    put("p2key_pause", "%d", plat_key_bound(PK_P2_PAUSE));
    put("p2key_moves", "%d", plat_key_bound(PK_P2_MOVES));
    put("p2key_ok", "%d", plat_key_bound(PK_P2_OK));
    put("key_tag", "%d", plat_key_bound(PK_TAG));
    put("key_assist", "%d", plat_key_bound(PK_ASSIST));
    put("p2key_tag", "%d", plat_key_bound(PK_P2_TAG));
    put("p2key_assist", "%d", plat_key_bound(PK_P2_ASSIST));
    for (i = 0; i < 4; i++) {
        snprintf(k, sizeof k, "key5_%s", n5[i]);
        put(k, "%d", plat_key_bound(PK_5_P + i));
        snprintf(k, sizeof k, "p2key5_%s", n5[i]);
        put(k, "%d", plat_key_bound(PK_P2_5_P + i));
    }
    put_pad("pad", 0);
    put_pad("p2pad", 1);
    write_kv(path);
}

/* buttons= alone: the layout the game's own menus changed (OPTIONS, the
 * pause menu), kept for the next start (game_main.c) */
void port_ini_put_buttons(int n)
{
    const char *path = port_ini_path();

    if (!path || !path[0])
        return;
    g_nkv = 0;
    put("buttons", "%d", n);
    write_kv(path);
}

/* g_kv's lines into umk3.ini, the rest kept */
static void write_kv(const char *path)
{
    char *buf = NULL, *line, *next;
    long size = 0;
    FILE *f;
    int i;

    f = fopen(path, "rb");
    if (f) {
        fseek(f, 0, SEEK_END);
        size = ftell(f);
        fseek(f, 0, SEEK_SET);
        buf = malloc((size_t)size + 1);
        if (buf && fread(buf, 1, (size_t)size, f) != (size_t)size)
            size = 0;
        fclose(f);
    }
    if (!buf)
        size = 0;
    f = fopen(path, "wb");
    if (!f) {
        printf("settings menu: cannot write %s\n", path);
        free(buf);
        return;
    }
    if (buf) {
        buf[size] = 0;
        for (line = buf; line && *line; line = next) {
            char *eq, *end;
            size_t n;

            next = strchr(line, '\n');
            if (next)
                *next++ = 0;
            end = line + strlen(line);
            if (end > line && end[-1] == '\r')
                *--end = 0;
            if (!*line)
                continue;
            eq = strchr(line, '=');
            n = eq ? (size_t)(eq - line) : 0;
            for (i = 0; i < g_nkv; i++)
                if (n && strlen(g_kv[i].k) == n && strncmp(line, g_kv[i].k, n) == 0)
                    break;
            if (i == g_nkv)
                fprintf(f, "%s\n", line);
            else if (!g_kv[i].del && !g_kv[i].done) {
                fprintf(f, "%s=%s\n", g_kv[i].k, g_kv[i].v);
                g_kv[i].done = 1;
            }
        }
    }
    for (i = 0; i < g_nkv; i++)
        if (!g_kv[i].del && !g_kv[i].done)
            fprintf(f, "%s=%s\n", g_kv[i].k, g_kv[i].v);
    fclose(f);
    free(buf);
    printf("settings menu: saved %s\n", path);
}

/* UMK3_SETTINGS="tick[:page]" (game_main.c): the menu open at that page,
 * for a script's screenshot */
void set_menu_page(int page);

/* a script's page, its nth row that can be chosen (game_main.c UMK3_SETTINGS) */
void set_menu_script(int page, int nth)
{
    int i;

    set_menu_page(page);
    build();
    for (i = 0; i < g_n && nth >= 0; i++)
        if (g_rows[i].en && nth-- == 0)
            g_sel = i;
}

void set_menu_page(int page)
{
    if (page >= 0 && page < N_PAGES && page != g_page) {
        turn_page(page - g_page);
        build();
    }
}

#if defined(UMK3_GODOT) && !defined(UMK3_LEGACY)
#include "godot_settings.h"            /* the Godot version's own options screen */
#endif
