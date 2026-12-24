/* palette_studio.c -- the PALETTE STUDIO's panel and keys. Port, not in the
 * binary (Mary 2026-12-18, after MK4's CUSTOMIZE and SKIN PICTURE).
 *
 * The fighter stands alone in his stance before a stage's picture -- a
 * scene of its own in the front end (FrontEnd.c), no fight (Mary). Two pages:
 *
 *   COLOR   a full colour picker -- a square of saturation and light at
 *           the hue, a strip of hues beside it -- and MK4's three bars,
 *           COLOR, LIGHT and SAT, for the pad; the swatch of the colour and
 *           of the cloth's own; SAVE, ORIGINAL, PHOTO, EXIT. The fighter
 *           recoloured as it moves (draw_gl.c port_pal_refresh).
 *   PHOTO   a frame over the view; the fighter turned, the camera tilted,
 *           slid and zoomed; A or the button takes the picture inside the
 *           frame: the palette's photograph in the list.
 *
 * What is made is kept by custom_palettes.c; its EXIT back to the list
 * (cp_studio.quit, FrontEnd.c). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "platform/platform.h"
#include "custom_palettes.h"
#include "photo_mode.h"
#include "palettes.h"
#include "mods.h"
#include "xmas_hat.h"

extern int   limeScreenWidth, limeScreenHeight;
extern float FE_HeightScale, FE_WidthScale;
extern float PortMouseX, PortMouseY;
extern char  Language[10];
extern const char *CharacterNames[27];

void limeFillRect(float x, float y, float w, float h, float r, float g, float b, float a);
void limeFillRectGrad(float x, float y, float w, float h, const float *c);
void limeEnableAlphaBlending_Basic(void);
void limeSet2DDrawing(void);
void limeDisableDepthTest(void);
void PortPhotoText(const char *s, float x, float y, int align, float scale, const float rgb[3]);
void port_pal_refresh(int n);           /* draw_gl.c */

static int es(void) { return Language[0] == 'E' && Language[1] == 'S'; }
static const char *tx(const char *a, const char *b) { return es() ? a : b; }
static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }

static const float C_BONE[3]   = { 0.93f, 0.90f, 0.85f };
static const float C_ASH[3]    = { 0.66f, 0.62f, 0.57f };
static const float C_BRONZE[3] = { 0.85f, 0.60f, 0.29f };
static const float C_GOLD[3]   = { 1.00f, 0.80f, 0.32f };

enum { PG_COLOR, PG_PHOTO, PG_LOAD };
#define PS_LROW 18.0f                  /* a row of CARGAR's list */
static int   g_page, g_row;             /* the pad's bar: 0 COLOR 1 LIGHT 2 SAT */
static int   g_dirty, g_changed;        /* to recolour; changed since saved */
static int   g_still = -1;              /* frames since the colour last moved (-1: done) */
static int   g_drag;                    /* the mouse: 1 square 2 strip 3..5 bars 6 view */
static int   g_mouse_was, g_mx0, g_my0;
static char  g_toast[96];
static int   g_toast_t;
static int   g_quit_armed;              /* EXIT with changes: once more */
static int   g_pad_last;
static unsigned g_pb_was;
static int   g_k_was[16];
static int   g_refresh_wait;

/* the view (FrontEnd.c draws the fighter by it): his turn in degrees, the
 * camera's distance and tilt, where he stands in the picture */
static float g_turn, g_dist = 6.3f, g_tilt = 0.22f, g_side = 0.0f, g_up = 0.0f;

static void view_reset(void)
{
    g_turn = 0.0f;
    g_dist = 6.3f;
    g_tilt = 0.22f;            /* a little from above: easier to handle (Mary) */
    g_side = 0.0f;                      /* on him: the camera goes round him (Mary) */
    g_up = 0.0f;
}

/* turn (degrees), tilt (degrees), zoom (a factor), slide right and up */
/* The camera's limits (Mary: it went through the floor and the walls):
 * round him only on the stage's side -- a stage is built to be seen from
 * the front and has nothing behind -- never nearer than his reach or
 * further than the stage holds, and never under the floor: its eye at
 * least PS_FLOOR over it. FrontEnd.c aims at PS_AIM over his feet plus g_up. */
#define PS_TURN_MAX 85.0f
#define PS_FLOOR    0.35f
#define PS_AIM      1.0f              /* FrontEnd.c cp_studio_scene's at[2] */
static void view_limits(void)
{
    float lo;

    g_turn = clampf(g_turn, -PS_TURN_MAX, PS_TURN_MAX);
    g_dist = clampf(g_dist, 1.8f, 7.5f);
    g_up = clampf(g_up, PS_FLOOR - PS_AIM, 1.2f);  /* what it looks at, over the floor */
    g_side = clampf(g_side, -2.0f, 2.0f);
    lo = (PS_FLOOR - PS_AIM - g_up) / g_dist;
    lo = asinf(clampf(lo, -1.0f, 1.0f));
    g_tilt = clampf(g_tilt, lo, 1.2f);
}

static void view_move(float turn, float tilt, float zoom, float right, float up)
{
    g_turn += turn;
    g_tilt += tilt * 0.02f;
    if (zoom > 0.0f)
        g_dist /= zoom;
    if (g_page == PG_PHOTO) {           /* the photo's page slides too; the colour's only turns (Mary) */
        g_side -= right * 2.0f;
        g_up += up * 2.0f;
    }
    view_limits();
}

/* the photo page frames him in the middle; the colour page beside the panel */
static void set_page(int pg)
{
    g_page = pg;
    g_side = 0.0f;
    g_up = pg == PG_PHOTO ? -0.25f : 0.0f;  /* the photo: down to his feet */
    g_dist = pg == PG_PHOTO ? 6.8f : 6.3f;
    view_limits();
}

void ps_view(float *turn, float *dist, float *tilt, float *side, float *up)
{
    *turn = g_turn;
    *dist = g_dist;
    *tilt = g_tilt;
    *side = g_side;
    *up = g_up;
}

static void hsv_rgb(float h, float s, float v, float rgb[3])
{
    float c = v * s, hp = fmodf(h / 60.0f + 6.0f, 6.0f);
    float x = c * (1.0f - fabsf(fmodf(hp, 2.0f) - 1.0f)), m = v - c;
    float r = 0, g = 0, b = 0;

    if (hp < 1)      { r = c; g = x; }
    else if (hp < 2) { r = x; g = c; }
    else if (hp < 3) { g = c; b = x; }
    else if (hp < 4) { g = x; b = c; }
    else if (hp < 5) { r = x; b = c; }
    else             { r = c; b = x; }
    rgb[0] = r + m;
    rgb[1] = g + m;
    rgb[2] = b + m;
}

static void toast(const char *s)
{
    snprintf(g_toast, sizeof g_toast, "%s", s);
    g_toast_t = 150;
}

/* ------------------------------------------------------------ geometry */

typedef struct { float x, y, w, h; } RECT;

static int in_rect(const RECT *r, float x, float y)
{
    return x >= r->x && x < r->x + r->w && y >= r->y && y < r->y + r->h;
}

typedef struct {
    RECT panel, sq, strip, bar[4], sw, orig, b_save, b_new, b_load, b_orig, b_photo, b_exit, b_tl, b_tr;
    RECT tab[5], b_hat, b_all, b_adv, skinb;
    RECT list, l_back, l_new;
    RECT frame, p_shot, p_back, p_zin, p_zout;
} LAYOUT;

static float g_ui = 1.0f;                /* the panel's scale, to fit the screen */

/* the two lists (Mary): SKIN, and the palette to start from on that skin
 * (FrontEnd.c cp_from_options); g_menu 1 the palette's open, 2 SKIN's */
int  cp_from_options(int kind, int *out, int max);
void cp_from_name(int kind, int v, char *out, int size);
void cp_studio_rebase(int skin, int col);
int  cp_live_skin(void);
static int g_menu, g_msel, g_mn, g_mopt[24], g_base, g_nskins;

/* an open list's row k, under the box it drops from, at least 3/5 of the
 * panel wide, its right edge on the box's */
static RECT menu_row(const RECT *box, const RECT *panel, int k)
{
    float s = FE_HeightScale * g_ui, w = box->w;
    if (w < panel->w * 0.55f)
        w = panel->w * 0.55f;
    return (RECT){ box->x + box->w - w, box->y + box->h + 2.0f * s + k * 17.0f * s, w, 17.0f * s };
}

