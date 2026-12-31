/* tex_ahead.c -- a fight's textures read ahead. Port only, not in the binary.
 *
 * A fight's sheets were read and decoded one after another on the game's
 * thread: 1.3 s of the 1.5 a fight took to load, and an HD MODELS fighter's
 * parts later still, when first drawn, half a second in the middle of the
 * intro (measured 2026-12-25). So as soon as the menus know who fights (the
 * tower, the VERSUS screen, the select), threads of their own read them, and
 * the game's thread (draw_gl.c load_texture) only sends them to the card.
 *
 * What a fight needs: an HD MODELS fighter's sheets are those of his folder;
 * the rest is learnt -- each one the game's thread had to read is written to
 * umk3-fight-ahead.txt under its fighter ("F<n>") or the stage ("S<n>") and
 * read ahead from then on.
 *
 * Only inside Godot; without it every function here does nothing. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tex_ahead.h"
#include "mods.h"

#ifdef UMK3_GODOT
#include <windows.h>

#include "platform/godot_host.h"

double plat_time(void);
void lime_file_warm(const char *path);  /* lime_platform.c */
void st_heap_this_thread(void);         /* savestate.c */
extern char rgl_dir[1024];

#define AH_MAX   256
#define AH_BYTES ((long long)1024 << 20)        /* read and not asked for yet */
#define LEARN_MAX 6000                  /* every stage and fighter, their files too */

enum { EMPTY, WAITING, READING, DONE, DROPPED };
static struct {
    char path[96];
    LimeImage img;
    int ok;
    unsigned seq;                       /* the order asked for */
    volatile LONG state;
} g_ah[AH_MAX];
static unsigned g_seq;
static volatile long long g_bytes;
static HANDLE g_sem;

static struct { char group[8], name[88]; } g_learn[LEARN_MAX];
static int g_nlearn, g_learn_new, g_learn_read;
static double g_until;                  /* learning, and what is ready kept, until then */
static struct { int c[2], skin[2], stage; char base[2][32]; } g_now = { { -1, -1 }, { 0, 0 }, -1, { "", "" } };

/* the same sheet, whatever its extension and its letters' case */
static int same(const char *a, const char *b)
{
    const char *da = strrchr(a, '.'), *db = strrchr(b, '.');
    size_t na = da ? (size_t)(da - a) : strlen(a), nb = db ? (size_t)(db - b) : strlen(b);
    return na == nb && _strnicmp(a, b, na) == 0;
}

static DWORD WINAPI work(LPVOID p)
{
    (void)p;
    st_heap_this_thread();              /* the pixels are no state */
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    for (;;) {
        int i, best = -1;

        WaitForSingleObject(g_sem, INFINITE);
        while (__atomic_load_n(&g_bytes, __ATOMIC_ACQUIRE) > AH_BYTES)
            Sleep(5);
        for (;;) {                      /* the first asked for */
            best = -1;
            for (i = 0; i < AH_MAX; i++)
                if (g_ah[i].state == WAITING && (best < 0 || g_ah[i].seq < g_ah[best].seq))
                    best = i;
            if (best < 0 || InterlockedCompareExchange(&g_ah[best].state, READING, WAITING) == WAITING)
                break;
        }
        if (best < 0)
            continue;                   /* the game's thread read it itself */
        if (g_ah[best].path[0] == '!') {        /* a file: only off the disk */
            lime_file_warm(g_ah[best].path + 1);
            InterlockedExchange(&g_ah[best].state, EMPTY);
            continue;
        }
        memset(&g_ah[best].img, 0, sizeof g_ah[best].img);
        g_ah[best].ok = lime_tex_read(g_ah[best].path, &g_ah[best].img);
        if (g_ah[best].ok)
            __atomic_fetch_add(&g_bytes, (long long)g_ah[best].img.width * g_ah[best].img.height * 4, __ATOMIC_SEQ_CST);
        if (InterlockedCompareExchange(&g_ah[best].state, DONE, READING) == DROPPED) {
            if (g_ah[best].ok) {
                __atomic_fetch_sub(&g_bytes, (long long)g_ah[best].img.width * g_ah[best].img.height * 4, __ATOMIC_SEQ_CST);
                free(g_ah[best].img.rgba);
            }
            InterlockedExchange(&g_ah[best].state, EMPTY);
        }
    }
    return 0;
}

