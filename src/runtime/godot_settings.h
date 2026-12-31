/* The Godot version's options, a screen of its own (godot/options.gd) over the
 * main menu. What there is to set, what each thing says and what it does stay
 * here, in settings_menu.c, whose last lines include this: Godot is given the
 * very rows its panel would draw, as text, and asks for a change by row.
 *
 * Asked for on Godot's thread (godot_select_set, keys 80 and 81), done on the
 * game's (godot_options_take), and answered with the rows written again:
 *
 *      80  an order: its number << 26 | the player << 25 | the row's kind << 16
 *          | an argument (a control's code, a bar's 0..100)
 *      81  read: how many times the rows were written; 82: 1 while a key is
 *          waited for, 2 a pad's button */

enum { GS_ORDER = 80, GS_SERIAL, GS_WAITS };
enum { GSO_NONE, GSO_OPEN, GSO_LESS, GSO_MORE, GSO_PICK, GSO_BAR, GSO_BIND, GSO_CANCEL, GSO_CLOSE };

#define GS_RING 64
static volatile int g_gs_q[GS_RING];
static volatile int g_gs_in, g_gs_out, g_gs_serial;
static char g_gs_path[512];
static int  g_gs_save;                  /* game turns to the saving, 0 none */
static int  g_gs_was[3];                /* the panel's page, half and player, while a key is waited for */

int  plat_pad_raw(int player, PLAT_PAD *p);     /* platform/win32_gl.c: though a menu has them */

void godot_settings_path(const char *path)
{
    snprintf(g_gs_path, sizeof g_gs_path, "%s", path);
}

int godot_settings_get(int k)
{
    return k == GS_SERIAL ? g_gs_serial : k == GS_WAITS ? g_capture : 0;
}

void godot_settings_set(int k, int v)
{
    int n = (g_gs_in + 1) % GS_RING;

    if (k != GS_ORDER || n == g_gs_out)
        return;
    g_gs_q[g_gs_in] = v;
    g_gs_in = n;
}

/* A row's name there, so its number may change here */
static const char *gs_name(int kind)
{
#define GS(k) case R_##k: return #k
    switch (kind) {
    GS(DISPLAY); GS(MONITOR); GS(RES); GS(APPLY); GS(RRES); GS(AA); GS(TEXQ); GS(ASPECT); GS(UI); GS(HIDE); GS(LANG); GS(REND);
    GS(SMOOTH); GS(SMODEL); GS(HDMODEL); GS(MKXLIGHT); GS(VSYNC); GS(LOWLAT); GS(LAYOUT); GS(KEY); GS(KRESET); GS(DEVICE); GS(PICONS);
    GS(PADB); GS(PRESET); GS(SHARPA); GS(SHARPS); GS(RTSHADOW); GS(AO); GS(XMAS); GS(TAGREGEN); GS(TAGTIME); GS(CORNER); GS(CLICKS);
    GS(SLIDE); GS(MUSIC); GS(SFX); GS(AUDIODEV); GS(GPU); GS(GQ); GS(CONTACT); GS(BLOOM); GS(TONEMAP); GS(RTX); GS(DLSS5);
    GS(DLSS5_STAGE); GS(DLSS5_FIGHT); GS(DLSS5_PRESET); GS(DLSS5_NR); GS(DLSS5_SCALE);
    }
#undef GS
    return NULL;
}

/* UTF-8 as it is, any other byte left out */
static void gs_text(FILE *f, const char *s)
{
    const unsigned char *p = (const unsigned char *)s;

    fputc('"', f);
    while (*p) {
        int n = *p < 0x80 ? 1 : (*p & 0xe0) == 0xc0 ? 2 : (*p & 0xf0) == 0xe0 ? 3 : (*p & 0xf8) == 0xf0 ? 4 : 0, i;

        for (i = 1; i < n && (p[i] & 0xc0) == 0x80; i++)
            ;
        if (n == 0 || i < n) {
            p++;
            continue;
        }
        if (*p < 32)
            fprintf(f, "\\u%04x", *p);
        else {
            if (*p == '"' || *p == '\\')
                fputc('\\', f);
            fwrite(p, 1, (size_t)n, f);
        }
        p += n;
    }
    fputc('"', f);
}

