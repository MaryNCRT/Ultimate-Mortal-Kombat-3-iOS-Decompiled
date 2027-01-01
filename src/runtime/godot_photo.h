/* godot_photo.h -- the Godot version's own PHOTO MODE panel (godot/photo.gd).
 * Port, not in the binary. Included at the end of photo_mode.c, whose rows it
 * tells and moves.
 *
 * The mode is the game's: the frozen fight, the camera, the picture, and the
 * keys and the pad (photo_tick). Godot only draws the panel, says when the
 * mouse is over it (so a drag there does not turn the camera) and sends what
 * it clicked. Keys of godot_select_get / _set from 200. */

enum { PH_UP = 200, PH_SERIAL, PH_OVER, PH_ACT };
/* PH_ACT: what << 24 | value; the row is the one chosen */
enum { PHA_ROW = 1, PHA_CAT, PHA_STEP, PHA_HIDE, PHA_SLIDE };

static int g_gd_act[16], g_gd_w, g_gd_r;

/* 1: Godot draws it. A replay's stays the game's, with the player's panel */
static int godot_photo_over(void)
{
    return g_gd_on && !g_replay;
}

/* the numbers that go from one end to the other, for a slider */
static float *photo_range(int c, int r, float *lo, float *hi)
{
    static const struct { int at; float *v; float lo, hi; } t[] = {
        { CAT_CAMERA * 16 + 4, &g_zoom, 0.5f, 4.0f },
        { CAT_CAMERA * 16 + 5, &g_roll, -(float)M_PI / 4.0f, (float)M_PI / 4.0f },
        { CAT_IMAGE * 16 + 0, &g_fx.ev, -2.0f, 2.0f },   { CAT_IMAGE * 16 + 1, &g_fx.bri, -0.3f, 0.3f },
        { CAT_IMAGE * 16 + 2, &g_fx.con, 0.5f, 1.8f },   { CAT_IMAGE * 16 + 3, &g_fx.sat, 0.0f, 2.0f },
        { CAT_IMAGE * 16 + 4, &g_fx.temp, -1.0f, 1.0f }, { CAT_IMAGE * 16 + 5, &g_fx.tint, -1.0f, 1.0f },
        { CAT_IMAGE * 16 + 6, &g_fx.gamma, 0.6f, 1.6f }, { CAT_IMAGE * 16 + 7, &g_fx.sharp, 0.0f, 2.0f },
        { CAT_IMAGE * 16 + 8, &g_fx.hi, -1.0f, 1.0f },   { CAT_IMAGE * 16 + 9, &g_fx.sh, -1.0f, 1.0f },
        { CAT_EFFECTS * 16 + 1, &g_fx.focus, 0.25f, 3.0f }, { CAT_EFFECTS * 16 + 2, &g_fx.aperture, 0.5f, 6.0f },
        { CAT_EFFECTS * 16 + 3, &g_fx.bloom, 0.0f, 1.0f },  { CAT_EFFECTS * 16 + 4, &g_fx.vig, 0.0f, 1.0f },
        { CAT_EFFECTS * 16 + 5, &g_fx.ca, 0.0f, 1.0f },     { CAT_EFFECTS * 16 + 6, &g_fx.grain, 0.0f, 1.0f },
    };
    FX_FIG *p = &g_fig[g_fig_sel];
    size_t i;

    if (c == CAT_CHAR && r >= 1 && r <= 4) {
        *lo = r == 1 ? -180.0f : r == 4 ? -1.0f : -3.0f;
        *hi = r == 1 ? 180.0f : r == 4 ? 2.0f : 3.0f;
        return r == 1 ? &p->rot : r == 2 ? &p->dx : r == 3 ? &p->dy : &p->dz;
    }
    for (i = 0; i < sizeof t / sizeof t[0]; i++)
        if (t[i].at == c * 16 + r) {
            *lo = t[i].lo;
            *hi = t[i].hi;
            return t[i].v;
        }
    return NULL;
}

void godot_photo_set(int k, int v)
{
    if (k == PH_UP)
        g_gd_on = v;
    if (k == PH_OVER)
        g_gd_over = v;
    if (k == PH_ACT && g_gd_w - g_gd_r < 16)
        g_gd_act[g_gd_w++ & 15] = v;
}

/* what was clicked, on the game's own thread (photo_tick) */
static void godot_photo_acts(void)
{
    while (g_gd_r != g_gd_w) {
        int a = g_gd_act[g_gd_r++ & 15], what = a >> 24, v = a & 0xffffff;
        float lo, hi, *p;

        g_pad_last = 0;
        switch (what) {
        case PHA_ROW:  if (v < ROWS(g_cat)) g_row = v; break;
        case PHA_CAT:  if (v < CAT_N) { g_cat = v; g_row = 0; } break;
        case PHA_STEP: row_act(v - 1); break;
        case PHA_HIDE: g_panel_hidden ^= 1; break;
        case PHA_SLIDE:
            p = photo_range(g_cat, g_row, &lo, &hi);
            if (p)
                *p = lo + (hi - lo) * clampf((float)v / 1000.0f, 0.0f, 1.0f);
            cam_limit();
            break;
        }
    }
}

