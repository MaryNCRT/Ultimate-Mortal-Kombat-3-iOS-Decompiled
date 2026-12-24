/*
 * mp_lan.c -- LAN: the ONLINE screen's whole service over the local network,
 * with no accounts. Port, not in the binary: the iPhone game only knew
 * Bluetooth.
 *
 * The ONLINE screen (FrontEnd.c FE_Task_Online) talks to two layers: mp_net.c
 * (the link of a fight: the game's packets, acknowledged) and mp_eos.h (who
 * is on line, a player found by their code, datagrams to a player, and the
 * lobbies -- rooms, QUICK MATCH, PARTY, KING OF THE HILL -- with their
 * attributes). Over the internet that second layer is Epic Online Services
 * (mp_eos.c). This file is the same layer over UDP on the local network:
 * with LAN on (mponline_set_lan), every mpeos_* and mplobby_* call comes
 * here instead, so the screen, the rooms, the rules, rollback, the
 * spectators, TAG TEAM and SIMUL work over LAN unchanged. Nobody logs in: a
 * player is their profile (profiles.c), and a game's "user" is a random id
 * made when it starts (eight hex digits), in the place of an EOS user.
 *
 * ## The wire
 *
 * Every datagram: "U3L", a kind, the sender's id (12 bytes), the receiver's
 * id (12 bytes, empty: anyone), then the kind's payload -- most of them
 * "key\0value\0" pairs. UDP ports 27580-27595 (mp_net.c's own are
 * 27560-27575): the first free one, so several games run on one computer.
 *
 * ## Finding each other
 *
 * Each game says who it is (BEACON: code, name, look, lobby) once a second
 * to every game it can reach: this computer (127.0.0.1, all sixteen ports),
 * 255.255.255.255, and EVERY network adapter's own broadcast address --
 * Windows sends 255.255.255.255 down one adapter only, so a virtual LAN
 * (Radmin VPN 26.x, Hamachi 25.x, ZeroTier) needs its own. Some of those
 * drop broadcasts altogether: the player may type the other computer's
 * address (mplan_add_host, kept in lan_hosts.txt), and every beacon goes to
 * it as well; a game that hears from an address it could not reach answers
 * there too, so one side typing is enough.
 *
 * ## Lobbies
 *
 * The owner's game holds the lobby: it advertises it (ADVERT, once a second,
 * as the beacon goes), takes joins (JOIN, which goes to everyone: only the
 * lobby's owner answers), and sends each member the lobby (INFO: its
 * attributes, the members in order and the address the owner sees each at)
 * and every member's attributes (MEMBER), on each change and once a second.
 * A member sends its own attributes to the owner the same way. A member not
 * heard for 15 s is dropped; an owner not heard for 10 s ends the lobby
 * (MPLOBBY_EV_CLOSED). An owner who leaves with others in it hands it to the
 * next (PROMOTE), as EOS's host migration did. The attributes are mp_eos.h's,
 * read the same way, so the "go" call, the line, the votes and KING OF THE
 * HILL's stats behave as they do over EOS.
 */

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#else
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200112L
#endif
#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE
#endif
#include <arpa/inet.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#define closesocket close
typedef int SOCKET;
#define INVALID_SOCKET (-1)
#endif
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "mp_eos.h"
#include "profiles.h"

/* ------------------------------------------------------- the switch */

/* Every public mpeos_* / mplobby_* call: to this file with LAN on, to
 * mp_eos.c (renamed eos_* there, mp_eos_rename.h) otherwise. The pure ones
 * (mplobby_key_clean, _go_parts, _go_stage) are mp_eos.c's alone. */
#define MP_API(R, V) \
    R(int, mpeos_state, (void), ()) \
    V(mpeos_start, (void), ()) \
    V(mpeos_advertise, (const char *code), (code)) \
    V(mpeos_unadvertise, (void), ()) \
    V(mpeos_lookup, (const char *code), (code)) \
    R(int, mpeos_lookup_result, (char *who, int n), (who, n)) \
    V(mpeos_send, (const char *who, const void *p, int n), (who, p, n)) \
    R(int, mpeos_recv, (char *who, int wn, void *buf, int max), (who, wn, buf, max)) \
    R(int, mpeos_players, (void), ()) \
    R(int, mplobby_state, (void), ()) \
    R(int, mplobby_event, (void), ()) \
    R(unsigned, mplobby_serial, (void), ()) \
    R(int, mplobby_create, (const char *name, const char *rules, int priv, int max_members), \
      (name, rules, priv, max_members)) \
    R(int, mplobby_join, (const char *id), (id)) \
    V(mplobby_leave, (void), ()) \
    V(mplobby_search, (const char *rules, const char *key), (rules, key)) \
    V(mplobby_set_quick, (const char *tag), (tag)) \
    V(mplobby_search_quick, (const char *rules, const char *tag), (rules, tag)) \
    R(int, mplobby_results, (struct mplobby_info *out, int max), (out, max)) \
    R(const struct mplobby_info *, mplobby_info, (void), ()) \
    R(int, mplobby_members, (struct mplobby_member *out, int max), (out, max)) \
    R(int, mplobby_am_owner, (void), ()) \
    V(mplobby_set_me, (const char *code, const char *name, const char *look, int ready), \
      (code, name, look, ready)) \
    V(mplobby_set_ready, (int ready), (ready)) \
    V(mplobby_set_kh, (const char *kh), (kh)) \
    V(mplobby_set_rv, (const char *rv), (rv)) \
    V(mplobby_set_msg, (const char *msg), (msg)) \
    V(mplobby_set_rules, (const char *rules), (rules)) \
    V(mplobby_set_name, (const char *name), (name)) \
    V(mplobby_set_priv, (int priv), (priv)) \
    V(mplobby_set_key, (const char *key), (key)) \
    V(mplobby_kick, (const char *who), (who)) \
    V(mplobby_invite, (const char *code), (code)) \
    V(mplobby_invite_got, (const unsigned char *p, int n), (p, n)) \
    R(int, mplobby_invite_status, (void), ()) \
    R(int, mplobby_invites, (struct mplobby_invite *out, int max), (out, max)) \
    R(int, mplobby_accept_invite, (int i), (i)) \
    V(mplobby_drop_invite, (int i), (i)) \
    V(mplobby_promote, (const char *who), (who)) \
    V(mplobby_dissolve, (void), ()) \
    V(mplobby_leave_now, (void), ()) \
    V(mplobby_set_room, (const char *opts), (opts)) \
    V(mplobby_set_line, (const char *line), (line)) \
    R(const char *, mplobby_room, (void), ()) \
    R(const char *, mplobby_line, (void), ()) \
    V(mplobby_want, (const char *act), (act)) \
    V(mplobby_report, (const char *res), (res)) \
    V(mplobby_vote, (int stage), (stage)) \
    V(mplobby_call, (const char *a, const char *b, int stage), (a, b, stage)) \
    R(int, mplobby_take_call, (char *code, int cn, char *who, int wn), (code, cn, who, wn))

#define DECL_R(t, n, a, c) t eos_##n a; static t lan_##n a;
#define DECL_V(n, a, c) void eos_##n a; static void lan_##n a;
MP_API(DECL_R, DECL_V)
void eos_mpeos_tick(void);
static void lan_tick(void);

static int g_lan;                       /* LAN on: this file answers */

#define DISP_R(t, n, a, c) t n a { return g_lan ? lan_##n c : eos_##n c; }
#define DISP_V(n, a, c) void n a { if (g_lan) lan_##n c; else eos_##n c; }
MP_API(DISP_R, DISP_V)

/* EOS keeps ticking under LAN: a login begun earlier finishes, its callbacks
 * run, and ONLINE is as it was when the player goes back to it */
void mpeos_tick(void)
{
    if (g_lan)
        lan_tick();
    eos_mpeos_tick();
}

/* ------------------------------------------------------------ basics */

#define PORT_FIRST   27580
#define PORT_COUNT   16
#define HDR          28
#define MAX_DGRAM    1500
#define BEACON_MS    1000
#define PEER_GONE_MS 9000          /* a stage loading holds the beacons */
#define ADV_GONE_MS  4000
#define SEND_MS      1000               /* a lobby's state, again */
#define MEMBER_GONE_MS 15000
#define OWNER_GONE_MS  15000
#define JOIN_MS      400
#define JOIN_GIVEUP_MS 6000
#define LOOK_MS      500
#define LOOK_GIVEUP_MS 8000
#define SEARCH_MS    700
#define MAX_PEERS    32
#define MAX_ADV      32
#define MAX_HOSTS    16
#define MAX_BOOK     64
#define MAX_BCAST    16
#define QUEUE_N      128

enum { K_BEACON = 1, K_QUERY, K_P2P,
       K_ADVERT = 10, K_JOIN, K_REFUSE, K_INFO, K_MEMBER, K_LEAVE, K_KICK, K_CLOSE,
       K_PROMOTE, K_INVITE };

static SOCKET   g_sock = INVALID_SOCKET;
static int      g_port;
static int      g_state = MPEOS_OFF;
static char     g_me[12];               /* this game's id, 8 hex digits */
static int      g_nobcast;              /* test aid: the typed addresses alone */
int mplan_add_host(const char *text);

static unsigned now_ms(void)
{
#ifdef _WIN32
    return (unsigned)GetTickCount();
#else
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (unsigned)(t.tv_sec * 1000u + t.tv_nsec / 1000000u);
#endif
}

static void copy_str(char *dst, int n, const char *s)
{
    snprintf(dst, (size_t)n, "%s", s ? s : "");
}

static const char *addr_text(const struct sockaddr_in *a, char *out, int n)
{
    unsigned ip = ntohl(a->sin_addr.s_addr);
    snprintf(out, (size_t)n, "%u.%u.%u.%u:%u", ip >> 24, (ip >> 16) & 255, (ip >> 8) & 255,
             ip & 255, (unsigned)ntohs(a->sin_port));
    return out;
}

