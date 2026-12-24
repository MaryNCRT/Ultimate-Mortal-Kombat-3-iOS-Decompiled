/*
 * mp_net.c -- the network session under the game's multiplayer code. Port,
 * not in the binary.
 *
 * The iPhone game kept its multiplayer in two files. limeMPGameSpecific.m is
 * plain C -- the packets, the heartbeat, the sync, the sprite-list queue --
 * and is transcribed in decomp/gamecode/limeMPGameSpecific.c. limeMPSession.m
 * is an Objective-C class around GKSession, Apple's Bluetooth peer-to-peer
 * session, and that is what this file replaces: the C file asks "is there a
 * session", "am I the server", "send this packet", and the answers come from
 * here instead of from GameKit.
 *
 * What the original put on the wire is kept: every game packet is a 4-byte
 * big-endian type followed by its payload, sent reliably except the sprite
 * lists (5) and the joystick (6), which went unreliable. GKSession gave
 * reliable delivery itself; UDP does not, so reliable packets carry a
 * sequence number here, are acknowledged, sent again until they are, and
 * handed over in order.
 *
 * ## Finding the other player
 *
 * The ONLINE screen (FrontEnd.c, FE_Task_Online) opens a session. FIND MATCH
 * asks for a player by their code -- the id in their profiles.ini -- and the
 * game with that code, if its ONLINE screen is open, answers and hosts. The
 * question goes two ways at once: to the games on this computer and on the
 * local network (UDP ports 27560-27575, broadcast), and over the internet
 * through Epic Online Services (mp_eos.c), where the game with the ONLINE
 * screen open owns a lobby named after its code. Whichever answers is the
 * link, and the same messages go over either: over EOS they are P2P
 * datagrams, acknowledged here exactly as over UDP.
 *
 * ## MULTIPLAYER: the local network alone
 *
 * PLAY > MULTIPLAYER is the iPhone's Bluetooth lobby (FE_Task_Multiplayer),
 * a list of the players nearby. Here it lists the games on the local network
 * with that screen open, and never touches EOS (mpnet_set_lan_only). Each
 * game says HELLO with its profile once a second, broadcast; choosing a
 * name asks that game by its code, the same JOIN as FIND MATCH, and from
 * there the fight is the online one. The broadcasts go to 255.255.255.255
 * and to every network adapter's own broadcast address, so a virtual LAN
 * (Radmin VPN, Hamachi, ZeroTier) is reached as well as the real one:
 * Windows sends 255.255.255.255 down one adapter only.
 */

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200112L
#endif
#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE                 /* getifaddrs */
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
#include "mp_net.h"
#include "profiles.h"

/* limeMPGameSpecific.c */
void processPacket(const void *payload, long len, long type);
void disconnected(void);
void endMP(void);

#define PORT_FIRST    27560
#define PORT_COUNT    16
#define MAX_PACKET    1400
#define RESEND_MS     120
#define JOIN_MS       400
#define FIND_MS       10000             /* "not found" after ten seconds */
#define FIND_NET_MS   20000             /* ...twenty with the internet: EOS's
                                         * search sees a lobby a few seconds
                                         * after it is made */
#define LOOK_MS        2500             /* the code asked of EOS again */
#define FIND_EOS_MS   30000             /* found over the internet: thirty */
#define KEEP_MS       1000
#define LINK_LOST_MS  15000
#define WINDOW        256               /* reliable packets in flight */

#define HELLO_MS      1000              /* MULTIPLAYER: "I am here" */
#define HELLO_GONE_MS 3500              /* off the list when not heard */
#define LOBBY_MAX     16
#define BCAST_MAX     16

enum { K_JOIN = 1, K_ACCEPT, K_BUSY, K_DATA_U, K_DATA_R, K_ACK, K_BYE, K_KEEP,
       K_HELLO,
       K_SPEC = 0x30 };                 /* spectators (rollback.c rb_spec_*), outside the session */

void rb_spec_packet(const char *who, const unsigned char *b, int n);    /* rollback.c */

