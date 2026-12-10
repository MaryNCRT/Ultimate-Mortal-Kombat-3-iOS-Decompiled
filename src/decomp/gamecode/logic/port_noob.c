/*
 * port_noob.c -- Port, not in the binary: Noob Saibot's special moves and
 * kombos.
 *
 * The iOS game has Noob Saibot's model, skin and a 347-frame animation set
 * built on the ninja rig (character_anitabs1[23] is nj_ani_data, the same as
 * Scorpion's), but no moves: every per-character button table
 * (ochar_hp_close ... ochar_up) holds 0 at index 23, DoASpecial stops at 0x16,
 * and his kombo entries point at Kano's trees, which Kano's animation numbers
 * drive -- on a ninja's animation table. See
 * docs/research/NOOB-ARCADE-POSES.md.
 *
 * Mary chose (2026-12-10) to build him from the binary's own routines, with
 * the 1995 arcade game, played from her own ROM, as the reference for what
 * each move does. Nothing here comes from the arcade program; the inputs are
 * the published ones:
 *
 *      Fireball        D, F, LP    t_do_ermac_zap (zap 0x2c). Its wind-up is
 *                                  Ermac's SKPRO frames, which Noob's list
 *                                  lacks: Players.c gives him his spear
 *                                  throw in their place (port_noob_frames)
 *      Teleport Slam   D, U        t_do_scorp_tele, on Kung Lao's D,U table
 *      Kombos                      Scorpion's elbow and knee trees
 *
 * The Shadow Toss (F, F, HP) is not here yet: it needs the shadow clone the
 * binary names (noob_p, delete_slave, move_slave_too) read first.
 *
 * The tables are the engine's own data, extracted from the player's binary
 * at build time (tools/build/logic_tables.py); port_noob_install fills in
 * index 23 once, before a fight can start. Nothing it writes changes another
 * character's entry.
 */

#include "mk3logic.h"

extern uint32_t ochar_lp_close[];          /* 0x0016e78c, 24 entries */
extern uint32_t ochar_up[];                /* 24 entries */
extern uint32_t ochar_elbow_combos[];      /* 0x001663fc, 24 entries */
extern uint32_t ochar_knee_combos[];       /* 0x0016645c, 24 entries */
extern uint32_t ct_scorp_elbow2[];         /* 0x00165814 */
extern uint32_t ct_scorp_knee2[];          /* 0x00165874 */
extern uint32_t scom_lao_teleport[];       /* 0x0016a588: D then U */

long secret_move_search(MK3OBJ *obj, uint32_t arg, uint32_t *table);
long stick_look_lr2(MK3OBJ *obj, uint32_t a, uint32_t b,
                    uint32_t c, uint32_t d);
void restricted_xfer(MK3OBJ *obj, MK3OBJ *other);
long t_do_scorp_tele(MK3THREAD *thread);

long t_do_ermac_zap(MK3THREAD *thread);

#define NOOB_SAIBOT 0x17

/* secret_move_search's 0x48-byte entries (moves.c): the button pair, the
 * xfer_types_table index, a predicate, the handler, then the stick table --
 * a deadline and two six-word halves, newest direction first, one half per
 * facing. 7 is down; 8 and 9 are back and forward, swapped between the two
 * halves. This is sm_ermac_lpc's entry with forward in place of back. */
static uint32_t sm_noob_lpc[19] = {
    0x10000, 0x100000, 0x0, 0x0, 0x0 /* t_do_ermac_zap */, 0x10,
    0x9, 0x7, 0x0, 0x0, 0x0, 0x0,
    0x8, 0x7, 0x0, 0x0, 0x0, 0x0,
    0x0,
};

static long noob_lp_close(MK3OBJ *obj, uint32_t arg)
{
    return secret_move_search(obj, arg, sm_noob_lpc);
}

/* lao_up (moves.c) with Scorpion's teleport: the same D,U table and the same
 * stick masks, a ninja's handler. */
static void noob_up(MK3OBJ *obj, MK3OBJ *other)
{
    if (stick_look_lr2(obj, (uint32_t)(uintptr_t)other,
                       (uint32_t)(uintptr_t)scom_lao_teleport,
                       0x00030070u, 0x00307000u)) {
        obj->field38 = (uint32_t)(uintptr_t)t_do_scorp_tele;
        restricted_xfer(obj, other);
    }
}

void port_noob_install(void)
{
    static int done;

    if (done)
        return;
    done = 1;

    sm_noob_lpc[4] = (uint32_t)(uintptr_t)t_do_ermac_zap;

    ochar_lp_close[NOOB_SAIBOT]     = (uint32_t)(uintptr_t)noob_lp_close;
    ochar_up[NOOB_SAIBOT]           = (uint32_t)(uintptr_t)noob_up;
    ochar_elbow_combos[NOOB_SAIBOT] = (uint32_t)(uintptr_t)ct_scorp_elbow2;
    ochar_knee_combos[NOOB_SAIBOT]  = (uint32_t)(uintptr_t)ct_scorp_knee2;
}
