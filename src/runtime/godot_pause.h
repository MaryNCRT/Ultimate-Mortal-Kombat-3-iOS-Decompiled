/* godot_pause.h -- the Godot version's own pause (godot/pause.gd): the menu and
 * the moves list. Port, not in the binary. Included at the end of GameCode.c,
 * whose menu, tables and icons it takes.
 *
 * The screen is Godot's, over the paused fight. The game keeps GamePaused as it
 * has it (1 the menu, 2 the moves) and does what is picked; it only stops
 * drawing its own panel. Its keys in godot_select_get / _set start at 64. */

enum { PAUSE_ON = 64, PAUSE_DO, PAUSE_ROWS, PAUSE_TRAIN_MOVES, PAUSE_TRAIN_INPUTS, PAUSE_LOOK, PAUSE_SETS };
enum { DO_RESUME = 1, DO_EXIT, DO_MOVES, DO_MENU, DO_BUTTONS, DO_AUDIO, DO_VIDEO, DO_TRAIN_MOVES, DO_TRAIN_INPUTS,
       DO_PHOTO, DO_TRAIN_MOVES_BACK };

int set_menu_is_open(void);             /* settings_menu.c */
int photo_allowed(void);                /* photo_mode.c */
void photo_open(int from_menu);
int port_hd_look(void);                 /* mods.c */
int PortPictureOf(int side, long c, int in_play, char *own, int n, int *pal);    /* godot_select.h */

static int g_pause_on, g_pause_do;
static int g_pause_sets, g_pause_ask;   /* its options are open; ESC asked for them */

/* 1: Godot has this pause. A network game's, and the one of the on-screen
 * controls, whose rows are others, stay the game's own. */
int godot_pause_over(void)
{
    return g_pause_on && CurrentTask == 6 && (GamePaused == 1 || GamePaused == 2)
        && GameMode != 1 && PortHideControls;
}

void godot_pause_set(int k, int v)
{
    if (k == PAUSE_ON)
        g_pause_on = v;
    if (k == PAUSE_DO)
        g_pause_do = v;
    if (k == PAUSE_SETS)
        g_pause_sets = v;
}

/* ESC, or the pad's own button, over this pause: Godot's options and not the
 * panel. 1 when it was for them (they close themselves). */
int godot_pause_esc(void)
{
    if (!godot_pause_over())
        return 0;
    if (!g_pause_sets)
        g_pause_ask++;
    return 1;
}

int godot_pause_busy(void)
{
    return g_pause_sets;
}

int godot_pause_get(int k)
{
    switch (k) {
    case PAUSE_ON:           return godot_pause_over() ? (set_menu_is_open() ? 3 : (int)GamePaused) : 0;
    case PAUSE_ROWS:         return (GameMode == 6 && PortPractice ? 1 : 0) | (photo_allowed() ? 2 : 0);
    case PAUSE_TRAIN_MOVES:  return PortTrainMoves;
    case PAUSE_TRAIN_INPUTS: return PortTrainInputs;
    case PAUSE_LOOK:         return port_hd_look();
    case PAUSE_SETS:         return g_pause_ask;
    }
    return 0;
}

/* What was picked, on the game's own thread and at its own moment; 1 when the
 * screen is Godot's and there is nothing to draw. */
static int godot_pause_tick(void)
{
    int what = g_pause_do;

    g_pause_do = 0;
    if (!godot_pause_over())
        return 0;
    switch (what) {
    case DO_RESUME:
        GamePaused = 0;
        PauseMenuAreYouSure = 0;
        break;
    case DO_EXIT:                       /* as the menu's own EXIT, confirmed */
        GamePaused          = 0;
        PauseMenuAreYouSure = 0;
        RoundHasEnded       = 0;
        DontQuitAfterFade   = 0;
        QuitAsLose();
        break;
    case DO_MOVES:   GamePaused = 2; break;
    case DO_MENU:    GamePaused = 1; break;
    case DO_BUTTONS: set_menu_open_controls(); break;
    case DO_AUDIO:   set_menu_open_audio(); break;
    case DO_VIDEO:   set_menu_open_video(); break;
    case DO_TRAIN_MOVES: case DO_TRAIN_MOVES_BACK:
        PortTrainMoves = (PortTrainMoves + (what == DO_TRAIN_MOVES ? 1 : 3)) & 3;
        PortTrainSave();
        break;
    case DO_TRAIN_INPUTS:
        PortTrainInputs ^= 1;
        PortTrainSave();
        break;
    case DO_PHOTO:   photo_open(1); break;
    }
    return 1;
}