static void gs_page(FILE *f, int page, int sub, int player, int first)
{
    int i, any = 0;

    g_page = page;
    g_fsub = sub;
    g_player = player;
    build();
    fprintf(f, "%s{\"page\":%d,\"sub\":%d,\"player\":%d,\"rows\":[", first ? "" : ",\n", page, sub, player);
    for (i = 0; i < g_ln; i++) {
        const char *n = gs_name(g_rows[i].kind), *v = g_rows[i].value;
        int on = -1, bar = -1;

        if (!n)
            continue;
        if (v[0] == '\004') {
            on = v[1] == '1';
            v = "";
        } else if (v[0] == '\003' && strlen(v) >= 4) {
            sscanf(v + 1, "%3d", &bar);
            v += 4;
        }
        fprintf(f, "%s\n{\"n\":\"%s\",\"k\":%d,\"a\":%d,\"e\":%d,\"on\":%d,\"bar\":%d,\"l\":", any++ ? "," : "", n,
                g_rows[i].kind, g_rows[i].arg, g_rows[i].en, on, bar);
        gs_text(f, g_rows[i].label);
        fputs(",\"v\":", f);
        gs_text(f, v);
        fputs(",\"h\":", f);
        gs_text(f, row_help(g_rows[i].kind));
        fputc('}', f);
    }
    fputs("]}", f);
}

static void gs_write(void)
{
    const int page = g_page, sub = g_fsub, player = g_player, sel = g_sel, cap = g_capture;
    char tmp[520];
    FILE *f;
    int i;

    if (!g_gs_path[0])
        return;
    snprintf(tmp, sizeof tmp, "%s.new", g_gs_path);
    if (!(f = fopen(tmp, "wb")))
        return;
    g_capture = 0;
    fprintf(f, "{\"es\":%d,\"tall\":%d,\"pages\":[", Language[0] == 'E' && Language[1] == 'S', g_gfx.rh);
    for (i = 0; i < PAGE_CTL; i++)
        gs_page(f, i, 0, 0, i == 0);
    for (i = 0; i < 4; i++)
        gs_page(f, PAGE_CTL, i >> 1, i & 1, 0);
    fputs("]}\n", f);
    fclose(f);
    remove(g_gs_path);
    rename(tmp, g_gs_path);
    g_page = page;
    g_fsub = sub;
    g_player = player;
    g_sel = sel;
    g_capture = cap;
    build();
    g_gs_serial++;
}

static void gs_look(void)               /* as the panel does when it opens */
{
    port_gfx_get(&g_gfx);
    g_disp_mode = g_gfx.mode;
    g_disp_w = g_gfx.w;
    g_disp_h = g_gfx.h;
    g_disp_mon = g_gfx.monitor;
}

/* Every turn of the game's loop */
void godot_settings_take(void)
{
    int did = 0;

    if (set_menu_is_open())             /* the panel itself, over a pause */
        return;
    while (g_gs_out != g_gs_in) {
        const int v = g_gs_q[g_gs_out], order = v >> 26 & 31, kind = v >> 16 & 255, arg = v & 0xffff;
        const int player = g_player;
        int i;

        g_gs_out = (g_gs_out + 1) % GS_RING;
        g_player = v >> 25 & 1;
        switch (order) {
        case GSO_OPEN:
            gs_look();
            break;
        case GSO_LESS: case GSO_MORE:
            if (gs_name(kind))
                change(kind, order == GSO_MORE ? 1 : -1);
            break;
        case GSO_BAR:
            if (is_bar(kind))
                bar_set(kind, (float)(arg > 100 ? 100 : arg) / 100.0f);
            break;
        case GSO_PICK:                  /* only what does something: the lists are Godot's */
            if (kind == R_APPLY || kind == R_KRESET || kind == R_PRESET)
                pick(kind);
            break;
        case GSO_BIND: {
            const int page = g_page, sub = g_fsub;

            g_page = PAGE_CTL;
            g_fsub = kind == R_PADB;
            build();
            for (i = 0; i < g_n; i++)
                if (g_rows[i].kind == kind && g_rows[i].arg == arg && (kind == R_KEY || kind == R_PADB)) {
                    g_sel = i;
                    g_gs_was[0] = page;
                    g_gs_was[1] = sub;
                    g_gs_was[2] = player;
                    pick(kind);         /* capture() goes on with these rows */
                    g_gs_serial++;
                    return;
                }
            g_page = page;
            g_fsub = sub;
            break;
        }
        case GSO_CANCEL:
        case GSO_CLOSE:
            if (g_capture) {
                g_capture = 0;
                g_page = g_gs_was[0];
                g_fsub = g_gs_was[1];
                g_player = g_gs_was[2];
            } else
                g_player = player;
            if (order == GSO_CLOSE)
                g_gs_save = 1;
            did = 1;
            continue;
        }
        g_player = player;
        did = 1;
    }
    if (g_capture == 1 || g_capture == 2) {
        plat_pad_raw(0, &g_pad[0]);
        plat_pad_raw(1, &g_pad[1]);
        capture();
        if (!g_capture) {
            g_page = g_gs_was[0];
            g_fsub = g_gs_was[1];
            g_player = g_gs_was[2];
            did = 1;
        }
    }
    if (did && !g_capture)
        gs_write();
    if (g_dirty && g_gs_save <= 0)
        g_gs_save = 40;                 /* a bar being moved is saved once */
    if (g_gs_save > 0 && --g_gs_save == 0 && g_dirty) {
        g_dirty = 0;
        save_ini();
    }
}
