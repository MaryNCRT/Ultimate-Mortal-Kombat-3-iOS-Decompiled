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
 *      Disabler        D, F, LP    Ermac's zap with MUGEN's cloud (below). Its wind-up is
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

#include <string.h>
#include "mk3logic.h"

#define NOOB_REACTION 0x18   /* the Disabler's reaction slot, see t_r_noob_disabler */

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

void zap_init_special_act(MK3OBJ *obj);
void get_char_ani2(MK3OBJ *obj);
void borrow_char_ani(MK3OBJ *obj);
void q_is_he_react_fk(MK3OBJ *obj);
void ochar_sound(MK3OBJ *obj);
void adjust_xy_a5(MK3OBJ *obj);
void set_proj_vel(MK3OBJ *obj);
MK3OBJ *create_proj_proc(MK3OBJ *obj);
long t_animate_a0_frames(MK3THREAD *thread);
long tl_projectile_flight(MK3THREAD *thread);
long t_local_reaction_exit(MK3THREAD *thread);
long t_backwards_ani2(MK3THREAD *thread);
long tl_delete_proj_and_die(MK3THREAD *thread);
long tl_do_proj_sitting_duck(MK3THREAD *thread);

#define NOOB_SAIBOT 0x17

/* secret_move_search's 0x48-byte entries (moves.c): the button pair, the
 * xfer_types_table index, a predicate, the handler, then the stick table --
 * a deadline and two six-word halves, newest direction first, one half per
 * facing. 7 is down; 8 and 9 are back and forward, swapped between the two
 * halves. This is sm_ermac_lpc's entry with forward in place of back. */
/* The Disabler (MUGEN's "stun cloud", D,F,LP): Ermac's zap, launch, flight
 * and collision as the binary has them (mkzap.c tl_do_ermac_zap and
 * t_ermac_zap_proc, copied line for line), with what is SEEN and HEARD
 * changed: the MUGEN character's sounds (20,34 thrown, 20,33 on the hit,
 * res/audio/noob_disabler*.wav in the player's files) in place of Ermac's,
 * and at the impact the curse it leaves on the victim (Particles.c) in place
 * of the fire create_fx 5 makes. Missing sounds stay silent. */
void port_noob_fx_curse(void);
long lime_port_sound(const char *name);
void limePlaySound(long h, float v, float p, long f);
extern int   Settings[10];
extern float MusicVol[];

static void noob_sound(const char *name)
{
    if (Settings[3] != 0)
        limePlaySound(lime_port_sound(name), MusicVol[Settings[3]] / 100.0f,
                      1.0f, 0);
}

static long t_noob_zap_proc(MK3THREAD *thread)
{
    MK3OBJ  *obj   = (MK3OBJ *)thread->proc;
    uint32_t frame = thread->frame;
    uint32_t token = *mk3_frame(thread, frame + 1);

    if (token == 0) {
        obj->field40 = 0x17;
        obj->field1c = 0x19;
        borrow_char_ani(obj);

        obj->field1c = 0xa0000;
        q_is_he_react_fk(obj);
        if (obj->field5c != 0)
            obj->field1c = 0xd0000;

        obj->field20 = 3;
        set_proj_vel(obj);

        obj->field48 = 0x19;

        *mk3_frame(thread, frame + 1) = 0xc7;
        thread->frame = thread->frame + 1;
        mk3_frame(thread, thread->frame)[1] =
            (uint32_t)(uintptr_t)tl_projectile_flight;
        *mk3_frame(thread, thread->frame + 1) = 0;
        return 0;
    }

    if (token != 0xc7)
        return -3;

    noob_sound("noob_disabler_hit");
    port_noob_fx_curse();
    return mk3_install(thread, (MK3THREADFUNC)tl_delete_proj_and_die);
}

