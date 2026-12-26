/*
 * gamecode_stubs.c — the three boundaries the front end calls across.
 *
 * `decomp/gamecode` is complete, but a menu that runs still has to resolve
 * everything it calls *out* to. Three groups, and they are stubbed for three
 * different reasons:
 *
 *   EA_SDK / EASOC   ~27 calls. Store, social, tracking, Facebook, leaderboards.
 *                    These went to EA's servers, some of which no longer exist.
 *                    The project's plan was always to delete this layer rather
 *                    than decompile it, and these are that deletion.
 *
 *   multiplayer      was ~30 calls here; now decomp/gamecode/limeMPGameSpecific.c
 *                    (the game's packets) over runtime/mp_net.c (the session).
 *
 *   mk3_*            7 calls into gamecode/logic, the fight engine, which is
 *                    3 of 2,172 written. The front end only reaches these on
 *                    the way *out* of the menus, so a menu build can link
 *                    without them and a fight build cannot.
 *
 * ## Every answer here is a state the original could produce
 *
 * That is the rule this file follows and it is worth stating. The store and
 * the leaderboards answer as a device with no network does, a state the front
 * end has real code for, so the menus behave like the retail game offline,
 * not like a game running against a broken library.
 *
 * Where an answer would be a lie, the call does nothing and returns nothing
 * instead. `EASOC_FBGetFriendName` returns an empty string rather than a name.
 */

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "gamecode_globals.h"
#include "mp_eos.h"           /* port: LOBBIES, the members' looks */


/* ---- counters, so a test can assert a call happened without a server ---- */

static long g_ea_events;

long gamecode_stub_ea_events(void)  { return g_ea_events; }


/* ------------------------------------------------------------- EA_SDK ---- */

void EASDK_LogEvent(long id, long a, const char *s1, long b, const char *s2)
{ (void)id; (void)a; (void)s1; (void)b; (void)s2; g_ea_events++; }

void EASDK_LogEventEnumEnum(long id, long a, long b, long c, long d)
{ (void)id; (void)a; (void)b; (void)c; (void)d; g_ea_events++; }

void EASDK_LogEventEnumEnumString(long id, long a, const char *s1,
                                  long b, const char *s2)
{ (void)id; (void)a; (void)s1; (void)b; (void)s2; g_ea_events++; }

void EASDK_LogEventEnumEnumStringNum(long id, long a, const char *s,
                                     long b, long n)
{ (void)id; (void)a; (void)s; (void)b; (void)n; g_ea_events++; }

void EASDK_SetLoggingDisable(long off) { (void)off; }
void EASDK_ShowMessage(void)           { }
/* Opened from the first screen, where the version is chosen, MORE GAMES goes
 * back to it: the game ends and says so in a file, which whoever opened it
 * looks for (UMK3_FIRST_SCREEN names it). Without one it does nothing. */
void EASDK_GetMoreGames(const char *language, long a)
{
    extern void plat_quit(void);
    const char *back = getenv("UMK3_FIRST_SCREEN");
    FILE *f;
    (void)language; (void)a;
    if (!back || !*back || !(f = fopen(back, "w")))
        return;
    fclose(f);
    plat_quit();
}

/* Connected means an account: the launcher wrote leaderboards.txt (below).
 * A GUEST is the device with no network, which is what keeps the guest out
 * of the leaderboards -- the front end then shows its own "no internet". The
 * ticker stays empty either way; DrawTicker handles that. */
static int mayhem_load(void);
long        EASDK_ConnectedToNetwork(void)      { return mayhem_load(); }
void       *EASDK_GetLoadedTicker(long i)       { (void)i; return NULL; }
long        EASDK_GetTickerId(void *t)          { (void)t; return 0; }
const char *EASDK_GetTickerMsg(void)            { return ""; }
const char *EASDK_GetTickerUrl(void *t)         { (void)t; return ""; }


/* -------------------------------------------------- EA social / Mayhem ---- */

void  EASOC_debugFunc(void)                     { }
void  EASOC_FBInit(void)                        { }
int   EASOC_FBGetFriendsNum(void)               { return 0; }
char *EASOC_FBGetFriendName(int index)          { (void)index; return ""; }

