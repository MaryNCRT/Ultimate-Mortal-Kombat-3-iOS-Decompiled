/* rollback.h -- rollback netcode for ONLINE fights. Port, not in the binary;
 * see rollback.c. */
#ifndef UMK3_ROLLBACK_H
#define UMK3_ROLLBACK_H

#include <stdint.h>

/* the packet types, after the binary's 1..14 (limeMPGameSpecific.c) */
#define RB_PKT_INPUT  20                /* unreliable, every frame */
#define RB_PKT_HELLO  21                /* reliable, once a fight */
#define RB_PKT_HASH   22                /* reliable, once a second */
#define PORT_PKT_PALETTE 23             /* reliable: a side's colour pick (FrontEnd.c) */
#define PORT_PKT_STAGE   24             /* the host's STAGE SELECT, for the guest (debug_menu.c) */
#define RB_PKT_SETUP  25                /* reliable, once a fight: the fighters and the level */
#define PORT_PKT_SKIN 26                /* reliable: a side's added skin (FrontEnd.c) */
#define PORT_PKT_CPAL 28                /* reliable: a side's custom palette, whole (FrontEnd.c) */
#define PORT_PKT_XMAS 29                /* reliable: a side's day of Christmas hats (xmas_hat.c) */
#define PORT_PKT_LOOK 30                /* reliable: what a side's partner wears (FrontEnd.c) */
#define PORT_PKT_PARTNER 27             /* reliable: TAG TEAM / SIMUL, a side's partner (FrontEnd.c) */

/* what the two sides of a fight wear, for its spectators (FrontEnd.c) */
#define PORT_LOOKS 640
void PortLooksPack(unsigned char *b, int c1, int c2);
void PortLooksUnpack(const unsigned char *b);           /* NULL: an older host, none told */

/* 1 from an online fight's Task_GameInit to its Task_GameDestroy: both
 * machines run the fight engine, from both players' inputs. */
int  rb_active(void);
/* 1 while a frame is run again after a rollback (or a stall): no sound. */
int  rb_quiet(void);
/* limePlaySound's sound h: 1 to play it. A frame run again plays the sounds
 * it did not play the first time -- the other side's late press -- and not
 * the ones it did. */
int  rb_sound_ok(umk3_long h);
/* the rollback's numbers on one line, 0 when no rollback fight is on */
int  rb_stats(char *out, int n);
/* 1 while a frame is run again after a rollback: nothing drawn. */
int  rb_nodraw(void);

/* Task_GameInit, state 0, of an online fight, before STAGE SELECT: the
 * hellos -- each side's rules block and a random number -- traded and
 * checked. 1 while waiting; 2 when the fight is refused (other rules,
 * another version, no answer, the link gone): the caller goes back to the
 * ONLINE screen (rb_refusal says why). 0 to go on: with HOST ADVANTAGE OFF
 * the side and the level are drawn (c1 / c2 swapped, *level set); with it
 * ON the guest has waited for the host's level. */
int  rb_online_gate(long *c1, long *c2, long *level);
/* why the last fight was refused: 1 other rules, 2 another version,
 * 3 no answer, 4 the link gone; 0 none */
int  rb_refusal(void);
/* 1 while the gate runs: a link lost then is the gate's to tell
 * (limeMPGameSpecific.c disconnected) */
int  rb_gate_busy(void);
/* host's STAGE SELECT cancelled: the next fight says hello again */
void rb_gate_reset(void);
/* GameMode 1: 1 if this machine plays player one -- the host, unless the
 * draw put it on the right (HOST ADVANTAGE OFF), until Task_GameDestroy */
int  rb_local_p1(void);
/* Then, the two fighters and the level, which also seed the two
 * generators. */
void rb_online_begin(int c1, int c2, int level);
/* Task_GameDestroy */
void rb_online_end(void);
/* Task_MultiplayerSync: the other machine said hello, the fight may start. */
int  rb_ready(void);
/* Task_GameMain: runs `frame` -- the game's own frame -- once, or again from
 * a snapshot after a rollback, or holds it while the other side catches up. */
void rb_frame(void (*frame)(void));
/* Inside the frame: the two players' inputs for it (rb_game_* packing). */
void rb_inputs(uint16_t *p1, uint16_t *p2);
/* processPacket, types RB_PKT_* */
void rb_net(umk3_long type, const void *data, umk3_long len);
/* game_main.c, every frame: the last inputs go on being sent for a while
 * after a fight, so the other side can finish it. */