static long tl_do_noob_zap(MK3THREAD *thread)
{
    MK3OBJ  *obj   = (MK3OBJ *)thread->proc;
    uint32_t frame = thread->frame;
    uint32_t token = *mk3_frame(thread, frame + 1);

    if (token == 0) {
        obj->field20 = 0x27;
        obj->a10     = 0;
        zap_init_special_act(obj);

        obj->field40 = 0x11;
        get_char_ani2(obj);

        /* MUGEN action 1200: 1004-0 and 1004-1 three ticks each, then
         * the kneel (frames 338..340, Players.c) -- Ermac's 4 a frame */
        obj->field1c = 0x00030003;
        q_is_he_react_fk(obj);
        if (obj->field5c != 0)
            obj->field1c = 0x00020003;

        *mk3_frame(thread, frame + 1) = 0xf1;
        thread->frame = thread->frame + 1;
        mk3_frame(thread, thread->frame)[1] =
            (uint32_t)(uintptr_t)t_animate_a0_frames;
        *mk3_frame(thread, thread->frame + 1) = 0;
        return 0;
    }

    if (token == 0xf2) {
        /* MUGEN's rise (1004-1, 1004-0, 4 ticks each): the binary's own
         * reverse player (t_backwards_ani2, the get_char_ani2 one: the throw
         * is an ani2 animation; joy.c's duck stand-up uses the other), on the
         * throw's animation -- 340, 339, 338 at 4 ticks */
        obj->field40 = 0x11;
        obj->field1c = 4;
        *mk3_frame(thread, frame + 1) = 0xf3;
        thread->frame = thread->frame + 1;
        mk3_frame(thread, thread->frame)[1] =
            (uint32_t)(uintptr_t)t_backwards_ani2;
        *mk3_frame(thread, thread->frame + 1) = 0;
        return 0;
    }
    if (token == 0xf3)
        return mk3_install(thread, (MK3THREADFUNC)t_local_reaction_exit);

    if (token != 0xf1)
        return -3;

    noob_sound("noob_disabler");

    obj->field1c = (uint32_t)~0x27u;
    obj->field20 = (uint32_t)~0x27u + 0x18;
    obj->field30 = obj->field00->slave;
    adjust_xy_a5(obj);

    obj->field38 = (uint32_t)(uintptr_t)t_noob_zap_proc;
    create_proj_proc(obj);

    /* the kneel held, then the rise: MUGEN's action 1200 is 3+3+42+4+4 =
     * 56 ticks, the kneel from tick 6. Here 3 frames at 3 ticks (9), the
     * kneel held 27, the reverse 20 at 4 a frame -- its first three (the
     * animation's ICEBS1, OBLOPUNCH1 and SZICEPRO3) all the kneel
     * (Players.c), then 339 and 338: 56, the kneel from tick 6 to 48. The
     * sitting duck pops back here (token 0xf2) since it is pushed, not
     * installed. */
    obj->field20 = 27;
    *mk3_frame(thread, frame + 1) = 0xf2;
    thread->frame = thread->frame + 1;
    mk3_frame(thread, thread->frame)[1] =
        (uint32_t)(uintptr_t)tl_do_proj_sitting_duck;
    *mk3_frame(thread, thread->frame + 1) = 0;
    return 0;
}

/* t_do_ermac_zap's shape, its handler ours rather than projectile_jumps[44] */
static long t_do_noob_zap(MK3THREAD *thread)
{
    if (*mk3_frame(thread, thread->frame + 1) != 0)
        return -3;
    return mk3_push_handler(thread, (MK3THREADFUNC)tl_do_noob_zap);
}

