/* godot_trainer.h -- the Godot version's own training: the screen where the
 * FATALITY TRAINER is set up (godot/finisher.gd) and what a practice fight shows
 * over itself (godot/drill.gd). Port, not in the binary. Included at the end of
 * GameCode.c after godot_pause.h, whose writing of a moves list it takes.
 *
 * The game keeps measuring and listing (fatal_trainer.c, GameCode.c); it only
 * stops drawing its own panels while Godot's are there (TR_DRAWN). Its keys in
 * godot_select_get / _set start at 112. */

enum { TR_DRAWN = 112, TR_MOVE, TR_UNLIMITED, TR_DISTANCE, TR_ONEBUTTON, TR_INPUT,
       TR_WHO, TR_SERIAL, TR_D, TR_LO, TR_HI, TR_FLAGS, TR_LOGS, TR_HITS, TR_DAMAGE, TR_HELD, TR_FACING,
       TR_LOG = 140, TR_FRAMES = 160 };

int PortFTRawLines(void);               /* game_main.c: what is pressed, as pressed */
int PortFTRawHeld(int i, int *frames);  /* -1 what is held now */
int PortFTRawPicture(int bit, char *out, int n);
int PortFTKeyPicture(int k, char *out, int n);
extern int PortFTSkipping, PortFTOneButton, PortFTUnlimited, PortFTMove;
int photo_hide_hud(void);

static int g_tr_drawn, g_tr_who = -1;

/* 1: Godot draws the practice's panels, the game does not */
int godot_train_over(void)
{
    return g_tr_drawn && CurrentTask == 6 && GameMode == 6 && PortPractice;
}

void godot_train_set(int k, int v)
{
    switch (k) {
    case TR_DRAWN:     g_tr_drawn = v; break;
    case TR_MOVE:      PortFTMove = v; break;
    case TR_UNLIMITED: PortFTUnlimited = v; break;
    case TR_DISTANCE:  PortFTDistance = v; break;
    case TR_ONEBUTTON: PortFTOneButton = v; break;
    case TR_INPUT:     PortFTInput = v; break;
    case TR_WHO:       g_tr_who = v; break;
    }
}

/* What is up: 1 training, 2 the finishers', 3 the finishers' on its way to
 * FINISH HIM, 4 with a finisher playing; 0 nothing to show */
static int train_up(void)
{
    if (!godot_train_over() || GamePaused || photo_hide_hud())
        return 0;
    if (PortFT)
        return PortFTSkipping ? 3 : ft_live()->playing ? 4 : 2;
    return PortReplayHideMoves ? 0 : 1;
}

int godot_train_get(int k)
{
    const FT_LIVE *L = ft_live();
    int f = 0;

    if (k >= TR_LOG && k < TR_LOG + 16)
        return PortFTRawHeld(k - TR_LOG, &f);
    if (k >= TR_FRAMES && k < TR_FRAMES + 16) {
        PortFTRawHeld(k - TR_FRAMES, &f);
        return f;
    }
    switch (k) {
    case TR_DRAWN:     return train_up();
    case TR_MOVE:      return PortFTMove;
    case TR_UNLIMITED: return PortFTUnlimited;
    case TR_DISTANCE:  return PortFTDistance;
    case TR_ONEBUTTON: return PortFTOneButton;
    case TR_INPUT:     return PortFTInput;
    case TR_SERIAL: {                   /* the list is another: who, buttons, his control, the language */
        char hint[800];
        unsigned h = 2166136261u;
        const char *p = hint;
        void PortFTHintLine(char *out, int n);

        PortFTHintLine(hint, sizeof hint);
        while (*p)
            h = (h ^ (unsigned char)*p++) * 16777619u;
        h = (h ^ (unsigned)PLAYER1MODEL) * 16777619u;
        h = (h ^ (unsigned)Player1NumButtons) * 16777619u;
        h = (h ^ (unsigned char)Language[1]) * 16777619u;
        return (int)(h & 0x7fffffff);
    }
    case TR_D:         return L->d;
    case TR_LO:        return L->lo;
    case TR_HI:        return L->hi >= FT_DMAX ? -1 : L->hi;
    case TR_FLAGS:     return (L->any != 0) | (L->in != 0) << 1 | (L->now != 0) << 2 | (L->window != 0) << 3
                            | (L->mercy != 0) << 4 | (L->after_mercy != 0) << 5 | (L->on != 0) << 6;
    case TR_LOGS:      return PortFTRawLines();
    case TR_HITS:      return ComboTimer[0] > 0.0f ? (int)ComboNumber[0] : 0;
    case TR_DAMAGE:    return ComboTimer[0] > 0.0f ? (int)ComboDamage[0] : 0;
    case TR_HELD:      return PortFTRawHeld(-1, &f);
    case TR_FACING: {                   /* 1: he looks to the left */
        const unsigned short *obj = (const unsigned short *)(void *)GameObjects;
        return CurrentTask == 6 && obj ? (obj[0x0a / 2] & 0x10) != 0 : 0;
    }
    }
    return 0;
}

static void tr_picture(FILE *f, int (*of)(int, char *, int), int i, int first)
{
    char file[160] = "";

    if (!of(i, file, sizeof file))
        file[0] = 0;
    if (!first)
        fputc(',', f);
    pl_ascii(f, file);
}

/* His finishers with their inputs, and his moves as the pause lists them: of
 * the one chosen (TR_WHO), or in a fight of player one's */
int godot_train_list(const char *path)
{
    const int fight = CurrentTask == 6;
    const long c = fight ? (long)PLAYER1MODEL : g_tr_who;
    const FT_MOVE *m;
    const char *nm;
    const int *seq;
    static const int none[1] = { -1 };
    int i, j, n = 0;
    FILE *f;

    if (c < 0 || c > 26 || (f = fopen(path, "wb")) == NULL)
        return 0;
    m = ft_moves_of((int)c, &n);
    fprintf(f, "{\"es\":%d,\"finishers\":[", Language[0] == 'E' && Language[1] == 'S');
    for (i = 0; i < n; i++) {
        int same = 0, nth = 0;
        char name[64];

        for (j = 0; j < n; j++)
            if (m[j].kind == m[i].kind) {
                same++;
                nth += j < i;
            }
        if (same > 1)
            snprintf(name, sizeof name, "%s (%d)", ft_kind_name(m[i].kind), nth + 1);
        else
            snprintf(name, sizeof name, "%s", ft_kind_name(m[i].kind));
        nm = NULL;
        seq = none;
        ft_row(c, m[i].kind, &nm, &seq);
        fprintf(f, "%s\n{\"kind\":%d,\"done\":%d,\"name\":", i ? "," : "", m[i].kind, ft_done((int)c, m[i].kind));
        pl_ascii(f, name);
        fputs(",\"inputs\":", f);
        pl_inputs(f, seq, 0);
        fputc('}', f);
    }
    fputs("],\n\"mercy\":", f);
    nm = NULL;
    seq = none;
    ft_row(c, FT_MERCY, &nm, &seq);
    pl_inputs(f, seq, 0);
    fputs(",\n\"page\":", f);
    pl_page(f, 0, c, fight, 0);
    fputs(",\n\"buttons\":[", f);       /* the pictures of what TR_LOG's bits are, from bit 4 */
    for (i = 4; i < 31; i++)
        tr_picture(f, PortFTRawPicture, i, i == 4);
    fputs("],\n\"keys\":[", f);         /* again, the next finisher, one button */
    for (i = 0; i < 3; i++)
        tr_picture(f, PortFTKeyPicture, i, i == 0);
    fputs("]}\n", f);
    return fclose(f) == 0;
}