/* Mayhem was EA's leaderboard service; these are the account server's
 * (Port, not in the binary). The game has no HTTPS of its own, so the
 * launcher carries the boards both ways through two files beside umk3.ini:
 *
 *   leaderboards.txt   written by the launcher before the game starts, only
 *                      for an account (a guest has none):
 *                          user=Mary
 *                          board=survival_easy
 *                          Mary|41
 *                          ...rows, best first
 *   scores.txt         appended here, one "<board> <score>" a line; the
 *                      launcher posts them while the game runs (every few
 *                      seconds) and empties it. The server keeps each
 *                      account's best.
 *
 * The launcher writes leaderboards.txt again while the game runs, so the
 * other players' new scores come in: the file is read again whenever it
 * changed. A run that had the debug menu's help (game_main.c,
 * PortDbgTainted) is not posted.
 *
 * "Ready, nothing pending, no name needed" is still the answer: the boards
 * are already on disk, and the name is the account's. A score posted here is
 * also put into the board in memory, so the player sees it at once. */

#define MAYHEM_BOARDS 4
#define MAYHEM_ROWS   100

typedef struct { char name[24]; long score; } MayhemRow;
typedef struct { char key[33]; long n; MayhemRow row[MAYHEM_ROWS]; } MayhemBoard;

static char        g_mh_dir[512];       /* umk3.ini's folder, with the slash */
static char        g_mh_user[24];
static MayhemBoard g_mh_board[MAYHEM_BOARDS];
static long        g_mh_boards;
static int         g_mh_loaded = -1;    /* -1 not read yet, 0 no account, 1 */
static struct stat g_mh_st;             /* leaderboards.txt as last read */
static const char *g_mh_stat;           /* the board the screen asked for */

void mayhem_set_dir(const char *ini_path)
{
    const char *a = ini_path ? strrchr(ini_path, '/') : NULL;
    const char *b = ini_path ? strrchr(ini_path, '\\') : NULL;
    const char *sl = a > b ? a : b;
    size_t n = sl ? (size_t)(sl + 1 - ini_path) : 0;

    if (n >= sizeof g_mh_dir)
        n = 0;
    memcpy(g_mh_dir, ini_path ? ini_path : "", n);
    g_mh_dir[n] = 0;
    g_mh_loaded = -1;
}

static void mayhem_path(char *out, size_t size, const char *name)
{
    snprintf(out, size, "%s%s", g_mh_dir, name);
}

/* A friend's invite taken in the launcher while the game runs: the launcher
 * writes the friend's code to online_join.txt beside umk3.ini, and the
 * ONLINE screen finds it (FrontEnd.c, FE_Task_Online). Read once, then
 * removed. 1 and the code (XXXX-XXXX-XXXX) when there is one. */
int port_online_join_code(char *out, size_t n)
{
    static int tick;
    char path[600], line[32];
    FILE *f;
    size_t k = 0;
    int i;

    if (++tick % 30)                    /* twice a second is plenty */
        return 0;
    mayhem_path(path, sizeof path, "online_join.txt");
    if (!(f = fopen(path, "r")))
        return 0;
    line[0] = 0;
    if (!fgets(line, sizeof line, f))
        line[0] = 0;
    fclose(f);
    remove(path);
    for (i = 0; line[i] && k + 1 < n; i++)
        if ((line[i] >= '0' && line[i] <= '9') || (line[i] >= 'A' && line[i] <= 'Z') || line[i] == '-')
            out[k++] = line[i];
    out[k] = 0;
    return k == 14;
}

static MayhemBoard *mayhem_board(const char *key, int make)
{
    long i;

    for (i = 0; i < g_mh_boards; i++)
        if (strcmp(g_mh_board[i].key, key) == 0)
            return &g_mh_board[i];
    if (!make || g_mh_boards == MAYHEM_BOARDS)
        return NULL;
    memset(&g_mh_board[g_mh_boards], 0, sizeof g_mh_board[0]);
    snprintf(g_mh_board[g_mh_boards].key, sizeof g_mh_board[0].key, "%s", key);
    return &g_mh_board[g_mh_boards++];
}

/* the font draws ASCII; anything else in a name becomes '?' */
static void mayhem_name(char *out, size_t size, const char *in)
{
    size_t k = 0;

    for (; *in && k + 1 < size; in++)
        out[k++] = (*in >= 0x20 && *in < 0x7f && *in != '|') ? *in : '?';
    out[k] = 0;
}

/* The ONLINE screen's FRIENDS (FrontEnd.c). friends.txt, written by the
 * launcher while the game runs (main.js, pollFriends): the account's
 * friends and the invites to an online fight, "friend|CODE|name|look" and
 * "invite|CODE|name|look" (the look: profiles.ini's fields after the name),
 * read again when it changes. online_invite.txt, what
 * the player pressed ("invite CODE", "join CODE"), for the launcher to send
 * on. No file: no account, no list. */
#define OF_MAX 24
/* kind: 0 a friend, 1 their invite to a fight, 2 their friend request,
 * 3 this player's request to them, still pending */
