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
 *      Shadow Throw    F, F, HP    his shadow, a projectile drawn with his
 *                                  body, runs out and throws (below)
 *
 * The tables are the engine's own data, extracted from the player's binary
 * at build time (tools/build/logic_tables.py); port_noob_install fills in
 * index 23 once, before a fight can start. Nothing it writes changes another
 * character's entry.
 */

#include <string.h>
#include "mk3logic.h"

#define NOOB_REACTION 0x18   /* the Disabler's reaction slot, see t_r_noob_disabler */
#define NOOB_SLAM_REACTION 0x1f     /* the Teleport Slam's, see t_r_noob_slam */
#define NOOB_CLONE_STK 0xc0  /* the clone's strike: an index past every row (get_char_stk) */

extern uint32_t ochar_lp_close[];          /* 0x0016e78c, 24 entries */
extern uint32_t ochar_hp_close[];          /* 0x0016e72c, 24 entries */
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

/* Which of a side's Noob projectiles is out: his shadow (1) or the
 * Disabler's cloud (0). The draw (GameCode.c) shows the one and hides the
 * other, and frames do not tell them apart: the shadow's grab plays his
 * throw's frames, 338..340, the cloud's own. */
int port_noob_shadow_out[2];
static int port_noob_shadow_busy[2];    /* his shadow throwing: Noob waits */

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
    port_noob_shadow_out[obj->field00->field08 & 1] = 0;   /* the cloud's */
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

/* The Shadow Throw (F, F, HP; MUGEN Sp.st 1610..1621, MK Trilogy HD's
 * poderes.cns 11540..11547). Noob pushes his hands forward -- the
 * Disabler's first two frames, standing (338, 339) -- and his shadow runs
 * out of him at MUGEN's 10 px a tick: a projectile drawn with his own body,
 * all black (GameCode.c), playing his run (0x46, run_setup's). It is the
 * binary's own projectile machinery -- create_proj_proc,
 * tl_projectile_flight, the strike and onscreen checks -- as the Disabler's
 * is. Noob is back in control after 6 + 12 + 6 ticks, MUGEN's 21, while his
 * shadow still runs.
 *
 * On a hit the shadow throws the victim with Noob's own throw, the ninja's
 * (t_noob_slam: body_slam_init under Scorpion's number, then t_njsl3) --
 * grab, roll back, the victim kicked over its head -- as both references
 * do it (MUGEN Sp.st 1612 plays anim 25, Noob's throw; Trilogy HD 11544
 * binds the victim from in front of the shadow, over it, to behind it).
 * The binary's routines cannot run on the shadow as they stand:
 *   - t_grab_animation looks the grab up by the PART's character, and the
 *     shadow's part is not Noob's -- borrow_char_ani, as the run is;
 *   - do_ani_offset_xy places the victim from his own PROC's `him`, which
 *     is Noob -- so for each double step his `him` is the shadow's part;
 *   - t_flipped_pause waits on Noob's action, not the shadow's -- the
 *     victim is held by t_noob_held instead.
 * So the shadow walks t_njsl3's states itself, with the same calls in the
 * same order and the same rates (3; park 3; 3; park 8; 3). The victim then
 * flies back over the shadow and over Noob (Trilogy HD 11547: 2.5 forward,
 * 10 up, 0.375 gravity at its scale), lands behind him and takes the
 * binary's slam damage, Noob's (t_slam_damage). The shadow gets up and runs
 * on at 12 px (11545) until it is gone. */
void stop_a8(MK3OBJ *obj);
long tl_projectile_flight(MK3THREAD *thread);
long t_mframew(MK3THREAD *thread);
long t_flight(MK3THREAD *thread);
long t_slam_damage(MK3THREAD *thread);
long double_next_a9(MK3OBJ *obj);
long do_next_a9_frame(MK3OBJ *obj);
void get_his_char_ani(MK3OBJ *obj);
void takeover_him_sr(MK3OBJ *obj);
void xfer_to_thrown(MK3OBJ *obj);
void lights_on_slam(MK3OBJ *obj);
void ground_player(MK3OBJ *obj);
void grab_voice(MK3OBJ *obj);
void throw_voice(MK3OBJ *obj);
extern uint8_t ochar_slammed_anis[];       /* 0x0016726a */