static uint32_t sm_noob_lpc[19] = {
    0x10000, 0x100000, 0x0, 0x0, 0x0 /* t_do_noob_zap */, 0x10,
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

/* The Disabler's strike. Strike 0x19 is the ninjas' shared one (strike_tables
 * rows 18..23 are one row, 0x169f50, and its 0x19 is 0x169c94): box
 * 0x6d,0x3a,0x22,0x09, then 0x7701 -- block reaction 1, reaction 0x77
 * (_reaction_table: _t_r_ermac_zap, the knockdown) -- then the damage 0x1403
 * and 1. MUGEN's Disabler does not knock down: the victim staggers back on
 * his feet (COMMON1.CNS 21238, 28 ticks) and is cursed. Noob's copy keeps the
 * box, takes MUGEN's damage and reaction 0x18, _t_r_hi_punch's without the
 * blood (t_r_noob_disabler below): pushed back,
 * standing. Only for Noob (get_char_stk, other.c); the row is untouched. */
static uint32_t noob_disabler_stk[7];

uint32_t port_noob_strike(uint32_t chr, uint32_t stk)
{
    const uint32_t *e;

    if (chr != NOOB_SAIBOT || stk == 0)
        return stk;
    e = (const uint32_t *)(uintptr_t)stk;
    /* the ninjas' zap strike, recognised by its box and its reaction */
    if (e[0] != 0x6d || e[1] != 0x3a || e[2] != 0x22 || e[3] != 0x09
        || (e[4] & 0xff00) != 0x7700)
        return stk;
    memcpy(noob_disabler_stk, e, sizeof noob_disabler_stk);
    noob_disabler_stk[4] = (e[4] & ~0xff00u) | (NOOB_REACTION << 8);
    /* the damage, MUGEN's (Sp.st 1601, damage = 10,0): 10 of a life of 1000
     * through no block, none through one. Health here is 0xa6 (166), so 2
     * and 0 -- byte 1 full, byte 0 chip, as strike_check_regs reads them.
     * Ermac's zap does 0x14 and 3. */
    noob_disabler_stk[5] = 0x0200u;
    return (uint32_t)(uintptr_t)noob_disabler_stk;
}

/* The Disabler's curse (MUGEN COMMON1.CNS 2395..2416): while one fighter
 * carries it, the other cannot be hit by him (nothitby) and hits him through
 * his block (unguardable). It lasts until the round ends -- someone's health
 * at 0, or the cursed one's health back up, the next round or fight. The
 * side cursed, or -1. Read by strike_check_regs (other.c). */
/* Port, not in the binary: the Disabler's reaction. _t_r_hi_punch
 * (mkreact.c, armv7 0x45784) state for state -- the victim pushed back on his
 * feet, SCHIHIT at rate 3 -- without its create_blood_proc: MUGEN's cloud
 * draws no blood, and the user asked for none. It takes slot 0x18 of
 * _reaction_table, a _t_r_dummy no strike row names, through
 * port_noob_reaction (other.c's react_xfer_him). */
void rsnd_react_voice(MK3OBJ *obj);
void rsnd_func(MK3OBJ *unused, uint32_t which);
void dec_my_p_hit(MK3OBJ *obj);
void inc_p_block(MK3OBJ *obj);
long t_r_airpunch(MK3THREAD *thread);
long t_cc_hi_punch(MK3THREAD *thread);
long t_reaction_start(MK3THREAD *thread);
long t_animate_a9(MK3THREAD *thread);


static long t_r_noob_disabler(MK3THREAD *thread)
{
    MK3OBJ *obj = (MK3OBJ *)thread->proc;
    uint32_t token = *mk3_frame(thread, thread->frame + 1);

    if (token == 0xe66) {
        rsnd_react_voice(obj);
        rsnd_func(obj, 7);
        dec_my_p_hit(obj);
        obj->field00->field18 = 0x509;
        obj->field1c = 0x509;
        obj->field40 = 0x3001c;
        *mk3_frame(thread, thread->frame + 1) = 0xe72;
        thread->frame = thread->frame + 1;
        mk3_frame(thread, thread->frame)[1] = (uint32_t)(uintptr_t)t_animate_a9;
        *mk3_frame(thread, thread->frame + 1) = 0;
        return 0;
    }
    if (token == 0xe72)
        return mk3_install(thread, (MK3THREADFUNC)t_local_reaction_exit);
    if (token != 0)
        return -3;
    inc_p_block(obj);
    obj->field30 = (uint32_t)(uintptr_t)t_r_airpunch;
    obj->field34 = 1;
    obj->field38 = (uint32_t)(uintptr_t)t_cc_hi_punch;
    *mk3_frame(thread, thread->frame + 1) = 0xe66;
    thread->frame = thread->frame + 1;
    mk3_frame(thread, thread->frame)[1] = (uint32_t)(uintptr_t)t_reaction_start;
    *mk3_frame(thread, thread->frame + 1) = 0;
    return 0;
}

uint32_t port_noob_reaction(uint32_t idx, uint32_t fn)
{
    return idx == NOOB_REACTION ? (uint32_t)(uintptr_t)t_r_noob_disabler : fn;
}

int  port_noob_fx_cursed(void);
void port_noob_fx_uncurse(void);

int port_noob_curse_side(void)
{
    static int32_t last[2] = { -1, -1 };
    int32_t h0 = *(const int32_t *)(G_BYTES + 0x368);
    int32_t h1 = *(const int32_t *)(G_BYTES + 0x36c);
    int c = port_noob_fx_cursed();

    if (c == 0 || c == 1) {
        int32_t hc = c ? h1 : h0;

        if (h0 <= 0 || h1 <= 0 || (last[c] >= 0 && hc > last[c])) {
            port_noob_fx_uncurse();
            c = -1;
        }
    }
    last[0] = h0;
    last[1] = h1;
    return c;
}

void port_noob_install(void)
{
    static int done;

    if (done)
        return;
    done = 1;

    sm_noob_lpc[4] = (uint32_t)(uintptr_t)t_do_noob_zap;

    ochar_lp_close[NOOB_SAIBOT]     = (uint32_t)(uintptr_t)noob_lp_close;
    ochar_up[NOOB_SAIBOT]           = (uint32_t)(uintptr_t)noob_up;
    ochar_elbow_combos[NOOB_SAIBOT] = (uint32_t)(uintptr_t)ct_scorp_elbow2;
    ochar_knee_combos[NOOB_SAIBOT]  = (uint32_t)(uintptr_t)ct_scorp_knee2;
}