/* the fighter's parts (palettes.ini name1/name2: Kabal's trousers and
 * jacket, the ninjas' suit and hair), the one the hue bar turns, and
 * ADVANCED -- light and saturation, for those who know more (Mary) */
static int  g_has2, g_has3, g_has4, g_zone, g_adv;
static char g_zn[4][40];   /* the third and fourth: WHITE HOOD's trousers, shoes (palettes.ini name3, name4) */
/* the parts' numbers in cp_live: hue, sat x, light x, intensity */
#define Z_HAT 4                        /* the Christmas hat's cloth, a part of its own (Mary) */
static const int g_pidx[5][4] = { { 0, 1, 2, 6 }, { 3, 4, 5, 7 }, { 8, 9, 10, 11 }, { 12, 13, 14, 15 }, { 16, 17, 18, 19 } };
static int nzones(void) { return g_has4 ? 4 : g_has3 ? 3 : g_has2 ? 2 : 1; }
static int hat_on(void) { return xmas_hat_have() && xmas_hat_worn((int)cp_live[CP_HAT]); }
/* the tabs: the sheet's parts, then the hat's while it is worn */
static int ntabs(void) { return nzones() + hat_on(); }
static int tab_zone(int t) { return t >= nzones() ? Z_HAT : t; }
static int zone_tab(int z) { return z == Z_HAT ? nzones() : z; }

static const char *zone_word(int z)
{
    const char *n = g_zn[z & 3], *bar = strchr(n, '|');
    static char out[4][40];

    if (z == Z_HAT)
        return tx("GORRO", "HAT");
    if (!n[0])
        return z == 3 ? tx("PARTE 4", "PART 4") : z == 2 ? tx("PARTE 3", "PART 3") : z ? tx("PARTE 2", "PART 2") : tx("PARTE 1", "PART 1");
    if (!bar)
        return n;
    if (es())
        snprintf(out[z], sizeof out[z], "%.*s", (int)(bar - n), n);
    else
        snprintf(out[z], sizeof out[z], "%s", bar + 1);
    return out[z];
}

/* Tight (Mary: too much empty room in the words and the boxes): each label
 * beside what it names, the buttons as tall as their words want */
#define PS_ROW   15.0f                  /* a button's height */
#define PS_GAP   3.0f
static LAYOUT layout_at(float s)
{
    LAYOUT L;
    float W = (float)limeScreenWidth, H = (float)limeScreenHeight;
    float pw = 190.0f * s, px = W - pw - 8.0f * s, py = 8.0f * s, x, y, w, bh = PS_ROW * s, g = PS_GAP * s;
    int i;

    memset(&L, 0, sizeof L);
    L.panel.x = px;
    L.panel.y = py;
    L.panel.w = pw;
    x = px + 7.0f * s;
    w = pw - 14.0f * s;
    y = py + 30.0f * s;                 /* the title and the name above */
    if (ntabs() > 1) {                  /* the parts, a tab each */
        int nt = ntabs(), t;
        float tw = (w - 1.5f * s * (float)(nt - 1)) / (float)nt;
        for (t = 0; t < nt; t++)
            L.tab[t] = (RECT){ x + (float)t * (tw + 1.5f * s), y, tw, bh };
        y += bh + g + 1.0f * s;
    }
    if (ntabs() > 1) {                  /* the part's colour on every part (Mary) */
        L.b_all = (RECT){ x, y, w, bh };
        y += bh + g;
    }
    if (xmas_hat_have()) {              /* the Christmas hat, on or off (Mary) */
        L.b_hat = (RECT){ x, y, w, bh };
        y += bh + g;
    }
    if (g_nskins > 1) {                 /* SKIN's list (Mary) */
        L.skinb = (RECT){ x, y, w, 18.0f * s };
        y += 18.0f * s + g;
    }
    /* the hue (Mary): the colour and the part's own, the hues under */
    L.sw = (RECT){ x, y, w * 0.70f, 22.0f * s };
    L.orig = (RECT){ x + w * 0.72f, y, w * 0.28f, 22.0f * s };
    y += 22.0f * s + g + 11.0f * s;     /* COLOR's word over the bar */
    L.bar[0] = (RECT){ x, y, w, 16.0f * s };
    y += 16.0f * s + g + 2.0f * s;
    L.bar[3] = (RECT){ x + 62.0f * s, y + 2.0f * s, w - 62.0f * s, 9.0f * s };   /* INTENSITY */
    y += 15.0f * s;
    L.b_adv = (RECT){ x, y, w, bh };    /* ADVANCED, and its two bars */
    y += bh + g;
    if (g_adv)
        for (i = 1; i < 3; i++) {
            L.bar[i] = (RECT){ x + 50.0f * s, y + 2.0f * s, w - 50.0f * s, 9.0f * s };
            y += 15.0f * s;
        }
    y += 2.0f * s;
    L.b_tl = (RECT){ x, y, 20.0f * s, bh };
    L.b_tr = (RECT){ x + w - 20.0f * s, y, 20.0f * s, bh };
    y += bh + g;
    L.b_save = (RECT){ x, y, w * 0.5f - 1.5f * s, bh + 2.0f * s };
    L.b_new  = (RECT){ x + w * 0.5f + 1.5f * s, y, w * 0.5f - 1.5f * s, bh + 2.0f * s };
    y += bh + 2.0f * s + g;
    L.b_load  = (RECT){ x, y, w * 0.5f - 1.5f * s, bh };
    L.b_orig  = (RECT){ x + w * 0.5f + 1.5f * s, y, w * 0.5f - 1.5f * s, bh };
    y += bh + g;
    L.b_photo = (RECT){ x, y, w * 0.5f - 1.5f * s, bh };
    L.b_exit  = (RECT){ x + w * 0.5f + 1.5f * s, y, w * 0.5f - 1.5f * s, bh };
    y += bh + 6.0f * s;
    L.panel.h = y - py;
    /* CARGAR's list in the same panel, BACK under it */
    L.list = (RECT){ x, py + 25.0f * s, w, L.panel.h - 25.0f * s - bh - 12.0f * s };
    L.l_back = (RECT){ x, py + L.panel.h - bh - 6.0f * s, w, bh };
    L.l_new = (RECT){ x, L.list.y + 18.0f * s, w, bh + 2.0f * s };
    s = FE_HeightScale;                 /* the photo page's frame: the screen's */

    /* the photo's frame: a portrait, 3 by 4, in the middle */
    L.frame.h = H * 0.76f;
    L.frame.w = L.frame.h * 0.75f;
    L.frame.x = (W - L.frame.w) * 0.5f;
    L.frame.y = H * 0.05f;
    {
        float by = L.frame.y + L.frame.h + 5.0f * s, bw = 64.0f * s, cx = W * 0.5f;
        L.p_shot = (RECT){ cx - bw - 28.0f * s, by, bw, 15.0f * s };
        L.p_back = (RECT){ cx + 28.0f * s, by, bw, 15.0f * s };
        L.p_zout = (RECT){ cx - 23.0f * s, by, 19.0f * s, 15.0f * s };
        L.p_zin  = (RECT){ cx + 4.0f * s, by, 19.0f * s, 15.0f * s };
    }
    return L;
}

/* the panel as big as it is meant, or smaller to fit between the top and
 * the hints' bar */
static LAYOUT layout(void)
{
    float s = FE_HeightScale, H = (float)limeScreenHeight;
    LAYOUT L = layout_at(s);
    float room = H - 18.0f * s - L.panel.y - 4.0f * s;

    g_ui = 1.0f;
    if (L.panel.h > room && L.panel.h > 0.0f) {
        g_ui = room / L.panel.h;
        L = layout_at(s * g_ui);
    }
    return L;
}

/* the hue bar turns the part chosen: the first's cp_live[0], the second's
 * cp_live[3] (-1, left as it is, until first turned) */
static int zone_now(void)  { return g_zone == Z_HAT ? (hat_on() ? Z_HAT : 0) : g_zone < nzones() ? g_zone : 0; }
static float *hue_of_zone(void)
{
    if (zone_now() == Z_HAT)
        return &cp_live[16];
    if (g_zone == 3 && g_has4) {        /* the fourth: cp_live[12] */
        if (cp_live[12] < 0.0f)
            cp_live[12] = cp_ref4[0];
        return &cp_live[12];
    }
    if (g_zone == 2 && g_has3) {        /* the third: cp_live[8], -1 until turned */
        if (cp_live[8] < 0.0f)
            cp_live[8] = cp_ref3[0];
        return &cp_live[8];
    }
    if (g_zone == 1 && g_has2) {
        if (cp_live[3] < 0.0f)
            cp_live[3] = cp_ref2[0];
        return &cp_live[3];
    }
    return &cp_live[0];
}

