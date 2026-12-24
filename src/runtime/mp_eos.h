/* mp_eos.h -- ONLINE over the internet, through Epic Online Services. Port,
 * not in the binary: what mp_net.c uses to reach a player outside the local
 * network. See mp_eos.c. */
#ifndef UMK3_MP_EOS_H
#define UMK3_MP_EOS_H

enum { MPEOS_OFF,                       /* no SDK in the build, no DLL or no eos.ini */
       MPEOS_STARTING,                  /* logging in */
       MPEOS_READY,
       MPEOS_FAILED };

int  mpeos_state(void);
/* Loads the DLL and logs in, once; later calls do nothing. */
void mpeos_start(void);
/* Once a frame: EOS_Platform_Tick, which runs the callbacks. */
void mpeos_tick(void);

/* While the ONLINE screen is open, this game can be found by its code. */
void mpeos_advertise(const char *code);
void mpeos_unadvertise(void);

/* Who has this code? mpeos_lookup_result: 0 still asking, 1 found (`who`
 * is their EOS user, a string for mpeos_send), -1 nobody. */
void mpeos_lookup(const char *code);
int  mpeos_lookup_result(char *who, int n);

/* Datagrams to and from an EOS user, unreliable: mp_net.c's own channel
 * does the acknowledging, as over UDP. mpeos_recv returns the bytes, 0 when
 * nothing is waiting. */
void mpeos_send(const char *who, const void *p, int n);
int  mpeos_recv(char *who, int wn, void *buf, int max);

/* The players with the ONLINE screen open, -1 while not known (internet
 * play off, or not counted yet); counted every 15 seconds. */
int  mpeos_players(void);

/* ---- LOBBIES (docs/research/ONLINE-PHASE-PLAN.md, stage 2) ----
 *
 * EOS lobbies in the bucket "umk3-lobby", one at a time. A lobby's own
 * attributes: "ver" (MPLOBBY_PROTO; a search sees only its own), "name",
 * "host" (the owner's name), "rules" (online_rules.c's text), "priv" (1: not
 * in the browser, found by its "key" alone), "key" (six letters and digits),
 * "go" (the owner calling two members to fight: "<n>:<A>:<B>", EOS users),
 * "room" (the room's options, lobby_queue.h's text), "q" (the line,
 * lobby_queue.h's text). Each member's: "code" (profiles.ini's), "name",
 * "look" (icon and colours, the caller's text), "ready", "want" (a request
 * to the owner about the line: "<n>:in|out|up|down"), "res" (how this
 * member's last fight ended: "<call n>:<W|L|D|X><1|0>", won / lost /
 * drawn / no result, the series over or not), "wins" (fights won in this
 * lobby), "vote" (a stage, mpLevelList's place). The call may end in
 * ":<stage>", the stage the room chose. A hosts the fight: B connects to it
 * through mp_net (mpnet_poll takes the call); A is often, not always, the
 * owner. Protocol 2: the room and the line (protocol 1's "go" was
 * "<n>:<EOS user>", the owner always A). */

/* Protocol 3 (2026-12-11): Noob Saibot on the roster online, so a build
 * without him never meets one with him. */
/* Protocol 4 (2026-12-17): Rain (26) on the roster, a fighter the binary
 * does not have; every per-fighter table grown to 27. */
#define MPLOBBY_PROTO       "4"
#define MPLOBBY_MAX_MEMBERS 8
#define MPLOBBY_MAX_RESULTS 32
#define MPLOBBY_KEY_MIN     4           /* a key the host types: 4..12 letters and digits */
#define MPLOBBY_KEY_MAX     12

struct mplobby_member {
    char who[40];                       /* EOS user, for kick / promote */
    char code[16];
    char name[64];
    char look[48];
    char want[72];                      /* "<n>:<act>", a request about the line */
    char res[32];                       /* "<call n>:<W|L|X><1|0>", the last fight */
    int  wins;                          /* fights won in this lobby */
    int  vote;                          /* the stage voted (mpLevelList's place), -1 none */
    char kh[40];                        /* KING OF THE HILL: "<streak>,<best>,<crowns>,<respect>,<wins>" */
    char rv[64];                        /* KING OF THE HILL: a respect vote, "<call>:<who>:<1..5>" */
    char msg[200];                      /* the PROFILE's message, "" none */
    int  ready;
    int  owner;
};