static struct { char code[16], name[32]; int invite; char look[48]; } g_of[OF_MAX];
/* the last FIND's player (online_find.txt), for its look */
static struct { char code[16], name[32]; char look[48]; } g_found;
static int g_of_n = -1;
static struct stat g_of_st;
/* port (0.1.23): the players online now ("online|N", -1 not known) and each
 * friend's record ("stats|CODE|fights|wins|losses|draws|best_streak|
 * koth_crowns|koth_best|koth_respect|on|message", main.js statsLine) */
#define PS_VALS 9                       /* the counts, then on (1 online now) */
static struct { char code[16]; int v[PS_VALS]; char msg[164]; } g_ofs[OF_MAX], g_player;
static int g_ofs_n, g_online = -1;
static int g_player_state;              /* 0 none, 1 asked, 2 here, -1 notfound, -2 guest, -3 error */

/* a "stats|" line's fields after "stats|" into `row`; 0 when malformed */
static int stats_parse(char *s, char *code, int *v, char *msg, size_t msgn)
{
    char *p = s, *bar;
    int k;

    s[strcspn(s, "\r\n")] = 0;
    if (strlen(s) < 15 || s[14] != '|')
        return 0;
    memcpy(code, s, 14);
    code[14] = 0;
    p = s + 15;
    for (k = 0; k < PS_VALS; k++) {
        if (!(bar = strchr(p, '|')) && k < PS_VALS - 1)
            return 0;
        v[k] = atoi(p);
        if (v[k] < 0)
            v[k] = 0;
        p = bar ? bar + 1 : p + strlen(p);
    }
    /* the message: UTF-8 kept, control characters out */
    {
        size_t j = 0;
        for (; *p && j + 1 < msgn; p++)
            msg[j++] = ((unsigned char)*p < 0x20 || *p == '|') ? ' ' : *p;
        msg[j] = 0;
    }
    return 1;
}

/* the players online now, -1 when the launcher has not said (no account) */
int port_online_count(void) { return g_of_n >= 0 ? g_online : -1; }

/* A player's record: v[0..8] fights, wins, losses, draws, best streak,
 * crowns, longest reign, respect, online now; msg their message. 1 when
 * known (a friend's from friends.txt, anyone's asked with
 * port_online_player_ask). */
int port_online_stats(const char *code, int *v, char *msg, int msgn)
{
    int i;

    if (g_player_state == 2 && !strcmp(g_player.code, code)) {
        memcpy(v, g_player.v, sizeof g_player.v);
        snprintf(msg, (size_t)msgn, "%s", g_player.msg);
        return 1;
    }
    for (i = 0; i < g_ofs_n; i++)
        if (!strcmp(g_ofs[i].code, code)) {
            memcpy(v, g_ofs[i].v, sizeof g_ofs[i].v);
            snprintf(msg, (size_t)msgn, "%s", g_ofs[i].msg);
            return 1;
        }
    return 0;
}

int port_online_friend(int i, char *code, char *name, int *invite)
{
    static int tick;

    if (i == 0 && (g_of_n < 0 || ++tick % 30 == 0)) {
        char path[600], line[400];
        struct stat st;
        FILE *f;

        mayhem_path(path, sizeof path, "friends.txt");
        if (stat(path, &st) != 0) {
            g_of_n = 0;
            g_ofs_n = 0;
            g_online = -1;
            memset(&g_of_st, 0, sizeof g_of_st);
        } else if (g_of_n < 0 || st.st_mtime != g_of_st.st_mtime || st.st_size != g_of_st.st_size) {
            g_of_st = st;
            g_of_n = 0;
            g_ofs_n = 0;
            g_online = -1;
            if ((f = fopen(path, "r")) != NULL) {
                while (fgets(line, sizeof line, f)) {
                    char *a = strchr(line, '|'), *b = a ? strchr(a + 1, '|') : NULL;
                    /* 0.1.23: the count and the friends' records, not friends */
                    if (!strncmp(line, "online|", 7)) {
                        g_online = atoi(line + 7);
                        continue;
                    }
                    if (!strncmp(line, "stats|", 6)) {
                        if (g_ofs_n < OF_MAX && stats_parse(line + 6, g_ofs[g_ofs_n].code, g_ofs[g_ofs_n].v,
                                                            g_ofs[g_ofs_n].msg, sizeof g_ofs[0].msg))
                            g_ofs_n++;
                        continue;
                    }
                    if (g_of_n >= OF_MAX)
                        continue;
                    if (!a || !b || b - a - 1 != 14)
                        continue;
                    g_of[g_of_n].invite = !strncmp(line, "invite", 6) ? 1
                                        : !strncmp(line, "incoming", 8) ? 2
                                        : !strncmp(line, "outgoing", 8) ? 3 : 0;
                    memcpy(g_of[g_of_n].code, a + 1, 14);
                    g_of[g_of_n].code[14] = 0;
                    b[strcspn(b, "\r\n")] = 0;
                    {
                        char *c = strchr(b + 1, '|');
                        g_of[g_of_n].look[0] = 0;
                        if (c) {
                            *c = 0;
                            snprintf(g_of[g_of_n].look, sizeof g_of[0].look, "%s", c + 1);
                        }
                    }
                    mayhem_name(g_of[g_of_n].name, sizeof g_of[0].name, b + 1);
                    g_of_n++;
                }
                fclose(f);
            }
        }
    }
    if (i < 0 || i >= g_of_n)
        return 0;
    memcpy(code, g_of[i].code, 15);
    memcpy(name, g_of[i].name, sizeof g_of[0].name);
    *invite = g_of[i].invite;
    return 1;
}