/* ADVANCED's factors of the part chosen (Mary: each part its own) */
static int sat_idx(void)   { return g_pidx[zone_now()][1]; }
static int light_idx(void) { return g_pidx[zone_now()][2]; }
static int str_idx(void)   { return g_pidx[zone_now()][3]; }
static const float hat_ref[3] = { 0.0f, 0.91f, 0.62f };     /* red */
static const float *ref_of(int z) { return z == Z_HAT ? hat_ref : z == 3 ? cp_ref4 : z == 2 ? cp_ref3 : z == 1 ? cp_ref2 : cp_ref; }

/* the parts of the sheet being coloured: an added skin's own palettes.ini
 * section (NOOBSAIBOT_WHITEHOOD: hood, shirt, trousers), else the
 * fighter's */
static void zones_read(void)
{
    char sec[64];
    int skin = cp_live_from / 16;

    sec[0] = 0;
    if (skin > 0)
        mods_skin_stem(skin, sec, sizeof sec);
    if (!sec[0])
        snprintf(sec, sizeof sec, "%s", cp_live_base);
    g_has2 = pal_zones(sec, g_zn[0], g_zn[1], sizeof g_zn[0]);
    g_has3 = g_has2 && pal_zone3(sec, g_zn[2], sizeof g_zn[2]);
    g_has4 = g_has3 && pal_zone4(sec, g_zn[3], sizeof g_zn[3]);
    g_zone = zone_now();
}

/* the part chosen's colour -- hue, light, saturation, intensity -- on
 * every part, in one go (Mary 2026-12-19) */
static void act_all(void)
{
    int n = ntabs(), zn = zone_now(), z, i;
    float c[4];

    for (i = 0; i < 4; i++)
        c[i] = cp_live[g_pidx[zn][i]];
    if (c[0] < 0.0f)                    /* a part left as it is: its own hue */
        c[0] = ref_of(zn)[0];
    for (z = 0; z < n; z++)
        for (i = 0; i < 4; i++)
            cp_live[g_pidx[tab_zone(z)][i]] = c[i];
    g_dirty = g_changed = 1;
    toast(tx("MISMO COLOR EN TODAS LAS PARTES", "SAME COLOUR ON EVERY PART"));
}

/* every part as it was: the second's and third's hues left, factors 1 */
static void parts_reset(void)
{
    cp_live[1] = cp_live[2] = cp_live[4] = cp_live[5] = 1.0f;
    cp_live[3] = -1.0f;
    cp_live[6] = cp_live[7] = 0.0f;
    cp_live[8] = -1.0f;
    cp_live[9] = cp_live[10] = 1.0f;
    cp_live[11] = 0.0f;
    cp_live[12] = -1.0f;
    cp_live[13] = cp_live[14] = 1.0f;
    cp_live[15] = 0.0f;
    cp_live[16] = cp_live[19] = 0.0f;   /* the hat red again, on or off as it was */
    cp_live[17] = cp_live[18] = 1.0f;
}

/* the hat put on or taken off. Off on an ordinary day is "by the date", so
 * it is still worn at Christmas; off at Christmas is off */
static void act_hat(void)
{
    if (hat_on()) {
        cp_live[CP_HAT] = xmas_hat_day() ? 2.0f : 0.0f;
        g_zone = zone_now();
    } else {
        cp_live[CP_HAT] = 1.0f;
        if (!hat_on())
            return;
        g_zone = Z_HAT;                 /* its colour next */
    }
    g_changed = 1;
}

static void hue_set(float h)  { *hue_of_zone() = h; }
static void hue_turn(float d) { float *h = hue_of_zone(); *h = fmodf(*h + d + 360.0f, 360.0f); }

/* -------------------------------------------------------------- actions */

/* SAVE over the palette edited, or SAVE AS NEW (Mary). The game's own
 * colours 1..6 are never written: the studio only makes palettes of its
 * own (an online match must see the colours it was told) */
static void save(int as_new)
{
    char nm[40];

    if (!as_new && cp_studio.uid > 0 && cp_find(cp_studio.uid)) {
        cp_set(cp_studio.uid, cp_live);
    } else {
        int n, ids[CP_MAX];
        const char *c = cp_studio.ch >= 0 && cp_studio.ch < 27 && CharacterNames[cp_studio.ch]
                        ? CharacterNames[cp_studio.ch] : "FIGHTER";
        n = cp_of(cp_studio.ch, ids, CP_MAX);
        snprintf(nm, sizeof nm, "%.20s %d", c, n + 1);
        cp_studio.uid = cp_add(cp_studio.ch, nm, cp_live);
        if (!cp_studio.uid) {
            toast(tx("LA LISTA ESTA LLENA", "THE LIST IS FULL"));
            return;
        }
    }
    port_pal_refresh(CP_BASE + cp_studio.uid);  /* a fight that has it loaded */
    g_changed = 0;
    g_quit_armed = 0;
    toast(as_new ? tx("GUARDADA COMO NUEVA", "SAVED AS NEW") : tx("PALETA GUARDADA", "PALETTE SAVED"));
}

static void act_save(void)     { save(0); }
static void act_save_new(void) { save(1); }

static void act_original(void)
{
    if (!cp_ref_known)
        return;
    cp_live[0] = cp_ref[0];             /* every part as it was, ADVANCED off */
    parts_reset();
    g_dirty = g_changed = 1;
}

static void act_menu_open(int which)
{
    int k, cur = which == 2 ? cp_live_skin() : g_base;
    g_mn = cp_from_options(which == 2 ? 0 : 1, g_mopt, 24);
    g_msel = 0;
    for (k = 0; k < g_mn; k++)
        if (g_mopt[k] == cur)
            g_msel = k;
    g_menu = g_mn > 1 ? which : 0;
}

/* a row taken from the open list: a skin (its palettes start ORIGINAL), or
 * the palette to start from on the skin worn */
static void act_menu_take(int k)
{
    int v = k >= 0 && k < g_mn ? g_mopt[k] : 0, skin = cp_live_skin();
    float c[3];

    if (g_menu == 2) {
        skin = v;
        v = 0;
    }
    g_menu = 0;
    g_base = v;
    cp_studio_rebase(skin, v >= 13 ? v - 10 : 0);
    zones_read();                       /* the skin's own parts */
    cp_live[0] = pal_is_grey(cp_live_base) ? -1.0f : cp_ref[0];
    parts_reset();
    if (v >= 3 && v <= 6 && pal_preset(cp_live_base, v, c)) {
        cp_live[0] = c[0];              /* that colour's hue and factors */
        cp_live[1] = c[1];
        cp_live[2] = c[2];
        g_adv = c[1] != 1.0f || c[2] != 1.0f;
    }
    g_dirty = g_changed = 1;
}

static void act_shot(void)
{
    LAYOUT L = layout();
    float W = (float)limeScreenWidth, H = (float)limeScreenHeight;
    float crop[4];
    char path[1200];

    if (cp_studio.uid <= 0 || g_changed)
        act_save();                     /* a photo is of a palette in the list */
    if (cp_studio.uid <= 0)
        return;
    crop[0] = L.frame.x / W;
    crop[1] = L.frame.y / H;
    crop[2] = L.frame.w / W;
    crop[3] = L.frame.h / H;
    cp_photo_path(cp_studio.uid, path, sizeof path);
    photo_fe_shot(path, crop);
    toast(tx("FOTO GUARDADA", "PHOTO SAVED"));
}

static void act_exit(void)
{
    if (g_changed && !g_quit_armed) {
        g_quit_armed = 1;
        toast(tx("SIN GUARDAR: PULSA SALIR OTRA VEZ", "NOT SAVED: PRESS EXIT AGAIN"));
        return;
    }
    cp_studio.quit = 1;
}

/* ---- CARGAR: a palette made before to start from, his first (Mary) */
typedef struct { char name[40]; char who[24]; float hsl[CP_N]; int uid; } LOADROW;
static LOADROW g_rows[CP_MAX + 8];
static int g_nrows, g_lsel, g_ltop;