struct mplobby_info {
    char id[128];
    char name[48];
    char host[64];
    char rules[64];
    char key[MPLOBBY_KEY_MAX + 4];
    char owner[40];                     /* EOS user */
    char room[48];                      /* lobby_queue.h lq_opts text */
    char go[96];                        /* the last fight call */
    int  priv;
    char qm[16];                        /* QUICK MATCH's tag, "" not a quick lobby;
                                           "koth" a KING OF THE HILL, "party" a PARTY */
    int  quick;                         /* a QUICK MATCH lobby (the tag "n<version>") */
    int  koth;                          /* a KING OF THE HILL */
    char hlook[48];                     /* the host's look ("icon|colour|...", the member's "look"):
                                           the browser's cards show the host's fighter */
    int  members, max_members;
};

enum { MPLOBBY_NONE,                    /* in no lobby */
       MPLOBBY_CREATING, MPLOBBY_JOINING,
       MPLOBBY_IN,
       MPLOBBY_LEAVING };

/* Why the last lobby ended or a create / join failed (mplobby_event). */
enum { MPLOBBY_EV_NONE, MPLOBBY_EV_LEFT, MPLOBBY_EV_KICKED, MPLOBBY_EV_CLOSED,
       MPLOBBY_EV_FULL, MPLOBBY_EV_NOT_FOUND, MPLOBBY_EV_FAILED, MPLOBBY_EV_OFFLINE };

int  mplobby_state(void);
int  mplobby_event(void);
/* Bumped on every change (members, attributes, state): the screen redraws
 * its copy when it moves. */
unsigned mplobby_serial(void);

/* Create: 2..MPLOBBY_MAX_MEMBERS players; a private one gets a key. Fails
 * (0) while in a lobby or off line. */
int  mplobby_create(const char *name, const char *rules, int priv, int max_members);
/* Join a lobby by its id (a search result's). */
int  mplobby_join(const char *id);
void mplobby_leave(void);

/* Search: the open public lobbies of this version, or, with a key, the one
 * private lobby that has it. `rules` non-NULL keeps those with exactly these
 * rules. mplobby_results: -1 searching, else how many (copied into out). */
void mplobby_search(const char *rules, const char *key);
int  mplobby_results(struct mplobby_info *out, int max);

/* QUICK MATCH (ONLINE-PHASE-PLAN.md stage 5). mplobby_set_quick: the next
 * lobby created is a quick one, its attribute "qm" `tag` (the netcode's
 * version: only games that can fight each other meet), private (never in
 * the browser). mplobby_search_quick: the quick lobbies with `tag` and these
 * rules that have a free place, as mplobby_results gives them. */
void mplobby_set_quick(const char *tag);
void mplobby_search_quick(const char *rules, const char *tag);

/* The lobby this game is in (NULL when none) and its members. */
const struct mplobby_info *mplobby_info(void);
int  mplobby_members(struct mplobby_member *out, int max);
int  mplobby_am_owner(void);

/* This game's member attributes; sent when changed. */
void mplobby_set_me(const char *code, const char *name, const char *look, int ready);
void mplobby_set_ready(int ready);
/* KING OF THE HILL's stats, a respect vote, the PROFILE's message: this
 * player's member attributes (struct mplobby_member kh, rv, msg) */
void mplobby_set_kh(const char *kh);
void mplobby_set_rv(const char *rv);
void mplobby_set_msg(const char *msg);
/* The owner's: the lobby's name and rules (members see them change). */
void mplobby_set_rules(const char *rules);
void mplobby_set_name(const char *name);
/* The owner's: public or private after the lobby is made (the key stays). */
void mplobby_set_priv(int priv);
/* The key, the host's own (Mary): before creating, the next lobby's (too
 * short or empty: one made up, six characters); in a lobby, the owner's
 * change. mplobby_key_clean: what a key keeps of a text (letters and
 * digits, upper case, MPLOBBY_KEY_MAX at most). */
void mplobby_set_key(const char *key);
void mplobby_key_clean(const char *in, char *out, int n);
void mplobby_kick(const char *who);