static SOCKET   g_sock = INVALID_SOCKET;
static int      g_port;
static int      g_session;              /* gSession exists */
static int      g_connected;
static int      g_server;
static int      g_status = MPNET_IDLE;
/* Where a message came from or goes: a UDP address, or an EOS user. */
struct paddr { int eos; struct sockaddr_in in; char who[40]; };
static struct paddr g_peer_addr;
static char     g_eos_target[40];       /* the code's owner, from the lobby search */
static struct mpnet_peer g_peer;
static char     g_want[16];             /* the code FIND MATCH asked for */
static unsigned g_find_start, g_join_last, g_keep_last, g_heard, g_look_last;

/* reliable channel */
struct pend { int used; uint32_t seq; unsigned sent; int len;
              unsigned char buf[MAX_PACKET]; };
static struct pend g_out[WINDOW];
static uint32_t g_out_seq;              /* next to send */
static uint32_t g_in_next;              /* next to hand over */
struct held { int used; uint32_t seq; int len; unsigned char buf[MAX_PACKET]; };
static struct held g_in[WINDOW];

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

static void put32(unsigned char *p, uint32_t v)
{ p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24; }
static uint32_t get32(const unsigned char *p)
{ return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }

static void hdr(unsigned char *p, int kind)
{ p[0] = 'U'; p[1] = '3'; p[2] = (unsigned char)kind; p[3] = 1; }

/* ------------------------------------------------------------- socket */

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
            printf("online: listening on UDP %d\n", g_port);
            return 1;
        }
    }
    printf("online: no free UDP port in %d-%d\n", PORT_FIRST,
           PORT_FIRST + PORT_COUNT - 1);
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
        sendto(g_sock, (const char *)p, n, 0, (const struct sockaddr *)a,
               sizeof *a);
}

static void send_now(const struct paddr *a, const void *p, int n)
{
    if (a->eos)
        mpeos_send(a->who, p, n);
    else
        send_in(&a->in, p, n);
}

/* A spectator's packet (ONLINE stage 4c), to any EOS user, the session or
 * none: "U3" K_SPEC 0, then rollback.c's bytes. Unreliable; rollback.c
 * resends what was not acknowledged. */
void mpnet_spec_send(const char *who, const void *p, int n)
{
    unsigned char b[MAX_PACKET + 8];

    if (!who || !who[0] || n < 0 || n > MAX_PACKET)
        return;
    b[0] = 'U'; b[1] = '3'; b[2] = K_SPEC; b[3] = 0;
    memcpy(b + 4, p, (size_t)n);
    mpeos_send(who, b, n + 4);
}

/* A test aid (port): a bad line, on the sending side. UMK3_NET_LOSS=<0..90>
 * drops that percent of the packets, UMK3_NET_LAG=<ms> holds each one that
 * long (UMK3_NET_JITTER=<ms> adds up to that much more, at random). Both
 * games of a test get them for a line bad both ways. */
#define LAG_SLOTS 512
static struct lagged { unsigned at; int n; struct paddr a; unsigned char b[MAX_PACKET + 16]; }
    *g_lag;
static int g_lag_n, g_net_loss = -1, g_net_lag, g_net_jitter;

static void lag_release(void)
{
    unsigned t;
    int i;

    if (!g_lag_n)
        return;
    t = now_ms();
    for (i = 0; i < LAG_SLOTS; i++)
        if (g_lag[i].n && (int)(t - g_lag[i].at) >= 0) {
            send_now(&g_lag[i].a, g_lag[i].b, g_lag[i].n);
            g_lag[i].n = 0;
            g_lag_n--;
        }
}