static void threads(void)
{
    SYSTEM_INFO si;
    int i, n;

    if (g_sem)
        return;
    g_sem = CreateSemaphoreA(NULL, 0, 1 << 20, NULL);
    GetSystemInfo(&si);
    n = (int)si.dwNumberOfProcessors - 4;       /* the game, Godot, the sound */
    n = n > 12 ? 6 : n < 2 ? 1 : n / 2;         /* more, and the frames meanwhile wait for memory */
    for (i = 0; g_sem && i < n; i++) {
        HANDLE t = CreateThread(NULL, 1 << 20, work, NULL, 0, NULL);
        if (t)
            CloseHandle(t);
    }
}

static int ask(const char *path)
{
    int i, at = -1;

    if (!g_sem || strlen(path) >= sizeof g_ah[0].path || lime_tex_have(path))
        return 0;
    for (i = 0; i < AH_MAX; i++) {
        if (g_ah[i].state == EMPTY) {
            if (at < 0)
                at = i;
        } else if (g_ah[i].state != DROPPED && same(g_ah[i].path, path))
            return 0;
    }
    if (at < 0)
        return 0;
    strcpy(g_ah[at].path, path);
    g_ah[at].seq = ++g_seq;
    InterlockedExchange(&g_ah[at].state, WAITING);
    ReleaseSemaphore(g_sem, 1, NULL);
    return 1;
}

int tex_ahead_take(const char *path, LimeImage *img, int *ok)
{
    int i;

    if (!g_sem)
        return 0;
    for (i = 0; i < AH_MAX; i++)
        if (g_ah[i].state != EMPTY && g_ah[i].state != DROPPED && same(g_ah[i].path, path))
            break;
    if (i == AH_MAX)
        return 0;
    if (InterlockedCompareExchange(&g_ah[i].state, EMPTY, WAITING) == WAITING)
        return 0;                       /* not begun: read here, now */
    while (g_ah[i].state == READING)
        if (!godot_breathe())
            Sleep(0);
    *img = g_ah[i].img;
    *ok = g_ah[i].ok;
    if (*ok)
        __atomic_fetch_sub(&g_bytes, (long long)img->width * img->height * 4, __ATOMIC_SEQ_CST);
    InterlockedExchange(&g_ah[i].state, EMPTY);
    return 1;
}

/* What is read goes to the card from here, some each frame, so that the
 * fight's load finds it there. */
static void pump(double secs)
{
    const double t0 = plat_time();
    int i, best;

    do {
        for (i = 0, best = -1; i < AH_MAX; i++)
            if (g_ah[i].state == DONE && (best < 0 || g_ah[i].seq < g_ah[best].seq))
                best = i;
        if (best < 0)
            return;
        {
            char path[96];
            strcpy(path, g_ah[best].path);
            lime_tex_ahead(path);
            /* the card had it already, under another spelling: nobody takes
             * this one, and it held up all that came after it (10 s, Mary) */
            if (g_ah[best].state == DONE && strcmp(g_ah[best].path, path) == 0) {
                LimeImage img;
                int ok;
                if (tex_ahead_take(path, &img, &ok) && ok)
                    free(img.rgba);
            }
        }
    } while (plat_time() - t0 < secs);
}

int tex_ahead_ready(void)
{
    static double since;
    int i, busy = 0;

    for (i = 0; g_sem && i < AH_MAX; i++)
        busy |= g_ah[i].state != EMPTY && g_ah[i].state != DROPPED;
    if (!busy) {
        since = 0.0;
        return 1;
    }
    if (since == 0.0)
        since = plat_time();
    if (plat_time() - since < 10.0)
        return 0;
    since = 0.0;
    return 1;
}

/* the select's: is a fighter's reading over? The game goes on meanwhile */
int tex_ahead_skin_ready(int skin)
{
    char at[12];
    int i;

    snprintf(at, sizeof at, "@S%d@", skin);
    for (i = 0; g_sem && i < AH_MAX; i++)
        if (g_ah[i].state != EMPTY && g_ah[i].state != DROPPED && strncmp(g_ah[i].path, at, strlen(at)) == 0)
            return 0;
    return 1;
}

