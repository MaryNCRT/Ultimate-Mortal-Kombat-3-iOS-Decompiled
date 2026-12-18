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

extern int   limeScreenWidth, limeScreenHeight;
extern float FE_HeightScale;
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

enum { PG_COLOR, PG_PHOTO };
static int   g_page, g_row;             /* the pad's bar: 0 COLOR 1 LIGHT 2 SAT */
static int   g_dirty, g_changed;        /* to recolour; changed since saved */
static int   g_drag;                    /* the mouse: 1 square 2 strip 3..5 bars 6 view */
static int   g_mouse_was, g_mx0, g_my0;
static char  g_toast[96];
static int   g_toast_t;
static int   g_quit_armed;              /* EXIT with changes: once more */
static int   g_pad_last;
static unsigned g_pb_was;
static int   g_k_was[16];
static int   g_a_moved;                 /* the photo page: A held and the arrows moved */
static int   g_refresh_wait;

/* the view (FrontEnd.c draws the fighter by it): his turn in degrees, the
 * camera's distance and tilt, where he stands in the picture */
static float g_turn, g_dist = 5.5f, g_tilt = 0.0f, g_side = 1.0f, g_up = 0.0f;

static void view_reset(void)
{
    g_turn = 0.0f;
    g_dist = 5.5f;
    g_tilt = 0.0f;
    g_side = 1.0f;
    g_up = 0.0f;
}

/* turn (degrees), tilt (degrees), zoom (a factor), slide right and up */
static void view_move(float turn, float tilt, float zoom, float right, float up)
{
    g_turn = fmodf(g_turn + turn + 540.0f, 360.0f) - 180.0f;
    g_tilt = clampf(g_tilt + tilt * 0.02f, -0.8f, 1.6f);
    if (zoom > 0.0f)
        g_dist = clampf(g_dist / zoom, 1.4f, 9.0f);
    g_side = clampf(g_side - right * 2.0f, -2.5f, 2.5f);
    g_up = clampf(g_up + up * 2.0f, -1.0f, 1.2f);
}

/* the photo page frames him in the middle; the colour page beside the panel */
static void set_page(int pg)
{
    g_page = pg;
    g_side = pg == PG_PHOTO ? 0.0f : 1.0f;
    g_up = pg == PG_PHOTO ? -0.25f : 0.0f;  /* the photo: down to his feet */
    g_dist = pg == PG_PHOTO ? 6.2f : 5.5f;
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
    RECT panel, sq, strip, bar[3], sw, b_save, b_orig, b_photo, b_exit, b_tl, b_tr;
    RECT frame, p_shot, p_back, p_zin, p_zout;
} LAYOUT;

static float g_ui = 1.0f;                /* the panel's scale, to fit the screen */