/* ------------------------------------------------- the moves, for Godot */

static void pl_char(FILE *f, unsigned c)
{
    if (c == '"' || c == '\\')
        fputc('\\', f);
    if (c >= 0x800) {
        fputc(0xe0 | (c >> 12), f);
        fputc(0x80 | ((c >> 6) & 63), f);
        fputc(0x80 | (c & 63), f);
    } else if (c >= 0x80) {
        fputc(0xc0 | (c >> 6), f);
        fputc(0x80 | (c & 63), f);
    } else if (c >= 32)
        fputc((int)c, f);
}

static void pl_ascii(FILE *f, const char *s)    /* Latin-1, as the port writes it */
{
    fputc('"', f);
    for (; s && *s; s++)
        pl_char(f, (unsigned char)*s);
    fputc('"', f);
}

static void pl_game(FILE *f, const char *s)     /* the game's text: two bytes a letter */
{
    const unsigned char *p = (const unsigned char *)s;

    fputc('"', f);
    for (; p && (p[0] | p[1]); p += 2)
        pl_char(f, p[0] | (unsigned)p[1] << 8);
    fputc('"', f);
}

/* A move's inputs: a number is one of the icons (0 forward, 1 back, 2 up,
 * 3 down, 4 and 5 down with each, 6..14 the buttons' letters, 15 +), text
 * with an "=" is written, and any other is the picture of his own control */
static void pl_inputs(FILE *f, const int *seq, int p)
{
    char file[160];
    int i;

    fputc('[', f);
    for (i = 0; i < 15 && seq[i] != -1; i++) {
        int v = seq[i];

        if (i)
            fputc(',', f);
        if (v >= 6 && v <= 14 && PortMoveGlyph(v, p, file, sizeof file))
            pl_ascii(f, file);
        else if ((v == 30 || v == 31) && PortTagGlyph(v == 31, p, file, sizeof file))
            pl_ascii(f, file);
        else if (v >= 18 && v <= 20)
            pl_ascii(f, v == 18 ? "=(" : v == 19 ? "=)" : "=/");
        else if (v == 16 || v == 17 || v == 21 || v == 22) {
            const unsigned char *s = (const unsigned char *)GameTextNoHeader(v == 16 ? 0x3a8 : v == 17 ? 0x3a9
                                                                             : v == 21 ? 0x3aa : 0x3f9);
            fputs("\"=", f);
            for (; s[0] | s[1]; s += 2)
                pl_char(f, s[0] | (unsigned)s[1] << 8);
            fputc('"', f);
        } else
            fprintf(f, "%d", v);
    }
    fputc(']', f);
}