static void drop_all(void)
{
    int i;

    for (i = 0; i < AH_MAX; i++) {
        if (InterlockedCompareExchange(&g_ah[i].state, EMPTY, WAITING) == WAITING
            || InterlockedCompareExchange(&g_ah[i].state, DROPPED, READING) == READING)
            continue;
        if (g_ah[i].state == DONE) {
            if (g_ah[i].ok) {
                __atomic_fetch_sub(&g_bytes, (long long)g_ah[i].img.width * g_ah[i].img.height * 4, __ATOMIC_SEQ_CST);
                free(g_ah[i].img.rgba);
            }
            InterlockedExchange(&g_ah[i].state, EMPTY);
        }
    }
}

static void learn_file(int write)
{
    char path[1200], line[128], *bar;
    FILE *f;
    int i;

    snprintf(path, sizeof path, "%sumk3-fight-ahead.txt", rgl_dir);
    if (!(f = fopen(path, write ? "w" : "r")))
        return;
    if (write)
        for (i = 0; i < g_nlearn; i++)
            fprintf(f, "%s|%s\n", g_learn[i].group, g_learn[i].name);
    else
        while (g_nlearn < LEARN_MAX && fgets(line, sizeof line, f)) {
            line[strcspn(line, "\r\n")] = 0;
            if (!(bar = strchr(line, '|')) || bar - line >= (int)sizeof g_learn[0].group
                || strlen(bar + 1) >= sizeof g_learn[0].name)
                continue;
            *bar = 0;
            strcpy(g_learn[g_nlearn].group, line);
            strcpy(g_learn[g_nlearn++].name, bar + 1);
        }
    fclose(f);
}

static int ask_group(char kind, int n, int skin)
{
    char g[8], path[96];
    int i, k = 0;

    snprintf(g, sizeof g, "%c%d", kind, n);
    for (i = 0; i < g_nlearn; i++) {
        const char *name = g_learn[i].name;
        if (strcmp(g_learn[i].group, g) != 0)
            continue;
        if (strncmp(name, "@S*@", 4) == 0) {
            if (!skin)
                continue;
            snprintf(path, sizeof path, "@S%d@%s", skin, name + 4);
            name = path;
        }
        k += ask(name);
    }
    return k;
}

void tex_ahead_fight(int side, int c, int skin, const char *base)
{
    char name[96];
    int i, n = 0;

    side &= 1;
    if (c < 0 || !base || (g_now.c[side] == c && g_now.skin[side] == skin && g_until > plat_time()))
        return;
    threads();
    if (!g_learn_read) {
        g_learn_read = 1;
        learn_file(0);
    }
    g_now.c[side] = c;
    g_now.skin[side] = skin;
    snprintf(g_now.base[side], sizeof g_now.base[side], "%s", base);
    g_until = plat_time() + 60.0;
    n += ask_group('F', c, skin);
    if (mods_skin_is_hd(skin))
        for (i = 0; mods_skin_sheet(skin, i, name, sizeof name); i++)
            n += ask(name);
    if (n)
        printf("textures: %d of %s read ahead\n", n, base);
}

/* the character select's: a fighter's sheets, his own and his model's, read
 * by the threads while the one before him is still on the roof */
void tex_ahead_skin(int skin, const char *base)
{
    static const char *const own[] = { "DIFFUSE2", "DIFFUSE", "DIFFUSE_ICE" };
    char name[96];
    int i;

    if (skin <= 0)
        return;
    threads();
    for (i = 0; i < 3; i++) {
        snprintf(name, sizeof name, "@S%d@%s_%s.PNG", skin, base, own[i]);
        ask(name);
    }
    for (i = 0; mods_skin_sheet(skin, i, name, sizeof name); i++)
        ask(name);
    if (g_until < plat_time() + 20.0)
        g_until = plat_time() + 20.0;
}

void tex_ahead_stage(int stage)
{
    int n;

    if (g_now.stage == stage && g_until > plat_time())
        return;
    threads();
    g_now.stage = stage;
    if ((n = ask_group('S', stage, 0)) > 0)
        printf("textures: %d of stage %d read ahead\n", n, stage);
}