static void send_to(const struct paddr *a, const void *p, int n)
{
    if (g_net_loss < 0) {
        const char *l = getenv("UMK3_NET_LOSS"), *d = getenv("UMK3_NET_LAG"),
                   *j = getenv("UMK3_NET_JITTER");
        g_net_loss = l ? atoi(l) : 0;
        g_net_lag = d ? atoi(d) : 0;
        g_net_jitter = j ? atoi(j) : 0;
        if (g_net_loss > 90) g_net_loss = 90;
        if (g_net_loss || g_net_lag || g_net_jitter)
            printf("online: test line, %d%% lost, %d ms late (+%d)\n", g_net_loss,
                   g_net_lag, g_net_jitter);
    }
    if (g_net_loss > 0 && rand() % 100 < g_net_loss)
        return;
    if ((g_net_lag > 0 || g_net_jitter > 0) && n <= MAX_PACKET + 16) {
        int i;
        if (!g_lag)
            g_lag = (struct lagged *)calloc(LAG_SLOTS, sizeof *g_lag);
        for (i = 0; g_lag && i < LAG_SLOTS; i++)
            if (!g_lag[i].n) {
                g_lag[i].at = now_ms() + (unsigned)g_net_lag
                            + (g_net_jitter > 0 ? (unsigned)(rand() % (g_net_jitter + 1)) : 0u);
                g_lag[i].n = n;
                g_lag[i].a = *a;
                memcpy(g_lag[i].b, p, (size_t)n);
                g_lag_n++;
                return;
            }
    }
    send_now(a, p, n);
}

static void send_peer(const void *p, int n) { send_to(&g_peer_addr, p, n); }

/* Every adapter's broadcast address (address | ~mask), looked at again
 * every five seconds: Radmin VPN's 26.255.255.255 among them. */
static uint32_t g_bcast[BCAST_MAX];     /* network order */
static int      g_nbcast;
static unsigned g_bcast_at;

static void bcast_refresh(void)
{
    unsigned t = now_ms();

    if (g_bcast_at && t - g_bcast_at < 5000)
        return;
    g_bcast_at = t ? t : 1;
    g_nbcast = 0;
#ifdef _WIN32
    {
        INTERFACE_INFO l[32];
        DWORD got = 0;
        int i;
        if (g_sock == INVALID_SOCKET
            || WSAIoctl(g_sock, SIO_GET_INTERFACE_LIST, NULL, 0, l, sizeof l,
                        &got, NULL, NULL) != 0)
            return;
        for (i = 0; i < (int)(got / sizeof l[0]) && g_nbcast < BCAST_MAX; i++) {
            uint32_t ad = l[i].iiAddress.AddressIn.sin_addr.s_addr;
            uint32_t m = l[i].iiNetmask.AddressIn.sin_addr.s_addr;
            if (!(l[i].iiFlags & IFF_UP) || (l[i].iiFlags & IFF_LOOPBACK)
                || l[i].iiAddress.AddressIn.sin_family != AF_INET || !m)
                continue;
            g_bcast[g_nbcast++] = ad | ~m;
        }
    }
#else
    {
        struct ifaddrs *all, *f;
        if (getifaddrs(&all) != 0)
            return;
        for (f = all; f && g_nbcast < BCAST_MAX; f = f->ifa_next) {
            if (!f->ifa_addr || f->ifa_addr->sa_family != AF_INET
                || !(f->ifa_flags & IFF_UP) || (f->ifa_flags & IFF_LOOPBACK)
                || !f->ifa_netmask)
                continue;
            g_bcast[g_nbcast++] =
                ((struct sockaddr_in *)f->ifa_addr)->sin_addr.s_addr
                | ~((struct sockaddr_in *)f->ifa_netmask)->sin_addr.s_addr;
        }
        freeifaddrs(all);
    }
#endif
}

/* To every game on this computer and on every network: localhost, the
 * limited broadcast and each adapter's own, on all sixteen ports. */
static void send_everywhere(const void *p, int n)
{
    struct sockaddr_in a;
    int i, k;

    bcast_refresh();
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    for (i = 0; i < PORT_COUNT; i++) {
        a.sin_port = htons((unsigned short)(PORT_FIRST + i));
        if (PORT_FIRST + i != g_port) { /* this computer's other games */
            a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
            send_in(&a, p, n);
        }
        /* another computer's game: its port may well be this one's -- the
         * first game on each PC takes 27560, and skipping our own port on
         * the broadcasts too left two PCs deaf to each other (Mary: LAN did
         * not work); our own broadcast heard back is dropped by its code */
        a.sin_addr.s_addr = htonl(INADDR_BROADCAST);
        send_in(&a, p, n);
        for (k = 0; k < g_nbcast; k++) {
            a.sin_addr.s_addr = g_bcast[k];
            send_in(&a, p, n);
        }
    }
}