void rb_poll(void);
/* SPECTATORS (ONLINE stage 4c): watch the fight the host (an EOS user, the
 * room call's A) has on. rb_watch_poll, every frame: 1 = start the fight now
 * (*c1, *c2, *level), -1 = the host is gone, 0 otherwise. rb_watch_state:
 * 0 off, 1 asking, 2..3 watching, -1 the host had no fight. rb_watch_over:
 * the fight's last frame reached, back to the room. */
void rb_watch_begin(const char *host);
void rb_watch_stop(void);
int  rb_watch_poll(int *c1, int *c2, int *level);
int  rb_watching(void);
int  rb_watch_state(void);
int  rb_watch_over(void);

/* The replay player's frames: no sound, nothing drawn. */
void rb_silent(int quiet, int nodraw);

/* REPLAYS (rollback_probe.c): umk3.ini replays= records every fight but an
 * online one to replays/recent; --replay <file> (inside the exe's folder)
 * plays one, whose fighters and level rb_replay_peek reads first. */
void rb_replay_auto(int on);
void rb_replay_open(const char *rel);
int  rb_replay_peek(int32_t *c1, int32_t *c2, int32_t *level);
/* Task_GameDestroy */
void rb_replay_fight_over(void);
/* The player's buttons, left to right on its panel (debug_menu.c draws
 * them), and the bar above them. */
enum { RPB_START, RPB_BACK5, RPB_FRAME_BACK, RPB_PLAY, RPB_FRAME_FWD,
       RPB_FWD5, RPB_SLOWER, RPB_FASTER, RPB_SETTINGS,
       RPB_CAMERA,                      /* FREE CAMERA: PHOTO MODE's, the replay on (port) */
       RPB_MOVES,                       /* the moves panel shown or hidden (port) */
       RPB_CINEMA,                      /* CINEMA: the player fades while it plays (port) */
       RPB_COUNT,
       RPB_LIST = 20, RPB_CLOSE,        /* the top: the list, the X */
       RPB_SWITCH,                      /* a row picked: another replay */
       RPB_HIDE, RPB_SIZE,              /* the top: away, the scale */
       RPB_BAR = 100, RPB_ROW = 200 };  /* the bar; the list's rows, + index */
/* rp_info's state: the speed (0..4: x1/4 x1/2 x1 x2 x4) and these bits */
#define RPS_SPEED   0x07
#define RPS_PAUSED  0x08
#define RPS_SEEKING 0x10
#define RPS_END     0x20
#define RPS_DIFFERS 0x40

/* The player: 1 while --replay's fight is on; the frame in GameCodeMain's
 * place; a button pressed; the keys as held; the mouse on the panel (the
 * button under it, where along the bar, down), returning a button the
 * caller acts on itself (RPB_SETTINGS) or -1; the time and the state,
 * returning how far the fight is, 0..1. */
int   rp_playing(void);
void  rp_frame(void (*frame)(void));
void  rp_press(int id);
void  rp_keys(int play, int back, int fwd, int faster, int slower, int start);
int   rp_ui(int id, float at, int down);
float rp_info(char *time, int n, int *state);
/* The REPLAYS list (its length, -1 while closed): labels, how many are recent, the one
 * playing; and the playing one's label. A row picked ends this replay and
 * rp_ui returns RPB_SWITCH: the caller leaves the fight for the one
 * rb_replay_peek now reads, and rp_switching is 1 until that one begins. */
int   rp_list(const char **labels, int max, int *n_recent, int *current);
const char *rp_title(void);
int   rp_switching(void);
/* EXTRAS > REPLAYS (port, FrontEnd.c): the list (rel paths and labels,
 * the recent ones first), one played from the menu and left again */
int   rp_menu_list(char rel[][176], char label[][48], int max, int *n_recent);
int   rp_menu_play(const char *rel, int32_t *c1, int32_t *c2, int32_t *lv);
int   rp_menu(void);
void  rp_menu_stop(void);
/* PHOTO MODE (photo_mode.c): the replay's pause */
int   rp_paused(void);
void  rp_set_paused(int on);

#endif
