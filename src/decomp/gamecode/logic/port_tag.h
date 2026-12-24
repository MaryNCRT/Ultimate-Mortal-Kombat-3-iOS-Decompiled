/*
 * port_tag.h -- TAG TEAM, two fighters a side. **Port, not in the binary.**
 *
 * The design follows the arcade UMK3 TAG mod's (morphus56k.com, observed by
 * playing it; none of its code is used -- it ships TMS34010 patches of the
 * arcade program, which this project does not take from). What it is built
 * on is the engine's own endurance swap, from the iOS binary:
 *
 *   - `t_spawn_wingman` (other.c) clears one fighter slot and jumps a new
 *     character into it, announcing his name; `t_tag_in` is the same arrival
 *     for a tag, with the incoming fighter's own health.
 *   - `t_one_on_one` asks `t_is_endurance_possible` after every round and,
 *     when it says yes, `t_spawn_endurance_guy` brings the next fighter in
 *     and the round goes on. With tag on, "possible" is "the loser's
 *     partner is still standing".
 *   - event (3, 0xa) swaps the model drawn (Blood.c); with tag on it swaps
 *     the side's own, both sides, instead of endurance's player two.
 *
 * Everything the fight changes lives here, in a state file of the logic, so
 * a save state and the rollback keep it with the rest of the fight.
 */
#ifndef PORT_TAG_H
#define PORT_TAG_H

/* TAG TEAM is on (the PLAY menu's TAG TEAM, a 2 PLAYER fight) */
extern int  PortTag;
/* the select screen's step: 0 the point fighters, 1 their partners */
extern int  PortTagStage;
/* [side][0] the point fighter, [side][1] the partner */
extern int  PortTagTeam[2][2];
/* umk3.ini, the TAG TEAM settings: the bench heals red life (tag_regen=),
 * the combined health decides a time-out (tag_time_team=) */
extern int  PortTagRegen, PortTagTimeTeam;
/* the debug menu: frames left in which that side tags as soon as it can;
 * every bar full; the partner waiting on `side` out of the round */
extern int  PortDbgTag[2];
void tag_dbg_full(void);
void tag_dbg_out(int side);

#define TAG_FULL  0xa6                  /* a full bar: recharge_bars' 166 */

/* the fight's word (mk3_update's joy[]): TAG TEAM's own CHANGE and ASSIST
 * keys, above every bit TranslateJoybits reads (0x3ff, 0x400 the special
 * request, 0x800 / 0x1000 toward and away) -- GameCode.c sets them */
#define PORT_JOY_TAG     0x2000
#define PORT_JOY_ASSIST  0x4000

/* other.c t_results_of_round, a round out of time: the team with more health
 * (tag_timeout_winner, -1 none) gets the higher bar of the two in, so the
 * engine's own time-out names it */
int  tag_timeout_winner(void);
void tag_timeout_bars(int winner);

/* which member is in, 0 or 1 */
int  tag_active(int side);
/* a member's health, 0..TAG_FULL: the fighter in reads the engine's own bar */
int  tag_health(int side, int member);
/* the most a benched member heals to (the red part of his bar) */
int  tag_red(int side, int member);
/* t_tag_in: the health the member coming in brings, the bench's (the
 * member is already the side's active one when his thread runs) */
int  tag_incoming(int side);
/* the character of a member */
long tag_char(int side, int member);

/* the start of every round: both point fighters in, both bars full; and
 * of the match (TEAM FATAL BLOW, once a match) */
void tag_round_start(void);
void tag_match_start(void);

/* mk3.c mk3_update, before TranslateJoybits: HP+HK tags out (the two
 * buttons are taken out of the word that frame), the bench heals */
void tag_tick(long *joy);

/* other.c: t_is_endurance_possible's answer with tag on, for the round
 * `winner` won -- the loser's partner can come in; and the spawn */
int  tag_ko_possible(unsigned winner);
void tag_ko_spawn(unsigned winner);

/* other.c: the arrival, on the fighter's own thread */
struct MK3THREAD;
long t_tag_in(struct MK3THREAD *thread);

/* the ASSIST: the partner comes in beside the point fighter as a clone of
 * him in another object slot (mk3_clone, as Sub-Zero's decoy and every
 * projectile are made), with the partner's character, does his special and
 * goes -- other.c t_tag_assist. Its thread's pid is PORT_ASSIST_PID plus
 * the side, which t_local_reaction_exit looks for. */
#define PORT_ASSIST_PID  0x7a0
/* how far outside the arcade's camera box a fighter comes in from: its
 * own 0x3c is inside the port's 16:9 view */
#define PORT_TAG_OFFSCREEN 0xa0
long t_tag_assist(struct MK3THREAD *thread);
/* the fighter going out: a clone backflips away (other.c t_tag_exit) */
#define PORT_EXIT_PID    0x7a2
long t_tag_exit(struct MK3THREAD *thread);
/* the object slot a side's assist is in while it lasts, else -1 (the
 * renderer starts its spear there); and its end (other.c) */
int  tag_assist_slot(int side);
void tag_assist_end(int side);
void tag_exit_end(int side);
/* a TAG TEAM clone's own x velocity, by its object slot */
void tag_clone_vx_slot(int slot, int32_t vx);
/* SIMUL: a fighter in `slot` leaves with the exit flip (t_tag_exit) */
void tag_send_out_slot(int side, int slot);
/* a clone's x velocity while it flips (out: the one going out), 0 none */
void tag_clone_vx(int side, int out, int32_t vx);
/* which special the assist does: DoASpecial's `which`, from the stick
 * when it was called -- toward or none 0, away 1, up 2, down 3 */
int  tag_assist_which(int side);
/* other.c t_clock3: after a knock-out's partner comes in, the clock goes
 * on from where it was, not from 99 (1 once, with the two digits) */
int  tag_take_clock(uint32_t *hi, uint32_t *lo);
/* other.c t_results_of_round, a time-out: the team with more health
 * between its two wins (tag_time_team=): 0 or 1, -1 to leave it */
int  tag_timeout_winner(void);
/* mk3.c DisplayUpdate: gravity for TAG TEAM's clones (the assist and the
 * one going out), which the engine gives only its two fighters -- their
 * flips never came down */
void tag_clone_gravity(void);
/* moves.c: DoASpecial asked for its routine alone */
extern int port_special_peek;

#endif