/* "a.b.c.d" or "a.b.c.d:port" to an address; 0 when it is not one */
static int addr_parse(const char *s, uint32_t *ip, unsigned *port)
{
    unsigned v[4], p = 0;
    int k = 0;
    char tail = 0;

    while (*s == ' ')
        s++;
    if (sscanf(s, "%u.%u.%u.%u%n", &v[0], &v[1], &v[2], &v[3], &k) != 4)
        return 0;
    s += k;
    if (*s == ':' && sscanf(s + 1, "%u", &p) != 1)
        return 0;
    if (*s && *s != ':' && *s > ' ')   /* the line's end, CR LF */
        return 0;
    (void)tail;
    if (v[0] > 255 || v[1] > 255 || v[2] > 255 || v[3] > 255 || p > 65535)
        return 0;
    *ip = htonl(v[0] << 24 | v[1] << 16 | v[2] << 8 | v[3]);
    if (port)
        *port = p;
    return 1;
}

/* ------------------------------------------------------- key / value */

struct kv { unsigned char b[MAX_DGRAM]; int n; };

static void kv_put(struct kv *o, const char *k, const char *v)
{
    int lk = (int)strlen(k) + 1, lv = (int)strlen(v ? v : "") + 1;
    if (o->n + lk + lv > (int)sizeof o->b)
        return;
    memcpy(o->b + o->n, k, (size_t)lk);
    memcpy(o->b + o->n + lk, v ? v : "", (size_t)lv);
    o->n += lk + lv;
}

static void kv_puti(struct kv *o, const char *k, int v)
{
    char t[16];
    snprintf(t, sizeof t, "%d", v);
    kv_put(o, k, t);
}

/* the value of `k` in a payload, "" when missing */
static const char *kv_get(const unsigned char *p, int n, const char *k)
{
    int i = 0;

    while (i < n) {
        const char *key = (const char *)p + i, *val;
        int lk = (int)strnlen(key, (size_t)(n - i));
        if (i + lk >= n)
            break;
        val = key + lk + 1;
        i += lk + 1;
        {
            int lv = (int)strnlen(val, (size_t)(n - i));
            if (i + lv >= n)
                break;
            if (!strcmp(key, k))
                return val;
            i += lv + 1;
        }
    }
    return "";
}

#define KV(k) kv_get(pl, pn, k)

/* ------------------------------------------------------------ socket */

static uint32_t g_bcast[MAX_BCAST];     /* network order */
static uint32_t g_mine[MAX_BCAST];      /* this computer's own addresses */
static uint32_t g_mask[MAX_BCAST];      /* and their networks' masks */
static int      g_nbcast, g_nmine;
static unsigned g_bcast_at;

static void bcast_refresh(void)
{
    unsigned t = now_ms();

    if (g_bcast_at && t - g_bcast_at < 5000)
        return;
    g_bcast_at = t ? t : 1;
    g_nbcast = g_nmine = 0;
#ifdef _WIN32
    {
        INTERFACE_INFO l[32];
        DWORD got = 0;
        int i;
        if (g_sock == INVALID_SOCKET
            || WSAIoctl(g_sock, SIO_GET_INTERFACE_LIST, NULL, 0, l, sizeof l, &got, NULL, NULL) != 0)
            return;
        for (i = 0; i < (int)(got / sizeof l[0]) && g_nbcast < MAX_BCAST; i++) {
            uint32_t ad = l[i].iiAddress.AddressIn.sin_addr.s_addr;
            uint32_t m = l[i].iiNetmask.AddressIn.sin_addr.s_addr;
            if (!(l[i].iiFlags & IFF_UP) || (l[i].iiFlags & IFF_LOOPBACK)
                || l[i].iiAddress.AddressIn.sin_family != AF_INET || !m || !ad)
                continue;
            g_mask[g_nmine] = m;
            g_mine[g_nmine++] = ad;
            g_bcast[g_nbcast++] = ad | ~m;
        }
    }
#else
    {
        struct ifaddrs *all, *f;
        if (getifaddrs(&all) != 0)
            return;
        for (f = all; f && g_nbcast < MAX_BCAST; f = f->ifa_next) {
            uint32_t ad;
            if (!f->ifa_addr || f->ifa_addr->sa_family != AF_INET || !(f->ifa_flags & IFF_UP)
                || (f->ifa_flags & IFF_LOOPBACK) || !f->ifa_netmask)
                continue;
            ad = ((struct sockaddr_in *)f->ifa_addr)->sin_addr.s_addr;
            g_mask[g_nmine] = ((struct sockaddr_in *)f->ifa_netmask)->sin_addr.s_addr;
            g_mine[g_nmine++] = ad;
            g_bcast[g_nbcast++] = ad | ~((struct sockaddr_in *)f->ifa_netmask)->sin_addr.s_addr;
        }
        freeifaddrs(all);
    }
#endif
}

static int is_mine(uint32_t ip)
{
    int i;
    if ((ntohl(ip) >> 24) == 127)
        return 1;
    for (i = 0; i < g_nmine; i++)
        if (g_mine[i] == ip)
            return 1;
    return 0;
}

static void load_hosts(void);

static int sock_open(void)
{
    struct sockaddr_in a;
    int i, on = 1;

    if (g_sock != INVALID_SOCKET)
        return 1;
#ifdef _WIN32
    {
        static int up;
        WSADATA w;
        if (!up && WSAStartup(MAKEWORD(2, 2), &w) != 0)
            return 0;
        up = 1;
    }
#endif
    g_sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (g_sock == INVALID_SOCKET)
        return 0;
    setsockopt(g_sock, SOL_SOCKET, SO_BROADCAST, (const char *)&on, sizeof on);
#ifdef _WIN32
    {
        u_long nb = 1;
        ioctlsocket(g_sock, FIONBIO, &nb);
    }
#else
    fcntl(g_sock, F_SETFL, fcntl(g_sock, F_GETFL) | O_NONBLOCK);
#endif
    for (i = 0; i < PORT_COUNT; i++) {
        memset(&a, 0, sizeof a);
        a.sin_family = AF_INET;
        a.sin_addr.s_addr = htonl(INADDR_ANY);
        a.sin_port = htons((unsigned short)(PORT_FIRST + i));
        if (bind(g_sock, (struct sockaddr *)&a, sizeof a) == 0) {
            g_port = PORT_FIRST + i;
            g_bcast_at = 0;
            bcast_refresh();
            printf("lan: listening on UDP %d (%d network adapters)\n", g_port, g_nbcast);
            return 1;
        }
    }
    printf("lan: no free UDP port in %d-%d\n", PORT_FIRST, PORT_FIRST + PORT_COUNT - 1);
    closesocket(g_sock);
    g_sock = INVALID_SOCKET;
    return 0;
}

static void sock_close(void)
{
    if (g_sock != INVALID_SOCKET)
        closesocket(g_sock);
    g_sock = INVALID_SOCKET;
    g_port = 0;
}

static void send_in(const struct sockaddr_in *a, const void *p, int n)
{
    if (g_sock != INVALID_SOCKET)
        sendto(g_sock, (const char *)p, n, 0, (const struct sockaddr *)a, sizeof *a);
}

/* ------------------------------------------------- hosts and the book */

/* the addresses beyond the broadcasts: typed by the player (manual, all
 * sixteen ports, saved) or heard from (that port alone, while heard) */
static struct host { uint32_t ip; unsigned port; int manual; unsigned seen; } g_host[MAX_HOSTS];
static int g_nhost;

/* where each id was heard last */
static struct book { char id[12]; struct sockaddr_in in; unsigned seen; } g_book[MAX_BOOK];
static int g_nbook;

static void book_put(const char *id, const struct sockaddr_in *in)
{
    int i, old = 0;

    if (!id[0] || !strcmp(id, g_me))
        return;
    for (i = 0; i < g_nbook; i++)
        if (!strcmp(g_book[i].id, id))
            break;
    if (i == g_nbook) {
        if (g_nbook < MAX_BOOK)
            g_nbook++;
        else {
            for (i = 1; i < MAX_BOOK; i++)
                if (g_book[i].seen < g_book[old].seen)
                    old = i;
            i = old;
        }
        copy_str(g_book[i].id, sizeof g_book[i].id, id);
    }
    g_book[i].in = *in;
    g_book[i].seen = now_ms();
}

static const struct sockaddr_in *book_get(const char *id)
{
    int i;
    for (i = 0; i < g_nbook; i++)
        if (!strcmp(g_book[i].id, id))
            return &g_book[i].in;
    return NULL;
}

static void host_heard(const struct sockaddr_in *a)
{
    unsigned t = now_ms();
    int i;

    if (is_mine(a->sin_addr.s_addr))
        return;
    for (i = 0; i < g_nhost; i++)
        if (g_host[i].ip == a->sin_addr.s_addr) {
            g_host[i].seen = t;
            if (!g_host[i].manual)
                g_host[i].port = ntohs(a->sin_port);
            return;
        }
    /* only an address no broadcast of ours reaches is worth keeping */
    for (i = 0; i < g_nmine; i++)
        if ((a->sin_addr.s_addr & g_mask[i]) == (g_mine[i] & g_mask[i]))
            return;
    if (g_nhost == MAX_HOSTS)
        return;
    g_host[g_nhost].ip = a->sin_addr.s_addr;
    g_host[g_nhost].port = ntohs(a->sin_port);
    g_host[g_nhost].manual = 0;
    g_host[g_nhost].seen = t;
    g_nhost++;
}

static void hosts_tick(unsigned t)
{
    int i;
    for (i = 0; i < g_nhost; i++)
        if (!g_host[i].manual && t - g_host[i].seen > 30000) {
            memmove(&g_host[i], &g_host[i + 1], (size_t)(g_nhost - i - 1) * sizeof g_host[0]);
            g_nhost--;
            i--;
        }
}

#define HOSTS_FILE "lan_hosts.txt"

static void save_hosts(void)
{
    FILE *f = fopen(HOSTS_FILE, "w");
    int i;

    if (!f)
        return;
    fputs("# LAN: the addresses typed in the LAN screen, one a line (port: mp_lan.c)\n", f);
    for (i = 0; i < g_nhost; i++)
        if (g_host[i].manual) {
            unsigned ip = ntohl(g_host[i].ip);
            fprintf(f, "%u.%u.%u.%u\n", ip >> 24, (ip >> 16) & 255, (ip >> 8) & 255, ip & 255);
        }
    fclose(f);
}