static void load_rows(void)
{
    int i, pass, n = cp_count();

    g_nrows = 0;                        /* the game's colours 1..6 are not loaded (Mary) */
    for (pass = 0; pass < 2; pass++)    /* his, then the others' */
        for (i = n - 1; i >= 0 && g_nrows < (int)(sizeof g_rows / sizeof g_rows[0]); i--) {
            const CPAL *p = cp_at(i);
            LOADROW *r;
            if ((p->ch == cp_studio.ch) != (pass == 0))
                continue;
            r = &g_rows[g_nrows++];
            snprintf(r->name, sizeof r->name, "%s", p->name);
            snprintf(r->who, sizeof r->who, "%s", pass ? (p->ch >= 0 && p->ch < 27 ? CharacterNames[p->ch] : "") : "");
            r->uid = pass == 0 ? p->uid : 0;     /* his: OVERWRITE writes it */
            cp_get(p, r->hsl);
        }
    g_lsel = 0;
    g_ltop = 0;
}

static void act_load_open(void)
{
    load_rows();
    g_page = PG_LOAD;
}

/* none made yet: a new one, from the fighter's own colour */
static void act_load_new(void)
{
    cp_studio.uid = 0;
    cp_live[0] = cp_ref_known ? cp_ref[0] : 0.0f;
    parts_reset();
    g_dirty = g_changed = 1;
    g_page = PG_COLOR;
}

static void act_load_take(int i)
{
    if (i < 0 || i >= g_nrows)
        return;
    memcpy(cp_live, g_rows[i].hsl, sizeof cp_live);
    cp_studio.uid = g_rows[i].uid;      /* another fighter's: a new one of his */
    g_dirty = 1;
    g_changed = cp_studio.uid <= 0;
    g_page = PG_COLOR;
    toast(tx("COLOR CARGADO", "COLOUR LOADED"));
}

/* ------------------------------------------------------------- the keys */

static int edge(int i, int down)
{
    int e = down && !g_k_was[i];
    g_k_was[i] = down;
    return e;
}

static int tab_at(const LAYOUT *L, float x, float y)
{
    int t, n = ntabs();

    for (t = 0; n > 1 && t < n; t++)
        if (in_rect(&L->tab[t], x, y))
            return t;
    return -1;
}

/* FrontEnd.c, the studio's first frame */
void ps_start(void)
{
    g_page = PG_COLOR;
    g_row = 0;
    g_zone = 0;
    g_adv = cp_live[1] != 1.0f || cp_live[2] != 1.0f || cp_live[4] != 1.0f || cp_live[5] != 1.0f
         || cp_live[9] != 1.0f || cp_live[10] != 1.0f
         || (hat_on() && (cp_live[17] != 1.0f || cp_live[18] != 1.0f));
    zones_read();
    g_dirty = 1;
    g_changed = cp_studio.uid <= 0;     /* a new one is not in the list yet */
    g_drag = 0;
    g_toast_t = 0;
    g_quit_armed = 0;
    g_refresh_wait = 0;
    g_menu = 0;
    g_base = cp_live_from % 16 >= 3 ? cp_live_from % 16 + 10 : 0;
    {
        int o[24];
        g_nskins = cp_from_options(0, o, 24);
    }
    memset(g_k_was, 0, sizeof g_k_was);
    g_pb_was = ~0u;                     /* nothing held before counts */
    g_mouse_was = 7;
    view_reset();
}