/* ---------------------------------------------------------- profile */

#define INFO_BYTES (16 + 100 + 16)

static void info_put(unsigned char *p)
{
    const struct profile *pr = prof_get();

    memset(p, 0, INFO_BYTES);
    if (!pr)
        return;
    memcpy(p, pr->id, 15);
    snprintf((char *)p + 16, 100, "%s", pr->name);
    put32(p + 116, (uint32_t)pr->icon);
    put32(p + 120, pr->color);
    put32(p + 124, pr->color2);
    /* the gradient's kind, and above it the angle + 1 (0: none) and the
     * outfit: an older game reads the word as the kind and draws the icon
     * without them */
    put32(p + 128, ((uint32_t)pr->dark & 0xff) | ((uint32_t)(pr->angle + 1) & 0x1ff) << 8
                   | (uint32_t)(pr->alt & 7) << 20);   /* colour less one; an older game reads bit 20 */
}

static void info_get(const unsigned char *p, struct mpnet_peer *o)
{
    memset(o, 0, sizeof *o);
    memcpy(o->code, p, 15);
    memcpy(o->name, p + 16, 99);
    o->icon = (int)get32(p + 116);
    if (o->icon < 0 || o->icon >= PROF_ICONS)
        o->icon = 0;
    o->color = get32(p + 120);
    o->color2 = get32(p + 124);
    {
        uint32_t v = get32(p + 128);
        o->dark = (int)(v & 0xff);
        o->angle = (int)((v >> 8) & 0x1ff) - 1;
        if (o->angle >= 360)
            o->angle = -1;
        o->alt = (int)((v >> 20) & 7);
        if (o->alt >= PROF_ALTS)
            o->alt = 0;
    }
}

static const char *my_code(void)
{
    const struct profile *pr = prof_get();
    return pr ? pr->id : "";
}

/* Codes compare without the dashes and the case, so "abcd efgh ijkl" finds
 * ABCD-EFGH-IJKL. */
static int same_code(const char *a, const char *b)
{
    for (;;) {
        while (*a && !((*a >= '0' && *a <= '9') || (*a >= 'A' && *a <= 'Z')
                       || (*a >= 'a' && *a <= 'z')))
            a++;
        while (*b && !((*b >= '0' && *b <= '9') || (*b >= 'A' && *b <= 'Z')
                       || (*b >= 'a' && *b <= 'z')))
            b++;
        if (!*a || !*b)
            return !*a && !*b;
        if ((*a | 0x20) != (*b | 0x20))
            return 0;
        a++;
        b++;
    }
}

/* ------------------------------------------------- MULTIPLAYER lobby */

static int g_lan_only;                  /* MULTIPLAYER, not ONLINE */
static unsigned g_hello_last;
static struct lobby { struct sockaddr_in in; struct mpnet_peer who;
                      unsigned seen; } g_lobby[LOBBY_MAX];
static int g_nlobby;
static struct sockaddr_in g_direct;     /* the chosen one's address */

static void lobby_heard(const struct sockaddr_in *a, const unsigned char *info)
{
    struct mpnet_peer p;
    int i;

    info_get(info, &p);
    if (!p.code[0] || same_code(p.code, my_code()))
        return;
    for (i = 0; i < g_nlobby; i++)
        if (same_code(g_lobby[i].who.code, p.code))
            break;
    if (i == g_nlobby) {
        if (g_nlobby == LOBBY_MAX)
            return;
        g_nlobby++;
        printf("online: %s (%s) is on the local network at %s\n", p.name,
               p.code, inet_ntoa(a->sin_addr));
    }
    g_lobby[i].in = *a;
    g_lobby[i].who = p;
    g_lobby[i].seen = now_ms();
}