static void load_hosts(void)
{
    static int done;
    FILE *f;
    char line[64];

    if (done)
        return;
    done = 1;
    f = fopen(HOSTS_FILE, "r");
    if (!f)
        return;
    while (fgets(line, sizeof line, f) && g_nhost < MAX_HOSTS) {
        uint32_t ip;
        if (line[0] == '#' || !addr_parse(line, &ip, NULL))
            continue;
        g_host[g_nhost].ip = ip;
        g_host[g_nhost].port = 0;
        g_host[g_nhost].manual = 1;
        g_host[g_nhost].seen = now_ms();
        g_nhost++;
    }
    fclose(f);
}

/* ------------------------------------------------------------ sending */

static void hdr(unsigned char *b, int kind, const char *to)
{
    memset(b, 0, HDR);
    b[0] = 'U'; b[1] = '3'; b[2] = 'L'; b[3] = (unsigned char)kind;
    memcpy(b + 4, g_me, strlen(g_me));
    if (to && to[0])
        memcpy(b + 16, to, strlen(to) < 11 ? strlen(to) : 11);
}

/* To every game: this computer's, each network's broadcast, each host. */
static void send_everywhere(int kind, const void *p, int n)
{
    unsigned char b[MAX_DGRAM + HDR];
    struct sockaddr_in a;
    int i, k;

    if (g_sock == INVALID_SOCKET || n > MAX_DGRAM)
        return;
    hdr(b, kind, NULL);
    memcpy(b + HDR, p, (size_t)n);
    n += HDR;
    bcast_refresh();
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    for (i = 0; i < PORT_COUNT; i++) {
        a.sin_port = htons((unsigned short)(PORT_FIRST + i));
        if (PORT_FIRST + i != g_port && !g_nobcast) { /* this computer's other games */
            a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
            send_in(&a, b, n);
        }
        /* another computer's game may have the same port as this one */
        a.sin_addr.s_addr = htonl(INADDR_BROADCAST);
        if (!g_nobcast)
            send_in(&a, b, n);
        for (k = 0; k < g_nbcast && !g_nobcast; k++) {
            a.sin_addr.s_addr = g_bcast[k];
            send_in(&a, b, n);
        }
        for (k = 0; k < g_nhost; k++)
            if (!g_host[k].port || g_host[k].port == (unsigned)(PORT_FIRST + i)) {
                a.sin_addr.s_addr = g_host[k].ip;
                send_in(&a, b, n);
            }
    }
}

/* To one game by its id: where it was heard, or to everyone addressed to it. */
static void send_id(const char *id, int kind, const void *p, int n)
{
    unsigned char b[MAX_DGRAM + HDR];
    const struct sockaddr_in *a = book_get(id);

    if (g_sock == INVALID_SOCKET || n > MAX_DGRAM || !id || !id[0])
        return;
    if (!a) {
        /* not heard yet: to everyone, the receiver named (send_everywhere
         * leaves it empty, so it is put in afterwards) */
        unsigned char c[MAX_DGRAM + HDR];
        struct sockaddr_in s;
        int i, k;
        hdr(c, kind, id);
        memcpy(c + HDR, p, (size_t)n);
        bcast_refresh();
        memset(&s, 0, sizeof s);
        s.sin_family = AF_INET;
        for (i = 0; i < PORT_COUNT; i++) {
            s.sin_port = htons((unsigned short)(PORT_FIRST + i));
            if (PORT_FIRST + i != g_port && !g_nobcast) {
                s.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
                send_in(&s, c, n + HDR);
            }
            s.sin_addr.s_addr = htonl(INADDR_BROADCAST);
            if (!g_nobcast)
                send_in(&s, c, n + HDR);
            for (k = 0; k < g_nbcast && !g_nobcast; k++) {
                s.sin_addr.s_addr = g_bcast[k];
                send_in(&s, c, n + HDR);
            }
            for (k = 0; k < g_nhost; k++)
                if (!g_host[k].port || g_host[k].port == (unsigned)(PORT_FIRST + i)) {
                    s.sin_addr.s_addr = g_host[k].ip;
                    send_in(&s, c, n + HDR);
                }
        }
        return;
    }
    hdr(b, kind, id);
    memcpy(b + HDR, p, (size_t)n);
    send_in(a, b, n + HDR);
}

static void send_kv_id(const char *id, int kind, const struct kv *o) { send_id(id, kind, o->b, o->n); }

/* ------------------------------------------------------------ players */

static struct peer {
    char id[12], code[16], name[64], look[48], lobby[40];
    struct sockaddr_in in;
    unsigned seen;
} g_peer[MAX_PEERS];
static int g_npeer;

static void my_look(char *look, int n)
{
    const struct profile *me = prof_get();
    char ang[8];

    look[0] = 0;
    if (!me)
        return;
    if (me->angle >= 0)
        snprintf(ang, sizeof ang, "%d", me->angle);
    else
        snprintf(ang, sizeof ang, "-");
    /* FrontEnd.c PortLobbyMe's form */
    snprintf(look, (size_t)n, "%d|%06x|%c|%06x|%s|%d|%d", me->icon, me->color & 0xffffffu,
             me->dark == 1 ? 'D' : me->dark == 2 ? 'C' : 'L', me->color2 & 0xffffffu, ang, me->alt,
             prof_rec()->bg);
}

/* ------------------------------------------------------------ lobbies
 *
 * The same state mp_eos.c keeps, with the same names, so the two read
 * alike. */
static int      L_state = MPLOBBY_NONE, L_event;
static unsigned L_serial;
static char     L_id[40];
static struct mplobby_info   L_info;
static struct mplobby_member L_mem[MPLOBBY_MAX_MEMBERS];
static char     L_addr[MPLOBBY_MAX_MEMBERS][24];   /* where the owner sees each */
static unsigned L_heard[MPLOBBY_MAX_MEMBERS];      /* the owner: each member last heard */
static int      L_nmem;
static unsigned L_owner_heard, L_sent, L_join_at, L_join_last, L_lobby_n;
static int      L_dirty;                /* the owner: send the lobby now; a member: its own */

static char L_me_code[16], L_me_name[64], L_me_look[48];
static int  L_me_ready;
static char L_w_name[48], L_w_rules[64], L_w_key[MPLOBBY_KEY_MAX + 4], L_w_go[96];
static char L_w_room[48], L_w_q[520];
static char L_info_q[520];
static char L_me_want[72], L_me_res[32];
static char L_me_kh[40], L_me_rv[64], L_me_msg[200];
static int  L_me_wins, L_me_vote = -1;
static int  L_want_n;
static char L_my_go[24];
static char L_next_key[MPLOBBY_KEY_MAX + 4];
static int  L_w_priv, L_w_max, L_go_n;
static char L_w_qm[16], L_next_qm[16];
static char L_kicked[8][12];
static int  L_nkicked;

static char L_go_seen[96];
static int  L_go_primed;
static int  L_call;
static char L_call_code[16], L_call_who[40];

static int  L_search;                   /* 1 asking, until L_search_at */
static unsigned L_search_at;
static char L_s_rules[64], L_s_key[MPLOBBY_KEY_MAX + 4], L_s_qm[16];
static int  L_s_kind;                   /* 0 public, 1 by key, 2 quick */
static struct mplobby_info L_res[MPLOBBY_MAX_RESULTS];
static int  L_nres;

/* the lobbies heard of */
static struct adv { struct mplobby_info in; unsigned seen; } g_adv[MAX_ADV];
static int g_nadv;