void ps_tick(const PLAT_PAD *pad, int (*key)(int))
{
    const float dt = 1.0f / 60.0f;
    unsigned pb = pad && pad->connected ? pad->buttons : 0;
    unsigned hit = pb & ~g_pb_was;
    int stick_free = !pad || !pad->connected || (fabsf(pad->ax[0]) < 0.3f && fabsf(pad->ax[1]) < 0.3f);
    int lt = key(PK_LEFT) || (pad && pad->connected && pad->left);
    int rt = key(PK_RIGHT) || (pad && pad->connected && pad->right);
    int up = key(PK_UP) || (pad && pad->connected && pad->up);
    int dn = key(PK_DOWN) || (pad && pad->connected && pad->down);
    LAYOUT L = layout();

    if (!cp_studio.ready)
        return;
    if (g_pb_was == ~0u)
        hit = 0;
    g_pb_was = pb;
    if (g_toast_t > 0)
        g_toast_t--;
    if (pb || lt || rt || up || dn)
        g_pad_last = pb != 0 || (pad && pad->connected && (pad->left || pad->right || pad->up || pad->down));
    (void)stick_free;

    /* ---- the sticks and shoulders, both pages: turn, tilt, zoom ---- */
    if (pad && pad->connected) {
        float tr = pad->ax[2], tl = pad->ax[3];
        if (fabsf(tr) > 0.2f || fabsf(tl) > 0.2f)
            view_move(tr * 120.0f * dt, tl * 50.0f * dt, 0.0f, 0.0f, 0.0f);
        if (pb & (1u << PB_L1))
            view_move(-120.0f * dt, 0, 0, 0, 0);
        if (pb & (1u << PB_R1))
            view_move(120.0f * dt, 0, 0, 0, 0);
        if (pb & (1u << PB_L2))
            view_move(0, 0, 1.0f - 0.8f * dt, 0, 0);
        if (pb & (1u << PB_R2))
            view_move(0, 0, 1.0f + 0.8f * dt, 0, 0);
    }
    if (key(PK_PH_ROLL_L))
        view_move(-120.0f * dt, 0, 0, 0, 0);
    if (key(PK_PH_ROLL_R))
        view_move(120.0f * dt, 0, 0, 0, 0);
    if (key(PK_PH_RISE))
        view_move(0, 0, 1.0f + 0.8f * dt, 0, 0);
    if (key(PK_PH_SINK))
        view_move(0, 0, 1.0f - 0.8f * dt, 0, 0);

    if (g_page == PG_COLOR && g_menu) {
        /* ORIG.'s list open: up and down, A takes, B or X closes */
        if (edge(0, up) && g_msel > 0)
            g_msel--;
        if (edge(1, dn) && g_msel < g_mn - 1)
            g_msel++;
        if ((hit & (1u << PB_SOUTH)) || edge(2, key(PK_OK)))
            act_menu_take(g_msel);
        if ((hit & ((1u << PB_EAST) | (1u << PB_WEST))) || edge(5, key(PK_SETTINGS)) || edge(3, key(PK_PH_RESET)))
            g_menu = 0;
        else if (g_nskins > 1 && edge(8, lt || rt))
            act_menu_open(g_menu == 1 ? 2 : 1);     /* left/right: the other list, SKIN */
    } else if (g_page == PG_COLOR) {
        /* MK4's: the arrows the colour, up and down the bar, X ORIGINAL,
         * Y the PHOTO, A SAVE, B EXIT */
        /* the rows: the parts (if two), the hue, ADVANCED's light and
         * saturation when open; up and down among them */
        int rows[8], nr = 0, r;
        if (ntabs() > 1) rows[nr++] = 3;
        if (ntabs() > 1) rows[nr++] = 6;    /* SAME COLOUR ON ALL */
        if (xmas_hat_have()) rows[nr++] = 7;    /* the hat */
        rows[nr++] = 0;
        rows[nr++] = 4;                 /* INTENSITY */
        if (g_adv) { rows[nr++] = 1; rows[nr++] = 2; }
        for (r = 0; r < nr && rows[r] != g_row; r++)
            ;
        if (r == nr)
            r = 0;
        if (edge(0, up))
            r = (r + nr - 1) % nr;
        if (edge(1, dn))
            r = (r + 1) % nr;
        g_row = rows[r];
        if (g_row == 3) {
            if (edge(8, lt || rt))
                g_zone = tab_zone((zone_tab(zone_now()) + (rt ? 1 : ntabs() - 1)) % ntabs());
        } else if (g_row == 6) {
            ;                           /* a button: A */
        } else if (g_row == 7) {
            if (edge(8, lt || rt))
                act_hat();
        } else if (lt || rt) {
            float d = (rt ? 1.0f : -1.0f) * dt;
            if (g_row == 0)
                hue_turn(d * 90.0f);
            else if (g_row == 4)
                cp_live[str_idx()] = clampf(cp_live[str_idx()] + d * 0.5f, 0.0f, 1.0f);
            else {
                int k = g_row == 1 ? light_idx() : sat_idx();
                cp_live[k] = clampf(cp_live[k] + d * 0.6f, 0.0f, 2.0f);
            }
            g_dirty = g_changed = 1;
        }
        if ((hit & (1u << PB_L3)) || edge(9, key(PK_PH_PLAY)))
            g_adv ^= 1;
        if ((hit & (1u << PB_SOUTH)) || edge(2, key(PK_OK))) {
            if (g_row == 6)
                act_all();              /* A on SAME COLOUR ON ALL */
            else if (g_row == 7)
                act_hat();
            else
                act_save();
        }
        if ((hit & (1u << PB_WEST)) || edge(3, key(PK_PH_RESET)))
            act_menu_open(1);           /* X: the palette's list (Mary) */
        if ((hit & (1u << PB_NORTH)) || edge(4, key(PK_PH_SHOT)))
            set_page(PG_PHOTO);
        if ((hit & (1u << PB_R3)) || edge(7, key(PK_PH_HIDE)))
            act_save_new();
        if ((hit & (1u << PB_SELECT)) || edge(6, key(PK_PH_TAB)))
            act_load_open();
        if ((hit & ((1u << PB_EAST) | (1u << PB_START))) || edge(5, key(PK_SETTINGS)))
            act_exit();
    } else if (g_page == PG_LOAD) {
        /* CARGAR: up and down the list, A takes, B back */
        if (edge(0, up) && g_lsel > 0)
            g_lsel--;
        if (edge(1, dn) && g_lsel < g_nrows - 1)
            g_lsel++;
        if ((hit & (1u << PB_SOUTH)) || edge(2, key(PK_OK))) {
            if (g_nrows == 0)
                act_load_new();
            else
                act_load_take(g_lsel);
        }
        if ((hit & ((1u << PB_EAST) | (1u << PB_START))) || edge(5, key(PK_SETTINGS)))
            g_page = PG_COLOR;
    } else {
        /* SKIN PICTURE's: the arrows turn and tilt, A and the arrows
         * slide, X and Y zoom, A alone the photo, B back */
        int a_held = (pb & (1u << PB_SOUTH)) != 0;
        static int a_was, a_moved;
        float h = (rt ? 1.0f : 0.0f) - (lt ? 1.0f : 0.0f), v = (up ? 1.0f : 0.0f) - (dn ? 1.0f : 0.0f);

        if (a_held && (h != 0.0f || v != 0.0f)) {
            view_move(0, 0, 0, h * 0.6f * dt, v * 0.6f * dt);
            a_moved = 1;
        } else if (h != 0.0f || v != 0.0f)
            view_move(h * 120.0f * dt, v * 50.0f * dt, 0, 0, 0);
        if (pb & (1u << PB_WEST))
            view_move(0, 0, 1.0f - 0.8f * dt, 0, 0);
        if (pb & (1u << PB_NORTH))
            view_move(0, 0, 1.0f + 0.8f * dt, 0, 0);
        if (a_was && !a_held) {         /* let go: a photo, unless it slid */
            if (!a_moved)
                act_shot();
            a_moved = 0;
        }
        a_was = a_held;
        if (edge(2, key(PK_OK)) || edge(4, key(PK_PH_SHOT)))
            act_shot();
        if ((hit & ((1u << PB_EAST) | (1u << PB_START))) || edge(5, key(PK_SETTINGS)))
            set_page(PG_COLOR);
    }

    /* ---- the mouse ---- */
    {
        int mx, my, btn = plat_mouse_buttons(), wheel = plat_mouse_wheel();
        int left = btn & 1, press = left && !(g_mouse_was & 1);
        float px = PortMouseX, py = PortMouseY;

        plat_mouse(&mx, &my);
        if (btn || wheel)
            g_pad_last = 0;
        if (press) {
            g_drag = 0;
            if (g_page == PG_COLOR && g_menu) {
                const RECT *box = g_menu == 2 ? &L.skinb : &L.orig;
                int k;
                for (k = 0; k < g_mn; k++) {
                    RECT r = menu_row(box, &L.panel, k);
                    if (in_rect(&r, px, py))
                        break;
                }
                if (k < g_mn)
                    act_menu_take(k);
                else
                    g_menu = 0;         /* a click elsewhere closes it */
            } else if (g_page == PG_COLOR) {
                if (in_rect(&L.orig, px, py))         act_menu_open(1);
                else if (g_nskins > 1 && in_rect(&L.skinb, px, py)) act_menu_open(2);
                else if (in_rect(&L.bar[0], px, py))  g_drag = 3;
                else if (in_rect(&L.bar[3], px, py))  g_drag = 8;
                else if (g_adv && in_rect(&L.bar[1], px, py)) g_drag = 4;
                else if (g_adv && in_rect(&L.bar[2], px, py)) g_drag = 5;
                else if (ntabs() > 1 && in_rect(&L.b_all, px, py)) act_all();
                else if (xmas_hat_have() && in_rect(&L.b_hat, px, py)) act_hat();
                else if (tab_at(&L, px, py) >= 0)     g_zone = tab_zone(tab_at(&L, px, py));
                else if (in_rect(&L.b_adv, px, py))   g_adv ^= 1;
                else if (in_rect(&L.b_save, px, py))  { if (cp_studio.uid > 0) act_save(); else act_save_new(); }
                else if (in_rect(&L.b_new, px, py))   act_save_new();
                else if (in_rect(&L.b_load, px, py))  act_load_open();
                else if (in_rect(&L.b_orig, px, py))  act_original();
                else if (in_rect(&L.b_photo, px, py)) set_page(PG_PHOTO);
                else if (in_rect(&L.b_exit, px, py))  act_exit();
                else if (in_rect(&L.b_tl, px, py))    view_move(-30.0f, 0, 0, 0, 0);
                else if (in_rect(&L.b_tr, px, py))    view_move(30.0f, 0, 0, 0, 0);
                else if (!in_rect(&L.panel, px, py))  g_drag = 6;
            } else if (g_page == PG_LOAD) {
                float rh = PS_LROW * FE_HeightScale * g_ui;
                int k = (int)((py - L.list.y) / rh);
                if (in_rect(&L.l_back, px, py))       g_page = PG_COLOR;
                else if (g_nrows == 0 && in_rect(&L.l_new, px, py)) act_load_new();
                else if (in_rect(&L.list, px, py))    act_load_take(g_ltop + k);
                else if (!in_rect(&L.panel, px, py))  g_drag = 6;
            } else {
                if (in_rect(&L.p_shot, px, py))       act_shot();
                else if (in_rect(&L.p_back, px, py))  set_page(PG_COLOR);
                else if (in_rect(&L.p_zin, px, py))   view_move(0, 0, 1.15f, 0, 0);
                else if (in_rect(&L.p_zout, px, py))  view_move(0, 0, 1.0f / 1.15f, 0, 0);
                else                                  g_drag = 6;
            }
            g_mx0 = mx;
            g_my0 = my;
        }
        if (g_page == PG_PHOTO && (btn & 6) && !(g_mouse_was & 6)) {  /* right or middle: slide */
            g_drag = 7;
            g_mx0 = mx;
            g_my0 = my;
        }
        if (!btn)
            g_drag = 0;
        if (g_drag >= 1 && g_drag <= 5) {
            float t = clampf((px - L.bar[g_drag - 3].x) / L.bar[g_drag - 3].w, 0.0f, 1.0f);
            if (g_drag == 3)
                hue_set(t * 359.9f);
            else
                cp_live[g_drag == 4 ? light_idx() : sat_idx()] = t * 2.0f;   /* LIGHT, SATURATION: x0..x2 */
            g_row = g_drag == 3 ? 0 : g_drag - 3;
            g_dirty = g_changed = 1;
        } else if (g_drag == 8) {
            cp_live[str_idx()] = clampf((px - L.bar[3].x) / L.bar[3].w, 0.0f, 1.0f);
            g_row = 4;
            g_dirty = g_changed = 1;
        } else if (g_drag == 6 && (mx != g_mx0 || my != g_my0)) {
            view_move((float)(mx - g_mx0) * 0.4f, (float)(my - g_my0) * 0.2f, 0, 0, 0);
            g_mx0 = mx;
            g_my0 = my;
        } else if (g_drag == 7 && (mx != g_mx0 || my != g_my0)) {
            view_move(0, 0, 0, -(float)(mx - g_mx0) * 0.002f, (float)(my - g_my0) * 0.002f);
            g_mx0 = mx;
            g_my0 = my;
        }
        if (wheel && g_page == PG_LOAD && in_rect(&L.panel, px, py))
            g_ltop -= wheel;            /* the list scrolls */
        else if (wheel && !(g_page != PG_PHOTO && in_rect(&L.panel, px, py)))
            view_move(0, 0, powf(1.1f, (float)wheel), 0, 0);
        g_mouse_was = btn;
    }

    /* the fighter recoloured: at most every other frame while it moves */
    if (g_dirty && ++g_refresh_wait >= 1) {
        extern int port_pal_fast;
        double plat_time(void), t0 = plat_time();
        port_pal_fast = 1;              /* moving: the quick pass, the full one when it stops */
        port_pal_refresh(CP_LIVE);
        port_pal_fast = 0;
        g_still = 0;
        if (getenv("UMK3_CP_TIME"))
            printf("palette studio: recolour %.1f ms\n", (plat_time() - t0) * 1000.0);
        g_dirty = 0;
        g_refresh_wait = 0;
    } else if (g_still >= 0 && ++g_still >= 8) {
        port_pal_refresh(CP_LIVE);      /* stopped: the small sheets upscaled again */
        g_still = -1;
    }
}