static void lobby_tick(unsigned t)
{
    int i;

    for (i = 0; i < g_nlobby; i++)
        if (t - g_lobby[i].seen > HELLO_GONE_MS) {
            memmove(&g_lobby[i], &g_lobby[i + 1],
                    (size_t)(g_nlobby - i - 1) * sizeof g_lobby[0]);
            g_nlobby--;
            i--;
        }
    if (!g_hello_last || t - g_hello_last > HELLO_MS) {
        unsigned char b[4 + INFO_BYTES];
        g_hello_last = t;
        hdr(b, K_HELLO);
        info_put(b + 4);
        send_everywhere(b, sizeof b);
    }
}

void mpnet_set_lan_only(int on) { g_lan_only = on; }

/* ------------------------------------------------------- connection */

static void reliable_reset(void)
{
    memset(g_out, 0, sizeof g_out);
    memset(g_in, 0, sizeof g_in);
    g_out_seq = 0;
    g_in_next = 0;
}

static void connect_to(const struct paddr *a, const unsigned char *info,
                       int server)
{
    g_peer_addr = *a;
    info_get(info, &g_peer);
    g_server = server;
    g_connected = 1;
    g_status = MPNET_CONNECTED;
    g_heard = g_keep_last = now_ms();
    g_want[0] = 0;
    reliable_reset();
    if (a->eos)
        printf("online: connected to %s (%s) over %s, %s\n", g_peer.name, g_peer.code,
               mponline_lan() ? "LAN" : "the internet", server ? "hosting" : "joining");
    else
        printf("online: connected to %s (%s) at %s:%d, %s\n", g_peer.name,
               g_peer.code, inet_ntoa(a->in.sin_addr), ntohs(a->in.sin_port),
               server ? "hosting" : "joining");
}

/* The link went: as when GKSession reported the peer gone. */
static void link_lost(void)
{
    if (!g_connected)
        return;
    printf("online: the other player is gone\n");
    g_connected = 0;
    g_status = MPNET_LOST;
    disconnected();
    endMP();
}

/* ------------------------------------------------- session interface */

int mpnet_session_exists(void) { return g_session; }

void mpnet_session_create(void)
{
    /* UMK3_ONLINE_NOLAN=1: the internet alone (testing EOS on one PC) */
    const char *nolan = getenv("UMK3_ONLINE_NOLAN");
    int lan = (g_lan_only || !(nolan && nolan[0] == '1')) && sock_open();

    g_nlobby = 0;
    g_hello_last = 0;
    g_bcast_at = 0;
    memset(&g_direct, 0, sizeof g_direct);
    if (g_lan_only) {
        if (!lan)
            return;
    } else {
        mpeos_start();
        if (!lan && (mpeos_state() == MPEOS_OFF || mpeos_state() == MPEOS_FAILED))
            return;
        mpeos_advertise(my_code());
    }
    g_session = 1;
    g_connected = 0;
    g_server = 0;
    g_want[0] = 0;
    if (g_status != MPNET_LOST)
        g_status = MPNET_IDLE;
}

void mpnet_session_destroy(void)
{
    if (g_connected) {
        unsigned char b[4];
        hdr(b, K_BYE);
        send_peer(b, 4);
        send_peer(b, 4);
    }
    g_connected = 0;
    g_session = 0;
    g_want[0] = 0;
    mpeos_unadvertise();
    sock_close();
}

int mpnet_connection_state(void) { return g_connected ? 2 : 0; }
int mpnet_session_state(void)    { return g_connected ? 2 : 0; }
int mpnet_am_server(void)        { return g_connected && g_server; }
int mpnet_is_working(void)       { return g_session && g_want[0] != 0; }
int mpnet_peer_count(void)       { return g_session && g_lan_only ? g_nlobby : 0; }
int mpnet_internet(void)         { return mpeos_state(); }