int godot_photo_get(int k)
{
    unsigned h = 2166136261u;
    int r;

    if (k == PH_UP)
        return godot_photo_over() && photo_on();
    if (k != PH_SERIAL || !photo_on())
        return 0;
    for (r = 0; r < ROWS(g_cat); r++) { /* changes with anything that is shown */
        char lb[64], va[64], *p;
        row_text(g_cat, r, lb, va, sizeof lb);
        for (p = va; *p; p++)
            h = (h ^ (unsigned char)*p) * 16777619u;
        h = (h ^ 31u) * 16777619u;
    }
    h = (h ^ (unsigned)(g_cat * 64 + g_row * 4 + g_panel_hidden * 2 + g_pad_last)) * 16777619u;
    h = (h ^ (unsigned)(es() + g_pad_kind * 2 + (g_toast_t > 0) * 64 + g_shots_saved * 128)) * 16777619u;
    return (int)(h & 0x7fffffff);
}

static void ph_text(FILE *f, const char *s)     /* Latin-1, as the port writes it */
{
    fputc('"', f);
    for (; *s; s++) {
        unsigned c = (unsigned char)*s;
        if (c == '"' || c == '\\')
            fputc('\\', f);
        if (c >= 0x80) {
            fputc(0xc0 | (c >> 6), f);
            fputc(0x80 | (c & 63), f);
        } else if (c >= 32)
            fputc((int)c, f);
    }
    fputc('"', f);
}

/* a hint's pictures and what they do: the glyphs' names between \001 */
static void ph_hint(FILE *f, int first, const char *word, int n, char *const *tok)
{
    int i, some = 0;

    fprintf(f, "%s[", first ? "" : ",");
    ph_text(f, word);
    fputs(",[", f);
    for (i = 0; i < n; i++) {
        const char *a = strchr(tok[i], 1), *z = a ? strchr(a + 1, 1) : NULL;
        char file[128];
        if (z)
            snprintf(file, sizeof file, "glyphs/%.*s.png", (int)(z - a - 1), a + 1);
        else
            snprintf(file, sizeof file, "=%s", tok[i]);
        fputs(some++ ? "," : "", f);
        ph_text(f, file);
    }
    fputs("]]", f);
}

/* What the panel shows now, for Godot (its method "photo") */
int godot_photo_list(const char *path)
{
    FILE *f = fopen(path, "wb");
    int r;

    if (!f)
        return 0;
    fprintf(f, "{\"es\":%d,\"cat\":%d,\"row\":%d,\"hidden\":%d,\"pad\":%d,\"toast\":", es(), g_cat, g_row,
            g_panel_hidden, g_pad_last);
    ph_text(f, g_toast_t > 0 ? g_toast : "");
    fprintf(f, ",\"post\":%d,\"rows\":[", rgl_post_available());
    for (r = 0; r < ROWS(g_cat); r++) {
        char lb[64], va[64];
        float lo, hi, *p = photo_range(g_cat, r, &lo, &hi);
        row_text(g_cat, r, lb, va, sizeof lb);
        fprintf(f, "%s[", r ? "," : "");
        ph_text(f, lb);
        fputc(',', f);
        ph_text(f, va);
        fprintf(f, ",%.3f,%.3f]", p ? (*p - lo) / (hi - lo) : -1.0f, p && lo < 0.0f ? -lo / (hi - lo) : 0.0f);
    }
    fputs("],\"hints\":[", f);
    if (g_pad_last) {
        ph_hint(f, 1, "turn", 1, (char *[]){ g_part("R_2D") });
        ph_hint(f, 0, "move", 1, (char *[]){ g_part("L_2D") });
        ph_hint(f, 0, "far", 2, (char *[]){ g_pb(PB_L2), g_pb(PB_R2) });
        ph_hint(f, 0, "shot", 1, (char *[]){ g_pb(PB_WEST) });
        ph_hint(f, 0, "hide", 1, (char *[]){ g_pb(PB_NORTH) });
        ph_hint(f, 0, "out", 1, (char *[]){ g_pb(PB_EAST) });
    } else {
        ph_hint(f, 1, "turn", 1, (char *[]){ "mouse" });
        ph_hint(f, 0, "far", 1, (char *[]){ "wheel" });
        ph_hint(f, 0, "move", 4, (char *[]){ g_kb(PK_UP), g_kb(PK_LEFT), g_kb(PK_DOWN), g_kb(PK_RIGHT) });
        ph_hint(f, 0, "shot", 1, (char *[]){ g_kb(PK_PH_SHOT) });
        ph_hint(f, 0, "hide", 1, (char *[]){ g_kb(PK_PH_HIDE) });
        ph_hint(f, 0, "out", 1, (char *[]){ g_kb(PK_PHOTO) });
    }
    fputs("],\"tabs\":[", f);
    if (g_pad_last)
        ph_hint(f, 1, "", 2, (char *[]){ g_pb(PB_L1), g_pb(PB_R1) });
    else
        ph_hint(f, 1, "", 1, (char *[]){ g_kb(PK_PH_TAB) });
    fputs("]}\n", f);
    return fclose(f) == 0;
}