#define NOOB_HELD_T0   0x5a0       /* t_noob_held's tokens: 0x5a0 + ticks */
#define NOOB_HELD_MAX  90
#define NOOB_RUN_T0    0x6a0       /* the shadow's run off: 0x6a0 + ticks */
#define NOOB_RUN_MAX   45

/* The victim, held while the shadow throws him: the binary's
 * t_flipped_pause, waiting not on an action but until the shadow hands him
 * to his flight (xfer_to_thrown takes his thread over). If it never does
 * -- the shadow gone -- he is let go after 90 ticks, as t_flipped_pause
 * lets go: grounded, back to fighting. */
static long t_noob_held(MK3THREAD *thread)
{
    MK3OBJ  *obj   = (MK3OBJ *)thread->proc;
    uint32_t token = *mk3_frame(thread, thread->frame + 1);

    if (token == 0) {
        lights_on_slam(obj);
        token = NOOB_HELD_T0;
    } else if (token < NOOB_HELD_T0 || token > NOOB_HELD_T0 + NOOB_HELD_MAX)
        return -3;

    if (token < NOOB_HELD_T0 + NOOB_HELD_MAX) {
        *mk3_frame(thread, thread->frame + 1) = token + 1;
        thread->fieldfc = 1;
        return 1;
    }
    ground_player(obj);
    return mk3_install(thread, (MK3THREADFUNC)t_local_reaction_exit);
}

/* The victim's flight: t_thrown_by_nj's four numbers and t_flight, on the
 * animation the throw left him in (xfer_to_thrown put it in 0x40), aimed
 * back toward Noob -- 0x1c goes to away_x_vel, so negative is toward him --
 * and high (Trilogy HD 11547), then t_slam_damage, which hands him to
 * t_land_on_my_back. */
static long t_noob_thrown(MK3THREAD *thread)
{
    MK3OBJ  *obj   = (MK3OBJ *)thread->proc;
    uint32_t token = *mk3_frame(thread, thread->frame + 1);

    if (token == 0) {
        obj->field1c = (uint32_t)-0x48000;     /* 4.5 px toward Noob */
        obj->field20 = (uint32_t)-0xa0000;     /* 10 up */
        obj->field24 = 0x6000;                 /* 0.375 */
        obj->field28 = 6;

        *mk3_frame(thread, thread->frame + 1) = 0x5f0;
        thread->frame = thread->frame + 1;
        mk3_frame(thread, thread->frame)[1] = (uint32_t)(uintptr_t)t_flight;
        *mk3_frame(thread, thread->frame + 1) = 0;
        return 0;
    }
    if (token != 0x5f0)
        return -3;
    return mk3_install(thread, (MK3THREADFUNC)t_slam_damage);
}

/* double_next_a9 with the victim placed from the shadow: his PROC's `him`
 * is the shadow's part for the one call (do_ani_offset_xy), then Noob's
 * again. Answers as double_next_a9 does -- 0 when his animation is done. */
static long noob_double_step(MK3OBJ *obj)
{
    MK3OBJPROC *his = obj->field00->field00->field00;
    uint32_t    saved = his->him;
    long        r;

    his->him = (uint32_t)(uintptr_t)obj->field08;
    r = double_next_a9(obj);
    his->him = saved;
    return r;
}

static long noob_push(MK3THREAD *thread, uint32_t back, MK3THREADFUNC f)
{
    *mk3_frame(thread, thread->frame + 1) = back;
    thread->frame = thread->frame + 1;
    mk3_frame(thread, thread->frame)[1] = (uint32_t)(uintptr_t)f;
    *mk3_frame(thread, thread->frame + 1) = 0;
    return 0;
}

static long noob_park(MK3THREAD *thread, uint32_t back, uint32_t n)
{
    *mk3_frame(thread, thread->frame + 1) = back;
    thread->fieldfc = n;
    return (long)n;
}