void mpnet_send(umk3_long type, const void *data, int len, int reliable)
{
    unsigned char b[MAX_PACKET];
    int n;

    if (!g_connected || len < 0 || len > MAX_PACKET - 12)
        return;
    if (!reliable) {
        hdr(b, K_DATA_U);
        b[4] = (unsigned char)(type >> 24); b[5] = (unsigned char)(type >> 16);
        b[6] = (unsigned char)(type >> 8);  b[7] = (unsigned char)type;
        memcpy(b + 8, data, (size_t)len);
        send_peer(b, len + 8);
        return;
    }
    {
        struct pend *p = &g_out[g_out_seq % WINDOW];
        if (p->used) {
            /* a whole window unacknowledged: the link is as good as gone */
            printf("online: send window full\n");
            return;
        }
        hdr(p->buf, K_DATA_R);
        put32(p->buf + 4, g_out_seq);
        p->buf[8] = (unsigned char)(type >> 24); p->buf[9] = (unsigned char)(type >> 16);
        p->buf[10] = (unsigned char)(type >> 8); p->buf[11] = (unsigned char)type;
        memcpy(p->buf + 12, data, (size_t)len);
        n = len + 12;
        p->len = n;
        p->seq = g_out_seq++;
        p->used = 1;
        p->sent = now_ms();
        send_peer(p->buf, n);
    }
}

/* ------------------------------------------------------- ONLINE screen */

void mpnet_find(const char *code)
{
    if (!g_session)
        mpnet_session_create();
    if (!g_session || g_connected)
        return;
    {
        /* the code as the player wrote it: spaces, dashes, lower case, and
         * "umk3:" in front as the log shows it -- the code alone kept */
        int k = 0;
        while (*code == ' ')
            code++;
        if ((code[0] | 32) == 'u' && (code[1] | 32) == 'm' && (code[2] | 32) == 'k'
            && code[3] == '3' && code[4] == ':')
            code += 5;
        for (; *code && k < (int)sizeof g_want - 1; code++) {
            int c = (unsigned char)*code;
            if (c >= 'a' && c <= 'z')
                c -= 32;
            if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z'))
                g_want[k++] = (char)c;
        }
        g_want[k] = 0;
        code = g_want;
    }
    g_eos_target[0] = 0;
    if (!g_lan_only)
        mpeos_lookup(code);
    g_find_start = g_look_last = now_ms();
    g_join_last = 0;
    g_status = MPNET_SEARCHING;
}

/* Port: LOBBIES (mp_eos.h). The lobby's owner called this game to fight:
 * its EOS user is known already, so the JOIN goes to it at once; the owner
 * answers as the code's owner and hosts. */
void mpnet_find_eos(const char *code, const char *who)
{
    mpnet_find(code);
    if (g_status == MPNET_SEARCHING && who && who[0]) {
        snprintf(g_eos_target, sizeof g_eos_target, "%s", who);
        g_join_last = 0;
    }
}

void mpnet_cancel_find(void)
{
    g_want[0] = 0;
    if (!g_connected)
        g_status = MPNET_IDLE;
}

int mpnet_status(void) { return g_status; }

const struct mpnet_peer *mpnet_peer(void)
{
    return g_peer.code[0] ? &g_peer : NULL;
}

const struct mpnet_peer *mpnet_lobby_peer(int i)
{
    return g_session && g_lan_only && i >= 0 && i < g_nlobby
           ? &g_lobby[i].who : NULL;
}

void mpnet_lobby_connect(int i)
{
    if (!mpnet_lobby_peer(i) || g_connected || g_want[0])
        return;
    printf("online: asking %s to play\n", g_lobby[i].who.name);
    g_direct = g_lobby[i].in;
    mpnet_find(g_lobby[i].who.code);
}

static void send_join(void)
{
    unsigned char b[4 + 16 + INFO_BYTES];
    struct paddr e;

    hdr(b, K_JOIN);
    memset(b + 4, 0, 16);
    memcpy(b + 4, g_want, strlen(g_want) < 15 ? strlen(g_want) : 15);
    info_put(b + 20);
    send_everywhere(b, sizeof b);
    if (g_direct.sin_port)
        send_in(&g_direct, b, sizeof b);
    if (g_eos_target[0]) {
        memset(&e, 0, sizeof e);
        e.eos = 1;
        snprintf(e.who, sizeof e.who, "%s", g_eos_target);
        send_to(&e, b, sizeof b);
    }
}

/* -------------------------------------------------------------- poll */