static void make_key(char *out)
{
    static const char abc[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    static unsigned seed;
    int i;

    if (!seed)
        for (i = 0; g_me[i]; i++)
            seed = seed * 31u + (unsigned char)g_me[i];
    seed ^= now_ms();
    for (i = 0; i < 6; i++) {
        seed = seed * 1103515245u + 12345u;
        out[i] = abc[(seed >> 16) % (sizeof abc - 1)];
    }
    out[6] = 0;
}

static void lobby_reset(int ev)
{
    if (L_state != MPLOBBY_NONE || ev != MPLOBBY_EV_NONE)
        L_event = ev;
    L_state = MPLOBBY_NONE;
    L_id[0] = 0;
    L_nmem = 0;
    L_dirty = 0;
    L_go_seen[0] = 0;
    L_go_primed = 0;
    L_call = 0;
    L_info_q[0] = 0;
    L_me_want[0] = L_me_res[0] = 0;
    L_me_kh[0] = L_me_rv[0] = 0;
    L_me_wins = 0;
    L_me_vote = -1;
    L_my_go[0] = 0;
    L_nkicked = 0;
    memset(&L_info, 0, sizeof L_info);
    L_serial++;
}

static int am_owner(void)
{
    return L_state == MPLOBBY_IN && !strcmp(L_info.owner, g_me);
}

static int mem_find(const char *who)
{
    int i;
    for (i = 0; i < L_nmem; i++)
        if (!strcmp(L_mem[i].who, who))
            return i;
    return -1;
}

/* this game's own attributes into its member entry */
static void me_into(struct mplobby_member *m)
{
    copy_str(m->who, sizeof m->who, g_me);
    copy_str(m->code, sizeof m->code, L_me_code);
    copy_str(m->name, sizeof m->name, L_me_name);
    copy_str(m->look, sizeof m->look, L_me_look);
    copy_str(m->want, sizeof m->want, L_me_want);
    copy_str(m->res, sizeof m->res, L_me_res);
    copy_str(m->kh, sizeof m->kh, L_me_kh);
    copy_str(m->rv, sizeof m->rv, L_me_rv);
    copy_str(m->msg, sizeof m->msg, L_me_msg);
    m->wins = L_me_wins;
    m->vote = L_me_vote;
    m->ready = L_me_ready;
}

static void mem_put(struct kv *o, const struct mplobby_member *m)
{
    kv_put(o, "code", m->code);
    kv_put(o, "name", m->name);
    kv_put(o, "look", m->look);
    kv_puti(o, "ready", m->ready);
    kv_put(o, "want", m->want);
    kv_put(o, "res", m->res);
    kv_puti(o, "wins", m->wins);
    kv_puti(o, "vote", m->vote);
    kv_put(o, "kh", m->kh);
    kv_put(o, "rv", m->rv);
    kv_put(o, "msg", m->msg);
}

static void mem_get(const unsigned char *pl, int pn, struct mplobby_member *m)
{
    copy_str(m->code, sizeof m->code, KV("code"));
    copy_str(m->name, sizeof m->name, KV("name"));
    copy_str(m->look, sizeof m->look, KV("look"));
    m->ready = KV("ready")[0] == '1';
    copy_str(m->want, sizeof m->want, KV("want"));
    copy_str(m->res, sizeof m->res, KV("res"));
    m->wins = atoi(KV("wins"));
    m->vote = KV("vote")[0] ? atoi(KV("vote")) : -1;
    copy_str(m->kh, sizeof m->kh, KV("kh"));
    copy_str(m->rv, sizeof m->rv, KV("rv"));
    copy_str(m->msg, sizeof m->msg, KV("msg"));
}

/* the owner: its wishes into the lobby it holds */
static void compose(void)
{
    int i = mem_find(g_me);

    copy_str(L_info.id, sizeof L_info.id, L_id);
    copy_str(L_info.owner, sizeof L_info.owner, g_me);
    copy_str(L_info.name, sizeof L_info.name, L_w_name);
    copy_str(L_info.host, sizeof L_info.host, L_me_name);
    copy_str(L_info.rules, sizeof L_info.rules, L_w_rules);
    copy_str(L_info.key, sizeof L_info.key, L_w_key);
    copy_str(L_info.room, sizeof L_info.room, L_w_room);
    copy_str(L_info.go, sizeof L_info.go, L_w_go);
    copy_str(L_info.qm, sizeof L_info.qm, L_w_qm);
    copy_str(L_info.hlook, sizeof L_info.hlook, L_me_look);
    L_info.priv = L_w_priv;
    L_info.quick = L_info.qm[0] == 'n';
    L_info.koth = !strcmp(L_info.qm, "koth");
    L_info.max_members = L_w_max;
    copy_str(L_info_q, sizeof L_info_q, L_w_q);
    if (i < 0 && L_nmem < MPLOBBY_MAX_MEMBERS) {
        /* the owner first, as it made the lobby */
        memmove(&L_mem[1], &L_mem[0], (size_t)L_nmem * sizeof L_mem[0]);
        memmove(&L_addr[1], &L_addr[0], (size_t)L_nmem * sizeof L_addr[0]);
        memmove(&L_heard[1], &L_heard[0], (size_t)L_nmem * sizeof L_heard[0]);
        L_nmem++;
        i = 0;
        memset(&L_mem[0], 0, sizeof L_mem[0]);
        L_addr[0][0] = 0;
    }
    if (i >= 0)
        me_into(&L_mem[i]);
    for (i = 0; i < L_nmem; i++)
        L_mem[i].owner = !strcmp(L_mem[i].who, g_me);
    L_info.members = L_nmem;
}

/* after any change: the "go" call taken once, as mp_eos.c lobby_refresh */
static void go_check(void)
{
    const char *go = L_info.go;
    int i;

    if (!L_go_primed) {
        L_go_primed = 1;
        copy_str(L_go_seen, sizeof L_go_seen, go);
    } else if (go[0] && strcmp(go, L_go_seen) != 0) {
        char gn[24], ga[40], gb[40];
        copy_str(L_go_seen, sizeof L_go_seen, go);
        if (mplobby_go_parts(go, gn, sizeof gn, ga, sizeof ga, gb, sizeof gb)
            && (!strcmp(ga, g_me) || !strcmp(gb, g_me)) && strcmp(ga, gb) != 0) {
            copy_str(L_my_go, sizeof L_my_go, gn);
            L_me_res[0] = 0;
            if (!strcmp(gb, g_me)) {
                for (i = 0; i < L_nmem; i++)
                    if (!strcmp(L_mem[i].who, ga)) {
                        copy_str(L_call_code, sizeof L_call_code, L_mem[i].code);
                        copy_str(L_call_who, sizeof L_call_who, L_mem[i].who);
                        L_call = 1;
                        printf("lan: lobby: called to fight %s (call %s)\n", L_mem[i].name, gn);
                    }
            } else
                printf("lan: lobby: called to fight, hosting (call %s)\n", gn);
        }
    }
}

static void owner_changed(void)
{
    compose();
    go_check();
    L_dirty = 1;
    L_serial++;
}

/* the owner: the lobby to every member */
static void owner_send(void)
{
    struct kv o;
    int i, j;
    char key[8];

    memset(&o, 0, sizeof o);
    o.n = 0;
    kv_put(&o, "lobby", L_id);
    kv_put(&o, "owner", g_me);
    kv_put(&o, "name", L_info.name);
    kv_put(&o, "host", L_info.host);
    kv_put(&o, "rules", L_info.rules);
    kv_put(&o, "key", L_info.key);
    kv_put(&o, "room", L_info.room);
    kv_put(&o, "go", L_info.go);
    kv_put(&o, "qm", L_info.qm);
    kv_put(&o, "hl", L_info.hlook);
    kv_puti(&o, "priv", L_info.priv);
    kv_puti(&o, "max", L_info.max_members);
    kv_put(&o, "q", L_info_q);
    kv_puti(&o, "n", L_nmem);
    for (i = 0; i < L_nmem; i++) {
        snprintf(key, sizeof key, "m%d", i);
        kv_put(&o, key, L_mem[i].who);
        snprintf(key, sizeof key, "a%d", i);
        kv_put(&o, key, L_addr[i]);
    }
    for (j = 0; j < L_nmem; j++) {
        if (!strcmp(L_mem[j].who, g_me))
            continue;
        send_kv_id(L_mem[j].who, K_INFO, &o);
        for (i = 0; i < L_nmem; i++) {
            struct kv m;
            memset(&m, 0, sizeof m);
            kv_put(&m, "lobby", L_id);
            kv_put(&m, "who", L_mem[i].who);
            mem_put(&m, &L_mem[i]);
            send_kv_id(L_mem[j].who, K_MEMBER, &m);
        }
    }
}

/* the owner: the lobby to everyone looking */
static void owner_advert(void)
{
    struct kv o;

    memset(&o, 0, sizeof o);
    kv_put(&o, "ver", MPLOBBY_PROTO);
    kv_put(&o, "lobby", L_id);
    kv_put(&o, "name", L_info.name);
    kv_put(&o, "host", L_info.host);
    kv_put(&o, "rules", L_info.rules);
    kv_put(&o, "key", L_info.key);
    kv_put(&o, "room", L_info.room);
    kv_put(&o, "qm", L_info.qm);
    kv_put(&o, "hl", L_info.hlook);
    kv_puti(&o, "priv", L_info.priv);
    kv_puti(&o, "n", L_nmem);
    kv_puti(&o, "max", L_info.max_members);
    send_everywhere(K_ADVERT, o.b, o.n);
}

/* a member: its own attributes to the owner */
static void member_send(void)
{
    struct kv o;
    struct mplobby_member m;

    memset(&o, 0, sizeof o);
    memset(&m, 0, sizeof m);
    me_into(&m);
    kv_put(&o, "lobby", L_id);
    mem_put(&o, &m);
    if (L_state == MPLOBBY_JOINING)
        send_everywhere(K_JOIN, o.b, o.n);  /* only the lobby's owner answers */
    else if (L_info.owner[0])
        send_kv_id(L_info.owner, K_MEMBER, &o);
}

static void send_lobby_only(const char *to, int kind)
{
    struct kv o;
    int k;
    memset(&o, 0, sizeof o);
    kv_put(&o, "lobby", L_id);
    for (k = 0; k < 3; k++)             /* unreliable: three times */
        send_kv_id(to, kind, &o);
}

/* the owner: `who` takes the lobby; `leaving` the owner goes as well */
static void hand_over(const char *who, int leaving)
{
    struct kv o;
    int k;

    memset(&o, 0, sizeof o);
    kv_put(&o, "lobby", L_id);
    kv_puti(&o, "leave", leaving);
    for (k = 0; k < 3; k++)
        send_kv_id(who, K_PROMOTE, &o);
    printf("lan: lobby: handed to %s\n", who);
}

static void drop_member(int i)
{
    memmove(&L_mem[i], &L_mem[i + 1], (size_t)(L_nmem - i - 1) * sizeof L_mem[0]);
    memmove(&L_addr[i], &L_addr[i + 1], (size_t)(L_nmem - i - 1) * sizeof L_addr[0]);
    memmove(&L_heard[i], &L_heard[i + 1], (size_t)(L_nmem - i - 1) * sizeof L_heard[0]);
    L_nmem--;
}

/* ---- what came in */

static void got_join(const char *from, const struct sockaddr_in *in, const unsigned char *pl, int pn)
{
    int i, k;
    char t[24];

    if (!am_owner() || strcmp(KV("lobby"), L_id))
        return;
    for (k = 0; k < L_nkicked; k++)
        if (!strcmp(L_kicked[k], from)) {
            struct kv o;
            memset(&o, 0, sizeof o);
            kv_put(&o, "lobby", L_id);
            kv_put(&o, "why", "kicked");
            send_kv_id(from, K_REFUSE, &o);
            return;
        }
    i = mem_find(from);
    if (i < 0) {
        if (L_nmem >= L_w_max) {
            struct kv o;
            memset(&o, 0, sizeof o);
            kv_put(&o, "lobby", L_id);
            kv_put(&o, "why", "full");
            send_kv_id(from, K_REFUSE, &o);
            return;
        }
        i = L_nmem++;
        memset(&L_mem[i], 0, sizeof L_mem[i]);
        copy_str(L_mem[i].who, sizeof L_mem[i].who, from);
        printf("lan: lobby: %s came in (%s)\n", KV("name"), addr_text(in, t, sizeof t));
    }
    mem_get(pl, pn, &L_mem[i]);
    copy_str(L_addr[i], sizeof L_addr[i], addr_text(in, t, sizeof t));
    L_heard[i] = now_ms();
    owner_changed();
}

static void got_member(const char *from, const struct sockaddr_in *in, const unsigned char *pl, int pn)
{
    if (L_state != MPLOBBY_IN || strcmp(KV("lobby"), L_id))
        return;
    if (am_owner()) {
        int i = mem_find(from);
        struct mplobby_member m;
        char t[24];
        if (i < 0) {                    /* dropped while away: in again */
            got_join(from, in, pl, pn);
            return;
        }
        L_heard[i] = now_ms();
        m = L_mem[i];
        mem_get(pl, pn, &m);
        copy_str(L_addr[i], sizeof L_addr[i], addr_text(in, t, sizeof t));
        if (memcmp(&m, &L_mem[i], sizeof m)) {
            L_mem[i] = m;
            owner_changed();
        }
    } else if (!strcmp(from, L_info.owner)) {
        int i = mem_find(KV("who"));
        if (i >= 0) {
            struct mplobby_member m = L_mem[i];
            mem_get(pl, pn, &m);
            if (memcmp(&m, &L_mem[i], sizeof m)) {
                L_mem[i] = m;
                go_check();
                L_serial++;
            }
        }
    }
}

static void got_info(const char *from, const unsigned char *pl, int pn)
{
    struct mplobby_info in;
    struct mplobby_member old[MPLOBBY_MAX_MEMBERS];
    int n, i, j, nold = L_nmem, found_me = 0;
    char key[8];

    if (strcmp(KV("lobby"), L_id) || strcmp(KV("owner"), from) || !strcmp(from, g_me))
        return;
    if (L_state != MPLOBBY_IN && L_state != MPLOBBY_JOINING)
        return;
    if (L_state == MPLOBBY_IN && am_owner())
        return;                         /* two owners: a hand-over crossing; ours stands */
    memcpy(old, L_mem, sizeof old);
    memset(&in, 0, sizeof in);
    copy_str(in.id, sizeof in.id, L_id);
    copy_str(in.owner, sizeof in.owner, from);
    copy_str(in.name, sizeof in.name, KV("name"));
    copy_str(in.host, sizeof in.host, KV("host"));
    copy_str(in.rules, sizeof in.rules, KV("rules"));
    copy_str(in.key, sizeof in.key, KV("key"));
    copy_str(in.room, sizeof in.room, KV("room"));
    copy_str(in.go, sizeof in.go, KV("go"));
    copy_str(in.qm, sizeof in.qm, KV("qm"));
    copy_str(in.hlook, sizeof in.hlook, KV("hl"));
    in.priv = KV("priv")[0] == '1';
    in.quick = in.qm[0] == 'n';
    in.koth = !strcmp(in.qm, "koth");
    in.max_members = atoi(KV("max"));
    n = atoi(KV("n"));
    if (n < 0)
        n = 0;
    if (n > MPLOBBY_MAX_MEMBERS)
        n = MPLOBBY_MAX_MEMBERS;
    in.members = n;
    for (i = 0; i < n; i++) {
        char who[40];
        snprintf(key, sizeof key, "m%d", i);
        copy_str(who, sizeof who, KV(key));
        for (j = 0; j < nold; j++)      /* what was known of them stays */
            if (!strcmp(old[j].who, who))
                break;
        if (j < nold)
            L_mem[i] = old[j];
        else {
            memset(&L_mem[i], 0, sizeof L_mem[i]);
            copy_str(L_mem[i].who, sizeof L_mem[i].who, who);
            L_mem[i].vote = -1;
        }
        L_mem[i].owner = !strcmp(who, from);
        snprintf(key, sizeof key, "a%d", i);
        copy_str(L_addr[i], sizeof L_addr[i], KV(key));
        if (!strcmp(who, g_me))
            found_me = 1;
        else if (L_addr[i][0] && !book_get(who)) {
            /* where the owner hears them: for a fight call or a spectator */
            uint32_t ip;
            unsigned port;
            if (addr_parse(L_addr[i], &ip, &port) && port) {
                struct sockaddr_in a;
                memset(&a, 0, sizeof a);
                a.sin_family = AF_INET;
                a.sin_addr.s_addr = ip;
                a.sin_port = htons((unsigned short)port);
                book_put(who, &a);
            }
        }
    }
    L_nmem = n;
    if (!found_me) {
        if (L_state == MPLOBBY_IN)
            member_send();              /* the owner lost us: in again */
        L_nmem = nold;
        memcpy(L_mem, old, sizeof old);
        return;
    }
    L_info = in;
    copy_str(L_info_q, sizeof L_info_q, KV("q"));
    L_owner_heard = now_ms();
    if (L_state == MPLOBBY_JOINING) {
        L_state = MPLOBBY_IN;
        L_event = MPLOBBY_EV_NONE;
        printf("lan: lobby joined (%s)\n", in.name);
    }
    go_check();
    L_serial++;
}

static void got_promote(const char *from, const unsigned char *pl, int pn)
{
    int i;

    if (L_state != MPLOBBY_IN || am_owner() || strcmp(KV("lobby"), L_id)
        || strcmp(from, L_info.owner))
        return;
    if (KV("leave")[0] == '1' && (i = mem_find(from)) >= 0)
        drop_member(i);
    /* as mp_eos.c on EOS_LMS_PROMOTED: the lobby's fields as they are */
    copy_str(L_w_name, sizeof L_w_name, L_info.name);
    copy_str(L_w_rules, sizeof L_w_rules, L_info.rules);
    copy_str(L_w_key, sizeof L_w_key, L_info.key);
    copy_str(L_w_room, sizeof L_w_room, L_info.room);
    copy_str(L_w_q, sizeof L_w_q, L_info_q);
    copy_str(L_w_go, sizeof L_w_go, "");
    L_w_priv = L_info.priv;
    copy_str(L_w_qm, sizeof L_w_qm, L_info.qm);
    L_w_max = L_info.max_members > 1 ? L_info.max_members : 2;
    if (!L_w_key[0])
        make_key(L_w_key);
    for (i = 0; i < L_nmem; i++)
        L_heard[i] = now_ms();
    copy_str(L_info.owner, sizeof L_info.owner, g_me);
    printf("lan: lobby: this game owns it now\n");
    owner_changed();
}

static void invite_store(const char *lobby, const char *from, const char *name);

static void on_dgram(const unsigned char *b, int n, const struct sockaddr_in *in)
{
    char from[12], to[12];
    const unsigned char *pl = b + HDR;
    int pn = n - HDR;

    if (n < HDR || b[0] != 'U' || b[1] != '3' || b[2] != 'L')
        return;
    memcpy(from, b + 4, 11);
    from[11] = 0;
    memcpy(to, b + 16, 11);
    to[11] = 0;
    if (!from[0] || !strcmp(from, g_me) || (to[0] && strcmp(to, g_me)))
        return;
    book_put(from, in);
    host_heard(in);
    switch (b[3]) {
    case K_BEACON: {
        int i;
        if (strcmp(KV("ver"), MPLOBBY_PROTO))
            return;
        for (i = 0; i < g_npeer; i++)
            if (!strcmp(g_peer[i].id, from))
                break;
        if (i == g_npeer) {
            char t[24];
            if (g_npeer == MAX_PEERS)
                return;
            g_npeer++;
            printf("lan: %s (%s) is on the network at %s\n", KV("name"), KV("code"),
                   addr_text(in, t, sizeof t));
        }
        copy_str(g_peer[i].id, sizeof g_peer[i].id, from);
        copy_str(g_peer[i].code, sizeof g_peer[i].code, KV("code"));
        copy_str(g_peer[i].name, sizeof g_peer[i].name, KV("name"));
        copy_str(g_peer[i].look, sizeof g_peer[i].look, KV("look"));
        copy_str(g_peer[i].lobby, sizeof g_peer[i].lobby, KV("lobby"));
        g_peer[i].in = *in;
        g_peer[i].seen = now_ms();
        if (KV("ask")[0] == '1') {      /* a game that just came: told back at once */
            extern void lan_beacon_to(const char *id);
            lan_beacon_to(from);
        }
        break;
    }
    case K_QUERY:
        {
            extern void lan_beacon_to(const char *id);
            lan_beacon_to(from);
        }
        if (am_owner())
            owner_advert();
        break;
    case K_P2P:
        {
            extern void lan_queue(const char *from, const unsigned char *p, int n);
            lan_queue(from, pl, pn);
        }
        break;
    case K_ADVERT: {
        int i;
        struct mplobby_info r;
        if (strcmp(KV("ver"), MPLOBBY_PROTO) || !KV("lobby")[0])
            return;
        memset(&r, 0, sizeof r);
        copy_str(r.id, sizeof r.id, KV("lobby"));
        copy_str(r.owner, sizeof r.owner, from);
        copy_str(r.name, sizeof r.name, KV("name"));
        copy_str(r.host, sizeof r.host, KV("host"));
        copy_str(r.rules, sizeof r.rules, KV("rules"));
        copy_str(r.key, sizeof r.key, KV("key"));
        copy_str(r.room, sizeof r.room, KV("room"));
        copy_str(r.qm, sizeof r.qm, KV("qm"));
        copy_str(r.hlook, sizeof r.hlook, KV("hl"));
        r.priv = KV("priv")[0] == '1';
        r.quick = r.qm[0] == 'n';
        r.koth = !strcmp(r.qm, "koth");
        r.members = atoi(KV("n"));
        r.max_members = atoi(KV("max"));
        for (i = 0; i < g_nadv; i++)
            if (!strcmp(g_adv[i].in.id, r.id))
                break;
        if (i == g_nadv) {
            if (g_nadv == MAX_ADV)
                return;
            g_nadv++;
        }
        g_adv[i].in = r;
        g_adv[i].seen = now_ms();
        break;
    }
    case K_JOIN:
        got_join(from, in, pl, pn);
        break;
    case K_REFUSE:
        if (L_state == MPLOBBY_JOINING && !strcmp(KV("lobby"), L_id)) {
            printf("lan: lobby: refused (%s)\n", KV("why"));
            lobby_reset(!strcmp(KV("why"), "full") ? MPLOBBY_EV_FULL
                        : !strcmp(KV("why"), "kicked") ? MPLOBBY_EV_KICKED : MPLOBBY_EV_FAILED);
        }
        break;
    case K_INFO:
        got_info(from, pl, pn);
        break;
    case K_MEMBER:
        got_member(from, in, pl, pn);
        break;
    case K_LEAVE:
        if (am_owner() && !strcmp(KV("lobby"), L_id)) {
            int i = mem_find(from);
            if (i >= 0) {
                printf("lan: lobby: %s left\n", L_mem[i].name);
                drop_member(i);
                owner_changed();
            }
        }
        break;
    case K_KICK:
        if (L_state == MPLOBBY_IN && !am_owner() && !strcmp(KV("lobby"), L_id)
            && !strcmp(from, L_info.owner)) {
            printf("lan: lobby: kicked out\n");
            lobby_reset(MPLOBBY_EV_KICKED);
        }
        break;
    case K_CLOSE:
        if ((L_state == MPLOBBY_IN || L_state == MPLOBBY_JOINING) && !am_owner()
            && !strcmp(KV("lobby"), L_id) && (!L_info.owner[0] || !strcmp(from, L_info.owner))) {
            printf("lan: lobby: closed\n");
            lobby_reset(MPLOBBY_EV_CLOSED);
        }
        break;
    case K_PROMOTE:
        got_promote(from, pl, pn);
        break;
    case K_INVITE:
        invite_store(KV("lobby"), KV("from"), KV("name"));
        break;
    }
}

/* ---- the P2P queue: mp_net.c's datagrams, for mpeos_recv */

static struct qd { char from[12]; int n; unsigned char b[MAX_DGRAM]; } *g_q;
static int g_qhead, g_qn;

void lan_queue(const char *from, const unsigned char *p, int n)
{
    struct qd *d;

    if (n <= 0 || n > MAX_DGRAM)
        return;
    if (!g_q && !(g_q = (struct qd *)calloc(QUEUE_N, sizeof *g_q)))
        return;
    if (g_qn == QUEUE_N) {              /* full: the oldest goes */
        g_qhead = (g_qhead + 1) % QUEUE_N;
        g_qn--;
    }
    d = &g_q[(g_qhead + g_qn) % QUEUE_N];
    copy_str(d->from, sizeof d->from, from);
    d->n = n;
    memcpy(d->b, p, (size_t)n);
    g_qn++;
}

static void pump(void)
{
    unsigned char b[MAX_DGRAM + HDR + 16];
    struct sockaddr_in a;

    while (g_sock != INVALID_SOCKET) {
        socklen_t al = sizeof a;
        int n = (int)recvfrom(g_sock, (char *)b, sizeof b, 0, (struct sockaddr *)&a, &al);
        if (n <= 0)
            break;
        on_dgram(b, n, &a);
    }
}

/* ---- the beacon */

static unsigned g_beacon_at;
static int g_beacon_ask = 1;            /* the first ones ask the others to answer */

static void beacon_kv(struct kv *o)
{
    const struct profile *me = prof_get();
    char look[48];

    memset(o, 0, sizeof *o);
    my_look(look, sizeof look);
    kv_put(o, "ver", MPLOBBY_PROTO);
    kv_put(o, "code", me ? me->id : "");
    kv_put(o, "name", me ? me->name : "");
    kv_put(o, "look", look);
    kv_put(o, "lobby", L_state == MPLOBBY_IN ? L_id : "");
}

void lan_beacon_to(const char *id)
{
    struct kv o;
    beacon_kv(&o);
    send_kv_id(id, K_BEACON, &o);
}

static void beacon(void)
{
    struct kv o;
    beacon_kv(&o);
    if (g_beacon_ask > 0) {
        kv_put(&o, "ask", "1");
        g_beacon_ask--;
    }
    send_everywhere(K_BEACON, o.b, o.n);
}

/* ---- the lookup (FIND MATCH by a code, an invite) */

static char     g_look[16];
static int      g_look_result;          /* 0 asking, 1 found, -1 none */
static char     g_look_who[16];
static unsigned g_look_at, g_look_last;

static int same_code(const char *a, const char *b)
{
    for (;;) {
        while (*a && !((*a >= '0' && *a <= '9') || ((*a | 32) >= 'a' && (*a | 32) <= 'z')))
            a++;
        while (*b && !((*b >= '0' && *b <= '9') || ((*b | 32) >= 'a' && (*b | 32) <= 'z')))
            b++;
        if (!*a || !*b)
            return !*a && !*b;
        if ((*a | 0x20) != (*b | 0x20))
            return 0;
        a++;
        b++;
    }
}

static int look_peer(const char *code)
{
    int i;
    for (i = 0; i < g_npeer; i++)
        if (same_code(g_peer[i].code, code))
            return i;
    return -1;
}

/* ---- invites */

static char L_inv_code[16];
static int  L_inv_state;                /* 0 none, 1 looking, 2 sent, -1 failed */
#define L_MAX_INV 8
static struct mplobby_invite L_inv[L_MAX_INV];
static int L_ninv;

static void invite_send(const char *who)
{
    struct kv o;
    int k;

    memset(&o, 0, sizeof o);
    kv_put(&o, "lobby", L_id);
    kv_put(&o, "from", L_me_name);
    kv_put(&o, "name", L_info.name);
    for (k = 0; k < 3; k++)
        send_kv_id(who, K_INVITE, &o);
    L_inv_state = 2;
    printf("lan: lobby: invite sent to %s\n", L_inv_code);
    L_serial++;
}

static void invite_store(const char *lobby, const char *from, const char *name)
{
    int i;

    if (!lobby || !lobby[0] || !strcmp(lobby, L_id))
        return;
    for (i = 0; i < L_ninv; i++)
        if (!strcmp(L_inv[i].lobby, lobby))
            break;
    if (i < L_ninv && !strcmp(L_inv[i].from, from ? from : ""))
        return;                         /* a copy (it comes three times) */
    if (i == L_ninv) {
        if (L_ninv == L_MAX_INV) {
            memmove(L_inv, L_inv + 1, sizeof L_inv[0] * (L_MAX_INV - 1));
            L_ninv--;
        }
        i = L_ninv++;
    }
    copy_str(L_inv[i].id, sizeof L_inv[i].id, "");
    copy_str(L_inv[i].lobby, sizeof L_inv[i].lobby, lobby);
    copy_str(L_inv[i].from, sizeof L_inv[i].from, from);
    copy_str(L_inv[i].name, sizeof L_inv[i].name, name);
    L_inv[i].seen = 0;
    printf("lan: lobby: invited to %s by %s\n", name ? name : "", from ? from : "");
    L_serial++;
}

/* ------------------------------------------------------------ the tick */

static void lan_tick(void)
{
    unsigned t;
    int i;

    if (g_sock == INVALID_SOCKET)
        return;
    pump();
    t = now_ms();
    if (!g_beacon_at || t - g_beacon_at >= BEACON_MS) {
        g_beacon_at = t ? t : 1;
        beacon();
        bcast_refresh();
        if (am_owner())
            owner_advert();
    }
    for (i = 0; i < g_npeer; i++)
        if (t - g_peer[i].seen > PEER_GONE_MS) {
            printf("lan: %s left the network\n", g_peer[i].name);
            memmove(&g_peer[i], &g_peer[i + 1], (size_t)(g_npeer - i - 1) * sizeof g_peer[0]);
            g_npeer--;
            i--;
        }
    for (i = 0; i < g_nadv; i++)
        if (t - g_adv[i].seen > ADV_GONE_MS) {
            memmove(&g_adv[i], &g_adv[i + 1], (size_t)(g_nadv - i - 1) * sizeof g_adv[0]);
            g_nadv--;
            i--;
        }
    hosts_tick(t);

    /* FIND MATCH's lookup */
    if (g_look[0] && g_look_result == 0) {
        int p = look_peer(g_look);
        if (p >= 0) {
            copy_str(g_look_who, sizeof g_look_who, g_peer[p].id);
            g_look_result = 1;
        } else if (t - g_look_at > LOOK_GIVEUP_MS)
            g_look_result = -1;
        else if (t - g_look_last > LOOK_MS) {
            g_look_last = t;
            send_everywhere(K_QUERY, "", 0);
        }
    }

    /* an invite on its way */
    if (L_inv_state == 1) {
        if (L_state != MPLOBBY_IN)
            L_inv_state = -1;
        else if (g_look_result == 1 && same_code(g_look, L_inv_code))
            invite_send(g_look_who);
        else if (g_look_result == -1) {
            L_inv_state = -1;
            printf("lan: lobby: %s not found to invite\n", L_inv_code);
            L_serial++;
        }
    }

    /* the search: answered once the adverts have had time to come */
    if (L_search == 1 && (int)(t - L_search_at) >= 0) {
        L_search = 0;
        L_nres = 0;
        for (i = 0; i < g_nadv && L_nres < MPLOBBY_MAX_RESULTS; i++) {
            const struct mplobby_info *r = &g_adv[i].in;
            int free_place = r->members < r->max_members;
            if (!strcmp(r->id, L_id) || !strcmp(r->owner, g_me))
                continue;
            if (L_s_kind == 2) {
                if (strcmp(r->qm, L_s_qm) || !free_place)
                    continue;
            } else if (L_s_kind == 1) {
                if (strcmp(r->key, L_s_key))
                    continue;
            } else if (r->priv || !free_place)
                continue;
            if (L_s_rules[0] && strcmp(r->rules, L_s_rules))
                continue;
            L_res[L_nres++] = *r;
        }
        L_serial++;
    }

    /* the lobby */
    if (L_state == MPLOBBY_JOINING) {
        if (t - L_join_at > JOIN_GIVEUP_MS) {
            printf("lan: lobby: nobody answered the join\n");
            lobby_reset(MPLOBBY_EV_NOT_FOUND);
        } else if (t - L_join_last > JOIN_MS) {
            L_join_last = t;
            member_send();
        }
    } else if (L_state == MPLOBBY_IN && am_owner()) {
        for (i = 0; i < L_nmem; i++)
            if (strcmp(L_mem[i].who, g_me) && t - L_heard[i] > MEMBER_GONE_MS) {
                printf("lan: lobby: %s is gone (not heard)\n", L_mem[i].name);
                drop_member(i);
                i--;
                owner_changed();
            }
        if (L_dirty || t - L_sent > SEND_MS) {
            L_dirty = 0;
            L_sent = t;
            owner_send();
        }
    } else if (L_state == MPLOBBY_IN) {
        if (t - L_owner_heard > OWNER_GONE_MS) {
            printf("lan: lobby: the owner is gone\n");
            lobby_reset(MPLOBBY_EV_CLOSED);
        } else if (L_dirty || t - L_sent > SEND_MS) {
            L_dirty = 0;
            L_sent = t;
            member_send();
        }
    }
}

/* ---------------------------------------------------- the public layer */

static void make_me(void)
{
    if (!g_me[0]) {
        unsigned v = now_ms() ^ (unsigned)time(NULL) * 2654435761u ^ (unsigned)(uintptr_t)&v;
#ifdef _WIN32
        v ^= (unsigned)GetCurrentProcessId() * 40503u;
#else
        v ^= (unsigned)getpid() * 40503u;
#endif
        srand(v);
        v ^= (unsigned)rand() << 16 ^ (unsigned)rand();
        snprintf(g_me, sizeof g_me, "%08X", v);
    }
}

static int lan_mpeos_state(void) { return g_state; }

static void lan_mpeos_start(void)
{
    make_me();
    load_hosts();
    if (g_sock != INVALID_SOCKET)
        return;
    if (sock_open()) {
        /* test aids: UMK3_LAN_NOBCAST=1 sends nothing to the broadcasts or
         * to this computer's other ports, so only an address typed is
         * reached (a network that drops broadcasts); UMK3_LAN_ADD=<ip>
         * types one */
        g_nobcast = getenv("UMK3_LAN_NOBCAST") != NULL;
        if (getenv("UMK3_LAN_ADD"))
            mplan_add_host(getenv("UMK3_LAN_ADD"));
        g_state = MPEOS_READY;
        g_beacon_at = 0;
        g_beacon_ask = 2;
        printf("lan: ready, this game is %s\n", g_me);
    } else
        g_state = MPEOS_FAILED;
}

static void lan_mpeos_advertise(const char *code) { (void)code; }   /* the beacon says it */
static void lan_mpeos_unadvertise(void) {}

static void lan_mpeos_lookup(const char *code)
{
    copy_str(g_look, sizeof g_look, code);
    g_look_result = 0;
    g_look_at = now_ms();
    g_look_last = 0;
    {
        int p = look_peer(code);
        if (p >= 0) {
            copy_str(g_look_who, sizeof g_look_who, g_peer[p].id);
            g_look_result = 1;
        }
    }
}

static int lan_mpeos_lookup_result(char *who, int n)
{
    if (g_look_result == 1 && who && n > 0)
        snprintf(who, (size_t)n, "%s", g_look_who);
    return g_look_result;
}

static void lan_mpeos_send(const char *who, const void *p, int n)
{
    if (g_state == MPEOS_READY && who && who[0] && n > 0)
        send_id(who, K_P2P, p, n);
}

static int lan_mpeos_recv(char *who, int wn, void *buf, int max)
{
    struct qd *d;
    int n;

    if (g_state != MPEOS_READY)
        return 0;
    if (!g_qn)
        pump();
    if (!g_qn)
        return 0;
    d = &g_q[g_qhead];
    g_qhead = (g_qhead + 1) % QUEUE_N;
    g_qn--;
    if (d->n > max)
        return -1;
    copy_str(who, wn, d->from);
    memcpy(buf, d->b, (size_t)d->n);
    n = d->n;
    return n;
}

static int lan_mpeos_players(void) { return g_state == MPEOS_READY ? g_npeer + 1 : -1; }

static int  lan_mplobby_state(void) { return L_state; }
static int  lan_mplobby_event(void) { return L_event; }
static unsigned lan_mplobby_serial(void) { return L_serial; }

static int lan_mplobby_create(const char *name, const char *rules, int priv, int max_members)
{
    if (g_state != MPEOS_READY) {
        L_event = MPLOBBY_EV_OFFLINE;
        return 0;
    }
    if (L_state != MPLOBBY_NONE)
        return 0;
    if (max_members < 2)
        max_members = 2;
    if (max_members > MPLOBBY_MAX_MEMBERS)
        max_members = MPLOBBY_MAX_MEMBERS;
    lobby_reset(MPLOBBY_EV_NONE);
    copy_str(L_w_name, sizeof L_w_name, name);
    copy_str(L_w_rules, sizeof L_w_rules, rules);
    L_w_priv = priv != 0;
    copy_str(L_w_qm, sizeof L_w_qm, L_next_qm);
    L_next_qm[0] = 0;
    if (L_w_qm[0] == 'n')
        L_w_priv = 1;
    L_w_max = max_members;
    L_w_go[0] = 0;
    L_w_q[0] = 0;
    L_go_n = 0;
    if (L_next_key[0]) {
        copy_str(L_w_key, sizeof L_w_key, L_next_key);
        L_next_key[0] = 0;
    } else
        make_key(L_w_key);
    snprintf(L_id, sizeof L_id, "L%s-%u", g_me, ++L_lobby_n);
    L_state = MPLOBBY_IN;
    L_event = MPLOBBY_EV_NONE;
    L_nmem = 0;
    copy_str(L_info.owner, sizeof L_info.owner, g_me);
    owner_changed();
    owner_advert();
    printf("lan: lobby created (%s)\n", L_w_priv ? L_w_key : L_w_name);
    return 1;
}

static int lan_mplobby_join(const char *id)
{
    int i;

    if (g_state != MPEOS_READY) {
        L_event = MPLOBBY_EV_OFFLINE;
        return 0;
    }
    if (L_state != MPLOBBY_NONE || !id || !id[0])
        return 0;
    lobby_reset(MPLOBBY_EV_NONE);
    copy_str(L_id, sizeof L_id, id);
    for (i = 0; i < g_nadv; i++)        /* the owner, if the lobby was seen */
        if (!strcmp(g_adv[i].in.id, id))
            copy_str(L_info.owner, sizeof L_info.owner, g_adv[i].in.owner);
    L_state = MPLOBBY_JOINING;
    L_event = MPLOBBY_EV_NONE;
    L_join_at = now_ms();
    L_join_last = 0;
    L_serial++;
    return 1;
}

static void lan_mplobby_leave(void)
{
    if (L_state == MPLOBBY_JOINING) {
        lobby_reset(MPLOBBY_EV_LEFT);
        return;
    }
    if (L_state != MPLOBBY_IN)
        return;
    if (am_owner()) {
        int i;
        for (i = 0; i < L_nmem; i++)
            if (strcmp(L_mem[i].who, g_me)) {
                hand_over(L_mem[i].who, 1);
                break;
            }
    } else
        send_lobby_only(L_info.owner, K_LEAVE);
    printf("lan: lobby: left\n");
    lobby_reset(MPLOBBY_EV_LEFT);
}

static void search_start(int kind, const char *rules, const char *key, const char *qm)
{
    L_nres = 0;
    L_search = 1;
    L_s_kind = kind;
    copy_str(L_s_rules, sizeof L_s_rules, rules);
    L_s_key[0] = 0;
    if (key)
        mplobby_key_clean(key, L_s_key, sizeof L_s_key);
    copy_str(L_s_qm, sizeof L_s_qm, qm);
    L_search_at = now_ms() + SEARCH_MS;
    L_serial++;
    if (g_state == MPEOS_READY)
        send_everywhere(K_QUERY, "", 0);
    else
        L_search_at = now_ms();
}

static void lan_mplobby_search(const char *rules, const char *key)
{
    search_start(key && key[0] ? 1 : 0, rules, key, NULL);
}

static void lan_mplobby_set_quick(const char *tag)
{
    copy_str(L_next_qm, sizeof L_next_qm, tag ? tag : "");
}

static void lan_mplobby_search_quick(const char *rules, const char *tag)
{
    search_start(2, rules, NULL, tag && tag[0] ? tag : "1");
}

static int lan_mplobby_results(struct mplobby_info *out, int max)
{
    int i;
    if (L_search == 1)
        return -1;
    for (i = 0; i < L_nres && i < max; i++)
        out[i] = L_res[i];
    return i;
}

static const struct mplobby_info *lan_mplobby_info(void)
{
    return L_state == MPLOBBY_IN ? &L_info : NULL;
}

static int lan_mplobby_members(struct mplobby_member *out, int max)
{
    int i;
    if (L_state != MPLOBBY_IN)
        return 0;
    for (i = 0; i < L_nmem && i < max; i++)
        out[i] = L_mem[i];
    return i;
}

static int lan_mplobby_am_owner(void) { return am_owner(); }

/* a change of this game's own attributes: the owner applies it, a member
 * sends it */
static void me_changed(void)
{
    if (am_owner())
        owner_changed();
    else
        L_dirty = 1;
}

static void lan_mplobby_set_me(const char *code, const char *name, const char *look, int ready)
{
    if (strcmp(L_me_code, code ? code : "") || strcmp(L_me_name, name ? name : "")
        || strcmp(L_me_look, look ? look : "") || L_me_ready != (ready != 0)) {
        copy_str(L_me_code, sizeof L_me_code, code);
        copy_str(L_me_name, sizeof L_me_name, name);
        copy_str(L_me_look, sizeof L_me_look, look);
        L_me_ready = ready != 0;
        me_changed();
    }
}

static void set_me_text(char *dst, size_t n, const char *v)
{
    if (strcmp(dst, v ? v : "")) {
        copy_str(dst, (int)n, v);
        me_changed();
    }
}

static void lan_mplobby_set_kh(const char *kh)   { set_me_text(L_me_kh, sizeof L_me_kh, kh); }
static void lan_mplobby_set_rv(const char *rv)   { set_me_text(L_me_rv, sizeof L_me_rv, rv); }
static void lan_mplobby_set_msg(const char *msg) { set_me_text(L_me_msg, sizeof L_me_msg, msg); }

static void lan_mplobby_set_ready(int ready)
{
    if (L_me_ready != (ready != 0)) {
        L_me_ready = ready != 0;
        me_changed();
    }
}

/* the owner's wishes: applied when this game owns the lobby */
static void w_set(char *dst, int n, const char *v)
{
    if (strcmp(dst, v ? v : "")) {
        copy_str(dst, n, v);
        if (am_owner())
            owner_changed();
    }
}

static void lan_mplobby_set_rules(const char *rules) { w_set(L_w_rules, sizeof L_w_rules, rules); }
static void lan_mplobby_set_name(const char *name)   { w_set(L_w_name, sizeof L_w_name, name); }
static void lan_mplobby_set_room(const char *opts)   { w_set(L_w_room, sizeof L_w_room, opts); }
static void lan_mplobby_set_line(const char *line)   { w_set(L_w_q, sizeof L_w_q, line); }

static void lan_mplobby_set_priv(int priv)
{
    if (L_w_priv != (priv != 0)) {
        L_w_priv = priv != 0;
        if (!L_w_key[0])
            make_key(L_w_key);
        if (am_owner())
            owner_changed();
    }
}

static void lan_mplobby_set_key(const char *key)
{
    char k[MPLOBBY_KEY_MAX + 4];

    mplobby_key_clean(key, k, sizeof k);
    if ((int)strlen(k) < MPLOBBY_KEY_MIN)
        k[0] = 0;
    if (L_state == MPLOBBY_NONE || L_state == MPLOBBY_CREATING) {
        copy_str(L_next_key, sizeof L_next_key, k);
        return;
    }
    if (!am_owner() || !k[0] || !strcmp(k, L_w_key))
        return;
    copy_str(L_w_key, sizeof L_w_key, k);
    owner_changed();
}

static void lan_mplobby_kick(const char *who)
{
    int i;

    if (!am_owner() || !who || !who[0] || !strcmp(who, g_me) || (i = mem_find(who)) < 0)
        return;
    send_lobby_only(who, K_KICK);
    if (L_nkicked < 8)
        copy_str(L_kicked[L_nkicked++], sizeof L_kicked[0], who);
    printf("lan: lobby: %s kicked\n", L_mem[i].name);
    drop_member(i);
    owner_changed();
}

static void lan_mplobby_invite(const char *code)
{
    if (L_state != MPLOBBY_IN || !code || !code[0])
        return;
    copy_str(L_inv_code, sizeof L_inv_code, code);
    L_inv_state = 1;
    lan_mpeos_lookup(code);
    L_serial++;
}

/* an invite in mp_eos.c's form, through mp_net (not sent by this file, which
 * has its own kind; read all the same) */
static void lan_mplobby_invite_got(const unsigned char *p, int n)
{
    char t[4 + 128 + 64 + 48 + 3];
    const char *lobby, *from, *name;

    if (n <= 4 || n >= (int)sizeof t)
        return;
    memcpy(t, p, (size_t)n);
    t[n] = t[n + 1] = t[n + 2] = 0;
    lobby = t + 4;
    from = lobby + strlen(lobby) + 1;
    name = from + strlen(from) + 1;
    invite_store(lobby, from, name);
}

static int lan_mplobby_invite_status(void) { return L_inv_state; }

static int lan_mplobby_invites(struct mplobby_invite *out, int max)
{
    int i;
    for (i = 0; i < L_ninv && i < max; i++)
        out[i] = L_inv[i];
    for (i = 0; i < L_ninv; i++)
        L_inv[i].seen = 1;
    return L_ninv < max ? L_ninv : max;
}

static void lan_mplobby_drop_invite(int i)
{
    if (i < 0 || i >= L_ninv)
        return;
    memmove(L_inv + i, L_inv + i + 1, sizeof L_inv[0] * (size_t)(L_ninv - i - 1));
    L_ninv--;
    L_serial++;
}

static int lan_mplobby_accept_invite(int i)
{
    char id[128];

    if (i < 0 || i >= L_ninv || L_state != MPLOBBY_NONE)
        return 0;
    copy_str(id, sizeof id, L_inv[i].lobby);
    lan_mplobby_drop_invite(i);
    return lan_mplobby_join(id);
}

static void lan_mplobby_promote(const char *who)
{
    if (!am_owner() || !who || !who[0] || !strcmp(who, g_me) || mem_find(who) < 0)
        return;
    hand_over(who, 0);
    copy_str(L_info.owner, sizeof L_info.owner, who);   /* a member now */
    {
        int i;
        for (i = 0; i < L_nmem; i++)
            L_mem[i].owner = !strcmp(L_mem[i].who, who);
    }
    L_owner_heard = now_ms();
    L_serial++;
}

static void lan_mplobby_dissolve(void)
{
    int i;

    if (!am_owner())
        return;
    for (i = 0; i < L_nmem; i++)
        if (strcmp(L_mem[i].who, g_me))
            send_lobby_only(L_mem[i].who, K_CLOSE);
    printf("lan: lobby: dissolved by its owner\n");
    lobby_reset(MPLOBBY_EV_LEFT);
}

static void lan_mplobby_leave_now(void)
{
    lan_mplobby_leave();
}

static const char *lan_mplobby_room(void)
{
    return am_owner() && L_w_room[0] ? L_w_room : L_info.room;
}

static const char *lan_mplobby_line(void)
{
    return am_owner() ? L_w_q : L_info_q;
}

static void lan_mplobby_want(const char *act)
{
    if (L_state != MPLOBBY_IN || !act || !act[0])
        return;
    snprintf(L_me_want, sizeof L_me_want, "%u.%d:%s", now_ms() & 0xffffu, ++L_want_n, act);
    me_changed();
}

static void lan_mplobby_report(const char *r)
{
    if (L_state != MPLOBBY_IN || !L_my_go[0] || !r || !r[0])
        return;
    snprintf(L_me_res, sizeof L_me_res, "%s:%s", L_my_go, r);
    if (r[0] == 'W')
        L_me_wins++;
    me_changed();
    printf("lan: lobby: the fight of call %s ended %s\n", L_my_go, r);
}

static void lan_mplobby_vote(int stage)
{
    if (L_me_vote != stage) {
        L_me_vote = stage;
        me_changed();
    }
}

static void lan_mplobby_call(const char *a, const char *b, int stage)
{
    if (!am_owner() || !a || !a[0] || !b || !b[0] || !strcmp(a, b))
        return;
    snprintf(L_w_go, sizeof L_w_go, "%u.%d:%s:%s:%d", now_ms() & 0xffffu, ++L_go_n, a, b, stage);
    owner_changed();
}

static int lan_mplobby_take_call(char *code, int cn, char *who, int wn)
{
    if (!L_call || L_state != MPLOBBY_IN)
        return 0;
    L_call = 0;
    copy_str(code, cn, L_call_code);
    copy_str(who, wn, L_call_who);
    return 1;
}

/* ---------------------------------------------------- the LAN screen's */

void mponline_set_lan(int on)
{
    on = on != 0;
    if (on == g_lan)
        return;
    if (!on) {
        /* out of LAN: out of its lobby, the socket closed */
        lan_mplobby_leave();
        sock_close();
        g_state = MPEOS_OFF;
        g_npeer = g_nadv = 0;
        g_look[0] = 0;
        g_qn = 0;
    } else {
        /* into LAN: out of an internet lobby first */
        eos_mplobby_leave();
    }
    g_lan = on;
    printf("lan: %s\n", on ? "on (the LAN screen)" : "off");
}

int mponline_lan(void) { return g_lan; }

int mplan_peers(struct mplan_peer *out, int max)
{
    int i;
    for (i = 0; i < g_npeer && i < max; i++) {
        copy_str(out[i].who, sizeof out[i].who, g_peer[i].id);
        copy_str(out[i].code, sizeof out[i].code, g_peer[i].code);
        copy_str(out[i].name, sizeof out[i].name, g_peer[i].name);
        copy_str(out[i].look, sizeof out[i].look, g_peer[i].look);
        {
            char t[24];
            addr_text(&g_peer[i].in, t, sizeof t);
            *strchr(t, ':') = 0;
            copy_str(out[i].addr, sizeof out[i].addr, t);
        }
        out[i].in_lobby = g_peer[i].lobby[0] != 0;
    }
    return i;
}

const char *mplan_peer_look(const char *code)
{
    int p = look_peer(code ? code : "");
    return p >= 0 ? g_peer[p].look : NULL;
}

int mplan_my_addrs(char out[][24], int max)
{
    int i, n = 0;

    if (g_sock == INVALID_SOCKET)
        return 0;
    bcast_refresh();
    for (i = 0; i < g_nmine && n < max; i++) {
        unsigned ip = ntohl(g_mine[i]);
        if ((ip >> 16) == 0xa9fe)       /* 169.254: no address given */
            continue;
        snprintf(out[n++], 24, "%u.%u.%u.%u", ip >> 24, (ip >> 16) & 255, (ip >> 8) & 255, ip & 255);
    }
    return n;
}

int mplan_add_host(const char *text)
{
    uint32_t ip;
    int i;

    if (!text || !addr_parse(text, &ip, NULL) || !ip || ip == htonl(INADDR_BROADCAST))
        return 0;
    for (i = 0; i < g_nhost; i++)
        if (g_host[i].ip == ip)
            break;
    if (i == g_nhost) {
        if (g_nhost == MAX_HOSTS) {     /* full: the oldest heard one goes */
            for (i = 0; i < g_nhost && g_host[i].manual; i++)
                ;
            if (i == g_nhost)
                return 0;
            memmove(&g_host[i], &g_host[i + 1], (size_t)(g_nhost - i - 1) * sizeof g_host[0]);
            g_nhost--;
        }
        i = g_nhost++;
        g_host[i].ip = ip;
    }
    g_host[i].manual = 1;
    g_host[i].port = 0;
    g_host[i].seen = now_ms();
    save_hosts();
    g_beacon_at = 0;                    /* told at once */
    g_beacon_ask = 2;
    printf("lan: %s added by hand\n", text);
    return 1;
}

int mplan_hosts(char out[][24], int max)
{
    int i, n = 0;
    for (i = 0; i < g_nhost && n < max; i++)
        if (g_host[i].manual) {
            unsigned ip = ntohl(g_host[i].ip);
            snprintf(out[n++], 24, "%u.%u.%u.%u", ip >> 24, (ip >> 16) & 255, (ip >> 8) & 255, ip & 255);
        }
    return n;
}

void mplan_drop_host(int k)
{
    int i, n = 0;
    for (i = 0; i < g_nhost; i++)
        if (g_host[i].manual && n++ == k) {
            memmove(&g_host[i], &g_host[i + 1], (size_t)(g_nhost - i - 1) * sizeof g_host[0]);
            g_nhost--;
            save_hosts();
            return;
        }
}