static long t_noob_clone_proc(MK3THREAD *thread)
{
    MK3OBJ  *obj   = (MK3OBJ *)thread->proc;
    uint32_t token = *mk3_frame(thread, thread->frame + 1);

    if (token == 0) {
        obj->field40 = 0x46;
        obj->field1c = NOOB_SAIBOT;
        borrow_char_ani(obj);

        obj->field1c = 0xa0000;
        obj->field20 = 3;
        set_proj_vel(obj);

        obj->field48 = NOOB_CLONE_STK;
        return noob_push(thread, 0xd1, (MK3THREADFUNC)tl_projectile_flight);
    }

    if (token == 0xd1) {
        /* the hit: body_slam_init's work, for the shadow. The victim's
         * slammed animation (Scorpion's entry, as t_noob_slam borrows it)
         * into 0x48, him in 0xa10, the grab for the shadow, and the victim
         * taken over and held. */
        stop_a8(obj->field08);
        grab_voice(obj);

        /* Noob waits in his move until his shadow is up again
         * (tl_do_noob_shadow, 0xd7): his move's end, t_local_reaction_exit,
         * restarts the shadow's thread on t_self_terminate, and the
         * throw would stop half way with the victim held in the air. */
        port_noob_shadow_busy[obj->field00->field08 & 1] = 1;

        obj->field40 = ochar_slammed_anis[0x12];
        get_his_char_ani(obj);
        obj->field48 = obj->field40;
        obj->a10 = obj->field00->him;

        obj->field40 = 0x23;
        obj->field1c = NOOB_SAIBOT;
        borrow_char_ani(obj);

        obj->field38 = (uint32_t)(uintptr_t)t_noob_held;
        takeover_him_sr(obj);

        obj->field1c = 3;                       /* t_njsl3: the grab */
        return noob_push(thread, 0xd2, (MK3THREADFUNC)t_mframew);
    }
    if (token == 0xd2)
        return noob_park(thread, 0xd3, 3);
    if (token == 0xd3)
        throw_voice(obj);
    if (token == 0xd3 || token == 0xd4) {
        /* t_double_mframew, the victim placed from the shadow */
        if (noob_double_step(obj) != 0)
            return noob_park(thread, 0xd4, 3);

        obj->field38 = (uint32_t)(uintptr_t)t_noob_thrown;
        xfer_to_thrown(obj);
            return noob_park(thread, 0xd5, 8);
    }
    if (token == 0xd5) {
        obj->field1c = 3;                       /* up again */
        return noob_push(thread, 0xd6, (MK3THREADFUNC)t_mframew);
    }
    if (token == 0xd6) {
        port_noob_shadow_busy[obj->field00->field08 & 1] = 0;
        /* and away, running on (Trilogy HD 11545) */
        obj->field40 = 0x46;
        obj->field1c = NOOB_SAIBOT;
        borrow_char_ani(obj);
        obj->field1c = 0xc0000;
        obj->field20 = 3;
        set_proj_vel(obj);
        token = NOOB_RUN_T0;
    }
    if (token >= NOOB_RUN_T0 && token < NOOB_RUN_T0 + NOOB_RUN_MAX) {
        do_next_a9_frame(obj);
        return noob_park(thread, token + 3, 3);
    }
    if (token >= NOOB_RUN_T0 + NOOB_RUN_MAX && token < NOOB_RUN_T0 + NOOB_RUN_MAX + 3) {
        port_noob_shadow_out[obj->field00->field08 & 1] = 0;
        return mk3_install(thread, (MK3THREADFUNC)tl_delete_proj_and_die);
    }
    return -3;
}