static int from_peer(const struct paddr *a)
{
    if (!g_connected || a->eos != g_peer_addr.eos)
        return 0;
    if (a->eos)
        return !strcmp(a->who, g_peer_addr.who);
    return a->in.sin_addr.s_addr == g_peer_addr.in.sin_addr.s_addr
           && a->in.sin_port == g_peer_addr.in.sin_port;
}

static void deliver(const unsigned char *p, int n)
{
    long type = (long)((uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]);
    processPacket(p + 4, n - 4, type);
}

static void on_packet(const unsigned char *b, int n, const struct paddr *a)
{
    if (n < 4 || b[0] != 'U' || b[1] != '3')
        return;
    switch (b[2]) {
    case K_JOIN: {
        unsigned char r[4 + INFO_BYTES];
        char want[16];

        if (n < 4 + 16 + INFO_BYTES || !g_session)
            return;
        memcpy(want, b + 4, 15);
        want[15] = 0;
        if (!same_code(want, my_code()))
            return;
        {
            char theirs[16];
            memcpy(theirs, b + 20, 15);
            theirs[15] = 0;
            if (g_connected && !from_peer(a)) {
                /* the same player again by another route (the join goes
                 * to localhost and to the broadcast address) is not busy */
                if (!same_code(theirs, g_peer.code)) {
                    hdr(r, K_BUSY);
                    send_to(a, r, 4);
                }
                return;
            }
        }
        if (!g_connected) {
            char theirs[16];
            memcpy(theirs, b + 20, 15);
            theirs[15] = 0;
            /* both asked for each other at once: the lower code hosts,
             * the other waits for its ACCEPT */
            if (g_want[0] && same_code(g_want, theirs)
                && strcmp(my_code(), theirs) > 0)
                return;
            connect_to(a, b + 20, 1);
        }
        hdr(r, K_ACCEPT);
        info_put(r + 4);
        send_to(a, r, sizeof r);
        break;
    }
    case K_ACCEPT:
        if (n < 4 + INFO_BYTES || g_connected || !g_want[0])
            return;
        {
            struct mpnet_peer t;
            info_get(b + 4, &t);
            if (!same_code(t.code, g_want))
                return;
        }
        connect_to(a, b + 4, 0);
        break;
    case K_BUSY:
        if (!g_connected && g_want[0]) {
            g_want[0] = 0;
            g_status = MPNET_BUSY;
        }
        break;
    case K_DATA_U:
        if (from_peer(a) && n >= 8) {
            g_heard = now_ms();
            deliver(b + 4, n - 4);
        }
        break;
    case K_DATA_R: {
        uint32_t seq;
        unsigned char ack[8];

        if (!from_peer(a) || n < 12)
            return;
        g_heard = now_ms();
        seq = get32(b + 4);
        hdr(ack, K_ACK);
        put32(ack + 4, seq);
        send_peer(ack, 8);
        if ((int32_t)(seq - g_in_next) < 0 || seq - g_in_next >= WINDOW)
            return;                     /* a copy, or too far ahead */
        if (seq != g_in_next) {
            struct held *h = &g_in[seq % WINDOW];
            h->used = 1;
            h->seq = seq;
            h->len = n - 8;
            memcpy(h->buf, b + 8, (size_t)(n - 8));
            return;
        }
        g_in_next++;
        deliver(b + 8, n - 8);
        /* and whatever was waiting behind it */
        while (g_connected) {
            struct held *h = &g_in[g_in_next % WINDOW];
            if (!h->used || h->seq != g_in_next)
                break;
            h->used = 0;
            g_in_next++;
            deliver(h->buf, h->len);
        }
        break;
    }
    case K_ACK:
        if (from_peer(a) && n >= 8) {
            uint32_t seq = get32(b + 4);
            struct pend *p = &g_out[seq % WINDOW];
            g_heard = now_ms();
            if (p->used && p->seq == seq)
                p->used = 0;
        }
        break;
    case K_BYE:
        if (from_peer(a))
            link_lost();
        break;
    case K_KEEP:
        if (from_peer(a))
            g_heard = now_ms();
        break;
    case K_HELLO:
        if (g_lan_only && !a->eos && !g_connected && n >= 4 + INFO_BYTES)
            lobby_heard(&a->in, b + 4);
        break;
    case MPLOBBY_INV_KIND:              /* port: an invite to an EOS lobby (mp_eos.c) */
        if (a->eos)
            mplobby_invite_got(b, n);
        break;
    case K_SPEC:                        /* port: spectators (rollback.c) */
        if (a->eos)
            rb_spec_packet(a->who, b + 4, n - 4);
        break;
    }
}

