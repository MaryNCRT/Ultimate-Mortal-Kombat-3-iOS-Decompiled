/*
 * port_simul.h -- SIMUL, two fighters a side on the screen at once.
 * **Port, not in the binary.** docs/research/SIMUL.md.
 *
 * SIMUL is a TAG TEAM variant (PortTag and PortSimul both set): the same
 * select screen, preload, models and renderer support (port_tag.h), but
 * both members of a team fight at once. The point fighters are the
 * engine's own slots 0 and 1. The partners are fighters in two more object
 * slots, driven by the CPU (the engine's drone), each with his own health.
 *
 * Everything the engine keeps per SIDE rather than per fighter is swapped
 * around each thread that runs (simul_enter / simul_leave, from
 * mk3_update's thread loop):
 *
 *   - the health bars (G+0x368 / 0x36c and their second copies at 0x370 /
 *     0x374) hold the running fighter's and his target's;
 *   - the referee (t_one_on_one, the thread at the TList's front) sees each
 *     team's best, so a round ends only when both of a team are down.
 *
 * Each fighter aims at the nearest enemy still standing (Pp's `him` and
 * the Plyr beside it), chosen once a frame (simul_tick).
 */
#ifndef PORT_SIMUL_H
#define PORT_SIMUL_H

#include <stdint.h>

extern int PortSimul;

struct MK3THREAD;
struct MK3OBJ;

/* mk3.c mk3_update: once a frame before the threads (spawn, aim) */
void simul_tick(void);
/* and around each thread */
void simul_enter(struct MK3THREAD *t);
void simul_leave(struct MK3THREAD *t);
/* mk3.c mk3_init: the referee thread */
void simul_referee(struct MK3THREAD *t);
/* the start of a round: the partners come in again */
void simul_round_start(void);

/* other.c set_x_vel_player: a partner's own x velocity (the engine keeps
 * only its two fighters'); 1 when it was a partner */
int  simul_set_x_vel(struct MK3OBJ *obj);
/* mk3.c DisplayUpdate, after repell_func: the partners' x velocity, the
 * repel between every pair with a partner in it, and the partners kept in
 * the camera's box */
void simul_repell(void);
/* mk3.c DisplayUpdate: gravity for the partners */
void simul_gravity(void);

/* other.c strike_check_regs: a strike that misses its target is tried on
 * the other enemy; 1 when it was handled, the result in *ret */
int  simul_strike(struct MK3OBJ *obj, const uint32_t *p, long *ret);

/* a side's partner: his object slot (-1 none), his health 0..166 */
int  simul_slot(int side);
int  simul_health(int side);
void simul_dbg_full(void);              /* the debug menu: the partners still in */

/* other.c: the partner's thread, and his exit when knocked out */
long t_simul_partner(struct MK3THREAD *thread);
#define PORT_SIMUL_PID 0x7b0

#endif