/* Invites. mplobby_invite: a player by their code, found as FIND MATCH
 * finds them (their ONLINE screen open), then sent an EOS lobby invite;
 * mplobby_invite_status: 0 none, 1 looking, 3 sending, 2 sent, -1 failed.
 * mplobby_invites: the invites this game was sent (`seen` once read);
 * mplobby_accept_invite joins one (and drops it). */
struct mplobby_invite {
    char id[128];
    char lobby[128];
    char from[64];                      /* the host's name */
    char name[48];                      /* the lobby's */
    int  seen;
};
void mplobby_invite(const char *code);
/* The invite travels over P2P as one of mp_net's packets, of this kind
 * (mp_net.c on_packet gives it to mplobby_invite_got, whole). */
#define MPLOBBY_INV_KIND 0x40
void mplobby_invite_got(const unsigned char *p, int n);
int  mplobby_invite_status(void);
int  mplobby_invites(struct mplobby_invite *out, int max);
int  mplobby_accept_invite(int i);
void mplobby_drop_invite(int i);
void mplobby_promote(const char *who);
/* The owner closes the lobby with everyone in it (each told
 * MPLOBBY_EV_CLOSED). */
void mplobby_dissolve(void);
/* The game is closing: out of the lobby now, waiting a moment for EOS, so
 * the others see the place empty at once (a closed window left it taken
 * until EOS timed the player out -- Mary). */
void mplobby_leave_now(void);

/* The room (port, Mary 2026-11-12): its options and its line, as
 * lobby_queue.h's texts. The owner writes them (set before mplobby_create
 * for the first lobby's options); mplobby_room / mplobby_line give what the
 * owner wrote last, or the lobby's for anyone else. */
void mplobby_set_room(const char *opts);
void mplobby_set_line(const char *line);
const char *mplobby_room(void);
const char *mplobby_line(void);
/* A member asks the owner: "in", "out", "up" or "down" in the line. */
void mplobby_want(const char *act);
/* This game's last fight call ended: "W1" won (series over), "L0" lost
 * (series goes on), "X0" no result. Sent with that call's number. */
void mplobby_report(const char *res);
/* A "go" text's parts: its number, A (who hosts) and B; 0 when not one. */
int  mplobby_go_parts(const char *go, char *n, int nn, char *a, int an, char *b, int bn);
/* The stage a "go" names: mpLevelList's place, -1 none (the fight's own). */
int  mplobby_go_stage(const char *go);
/* This player's stage vote (member attribute "vote"), -1 none. */
void mplobby_vote(int stage);
/* The owner calls two members to fight, A hosting (either may be the
 * owner); B's mpnet_poll connects to A (mplobby_take_call: 1 once, with
 * A's code and EOS user). */
void mplobby_call(const char *a, const char *b, int stage);
int  mplobby_take_call(char *code, int cn, char *who, int wn);

/* ---- LAN (mp_lan.c): everything above over the local network ----
 *
 * With LAN on, every mpeos_* and mplobby_* call is answered by mp_lan.c from
 * the games on the local network (or a virtual one: Radmin VPN, Hamachi,
 * ZeroTier), with no login and no account: a player is their profile. The
 * LAN screen (FrontEnd.c, PortLanOpen) turns it on, ONLINE turns it off. */
void mponline_set_lan(int on);
int  mponline_lan(void);
/* the games on the network with the LAN screen open */
struct mplan_peer {
    char who[16];                       /* the game's id (mpeos_send's `who`) */
    char code[16];                      /* profiles.ini's */
    char name[64];
    char look[48];                      /* FrontEnd.c PortLobbyMe's form */
    char addr[24];                      /* where it was heard, "a.b.c.d" */
    int  in_lobby;
};
int  mplan_peers(struct mplan_peer *out, int max);
const char *mplan_peer_look(const char *code);  /* NULL when not on the network */
/* this computer's addresses, for the other player to type */
int  mplan_my_addrs(char out[][24], int max);
/* An address typed by the player ("a.b.c.d"): every beacon goes to it as
 * well, for the networks that drop broadcasts; kept in lan_hosts.txt.
 * 0 when the text is not an address. */
int  mplan_add_host(const char *text);
int  mplan_hosts(char out[][24], int max);
void mplan_drop_host(int i);

#endif