void mpnet_flush(void)
{
    lag_release();
    if (g_connected)
        mpeos_tick();
}

void mpnet_poll(void)
{
    unsigned char b[MAX_PACKET + 16];
    struct paddr a;
    unsigned t;
    int n, i;

    lag_release();
    mpeos_tick();
    if (!g_session) {
        /* no session -- a spectator watching, a member in a room between
         * fights: what EOS brings is read all the same, and only what
         * needs no session is taken (on_packet's K_SPEC and invites) */
        for (;;) {
            struct paddr e;
            memset(&e, 0, sizeof e);
            e.eos = 1;
            n = mpeos_recv(e.who, sizeof e.who, b, sizeof b);
            if (n == 0)
                break;
            if (n >= 4 && b[0] == 'U' && b[1] == '3'
                && (b[2] == K_SPEC || b[2] == MPLOBBY_INV_KIND))
                on_packet(b, n, &e);
        }
        return;
    }
    memset(&a, 0, sizeof a);
    while (g_sock != INVALID_SOCKET) {
        socklen_t al = sizeof a.in;
        n = (int)recvfrom(g_sock, (char *)b, sizeof b, 0, (struct sockaddr *)&a.in, &al);
        if (n <= 0)
            break;
        on_packet(b, n, &a);
        if (!g_session)                 /* the packet ended the session */
            return;
    }
    for (;;) {
        struct paddr e;
        memset(&e, 0, sizeof e);
        e.eos = 1;
        n = mpeos_recv(e.who, sizeof e.who, b, sizeof b);
        if (n == 0)
            break;
        if (n > 0)
            on_packet(b, n, &e);
        if (!g_session)
            return;
    }
    if (!g_connected && !g_lan_only) {
        char code[16], who[40];
        if (mplobby_take_call(code, sizeof code, who, sizeof who))
            mpnet_find_eos(code, who);
    }
    t = now_ms();
    if (!g_connected && g_want[0] && !g_eos_target[0]
        && mpeos_lookup_result(g_eos_target, sizeof g_eos_target) == 1)
        g_join_last = 0;                /* found over the internet: ask now */
    /* not there (yet): asked again -- one search alone, made the moment
     * the other player opened ONLINE or before EOS had listed their lobby,
     * was the whole try and ended in NOT FOUND (Mary: the code search did
     * not work) */
    if (!g_connected && g_want[0] && !g_eos_target[0] && !g_lan_only
        && mpeos_lookup_result(NULL, 0) == -1 && t - g_look_last > LOOK_MS) {
        g_look_last = t;
        mpeos_lookup(g_want);
    }
    if (!g_connected && g_want[0]) {
        if (t - g_find_start > (g_eos_target[0] ? FIND_EOS_MS
                                : g_lan_only ? FIND_MS : FIND_NET_MS)) {
            g_want[0] = 0;
            g_status = MPNET_NOT_FOUND;
        } else if (!g_join_last || t - g_join_last > JOIN_MS) {
            g_join_last = t;
            send_join();
        }
    }
    if (!g_connected && g_lan_only)
        lobby_tick(t);
    if (!g_connected)
        return;
    for (i = 0; i < WINDOW; i++) {
        struct pend *p = &g_out[i];
        if (p->used && t - p->sent > RESEND_MS) {
            p->sent = t;
            send_peer(p->buf, p->len);
        }
    }
    if (t - g_keep_last > KEEP_MS) {
        unsigned char k[4];
        g_keep_last = t;
        hdr(k, K_KEEP);
        send_peer(k, 4);
    }
    if (t - g_heard > LINK_LOST_MS)
        link_lost();
}