/* -------------------------------------------------------------- drawing */

static void frame_rect(const RECT *r, float t, const float rgb[3], float a)
{
    limeFillRect(r->x, r->y, r->w, t, rgb[0], rgb[1], rgb[2], a);
    limeFillRect(r->x, r->y + r->h - t, r->w, t, rgb[0], rgb[1], rgb[2], a);
    limeFillRect(r->x, r->y, t, r->h, rgb[0], rgb[1], rgb[2], a);
    limeFillRect(r->x + r->w - t, r->y, t, r->h, rgb[0], rgb[1], rgb[2], a);
}

/* the panel's words, at its scale */
#define PS_TEXT 1.6f                    /* the words larger than first made (Mary) */
/* the font's capitals run from 3.5 to 13.5 a unit of scale under the y it
 * is given (measured on the studio's captures): placed by their top, or
 * by their middle */
static void ptext(const char *t, float x, float ytop, int align, float scale, const float rgb[3])
{
    float e = scale * g_ui * PS_TEXT * FE_WidthScale;
    PortPhotoText(t, x, ytop - 3.5f * e, align, scale * g_ui * PS_TEXT, rgb);
}

static void ptext_mid(const char *t, float x, float cy, int align, float scale, const float rgb[3])
{
    float e = scale * g_ui * PS_TEXT * FE_WidthScale;
    PortPhotoText(t, x, cy - 8.5f * e, align, scale * g_ui * PS_TEXT, rgb);
}

static int hover(const RECT *r)
{
    return !g_pad_last && in_rect(r, PortMouseX, PortMouseY);
}

static void button(const RECT *r, const char *label, int main)
{
    float s = FE_HeightScale * g_ui, c[16];
    int h = hover(r);
    const float *top = main ? (const float[3]){ 0.55f, 0.08f, 0.05f } : (const float[3]){ 0.30f, 0.31f, 0.34f };
    const float *bot = main ? (const float[3]){ 0.20f, 0.02f, 0.02f } : (const float[3]){ 0.06f, 0.06f, 0.07f };
    int i;

    for (i = 0; i < 4; i++) {
        const float *k = i < 2 ? top : bot;
        c[i * 4] = k[0];
        c[i * 4 + 1] = k[1];
        c[i * 4 + 2] = k[2];
        c[i * 4 + 3] = 0.95f;
    }
    limeFillRectGrad(r->x, r->y, r->w, r->h, c);
    frame_rect(r, (h ? 1.5f : 1.0f) * s, h ? C_GOLD : C_BRONZE, h ? 1.0f : 0.8f);
    ptext_mid(label, r->x + r->w * 0.5f, r->y + r->h * 0.5f, 1, 0.24f, h ? C_GOLD : C_BONE);
}

static void hue_bar(const RECT *r, int vertical)
{
    int i, n = 24;

    for (i = 0; i < n; i++) {
        float a[3], b[3], c[16];
        int k;
        hsv_rgb(360.0f * i / n, 1.0f, 1.0f, a);
        hsv_rgb(360.0f * (i + 1) / n, 1.0f, 1.0f, b);
        for (k = 0; k < 4; k++) {
            /* corners: top left, top right, bottom right, bottom left */
            const float *q = vertical ? (k < 2 ? a : b) : (k == 0 || k == 3 ? a : b);
            c[k * 4] = q[0];
            c[k * 4 + 1] = q[1];
            c[k * 4 + 2] = q[2];
            c[k * 4 + 3] = 1.0f;
        }
        if (vertical)
            limeFillRectGrad(r->x, r->y + r->h * i / n, r->w, r->h / n + 0.5f, c);
        else
            limeFillRectGrad(r->x + r->w * i / n, r->y, r->w / n + 0.5f, r->h, c);
    }
}

static void grad_bar(const RECT *r, const float a[3], const float b[3])
{
    float c[16] = { a[0], a[1], a[2], 1, b[0], b[1], b[2], 1, b[0], b[1], b[2], 1, a[0], a[1], a[2], 1 };
    limeFillRectGrad(r->x, r->y, r->w, r->h, c);
}

static void marker_x(const RECT *r, float t, int on)
{
    float s = FE_HeightScale * g_ui, x = r->x + r->w * t;
    limeFillRect(x - 2.0f * s, r->y - 2.0f * s, 4.0f * s, r->h + 4.0f * s, 0.0f, 0.0f, 0.0f, 0.9f);
    limeFillRect(x - 1.0f * s, r->y - 1.0f * s, 2.0f * s, r->h + 2.0f * s,
                 on ? C_GOLD[0] : 1.0f, on ? C_GOLD[1] : 1.0f, on ? C_GOLD[2] : 1.0f, 1.0f);
}

static void hints(const char *line)
{
    float W = (float)limeScreenWidth, H = (float)limeScreenHeight, s = FE_HeightScale;
    limeFillRect(0.0f, H - 16.0f * s, W, 16.0f * s, 0.03f, 0.03f, 0.03f, 0.82f);
    limeFillRect(0.0f, H - 16.0f * s, W, 1.0f * s, C_BRONZE[0], C_BRONZE[1], C_BRONZE[2], 0.7f);
    PortPhotoText(line, W * 0.5f, H - 11.0f * s - 8.5f * 0.34f * FE_WidthScale, 1, 0.34f, C_BONE);
}