/* A friend's look by code, as profiles.c reads its own: icon, colour, L / D
 * / C, the other colour, the angle, the outfit. 0 for none. */
int port_online_friend_look(const char *code, int *icon, unsigned *color, int *dark,
                            unsigned *color2, int *angle, int *alt)
{
    char f[48], *fld[6] = { 0 }, *p;
    int i, k = 0;

    for (i = 0; i < g_of_n; i++)
        if (strcmp(g_of[i].code, code) == 0)
            break;
    if (i < g_of_n && g_of[i].look[0])
        snprintf(f, sizeof f, "%s", g_of[i].look);
    else if (g_found.look[0] && !strcmp(g_found.code, code))
        snprintf(f, sizeof f, "%s", g_found.look);
    else if (mplan_peer_look(code) && mplan_peer_look(code)[0])
        snprintf(f, sizeof f, "%s", mplan_peer_look(code));    /* port: a player on LAN (mp_lan.c) */
    else {
        /* port: a member of the lobby this game is in (FrontEnd.c LOBBIES
         * writes the look in this same form, mp_eos.c carries it) */
        struct mplobby_member m[MPLOBBY_MAX_MEMBERS];
        int j, n = mplobby_members(m, MPLOBBY_MAX_MEMBERS);
        for (j = 0; j < n; j++)
            if (m[j].look[0] && !strcmp(m[j].code, code))
                break;
        if (j >= n)
            return 0;
        snprintf(f, sizeof f, "%s", m[j].look);
    }
    for (p = f; k < 6; k++) {
        fld[k] = p;
        if (!(p = strchr(p, '|')))
            break;
        *p++ = 0;
    }
    *icon = atoi(fld[0]);
    if (*icon < 0 || *icon >= 24)
        *icon = 0;
    *color = fld[1] ? (unsigned)strtoul(fld[1], NULL, 16) & 0xffffff : 0x3a8ee6;
    *dark = fld[2] && (*fld[2] == 'D' || *fld[2] == 'd') ? 1
          : fld[2] && (*fld[2] == 'C' || *fld[2] == 'c') ? 2 : 0;
    *color2 = fld[3] && fld[3][0] ? (unsigned)strtoul(fld[3], NULL, 16) & 0xffffff
            : *dark == 1 ? 0x000000 : *dark == 2 ? 0x6e0b12 : 0xffffff;
    *angle = fld[4] && fld[4][0] >= '0' && fld[4][0] <= '9' ? atoi(fld[4]) : -1;   /* "-": none */
    *alt = fld[5] ? atoi(fld[5]) : 0;
    if (*alt < 0 || *alt >= 6)          /* profiles.h PROF_ALTS */
        *alt = 0;
    return 1;
}

/* 1 when the launcher wrote friends.txt: an account is logged in */
/* A line the launcher left for the game in `file` (beside umk3.ini): read
 * once, then removed. 1 and the line, 0 none. */
static int online_take(const char *file, char *out, int n)
{
    char path[600];
    FILE *f;

    mayhem_path(path, sizeof path, file);
    if (!(f = fopen(path, "r")))
        return 0;
    out[0] = 0;
    if (!fgets(out, n, f))
        out[0] = 0;
    fclose(f);
    remove(path);
    out[strcspn(out, "\r\n")] = 0;
    return out[0] != 0;
}

/* FIND's answer (main.js gameFind): the player and what they are to this
 * one -- "friend", "incoming", "outgoing", "self", "none"; or with no player
 * "notfound", "guest", "error". 1 when an answer came. */