static long tl_do_noob_shadow(MK3THREAD *thread)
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

        obj->field1c = 0x00020003;  /* 338, 339 at 3 ticks */
        *mk3_frame(thread, frame + 1) = 0xd5;
        thread->frame = thread->frame + 1;
        mk3_frame(thread, thread->frame)[1] =
            (uint32_t)(uintptr_t)t_animate_a0_frames;
        *mk3_frame(thread, thread->frame + 1) = 0;
        return 0;
    }

    if (token == 0xd5) {
        noob_sound("noob_shadow");

        obj->field1c = 0;           /* the shadow leaves from Noob himself */
        obj->field20 = 0;
        obj->field30 = obj->field00->slave;
        adjust_xy_a5(obj);

        obj->field38 = (uint32_t)(uintptr_t)t_noob_clone_proc;
        port_noob_shadow_out[obj->field00->field08 & 1] = 1;
        create_proj_proc(obj);

        *mk3_frame(thread, frame + 1) = 0xd6;
        thread->fieldfc = 12;
        return 12;
    }

    if (token == 0xd6) {
        obj->field40 = 0x11;
        obj->field1c = 3;
        *mk3_frame(thread, frame + 1) = 0xd7;
        thread->frame = thread->frame + 1;
        mk3_frame(thread, thread->frame)[1] =
            (uint32_t)(uintptr_t)t_backwards_ani2;
        *mk3_frame(thread, thread->frame + 1) = 0;
        return 0;
    }

    /* held in his last pose while his shadow throws (see
     * t_noob_clone_proc), 120 ticks at most */
    if (token == 0xd7 && port_noob_shadow_busy[obj->field00->field08 & 1])
        token = 0xd8;
    if (token >= 0xd8 && token < 0xd8 + 120
        && port_noob_shadow_busy[obj->field00->field08 & 1]) {
        *mk3_frame(thread, frame + 1) = token + 1;
        thread->fieldfc = 1;
        return 1;
    }
    if (token != 0xd7 && (token < 0xd8 || token > 0xd8 + 120))
        return -3;
    port_noob_shadow_busy[obj->field00->field08 & 1] = 0;
    return mk3_install(thread, (MK3THREADFUNC)t_local_reaction_exit);
}

static long t_do_noob_shadow(MK3THREAD *thread)
{
    if (*mk3_frame(thread, thread->frame + 1) != 0)
        return -3;
    return mk3_push_handler(thread, (MK3THREADFUNC)tl_do_noob_shadow);
}

/* sm_lk_hpc's first entry (Liu Kang's F,F,HP fireball, 0x16d92c) word for
 * word, the handler ours */
static uint32_t sm_noob_hpc[19] = {
    0x20010, 0x201000, 0x1, 0x0, 0x0 /* t_do_noob_shadow */, 0x1a,
    0x9, 0x9, 0x0, 0x0, 0x0, 0x0,
    0x8, 0x8, 0x0, 0x0, 0x0, 0x0,
    0x0,
};