static LAYOUT layout_at(float s)
{
    LAYOUT L;
    float W = (float)limeScreenWidth, H = (float)limeScreenHeight;
    float pw = 168.0f * s, px = W - pw - 10.0f * s, py = 14.0f * s, x, y, w;
    int i;

    memset(&L, 0, sizeof L);
    L.panel.x = px;
    L.panel.y = py;
    L.panel.w = pw;
    x = px + 10.0f * s;
    w = pw - 20.0f * s;
    y = py + 34.0f * s;
    L.sq.x = x;
    L.sq.y = y;
    L.sq.w = w - 18.0f * s;
    L.sq.h = L.sq.w * 0.72f;
    L.strip.x = x + w - 12.0f * s;
    L.strip.y = y;
    L.strip.w = 12.0f * s;
    L.strip.h = L.sq.h;
    y += L.sq.h + 8.0f * s;
    L.sw.x = x;
    L.sw.y = y;
    L.sw.w = w;
    L.sw.h = 16.0f * s;
    y += L.sw.h + 12.0f * s;
    for (i = 0; i < 3; i++) {           /* label above, bar under */
        L.bar[i].x = x;
        L.bar[i].y = y + 10.0f * s;
        L.bar[i].w = w;
        L.bar[i].h = 9.0f * s;
        y += 25.0f * s;
    }
    y += 4.0f * s;
    L.b_tl = (RECT){ x, y, 22.0f * s, 16.0f * s };
    L.b_tr = (RECT){ x + w - 22.0f * s, y, 22.0f * s, 16.0f * s };
    y += 22.0f * s;
    L.b_save  = (RECT){ x, y, w, 20.0f * s };
    y += 24.0f * s;
    L.b_orig  = (RECT){ x, y, w * 0.5f - 2.0f * s, 18.0f * s };
    L.b_photo = (RECT){ x + w * 0.5f + 2.0f * s, y, w * 0.5f - 2.0f * s, 18.0f * s };
    y += 22.0f * s;
    L.b_exit  = (RECT){ x, y, w, 18.0f * s };
    y += 26.0f * s;
    L.panel.h = y - py;
    s = FE_HeightScale;                 /* the photo page's frame: the screen's */

    /* the photo's frame: a portrait, 3 by 4, in the middle */
    L.frame.h = H * 0.80f;
    L.frame.w = L.frame.h * 0.75f;
    L.frame.x = (W - L.frame.w) * 0.5f;
    L.frame.y = H * 0.06f;
    {
        float by = L.frame.y + L.frame.h + 6.0f * s, bw = 70.0f * s, cx = W * 0.5f;
        L.p_shot = (RECT){ cx - bw - 30.0f * s, by, bw, 18.0f * s };
        L.p_back = (RECT){ cx + 30.0f * s, by, bw, 18.0f * s };
        L.p_zout = (RECT){ cx - 24.0f * s, by, 20.0f * s, 18.0f * s };
        L.p_zin  = (RECT){ cx + 4.0f * s, by, 20.0f * s, 18.0f * s };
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

/* -------------------------------------------------------------- actions */

static void act_save(void)
{
    char nm[40];

    if (cp_studio.uid > 0 && cp_find(cp_studio.uid)) {
        cp_set(cp_studio.uid, cp_live[0], cp_live[1], cp_live[2]);
    } else {
        int n, ids[CP_MAX];
        const char *c = cp_studio.ch >= 0 && cp_studio.ch < 27 && CharacterNames[cp_studio.ch]
                        ? CharacterNames[cp_studio.ch] : "FIGHTER";
        n = cp_of(cp_studio.ch, ids, CP_MAX);
        snprintf(nm, sizeof nm, "%.20s %d", c, n + 1);
        cp_studio.uid = cp_add(cp_studio.ch, nm, cp_live[0], cp_live[1], cp_live[2]);
        if (!cp_studio.uid) {
            toast(tx("LA LISTA ESTA LLENA", "THE LIST IS FULL"));
            return;
        }
    }
    port_pal_refresh(CP_BASE + cp_studio.uid);  /* a fight that has it loaded */
    g_changed = 0;
    g_quit_armed = 0;
    toast(tx("PALETA GUARDADA", "PALETTE SAVED"));
}

static void act_original(void)
{
    if (!cp_ref_known)
        return;
    memcpy(cp_live, cp_ref, sizeof cp_live);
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

/* ------------------------------------------------------------- the keys */

static int edge(int i, int down)
{
    int e = down && !g_k_was[i];
    g_k_was[i] = down;
    return e;
}

/* FrontEnd.c, the studio's first frame */
void ps_start(void)
{
    g_page = PG_COLOR;
    g_row = 0;
    g_dirty = 1;
    g_changed = cp_studio.uid <= 0;     /* a new one is not in the list yet */
    g_drag = 0;
    g_toast_t = 0;
    g_quit_armed = 0;
    g_refresh_wait = 0;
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

    if (g_page == PG_COLOR) {
        /* MK4's: the arrows the colour, up and down the bar, X ORIGINAL,
         * Y the PHOTO, A SAVE, B EXIT */
        if (edge(0, up))
            g_row = (g_row + 2) % 3;
        if (edge(1, dn))
            g_row = (g_row + 1) % 3;
        if (lt || rt) {
            float d = (rt ? 1.0f : -1.0f) * dt;
            if (g_row == 0)
                cp_live[0] = fmodf(cp_live[0] + d * 90.0f + 360.0f, 360.0f);
            else if (g_row == 1)
                cp_live[2] = clampf(cp_live[2] + d * 0.45f, 0.0f, 1.0f);
            else
                cp_live[1] = clampf(cp_live[1] + d * 0.45f, 0.0f, 1.0f);
            g_dirty = g_changed = 1;
        }
        if ((hit & (1u << PB_SOUTH)) || edge(2, key(PK_OK)))
            act_save();
        if ((hit & (1u << PB_WEST)) || edge(3, key(PK_PH_RESET)))
            act_original();
        if ((hit & (1u << PB_NORTH)) || edge(4, key(PK_PH_SHOT)))
            set_page(PG_PHOTO);
        if ((hit & ((1u << PB_EAST) | (1u << PB_START))) || edge(5, key(PK_SETTINGS)))
            act_exit();
    } else {
        /* SKIN PICTURE's: the arrows turn and tilt, A and the arrows
         * slide, X and Y zoom, A alone the photo, B back */
        int a_held = (pb & (1u << PB_SOUTH)) != 0;
        float h = (rt ? 1.0f : 0.0f) - (lt ? 1.0f : 0.0f), v = (up ? 1.0f : 0.0f) - (dn ? 1.0f : 0.0f);

        if (a_held && (h != 0.0f || v != 0.0f)) {
            view_move(0, 0, 0, h * 0.6f * dt, v * 0.6f * dt);
            g_a_moved = 1;
        } else if (h != 0.0f || v != 0.0f)
            view_move(h * 120.0f * dt, v * 50.0f * dt, 0, 0, 0);
        if (pb & (1u << PB_WEST))
            view_move(0, 0, 1.0f - 0.8f * dt, 0, 0);
        if (pb & (1u << PB_NORTH))
            view_move(0, 0, 1.0f + 0.8f * dt, 0, 0);
        {
            static int a_was;
            if (a_was && !a_held) {     /* let go: a photo, unless it slid */
                if (!g_a_moved)
                    act_shot();
                g_a_moved = 0;
            }
            a_was = a_held;
        }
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
            if (g_page == PG_COLOR) {
                if (in_rect(&L.sq, px, py))           g_drag = 1;
                else if (in_rect(&L.strip, px, py))   g_drag = 2;
                else if (in_rect(&L.bar[0], px, py))  g_drag = 3;
                else if (in_rect(&L.bar[1], px, py))  g_drag = 4;
                else if (in_rect(&L.bar[2], px, py))  g_drag = 5;
                else if (in_rect(&L.b_save, px, py))  act_save();
                else if (in_rect(&L.b_orig, px, py))  act_original();
                else if (in_rect(&L.b_photo, px, py)) set_page(PG_PHOTO);
                else if (in_rect(&L.b_exit, px, py))  act_exit();
                else if (in_rect(&L.b_tl, px, py))    view_move(-30.0f, 0, 0, 0, 0);
                else if (in_rect(&L.b_tr, px, py))    view_move(30.0f, 0, 0, 0, 0);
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
        if ((btn & 6) && !(g_mouse_was & 6)) {      /* right or middle: slide */
            g_drag = 7;
            g_mx0 = mx;
            g_my0 = my;
        }
        if (!btn)
            g_drag = 0;
        if (g_drag >= 1 && g_drag <= 5) {
            if (g_drag == 1) {
                cp_live[1] = clampf((px - L.sq.x) / L.sq.w, 0.0f, 1.0f);
                cp_live[2] = clampf(1.0f - (py - L.sq.y) / L.sq.h, 0.0f, 1.0f);
            } else if (g_drag == 2)
                cp_live[0] = clampf((py - L.strip.y) / L.strip.h, 0.0f, 1.0f) * 359.9f;
            else {
                float t = clampf((px - L.bar[g_drag - 3].x) / L.bar[g_drag - 3].w, 0.0f, 1.0f);
                if (g_drag == 3)
                    cp_live[0] = t * 359.9f;
                else if (g_drag == 4)
                    cp_live[2] = t;
                else
                    cp_live[1] = t;
                g_row = g_drag - 3;
            }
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
        if (wheel && !(g_page == PG_COLOR && in_rect(&L.panel, px, py)))
            view_move(0, 0, powf(1.1f, (float)wheel), 0, 0);
        g_mouse_was = btn;
    }

    /* the fighter recoloured: at most every other frame while it moves */
    if (g_dirty && ++g_refresh_wait >= 2) {
        port_pal_refresh(CP_LIVE);
        g_dirty = 0;
        g_refresh_wait = 0;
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
static void ptext(const char *t, float x, float y, int align, float scale, const float rgb[3])
{
    PortPhotoText(t, x, y, align, scale * g_ui, rgb);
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
    ptext(label, r->x + r->w * 0.5f, r->y + r->h * 0.5f - 5.0f * s, 1, 0.25f, h ? C_GOLD : C_BONE);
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
    limeFillRect(0.0f, H - 15.0f * s, W, 15.0f * s, 0.03f, 0.03f, 0.03f, 0.78f);
    limeFillRect(0.0f, H - 15.0f * s, W, 1.0f * s, C_BRONZE[0], C_BRONZE[1], C_BRONZE[2], 0.7f);
    PortPhotoText(line, W * 0.5f, H - 12.0f * s, 1, 0.22f, C_BONE);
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
        hints(tx("FLECHAS GIRAR   A+FLECHAS DESLIZAR   X/Y ZOOM   A FOTO   B VOLVER   RATON: ARRASTRAR GIRA, DERECHO DESLIZA, RUEDA ZOOM",
                 "ARROWS TURN   A+ARROWS SLIDE   X/Y ZOOM   A PHOTO   B BACK   MOUSE: DRAG TURNS, RIGHT SLIDES, WHEEL ZOOMS"));
    } else {
        const RECT *p = &L.panel;
        float s = FE_HeightScale * g_ui;
        float c[16];
        static const char *const nm_es[3] = { "COLOR", "LUZ", "SATURACION" };
        static const char *const nm_en[3] = { "COLOR", "LIGHT", "SATURATION" };
        float val[3];
        int i;

        /* the panel: dark stone, framed in bronze */
        {
            float k[16] = { 0.10f, 0.09f, 0.09f, 0.90f, 0.10f, 0.09f, 0.09f, 0.90f,
                            0.03f, 0.03f, 0.03f, 0.92f, 0.03f, 0.03f, 0.03f, 0.92f };
            limeFillRectGrad(p->x, p->y, p->w, p->h, k);
            frame_rect(p, 1.0f * s, C_BRONZE, 0.9f);
        }
        ptext(tx("PALETA PERSONALIZADA", "CUSTOM PALETTE"), p->x + p->w * 0.5f, p->y + 5.0f * s, 1, 0.27f, C_GOLD);
        {
            const CPAL *cp = cp_studio.uid > 0 ? cp_find(cp_studio.uid) : NULL;
            snprintf(line, sizeof line, "%s%s", cp ? cp->name
                     : (cp_studio.ch >= 0 && cp_studio.ch < 27 ? CharacterNames[cp_studio.ch] : ""),
                     g_changed ? " *" : "");
            ptext(line, p->x + p->w * 0.5f, p->y + 18.0f * s, 1, 0.22f, C_BONE);
        }

        /* the square: saturation across, light up; the strip of hues */
        hsv_rgb(cp_live[0], 1.0f, 1.0f, col);
        {
            float k1[16] = { 1, 1, 1, 1, col[0], col[1], col[2], 1, col[0], col[1], col[2], 1, 1, 1, 1, 1 };
            float k2[16] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1 };
            limeFillRectGrad(L.sq.x, L.sq.y, L.sq.w, L.sq.h, k1);
            limeFillRectGrad(L.sq.x, L.sq.y, L.sq.w, L.sq.h, k2);
            frame_rect(&L.sq, 1.0f * s, C_ASH, 0.8f);
            {
                float mx = L.sq.x + L.sq.w * cp_live[1], my = L.sq.y + L.sq.h * (1.0f - cp_live[2]);
                RECT m = { mx - 4.0f * s, my - 4.0f * s, 8.0f * s, 8.0f * s };
                RECT m2 = { mx - 3.0f * s, my - 3.0f * s, 6.0f * s, 6.0f * s };
                frame_rect(&m, 1.0f * s, (const float[3]){ 0, 0, 0 }, 1.0f);
                frame_rect(&m2, 1.0f * s, (const float[3]){ 1, 1, 1 }, 1.0f);
            }
        }
        hue_bar(&L.strip, 1);
        frame_rect(&L.strip, 1.0f * s, C_ASH, 0.8f);
        {
            float y = L.strip.y + L.strip.h * cp_live[0] / 360.0f;
            limeFillRect(L.strip.x - 2.0f * s, y - 1.5f * s, L.strip.w + 4.0f * s, 3.0f * s, 0, 0, 0, 0.9f);
            limeFillRect(L.strip.x - 1.0f * s, y - 0.5f * s, L.strip.w + 2.0f * s, 1.0f * s, 1, 1, 1, 1);
        }

        /* the swatches: the colour, and the cloth's own beside it */
        hsv_rgb(cp_live[0], cp_live[1], cp_live[2], col);
        hsv_rgb(cp_ref[0], cp_ref[1], cp_ref[2], ref);
        limeFillRect(L.sw.x, L.sw.y, L.sw.w * 0.72f, L.sw.h, col[0], col[1], col[2], 1.0f);
        limeFillRect(L.sw.x + L.sw.w * 0.74f, L.sw.y, L.sw.w * 0.26f, L.sw.h, ref[0], ref[1], ref[2], 1.0f);
        frame_rect(&L.sw, 1.0f * s, C_ASH, 0.8f);
        ptext(tx("ORIG.", "ORIG."), L.sw.x + L.sw.w * 0.87f, L.sw.y + L.sw.h + 1.0f * s, 1, 0.16f, C_ASH);
        snprintf(line, sizeof line, "#%02X%02X%02X", (int)(col[0] * 255.0f + 0.5f),
                 (int)(col[1] * 255.0f + 0.5f), (int)(col[2] * 255.0f + 0.5f));
        ptext(line, L.sw.x + L.sw.w * 0.36f, L.sw.y + 3.5f * s, 1, 0.2f,
                      cp_live[2] > 0.6f && cp_live[1] < 0.6f ? (const float[3]){ 0, 0, 0 } : C_BONE);

        /* MK4's three bars */
        val[0] = cp_live[0] / 360.0f;
        val[1] = cp_live[2];
        val[2] = cp_live[1];
        for (i = 0; i < 3; i++) {
            const RECT *b = &L.bar[i];
            float lo[3], hi[3];
            ptext(es() ? nm_es[i] : nm_en[i], b->x, b->y - 9.0f * s, 0, 0.2f,
                          i == g_row && g_pad_last ? C_GOLD : C_ASH);
            if (i == 0)
                hue_bar(b, 0);
            else if (i == 1) {
                hsv_rgb(cp_live[0], cp_live[1], 0.0f, lo);
                hsv_rgb(cp_live[0], cp_live[1], 1.0f, hi);
                grad_bar(b, lo, hi);
            } else {
                hsv_rgb(cp_live[0], 0.0f, cp_live[2], lo);
                hsv_rgb(cp_live[0], 1.0f, cp_live[2], hi);
                grad_bar(b, lo, hi);
            }
            frame_rect(b, 1.0f * s, i == g_row && g_pad_last ? C_GOLD : C_ASH, 0.8f);
            marker_x(b, val[i], i == g_row && g_pad_last);
        }
        (void)c;

        ptext(tx("GIRAR", "TURN"), p->x + p->w * 0.5f, L.b_tl.y + 3.0f * s, 1, 0.22f, C_ASH);
        button(&L.b_tl, "<", 0);
        button(&L.b_tr, ">", 0);
        button(&L.b_save, tx("GUARDAR", "SAVE"), 1);
        button(&L.b_orig, "ORIGINAL", 0);
        button(&L.b_photo, tx("FOTO", "PHOTO"), 0);
        button(&L.b_exit, tx("SALIR", "EXIT"), 0);

        hints(tx("< > COLOR   ARRIBA/ABAJO BARRA   A GUARDAR   X ORIGINAL   Y FOTO   L/R GIRAR   B SALIR",
                 "< > COLOUR   UP/DOWN BAR   A SAVE   X ORIGINAL   Y PHOTO   L/R TURN   B EXIT"));
    }
    if (g_toast_t > 0) {
        float H = (float)limeScreenHeight, tw = 190.0f * s;
        float a = g_toast_t > 30 ? 1.0f : g_toast_t / 30.0f;
        limeFillRect(W * 0.5f - tw * 0.5f, H - 40.0f * s, tw, 16.0f * s, 0.05f, 0.04f, 0.04f, 0.85f * a);
        limeFillRect(W * 0.5f - tw * 0.5f, H - 40.0f * s, tw, 1.0f * s, C_GOLD[0], C_GOLD[1], C_GOLD[2], a);
        PortPhotoText(g_toast, W * 0.5f, H - 36.5f * s, 1, 0.22f, C_BONE);
    }
}