int port_online_find_take(char *code, char *name, char *state)
{
    char line[200], *a, *b, *s;

    if (!online_take("online_find.txt", line, sizeof line))
        return 0;
    code[0] = name[0] = 0;
    snprintf(state, 16, "error");
    if (!(a = strchr(line, '|')) || !(b = strchr(a + 1, '|')) || !(s = strrchr(b, '|')))
        return 1;
    *a = *b = 0;
    snprintf(state, 16, "%s", s + 1);
    *s = 0;                             /* b + 1 .. s: the look, its fields */
    snprintf(code, 16, "%s", line);
    mayhem_name(name, 32, a + 1);
    snprintf(g_found.code, sizeof g_found.code, "%s", code);
    snprintf(g_found.name, sizeof g_found.name, "%s", name);
    snprintf(g_found.look, sizeof g_found.look, "%s", s > b ? b + 1 : "");
    return 1;
}

/* A player's profile, asked of the launcher (main.js gamePlayer): the
 * answer in online_player.txt, "player|CODE|name|look" and their "stats|"
 * line, or "-|notfound", "-|guest", "-|error" */
void port_online_tell(const char *what, const char *code);
void port_online_player_ask(const char *code)
{
    snprintf(g_player.code, sizeof g_player.code, "%s", code);
    g_player_state = 1;
    port_online_tell("player", code);
}

/* the answer's state for `code`: 0 none, 1 asked, 2 here (port_online_stats
 * has it; 3 here but they never sent a record), -1 nobody has the ID, -2 no
 * account, -3 failed */
int port_online_player_poll(const char *code)
{
    char path[600], line[400];
    FILE *f;

    if (strcmp(g_player.code, code))
        return 0;
    if (g_player_state == 1) {
        mayhem_path(path, sizeof path, "online_player.txt");
        if ((f = fopen(path, "r")) != NULL) {
            int got = 0;
            g_player_state = -3;
            while (fgets(line, sizeof line, f)) {
                if (!strncmp(line, "-|notfound", 10))
                    g_player_state = -1;
                else if (!strncmp(line, "-|guest", 7))
                    g_player_state = -2;
                else if (!strncmp(line, "player|", 7) && !strncmp(line + 7, code, 14))
                    g_player_state = 3;
                else if (!strncmp(line, "stats|", 6) && g_player_state == 3) {
                    char c[16];
                    if (stats_parse(line + 6, c, g_player.v, g_player.msg, sizeof g_player.msg)
                        && !strcmp(c, code))
                        got = 1;
                }
            }
            fclose(f);
            remove(path);
            if (got)
                g_player_state = 2;
        }
    }
    return g_player_state;
}

/* RENAME's answer (main.js gameRename): "rename|ok|NAME", "rename|taken|NAME"
 * or "rename|error|WHY". 1 when one came. */
int port_online_result_take(char *line, int n)
{
    return online_take("online_result.txt", line, n);
}

/* The ONLINE screen's notices (FrontEnd.c): the requests and invites the
 * player has already seen, by key ("R" or "I" and the code), kept in
 * online_seen.txt so a seen one is not new again after a restart. */
#define SEEN_MAX 64
static char g_seen[SEEN_MAX][16];
static int  g_seen_n = -1;

static void seen_load(void)
{
    char path[600], line[32];
    FILE *f;

    g_seen_n = 0;
    mayhem_path(path, sizeof path, "online_seen.txt");
    if (!(f = fopen(path, "r")))
        return;
    while (g_seen_n < SEEN_MAX && fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        if (line[0])
            snprintf(g_seen[g_seen_n++], sizeof g_seen[0], "%s", line);
    }
    fclose(f);
}

int port_online_seen_has(const char *key)
{
    int i;
    if (g_seen_n < 0)
        seen_load();
    for (i = 0; i < g_seen_n; i++)
        if (!strcmp(g_seen[i], key))
            return 1;
    return 0;
}

void port_online_seen_add(const char *key)
{
    char path[600];
    FILE *f;
    int i;

    if (port_online_seen_has(key))
        return;
    if (g_seen_n == SEEN_MAX) {         /* the oldest goes */
        memmove(g_seen[0], g_seen[1], sizeof g_seen[0] * (SEEN_MAX - 1));
        g_seen_n--;
    }
    snprintf(g_seen[g_seen_n++], sizeof g_seen[0], "%s", key);
    mayhem_path(path, sizeof path, "online_seen.txt");
    if ((f = fopen(path, "w")) != NULL) {
        for (i = 0; i < g_seen_n; i++)
            fprintf(f, "%s\n", g_seen[i]);
        fclose(f);
    }
}

int port_online_friends_known(void) { return g_of_st.st_size > 0 || g_of_n > 0; }