static long noob_hp_close(MK3OBJ *obj, uint32_t arg)
{
    return secret_move_search(obj, arg, sm_noob_hpc);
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
static uint32_t noob_clone_stk[7];
static uint32_t noob_slam_stk[7];

/* The shadow's strike: the same ninja strike (box and block reaction) with
 * reaction 0x32, _t_r_zoom -- the victim held, waiting, as Stryker's charge
 * holds him for its throw (tl_do_swat_zoom) -- and no damage: the throw's
 * slam does it (t_slam_damage, ochar_slam_damage[Noob] = 37). Asked for by
 * the index NOOB_CLONE_STK, which no row has; 0 for anything else. */
extern uint32_t *P32 strike_tables[];       /* 0x00169fbc */

uint32_t port_noob_strike_index(uint32_t chr, uint32_t idx)
{
    const uint32_t *e;

    if (chr != NOOB_SAIBOT || idx != NOOB_CLONE_STK)
        return 0;
    e = (const uint32_t *)(uintptr_t)strike_tables[chr][0x19];
    memcpy(noob_clone_stk, e, sizeof noob_clone_stk);
    noob_clone_stk[4] = (e[4] & ~0xff00u) | (0x32u << 8);
    noob_clone_stk[5] = 0;
    /* the box's reach: the zap's 0x6d px ahead of a projectile drawn as a
     * cloud there; the shadow is drawn where it is, so it must touch */
    noob_clone_stk[0] = 0x30u;
    return (uint32_t)(uintptr_t)noob_clone_stk;
}

uint32_t port_noob_strike(uint32_t chr, uint32_t stk)
{
    const uint32_t *e;

    if (chr != NOOB_SAIBOT || stk == 0)
        return stk;
    e = (const uint32_t *)(uintptr_t)stk;
    /* the ninjas' teleport strike (row 0x17, 0x169d20: box 0x4c,0x11,0x36,
     * 0x2a, reaction 0x73 _t_r_scorp_tele, damage 15 and 4): Noob's Teleport
     * Slam. MUGEN (Sp.st 1631..1643) hits for 20 and slams for 160 of 1000:
     * 30 of 166 here, the chip kept; the victim slammed (t_r_noob_slam). */
    if (e[0] == 0x4c && e[1] == 0x11 && e[2] == 0x36 && e[3] == 0x2a
        && (e[4] & 0xff00) == 0x7300) {
        memcpy(noob_slam_stk, e, sizeof noob_slam_stk);
        noob_slam_stk[4] = (e[4] & ~0xff00u) | (NOOB_SLAM_REACTION << 8);
        noob_slam_stk[5] = 0x1e04u;
        return (uint32_t)(uintptr_t)noob_slam_stk;
    }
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

long t_flight(MK3THREAD *thread);
long t_land_on_my_back(MK3THREAD *thread);

/* Port, not in the binary: the Teleport Slam's victim. Scorpion's teleport
 * strike (t_sctele_calla_2) carries Noob in; MUGEN's catch (Sp.st 1640..1643)
 * lifts the victim and drops him on the floor: shake, sound, screen shake
 * (6 for 16 ticks). Here the binary's pieces: t_r_scorp_tele's hit (sound,
 * shake) and t_reaction_start, a flight straight up and down on the
 * knockdown (t_flight, 0x1e) heavier than a jump's (8 up, 0.75 a tick),
 * then the landing shaken and t_land_on_my_back. */
void shake_a11(MK3OBJ *obj);

static long t_r_noob_slam(MK3THREAD *thread)
{
    MK3OBJ *obj = (MK3OBJ *)thread->proc;
    uint32_t token = *mk3_frame(thread, thread->frame + 1);

    if (token == 0xe90) {
        obj->field48 = 0x30003;
        shake_a11(obj);
        rsnd_react_voice(obj);
        obj->field40 = 0x1e;            /* SCKNOCKDOWN */
        obj->field1c = 0;
        obj->field20 = 0xfff80000u;     /* -8.0 */
        obj->field24 = 0xc000u;         /* 0.75 */
        obj->field28 = 5;
        *mk3_frame(thread, thread->frame + 1) = 0xe92;
        thread->frame = thread->frame + 1;
        mk3_frame(thread, thread->frame)[1] = (uint32_t)(uintptr_t)t_flight;
        *mk3_frame(thread, thread->frame + 1) = 0;
        return 0;
    }
    if (token == 0xe92) {
        obj->field48 = 0x60010;
        shake_a11(obj);
        rsnd_func(obj, 0xa);
        return mk3_install(thread, (MK3THREADFUNC)t_land_on_my_back);
    }
    if (token != 0)
        return -3;
    rsnd_func(obj, 0xa);
    obj->field30 = 0;
    obj->field34 = 0;
    obj->field38 = 0;
    *mk3_frame(thread, thread->frame + 1) = 0xe90;
    thread->frame = thread->frame + 1;
    mk3_frame(thread, thread->frame)[1] = (uint32_t)(uintptr_t)t_reaction_start;
    *mk3_frame(thread, thread->frame + 1) = 0;
    return 0;
}

uint32_t port_noob_reaction(uint32_t idx, uint32_t fn)
{
    if (idx == NOOB_SLAM_REACTION)
        return (uint32_t)(uintptr_t)t_r_noob_slam;
    if (idx == NOOB_REACTION)
        return (uint32_t)(uintptr_t)t_r_noob_disabler;
    return fn;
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
    sm_noob_hpc[4] = (uint32_t)(uintptr_t)t_do_noob_shadow;

    ochar_lp_close[NOOB_SAIBOT]     = (uint32_t)(uintptr_t)noob_lp_close;
    ochar_hp_close[NOOB_SAIBOT]     = (uint32_t)(uintptr_t)noob_hp_close;
    ochar_up[NOOB_SAIBOT]           = (uint32_t)(uintptr_t)noob_up;
    ochar_elbow_combos[NOOB_SAIBOT] = (uint32_t)(uintptr_t)ct_scorp_elbow2;
    ochar_knee_combos[NOOB_SAIBOT]  = (uint32_t)(uintptr_t)ct_scorp_knee2;
}