/* GameCode.c, after PHOTO MODE's: the studio over the frozen fight */
void ps_draw(void)
{
    float W = (float)limeScreenWidth, s = FE_HeightScale;
    LAYOUT L = layout();
    char line[200];
    float col[3], ref[3];

    if (!cp_studio.ready)
        return;
    if (photo_studio_shooting()) {      /* this frame is the photo: clean */
        photo_fe_drawn();
        return;
    }
    limeEnableAlphaBlending_Basic();
    limeSet2DDrawing();
    limeDisableDepthTest();

    if (g_page == PG_PHOTO) {
        float H = (float)limeScreenHeight;
        const RECT *f = &L.frame;
        /* the view outside the frame dimmed; the frame in gold */
        limeFillRect(0.0f, 0.0f, W, f->y, 0.0f, 0.0f, 0.0f, 0.45f);
        limeFillRect(0.0f, f->y + f->h, W, H - f->y - f->h, 0.0f, 0.0f, 0.0f, 0.45f);
        limeFillRect(0.0f, f->y, f->x, f->h, 0.0f, 0.0f, 0.0f, 0.45f);
        limeFillRect(f->x + f->w, f->y, W - f->x - f->w, f->h, 0.0f, 0.0f, 0.0f, 0.45f);
        frame_rect(f, 1.5f * s, C_GOLD, 0.9f);
        PortPhotoText(tx("FOTO DE LA PALETA", "PALETTE PICTURE"), W * 0.5f, f->y + 4.0f * s, 1, 0.3f, C_GOLD);
        button(&L.p_shot, tx("FOTO", "PHOTO"), 1);
        button(&L.p_back, tx("VOLVER", "BACK"), 0);
        button(&L.p_zout, "-", 0);
        button(&L.p_zin, "+", 0);
        hints(tx("FLECHAS GIRAR   A+FLECHAS MOVER   X/Y ZOOM   A FOTO   B VOLVER   RATON: ARRASTRAR GIRA, DERECHO MUEVE, RUEDA ZOOM",
                 "ARROWS TURN   A+ARROWS MOVE   X/Y ZOOM   A PHOTO   B BACK   MOUSE: DRAG TURNS, RIGHT MOVES, WHEEL ZOOMS"));
    } else {
        const RECT *p = &L.panel;
        float s = FE_HeightScale * g_ui;
        static const char *const nm_es[3] = { "COLOR", "LUZ", "SATUR." };   /* ADVANCED's */
        static const char *const nm_en[3] = { "COLOUR", "LIGHT", "SATUR." };
        float val[3];
        int i;

        /* the panel: dark stone, framed in bronze */
        {
            float k[16] = { 0.10f, 0.09f, 0.09f, 0.90f, 0.10f, 0.09f, 0.09f, 0.90f,
                            0.03f, 0.03f, 0.03f, 0.92f, 0.03f, 0.03f, 0.03f, 0.92f };
            limeFillRectGrad(p->x, p->y, p->w, p->h, k);
            frame_rect(p, 1.0f * s, C_BRONZE, 0.9f);
        }
        ptext(g_page == PG_LOAD ? tx("CARGAR UN COLOR", "LOAD A COLOUR") : tx("PALETA PERSONALIZADA", "CUSTOM PALETTE"),
              p->x + p->w * 0.5f, p->y + 4.0f * s, 1, 0.25f, C_GOLD);
        {
            const CPAL *cp = cp_studio.uid > 0 ? cp_find(cp_studio.uid) : NULL;
            snprintf(line, sizeof line, "%s%s", cp ? cp->name
                     : (cp_studio.ch >= 0 && cp_studio.ch < 27 ? CharacterNames[cp_studio.ch] : ""),
                     g_changed ? " *" : "");
            ptext(line, p->x + p->w * 0.5f, p->y + 17.0f * s, 1, 0.21f, C_BONE);
        }

        if (g_page == PG_LOAD) {
            /* the list: a swatch, the name, whose it is */
            float rh = PS_LROW * s;
            int vis = (int)(L.list.h / rh), k;

            if (g_lsel < g_ltop)
                g_ltop = g_lsel;
            if (g_lsel >= g_ltop + vis)
                g_ltop = g_lsel - vis + 1;
            if (g_ltop > g_nrows - vis)
                g_ltop = g_nrows - vis;
            if (g_ltop < 0)
                g_ltop = 0;
            if (g_nrows == 0) {
                ptext(tx("AUN NO HAS CREADO PALETAS", "NO PALETTES MADE YET"), L.list.x + L.list.w * 0.5f,
                      L.list.y + 4.0f * s, 1, 0.21f, C_ASH);
                button(&L.l_new, tx("CREAR NUEVA", "MAKE A NEW ONE"), 1);
            }
            for (k = 0; k < vis && g_ltop + k < g_nrows; k++) {
                const LOADROW *r = &g_rows[g_ltop + k];
                RECT row = { L.list.x, L.list.y + k * rh, L.list.w, rh - 2.0f * s };
                int on = g_ltop + k == g_lsel || hover(&row);
                if (hover(&row))
                    g_lsel = g_ltop + k;
                limeFillRect(row.x, row.y, row.w, row.h, on ? 0.22f : 0.06f, on ? 0.17f : 0.05f,
                             on ? 0.10f : 0.05f, 0.9f);
                hsv_rgb(r->hsl[0], clampf(cp_ref[1] * r->hsl[1], 0, 1), clampf(cp_ref[2] * r->hsl[2], 0, 1), col);
                limeFillRect(row.x + 2.0f * s, row.y + 2.0f * s, 16.0f * s, row.h - 4.0f * s, col[0], col[1], col[2], 1.0f);
                ptext_mid(r->name, row.x + 22.0f * s, row.y + row.h * 0.5f, 0, 0.21f, on ? C_GOLD : C_BONE);
                if (r->who[0])
                    ptext_mid(r->who, row.x + row.w - 3.0f * s, row.y + row.h * 0.5f, 2, 0.17f, C_ASH);
                if (on)
                    frame_rect(&row, 1.0f * s, C_GOLD, 0.9f);
            }
            button(&L.l_back, tx("VOLVER", "BACK"), 0);
            hints(g_nrows ? tx("ARRIBA/ABAJO ELEGIR   A CARGAR   B VOLVER", "UP/DOWN CHOOSE   A LOAD   B BACK")
                          : tx("A CREAR NUEVA   B VOLVER", "A MAKE A NEW ONE   B BACK"));
        } else {
        /* the parts' tabs */
        if (ntabs() > 1) {
            int k;
            for (k = 0; k < ntabs(); k++) {
                const RECT *t = &L.tab[k];
                int on = tab_zone(k) == zone_now();
                limeFillRect(t->x, t->y, t->w, t->h, on ? 0.30f : 0.07f, on ? 0.20f : 0.06f,
                             on ? 0.08f : 0.06f, 0.95f);
                frame_rect(t, (on ? 1.5f : 1.0f) * s,
                           on || (g_row == 3 && g_pad_last) ? C_GOLD : C_BRONZE, 0.9f);
                ptext_mid(zone_word(tab_zone(k)), t->x + t->w * 0.5f, t->y + t->h * 0.5f, 1,
                          ntabs() > 4 ? 0.15f : 0.22f, on ? C_GOLD : C_BONE);
            }
        }

        /* the colour: the part's own shading at the hue picked (ADVANCED's
         * factors on it), and the part as it was beside it */
        {
            int zn = zone_now();
            const float *rf = ref_of(zn);
            float hue = zn == 0 ? cp_live[0]
                      : cp_live[g_pidx[zn][0]] >= 0.0f ? cp_live[g_pidx[zn][0]] : rf[0];
            int dark;
            float sref = rf[1] > 0.05f ? rf[1] : 0.55f;   /* a grey part: as it is tinted */
            float vref = rf[1] > 0.05f ? rf[2] : 0.18f + rf[2] * 0.9f;
            float f = cp_live[str_idx()];
            sref += (1.0f - sref) * f * 0.85f;
            vref += (0.85f - vref) * f * 0.55f * (vref < 0.85f);
            hsv_rgb(hue, clampf(sref * cp_live[sat_idx()], 0, 1), clampf(vref * cp_live[light_idx()], 0, 1), col);
            hsv_rgb(rf[0], rf[1], rf[2], ref);
            dark = rf[2] > 0.6f && rf[1] < 0.5f;
            limeFillRect(L.sw.x, L.sw.y, L.sw.w, L.sw.h, col[0], col[1], col[2], 1.0f);
            limeFillRect(L.orig.x, L.orig.y, L.orig.w, L.orig.h, ref[0], ref[1], ref[2], 1.0f);
            frame_rect(&L.sw, 1.0f * s, C_ASH, 0.8f);
            frame_rect(&L.orig, 1.0f * s, C_ASH, 0.8f);
            snprintf(line, sizeof line, "%s %d", tx("TONO", "HUE"), (int)(hue + 0.5f) % 360);
            ptext_mid(line, L.sw.x + L.sw.w * 0.5f, L.sw.y + L.sw.h * 0.5f, 1, 0.24f,
                      dark ? (const float[3]){ 0, 0, 0 } : C_BONE);
            {   /* ORIG.: the start, a list (Mary) */
                char bn[48];
                int h = hover(&L.orig) || g_menu == 1;
                const float *tc = dark ? (const float[3]){ 0, 0, 0 } : h ? C_GOLD : C_BONE;
                float ax = L.orig.x + L.orig.w - 7.0f * s, ay = L.orig.y + L.orig.h * 0.5f - 1.5f * s;
                int i;
                if (g_base == 0)
                    snprintf(bn, sizeof bn, "ORIG.");
                else
                    cp_from_name(1, g_base, bn, sizeof bn);
                ptext_mid(bn, L.orig.x + (L.orig.w - 9.0f * s) * 0.5f, L.orig.y + L.orig.h * 0.5f, 1,
                          strlen(bn) > 7 ? 0.14f : 0.19f, tc);
                for (i = 0; i < 4; i++)         /* the list's arrow */
                    limeFillRect(ax - (4 - i) * s, ay + i * s, (8 - 2 * i) * s, 1.0f * s, tc[0], tc[1], tc[2], 1.0f);
                if (h)
                    frame_rect(&L.orig, 1.5f * s, C_GOLD, 1.0f);
            }
            val[1] = cp_live[light_idx()] * 0.5f;
            val[2] = cp_live[sat_idx()] * 0.5f;
            val[0] = hue / 360.0f;
        }

        /* the hues */
        ptext(tx("COLOR", "COLOUR"), L.bar[0].x, L.bar[0].y - 11.0f * s, 0, 0.2f,
              g_row == 0 && g_pad_last ? C_GOLD : C_ASH);
        hue_bar(&L.bar[0], 0);
        frame_rect(&L.bar[0], 1.0f * s, g_row == 0 && g_pad_last ? C_GOLD : C_ASH, 0.8f);
        marker_x(&L.bar[0], val[0], g_row == 0 && g_pad_last);

        /* INTENSITY: how much the colour takes (Mary: the trousers, the hair) */
        {
            const RECT *b = &L.bar[3];
            float lo[3], hi[3];
            int on = g_row == 4 && g_pad_last;
            ptext_mid(tx("INTENSIDAD", "INTENSITY"), p->x + 7.0f * s, b->y + b->h * 0.5f, 0, 0.2f,
                      on ? C_GOLD : C_ASH);
            hsv_rgb(val[0] * 360.0f, 0.25f, 0.35f, lo);
            hsv_rgb(val[0] * 360.0f, 1.0f, 0.9f, hi);
            grad_bar(b, lo, hi);
            frame_rect(b, 1.0f * s, on ? C_GOLD : C_ASH, 0.8f);
            marker_x(b, cp_live[str_idx()], on);
        }

        /* ADVANCED: light and saturation, x0..x2 of the sheet's own */
        if (xmas_hat_have()) {
            button(&L.b_hat, hat_on() ? tx("GORRO DE NAVIDAD: SI", "CHRISTMAS HAT: ON")
                                      : tx("GORRO DE NAVIDAD: NO", "CHRISTMAS HAT: OFF"), hat_on());
            if (g_row == 7 && g_pad_last)
                frame_rect(&L.b_hat, 1.5f * s, C_GOLD, 0.9f);
        }
        if (ntabs() > 1) {
            button(&L.b_all, tx("MISMO COLOR EN TODAS", "SAME COLOUR ON ALL"), 0);
            if (g_row == 6 && g_pad_last)
                frame_rect(&L.b_all, 1.5f * s, C_GOLD, 0.9f);
        }
        button(&L.b_adv, g_adv ? tx("AVANZADO  -", "ADVANCED  -") : tx("AVANZADO  +", "ADVANCED  +"), 0);
        if (g_adv)
            for (i = 1; i < 3; i++) {
                const RECT *b = &L.bar[i];
                float lo[3], hi[3];
                int on = g_row == i && g_pad_last;
                ptext_mid(es() ? nm_es[i] : nm_en[i], p->x + 7.0f * s, b->y + b->h * 0.5f, 0, 0.2f,
                          on ? C_GOLD : C_ASH);
                if (i == 1) {
                    hsv_rgb(val[0] * 360.0f, 0.7f, 0.0f, lo);
                    hsv_rgb(val[0] * 360.0f, 0.7f, 1.0f, hi);
                } else {
                    hsv_rgb(val[0] * 360.0f, 0.0f, 0.8f, lo);
                    hsv_rgb(val[0] * 360.0f, 1.0f, 0.8f, hi);
                }
                grad_bar(b, lo, hi);
                frame_rect(b, 1.0f * s, on ? C_GOLD : C_ASH, 0.8f);
                limeFillRect(b->x + b->w * 0.5f - 0.5f * s, b->y, 1.0f * s, b->h, 1, 1, 1, 0.5f); /* x1 */
                marker_x(b, val[i], on);
            }
        (void)nm_es;
        (void)nm_en;

        ptext_mid(tx("GIRAR", "TURN"), p->x + p->w * 0.5f, L.b_tl.y + L.b_tl.h * 0.5f, 1, 0.22f, C_ASH);
        button(&L.b_tl, "<", 0);
        button(&L.b_tr, ">", 0);
        button(&L.b_save, cp_studio.uid > 0 ? tx("SOBRESCRIBIR", "OVERWRITE") : tx("GUARDAR", "SAVE"), 1);
        button(&L.b_new, tx("GUARDAR NUEVA", "SAVE AS NEW"), 1);
        button(&L.b_load, tx("CARGAR", "LOAD"), 0);
        button(&L.b_orig, "ORIGINAL", 0);
        button(&L.b_photo, tx("FOTO", "PHOTO"), 0);
        button(&L.b_exit, tx("SALIR", "EXIT"), 0);

        if (g_nskins > 1) {             /* SKIN: the model, its own list (Mary) */
            char sn[48], line2[64];
            int h = hover(&L.skinb) || g_menu == 2;
            const float *tc = h ? C_GOLD : C_BONE;
            float ax = L.skinb.x + L.skinb.w - 9.0f * s, ay = L.skinb.y + L.skinb.h * 0.5f - 1.5f * s;
            int i;
            limeFillRect(L.skinb.x, L.skinb.y, L.skinb.w, L.skinb.h, 0.08f, 0.07f, 0.07f, 0.95f);
            frame_rect(&L.skinb, (h ? 1.5f : 1.0f) * s, h ? C_GOLD : C_BRONZE, 0.9f);
            cp_from_name(0, cp_live_skin(), sn, sizeof sn);
            snprintf(line2, sizeof line2, "SKIN: %s", sn);
            ptext_mid(line2, L.skinb.x + 7.0f * s, L.skinb.y + L.skinb.h * 0.5f, 0, 0.21f, tc);
            for (i = 0; i < 4; i++)
                limeFillRect(ax - (4 - i) * s, ay + i * s, (8 - 2 * i) * s, 1.0f * s, tc[0], tc[1], tc[2], 1.0f);
        }
        if (g_menu) {                   /* the open list, over the panel */
            const RECT *box = g_menu == 2 ? &L.skinb : &L.orig;
            int k;
            for (k = 0; k < g_mn; k++) {
                RECT r = menu_row(box, &L.panel, k);
                char nm[48];
                int on = g_pad_last ? k == g_msel : hover(&r);   /* one row lit, never two */
                limeFillRect(r.x, r.y, r.w, r.h, on ? 0.30f : 0.08f, on ? 0.20f : 0.07f, on ? 0.08f : 0.07f, 0.97f);
                frame_rect(&r, 1.0f * s, on ? C_GOLD : C_BRONZE, 0.9f);
                cp_from_name(g_menu == 2 ? 0 : 1, g_mopt[k], nm, sizeof nm);
                ptext_mid(nm, r.x + 6.0f * s, r.y + r.h * 0.5f, 0, 0.2f, on ? C_GOLD : C_BONE);
            }
        }
        hints(g_menu ? tx("ARRIBA/ABAJO ELEGIR   < > SKIN / PALETA   A TOMAR   B CERRAR", "UP/DOWN CHOOSE   < > SKIN / PALETTE   A TAKE   B CLOSE")
                     : tx("< > COLOR   ARRIBA/ABAJO FILA   A GUARDAR   R3/H NUEVA   L3/F AVANZADO   SELECT/TAB CARGAR   X BASE   Y FOTO   L/R GIRAR   B SALIR",
                 "< > COLOUR   UP/DOWN ROW   A SAVE   R3/H NEW   L3/F ADVANCED   SELECT/TAB LOAD   X BASE   Y PHOTO   L/R TURN   B EXIT"));
        }
    }
    if (g_toast_t > 0) {
        float H = (float)limeScreenHeight, tw = 190.0f * s;
        float a = g_toast_t > 30 ? 1.0f : g_toast_t / 30.0f;
        limeFillRect(W * 0.5f - tw * 0.5f, H - 40.0f * s, tw, 16.0f * s, 0.05f, 0.04f, 0.04f, 0.85f * a);
        limeFillRect(W * 0.5f - tw * 0.5f, H - 40.0f * s, tw, 1.0f * s, C_GOLD[0], C_GOLD[1], C_GOLD[2], a);
        PortPhotoText(g_toast, W * 0.5f, H - 36.5f * s, 1, 0.22f, C_BONE);
    }
}