void port_online_tell(const char *what, const char *code)
{
    char path[600];
    FILE *f;

    mayhem_path(path, sizeof path, "online_invite.txt");
    if ((f = fopen(path, "a")) != NULL) {
        fprintf(f, "%s %s\n", what, code);
        fclose(f);
    }
}

/* 1 while the launcher has not yet taken what port_online_tell wrote: it
 * deletes the file once it has sent it on (main.js gameAsked) */
int port_online_tell_pending(void)
{
    char path[600];
    struct stat st;

    mayhem_path(path, sizeof path, "online_invite.txt");
    return stat(path, &st) == 0;
}

static int mayhem_load(void)
{
    char path[600], line[256];
    MayhemBoard *bd = NULL;
    FILE *f;

    struct stat st;

    mayhem_path(path, sizeof path, "leaderboards.txt");
    if (stat(path, &st) != 0)
        memset(&st, 0, sizeof st);
    if (g_mh_loaded >= 0 && st.st_mtime == g_mh_st.st_mtime && st.st_size == g_mh_st.st_size)
        return g_mh_loaded;
    g_mh_st = st;
    g_mh_boards = 0;
    g_mh_user[0] = 0;
    f = fopen(path, "rb");
    g_mh_loaded = 0;
    if (!f)
        return 0;
    while (fgets(line, sizeof line, f)) {
        char *e = line + strlen(line), *bar;

        while (e > line && (e[-1] == '\n' || e[-1] == '\r'))
            *--e = 0;
        if (strncmp(line, "user=", 5) == 0) {
            mayhem_name(g_mh_user, sizeof g_mh_user, line + 5);
        } else if (strncmp(line, "board=", 6) == 0) {
            bd = mayhem_board(line + 6, 1);
        } else if (bd && (bar = strrchr(line, '|')) != NULL && bd->n < MAYHEM_ROWS) {
            *bar = 0;
            mayhem_name(bd->row[bd->n].name, sizeof bd->row[0].name, line);
            bd->row[bd->n].score = strtol(bar + 1, NULL, 10);
            bd->n++;
        }
    }
    fclose(f);
    g_mh_loaded = g_mh_user[0] != 0;
    return g_mh_loaded;
}

/* the player's own row, moved up if the new score beats it */
static void mayhem_place(MayhemBoard *bd, long score)
{
    long i, at = -1;
    MayhemRow me;

    for (i = 0; i < bd->n; i++)
        if (strcmp(bd->row[i].name, g_mh_user) == 0)
            at = i;
    if (at >= 0 && bd->row[at].score >= score)
        return;
    if (at < 0) {
        if (bd->n < MAYHEM_ROWS)
            at = bd->n++;
        else if (bd->row[MAYHEM_ROWS - 1].score < score)
            at = MAYHEM_ROWS - 1;
        else
            return;
    }
    snprintf(me.name, sizeof me.name, "%s", g_mh_user);
    me.score = score;
    while (at > 0 && bd->row[at - 1].score < score) {
        bd->row[at] = bd->row[at - 1];
        at--;
    }
    bd->row[at] = me;
}

int  EASOC_MayhemIsReady(void)                  { return 1; }
int  EASOC_MayhemIsPending(void)                { return 0; }
int  EASOC_MayhemNeedsUserName(void)            { return 0; }
void EASOC_MayhemReset(void)                    { }
void EASOC_MayhemTest(long a)                   { (void)a; }
void EASOC_MayhemSetUserName(const char *name)  { (void)name; }
void EASOC_MayhemGetUserStat(const char *stat)  { (void)stat; }

void EASOC_MayhemPostStatWithData(const char *key, long value,
                                  const long *data, long size)
{
    char path[600];
    MayhemBoard *bd;
    FILE *f;

    extern int PortDbgTainted;

    (void)data; (void)size;
    if (!key || value < 0 || !mayhem_load())
        return;
    if (PortDbgTainted) {
        printf("leaderboards: %s %ld not posted, the run had the debug menu's help\n", key, value);
        return;
    }
    mayhem_path(path, sizeof path, "scores.txt");
    f = fopen(path, "ab");
    if (f) {
        fprintf(f, "%s %ld\n", key, value);
        fclose(f);
    }
    bd = mayhem_board(key, 1);
    if (bd)
        mayhem_place(bd, value);
}

void EASOC_MayhemInitLeaderBoard(long board, const char *filter, long period,
                                 long count, const char *stat)
{ (void)board; (void)filter; (void)period; (void)count; g_mh_stat = stat; }

void EASOC_MayhemReloadLeaderBoard(long board, long period, long page,
                                   long count, const char *stat)
{ (void)board; (void)period; (void)page; (void)count; g_mh_stat = stat; }