void tex_ahead_loaded(void)
{
    lime_tex_trim();
    g_until = plat_time() + 12.0;       /* the intro's come as they are drawn */
    if (g_learn_new) {                  /* kept now: a short fight never gets there */
        g_learn_new = 0;
        learn_file(1);
    }
}

void tex_ahead_missed(const char *path, double secs)
{
    char g[8], name[96];
    const char *rest = mods_real_name(path);
    int i, s;

    if (secs < 0.001 || g_until <= plat_time() || g_now.stage < 0 || g_nlearn >= LEARN_MAX
        || strncmp(path, "extra:", 6) == 0)
        return;
    snprintf(name, sizeof name, "%s", path);
    snprintf(g, sizeof g, "S%d", g_now.stage);
    for (s = 0; s < 2; s++) {
        if (rest != path) {             /* an added skin's: his whose it is */
            if (atoi(path + 2) != g_now.skin[s])
                continue;
            snprintf(name, sizeof name, "@S*@%s", rest);
        } else if (!g_now.base[s][0] || _strnicmp(path, g_now.base[s], strlen(g_now.base[s])) != 0)
            continue;
        snprintf(g, sizeof g, "F%d", g_now.c[s]);
        break;
    }
    if ((s == 2 && rest != path) || strlen(name) >= sizeof g_learn[0].name)
        return;
    for (i = 0; i < g_nlearn; i++)
        if (strcmp(g_learn[i].group, g) == 0 && same(g_learn[i].name, name))
            return;
    strcpy(g_learn[g_nlearn].group, g);
    strcpy(g_learn[g_nlearn++].name, name);
    g_learn_new = 1;
}

/* A big file (a model, its movements) the fight's load opened: next time a
 * thread reads it first, so that it comes from memory and not from the disk. */
void tex_ahead_file(const char *path, long size)
{
    char g[8], name[sizeof g_learn[0].name];
    const char *own;
    int i, s;

    if (size < 65536 || g_until <= plat_time() || g_now.stage < 0 || g_nlearn >= LEARN_MAX
        || strlen(path) + 2 > sizeof name)
        return;
    snprintf(name, sizeof name, "!%s", path);
    for (own = path + strlen(path); own > path && own[-1] != '/' && own[-1] != '\\'; own--)
        ;
    snprintf(g, sizeof g, "S%d", g_now.stage);
    for (s = 0; s < 2; s++)
        if (g_now.base[s][0] && _strnicmp(own, g_now.base[s], strlen(g_now.base[s])) == 0) {
            snprintf(g, sizeof g, "F%d", g_now.c[s]);
            break;
        }
    for (i = 0; i < g_nlearn; i++)
        if (strcmp(g_learn[i].group, g) == 0 && _stricmp(g_learn[i].name, name) == 0)
            return;
    strcpy(g_learn[g_nlearn].group, g);
    strcpy(g_learn[g_nlearn++].name, name);
    g_learn_new = 1;
}

void tex_ahead_tick(void)
{
    if (g_until == 0.0)
        return;
    pump(0.004);
    if (g_until > plat_time())
        return;
    g_until = 0.0;
    drop_all();
    g_now.c[0] = g_now.c[1] = g_now.stage = -1;
    if (g_learn_new) {
        g_learn_new = 0;
        learn_file(1);
    }
}

#else
void tex_ahead_fight(int side, int c, int skin, const char *base) { (void)side; (void)c; (void)skin; (void)base; }
void tex_ahead_stage(int stage) { (void)stage; }
void tex_ahead_skin(int skin, const char *base) { (void)skin; (void)base; }
void tex_ahead_loaded(void) { }
int  tex_ahead_ready(void) { return 1; }
int  tex_ahead_skin_ready(int skin) { (void)skin; return 1; }
void tex_ahead_file(const char *path, long size) { (void)path; (void)size; }
void tex_ahead_missed(const char *path, double secs) { (void)path; (void)secs; }
void tex_ahead_tick(void) { }
int  tex_ahead_take(const char *path, LimeImage *img, int *ok) { (void)path; (void)img; (void)ok; return 0; }
#endif