static void pl_page(FILE *f, int side, long c, int in_play, int reader)
{
    const MOVESLISTENTRY *e = &MovesListTab[c];
    const int six = (side ? Player2NumButtons : Player1NumButtons) != 5;
    const long *table = six ? e->section[0].moves6 : e->section[0].moves5;
    long base = 0, r, n;
    int s, pal = 1, hd;
    char own[160], name[32];

    hd = PortPictureOf(side, c, in_play, own, sizeof own, &pal);
    fprintf(f, "{\"side\":%d,\"who\":%d,\"buttons\":%d,\"hd\":%d,\"palette\":%d,\"picture\":", side, (int)c,
            (int)(side ? Player2NumButtons : Player1NumButtons), hd, pal);
    pl_ascii(f, own);
    fputs(",\"name\":", f);
    pl_ascii(f, CharacterNames[c]);
    fputs(",\"lists\":[", f);
    for (s = 0; s < 2; s++) {
        int first = 1;

        fputs(s ? ",[" : "[", f);
        for (r = 0; r < e->section[s].rows; r++, first = 0) {
            fputs(first ? "[" : ",[", f);
            pl_game(f, GameTextNoHeader(e->section[s].nameId + r));
            fputc(',', f);
            pl_game(f, GameTextNoHeader(e->section[s].captionId + r));
            fputc(',', f);
            pl_inputs(f, (const int *)((const char *)table + (base + r) * 0x40), reader);
            fputc(']', f);
        }
        base += e->section[s].rows;
        if (c == 0x17) {                /* Noob Saibot's are the port's */
            n = s ? (long)(sizeof PortNoobFinishers / sizeof PortNoobFinishers[0])
                  : (long)(sizeof PortNoobSpecials / sizeof PortNoobSpecials[0]);
            for (r = 0; r < n; r++, first = 0) {
                const int *seq = s ? (six ? PortNoobFinishers[r].six : PortNoobFinishers[r].five)
                                   : (six ? PortNoobSpecials[r].six : PortNoobSpecials[r].five);
                fputs(first ? "[" : ",[", f);
                pl_ascii(f, s ? PortMvTx(PortNoobFinishers[r].es, PortNoobFinishers[r].en)
                              : PortMvTx(PortNoobSpecials[r].es, PortNoobSpecials[r].en));
                fputs(",\"\",", f);
                pl_inputs(f, seq, reader);
                fputc(']', f);
            }
        }
        fputc(']', f);
    }
    fputs(",[", f);
    n = e->rows3 ? e->rows3 : PortKombosRead(c, six);
    for (r = 0; r < n; r++) {
        snprintf(name, sizeof name, "KOMBO %d", (int)r + 1);
        fputs(r ? ",[" : "[", f);
        pl_ascii(f, name);
        fputs(",\"\",", f);
        pl_inputs(f, e->rows3 ? (const int *)((const char *)table + (base + r) * 0x40) : PortKomboSeq[r], reader);
        fputc(']', f);
    }
    fputs("]]}", f);
}

/* Everyone in this fight, whoever paused first: a file Godot reads */
int godot_pause_list(const char *path)
{
    static const int sw[] = { 6, 15, 8, 20, 30, -1 };
    static const int as6[] = { 7, 15, 9, 20, 31, -1 }, as5[] = { 31, -1 };
    const int me = PortMovesWho() == 2, tag = PortTag && GameMode == 6;
    int k;
    FILE *f;

    if (!godot_pause_over() || (f = fopen(path, "wb")) == NULL)
        return 0;
    fprintf(f, "{\"es\":%d,\"mode\":\"%s\",\"pages\":[", Language[0] == 'E' && Language[1] == 'S',
            !tag ? "" : PortSimul ? "SIMUL" : "TAG TEAM");
    for (k = 0; k < (tag ? 4 : 2); k++) {
        int side = tag ? me ^ (k >= 2) : me ^ k;
        int m = tag ? tag_active(side) ^ (k & 1) : 0;
        long c = tag ? tag_char(side, m) : -1;

        if (c < 0 || c > 26)
            c = side ? PLAYER2MODEL : PLAYER1MODEL;
        if (k)
            fputc(',', f);
        pl_page(f, side, c, !tag || !(k & 1), me);
    }
    fputc(']', f);
    if (tag && !PortSimul) {
        fputs(",\"tag\":[", f);
        pl_inputs(f, sw, me);
        fputc(',', f);
        pl_inputs(f, (me ? Player2NumButtons : Player1NumButtons) == 6 ? as6 : as5, me);
        fputc(']', f);
    }
    fputs("}\n", f);
    return fclose(f) == 0;
}