/* One page: the callback once a row, ranks 1..count on the page, and the
 * page's row count back. The screen enables Next for a full page (any period
 * but 5), so a full LAST page answers count - 1 -- the rows are all drawn
 * already, it only keeps Next from opening an empty page. */
long EASOC_MayhemGetLeaderBoard(long page, long count, long period, void *cb)
{
    void (*draw)(int, int, const char *, int, int, int) =
        (void (*)(int, int, const char *, int, int, int))cb;
    MayhemBoard *bd;
    long i, first = page * count, rows;

    (void)period;
    if (!mayhem_load() || !g_mh_stat || page < 0 || count <= 0)
        return 0;
    bd = mayhem_board(g_mh_stat, 0);
    if (!bd || first >= bd->n)
        return 0;
    rows = bd->n - first < count ? bd->n - first : count;
    for (i = 0; i < rows && draw; i++)
        draw((int)(i + 1), (int)first, bd->row[first + i].name, 1, 0,
             (int)bd->row[first + i].score);
    return (rows == count && first + rows >= bd->n) ? count - 1 : rows;
}


/* The account's own place on a board, for the ONLINE screen's PROFILE > MY
 * RECORD (FrontEnd.c): its rank (1 the best) and score, 0 when its name is
 * not on the board, -1 without an account (no leaderboards.txt). */
int port_board_me(const char *key, long *score)
{
    MayhemBoard *bd;
    long i;

    *score = 0;
    if (!mayhem_load())
        return -1;
    bd = mayhem_board(key, 0);
    if (!bd)
        return 0;
    for (i = 0; i < bd->n; i++)
        if (strcmp(bd->row[i].name, g_mh_user) == 0) {
            *score = bd->row[i].score;
            return (int)(i + 1);
        }
    return 0;
}


/* ABOUT > PC PORT (FrontEnd.c, FE_Task_About_About): the patrons and the
 * Patreon's newest posts, from patrons.txt beside umk3.ini -- the launcher
 * writes it from Patreon, live through the account server (or SPONSORS.md
 * of MaryNCRT/.github), before the game starts and again while it runs
 * (launcher/app/lib/patrons.js), so a new patron or post shows here without
 * a new build. One "<tier>|<names>" line a tier, one
 * "post|<date>|<title>|<link>" line a post. Read again when it changed.
 * The count of tiers; -1 when there is no file (the game was not started
 * from the launcher, or it was never online). */
#define PATRON_TIERS 8
#define PATRON_POSTS 5
static char g_pat_tier[PATRON_TIERS][32], g_pat_names[PATRON_TIERS][1000];
static char g_post_date[PATRON_POSTS][12], g_post_title[PATRON_POSTS][96], g_post_url[PATRON_POSTS][160];
static int  g_pat_n = -1, g_post_n;
static struct stat g_pat_st;

int port_patrons(int i, const char **tier, const char **names)
{
    char path[600], line[1100];
    struct stat st;
    FILE *f;

    mayhem_path(path, sizeof path, "patrons.txt");
    if (stat(path, &st) != 0) {
        g_pat_n = -1;
        return -1;
    }
    if (g_pat_n < 0 || st.st_mtime != g_pat_st.st_mtime || st.st_size != g_pat_st.st_size) {
        g_pat_st = st;
        g_pat_n = 0;
        g_post_n = 0;
        if ((f = fopen(path, "rb")) != NULL) {
            while (fgets(line, sizeof line, f)) {
                char *bar = strchr(line, '|'), *e = line + strlen(line);
                while (e > line && (e[-1] == '\n' || e[-1] == '\r'))
                    *--e = 0;
                if (line[0] == ';' || !bar)     /* a tier without names yet too */
                    continue;
                if (strncmp(line, "post|", 5) == 0) {
                    char *t = strchr(line + 5, '|'), *u = t ? strchr(t + 1, '|') : NULL;
                    if (!u || g_post_n >= PATRON_POSTS)
                        continue;
                    *t = *u = 0;
                    mayhem_name(g_post_date[g_post_n], sizeof g_post_date[0], line + 5);
                    mayhem_name(g_post_title[g_post_n], sizeof g_post_title[0], t + 1);
                    mayhem_name(g_post_url[g_post_n], sizeof g_post_url[0], u + 1);
                    g_post_n++;
                    continue;
                }
                if (g_pat_n >= PATRON_TIERS)
                    continue;
                *bar = 0;
                mayhem_name(g_pat_tier[g_pat_n], sizeof g_pat_tier[0], line);
                mayhem_name(g_pat_names[g_pat_n], sizeof g_pat_names[0], bar + 1);
                g_pat_n++;
            }
            fclose(f);
        }
    }
    if (i >= 0 && i < g_pat_n) {
        *tier = g_pat_tier[i];
        *names = g_pat_names[i];
    }
    return g_pat_n;
}

/* The Patreon's newest posts, newest first, out of the same file (read by
 * port_patrons): the count; i >= 0 gives that post's date (YYYY-MM-DD),
 * title and link. */
int port_patreon_post(int i, const char **date, const char **title, const char **url)
{
    const char *t, *n;
    if (port_patrons(-1, &t, &n) < 0)
        return 0;
    if (i >= 0 && i < g_post_n) {
        *date = g_post_date[i];
        *title = g_post_title[i];
        *url = g_post_url[i];
    }
    return g_post_n;
}

/* -------------------------------------------------------- multiplayer ---- */

/* Not stubbed any more: decomp/gamecode/limeMPGameSpecific.c is the game's
 * own multiplayer code and runtime/mp_net.c the session under it. */


/* ------------------------------------------- gamecode/logic, the fight ---- */

/* The menus call into these only on the way out, so a MENU-ONLY build links
 * against these and any build that carries the real `mk3.c` must not.
 *
 * `mk3.c` is now decompiled -- all nineteen of its functions -- so
 * `UMK3_HAVE_MK3` is what a target sets to say "the real ones are in this
 * link". `umk3-test` sets it; `umk3-menu` does not, because it links no
 * gamecode/logic at all and would otherwise fail to resolve them.
 *
 * The stubs stay rather than being deleted: the menu build is still the thing
 * that proves the front end works on its own, and it must keep building. */
#ifndef UMK3_HAVE_MK3

void mk3_init(long p1model, long p2model, void (*getBBox)(void), long flag)
{ (void)p1model; (void)p2model; (void)getBBox; (void)flag; }

void mk3_init_game(void)                       { }
void mk3_update(const long *joy, void **objects) { (void)joy; (void)objects; }
void mk3_dizzy(void)                           { }
void mk3_set_four_button(long side, long four) { (void)side; (void)four; }
long mk3_who_in_front(void)                    { return 0; }
void no_ai_hack(void)                          { }

#endif /* UMK3_HAVE_MK3 */


/* ------------------------------------------------- compiler support ---- */

/* The ARM EABI's signed-modulo helper. It is in the transcription because the
 * compiler emitted a real call rather than a reciprocal multiply -- which it
 * only does when the divisor is not a constant -- so the call is evidence about
 * the source and was kept. On a host it is just the operator.
 *
 * `long` and not `int`: the transcription declares it that way and on 32-bit
 * ARM the two are the same width. */
long __modsi3(long a, long b)
{
    return a % b;
}

/* The compiler-generated thunk that runs `LocaleManager`'s static destructor.
 * `__GLOBAL__D` registers it with `__cxa_atexit` at startup. There is no
 * LocaleManager here to destroy, so it does nothing, and it is stubbed rather
 * than removed because the registration call is part of the transcription. */
void __tcf_0(void *p)
{
    (void)p;
}


/* --------------------------------------------------------- the one C++ ---- */

/* `LocaleManager` is the only C++ class the front end touches, and the
 * transcription carries its symbols mangled because that is how they appear in
 * the binary: `_ZN13LocaleManagerC1Ev` is the constructor and
 * `_ZN13LocaleManager10s_instanceE` its static instance, both reached from the
 * translation unit's `__GLOBAL__I` static-initialisation thunk.
 *
 * Defining them here in C works because a mangled name is just a name to the
 * linker. The class body is not in the decomp, so the instance gets placeholder
 * storage rather than an invented layout -- nothing in the menus reads it, and
 * the constructor is what would fill it.
 */
struct LocaleManager_placeholder { long words[16]; };
struct LocaleManager_placeholder _ZN13LocaleManager10s_instanceE;

void _ZN13LocaleManagerC1Ev(void *self)
{
    (void)self;
}


/* -------------------------------------------------- an odd declaration ---- */

/* `PlayerZPos` used to be defined here, as a zeroed anonymous union. The image
 * holds 0xbee147ae there -- -0.44 -- and tools/mkglobals.py now defines it with
 * those bytes, because the only declaration that names it in full is the slot
 * FrontEnd.c reads it through. */

/* `TheHud` is a HUD, and HUD embeds a `HUDANIM anim` by value whose layout is
 * not established anywhere in the decomp. Its size is unknown, so the generator
 * skips it and this gives it the smallest storage that lets the tree link,
 * clearly marked. The HUD is a fight-screen structure; nothing in the menus
 * reads it. Whoever decompiles HUDANIM should delete this. */
struct HUD_placeholder { long words[16]; };
struct HUD_placeholder TheHud;
