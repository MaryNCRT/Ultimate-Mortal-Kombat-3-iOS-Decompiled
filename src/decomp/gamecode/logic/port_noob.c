#include <stdio.h>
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
 *      Teleport Slam   D, U        t_do_noob_tele (MUGEN's), on Kung Lao's D,U table
 *      Kombos                      his own trees (MUGEN's), noob_kombos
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
extern uint32_t ct_scorp_knee3[];          /* 0x0016588c: LK, then knee4 */
extern uint32_t ct_scorp_rhouse[];         /* 0x0016585c: HK, the roundhouse */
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
void port_noob_fx_curse(int owner);
long lime_port_sound(const char *name);
void lime_port_stop_sound(long h);         /* runtime/lime_menu.c */
void limePlaySound(long h, float v, float p, long f);
extern int   Settings[10];
extern float MusicVol[];

/* Which of a side's Noob projectiles is out: his shadow (1) or the
 * Disabler's cloud (0). The draw (GameCode.c) shows the one and hides the
 * other, and frames do not tell them apart: the shadow's grab plays his
 * throw's frames, 338..340, the cloud's own. */
int port_noob_shadow_out[2];

static void noob_sound_v(const char *name, int scale)
{
    float v;

    if (Settings[3] == 0)
        return;
    v = MusicVol[Settings[3]] / 100.0f * (float)scale / 100.0f;
    limePlaySound(lime_port_sound(name), v > 1.0f ? 1.0f : v, 1.0f, 0);
}

extern int port_noob_fx_hold;

/* the finishers' sounds loaded before they start (in the fatality's
 * pause), so that none is first read from the disk while it plays */
static void noob_preload(const char *const *names)
{
    port_noob_fx_hold = 0;              /* none left over from before */
    for (; *names; names++)
        lime_port_sound(*names);
}

static const char *const noob_slam_sounds[] = {
    "noob_teleport", "noob_catch", "noob_slam_hit", "noob_slam",
    "noob_slam_up", "noob_remains", NULL
};
static const char *const noob_storm_sounds[] = {
    "noob_disabler", "noob_storm_loop", "noob_storm_thunder",
    "noob_storm_strike", "noob_storm_crackle", NULL
};

/* a MUGEN playsnd: volumescale 100 unless said */
static void noob_sound(const char *name)
{
    noob_sound_v(name, 100);
}

static int noob_cloud_took[2];          /* the cloud struck, not blocked */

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

    if (token != 0xc7 && (token < 0xca || token > 0xca + 20))
        return -3;

    if (token == 0xc7) {                /* his reaction says if it took him */
        noob_sound("noob_disabler_hit");
        *mk3_frame(thread, frame + 1) = 0xca;
        thread->fieldfc = 2;
        return 2;
    }
    /* blocked: it bounces off him, 11 back and 5 up a tick (Trilogy HD) */
    if (!noob_cloud_took[obj->field00->field08 & 1] && token < 0xca + 20) {
        MK3OBJ *me  = obj->field08;
        MK3OBJ *his = (MK3OBJ *)(uintptr_t)obj->field00->him;

        me->field18 = 0;
        me->field1c = 0;
        me->field20 = 0;
        me->field0c += MK3_FIELD0E_S(his) >= MK3_FIELD0E_S(me) ? 0xfff50000u : 0xb0000u;
        me->field10 -= 5u << 16;
        *mk3_frame(thread, frame + 1) = token + 1;
        thread->fieldfc = 1;
        return 1;
    }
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
    noob_cloud_took[obj->field00->field08 & 1] = 0;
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
 * on at 12 px (11545) until it is gone. Noob is free meanwhile: his shadow
 * is not his slave (tl_do_noob_shadow lets go of it). */
void stop_a8(MK3OBJ *obj);
long tl_projectile_flight(MK3THREAD *thread);
long t_mframew(MK3THREAD *thread);
long t_flight(MK3THREAD *thread);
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
 * and high (Trilogy HD 11547), then on his back. */
void damage_to_me(MK3OBJ *obj);
void rsnd_func(MK3OBJ *unused, uint32_t which);
long t_land_on_my_back(MK3THREAD *thread);

static long t_noob_thrown(MK3THREAD *thread)
{
    MK3OBJ  *obj   = (MK3OBJ *)thread->proc;
    uint32_t token = *mk3_frame(thread, thread->frame + 1);

    if (token == 0) {
        obj->field1c = (uint32_t)-0x28000;     /* 2.5 px toward Noob */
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
    /* the landing costs him 8 (the UMK3 web game's), not the slam's 37 */
    obj->field1c = 8;
    obj->a10     = 8;
    damage_to_me(obj);
    rsnd_func(obj, 0xa);
    return mk3_install(thread, (MK3THREADFUNC)t_land_on_my_back);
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

        /* and let go of: create_proj_proc leaves it as Noob's slave
         * (proc 0x64 / 0x68), and his move's end -- t_local_reaction_exit's
         * back_to_normal, delete_slave -- restarts his slave's thread on
         * t_self_terminate. The shadow lives on its own until
         * tl_delete_proj_and_die, and his next projectile is a fresh one. */
        obj->field00->field64 = 0;
        obj->field00->slave   = 0;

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

    if (token != 0xd7)
        return -3;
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
static uint32_t sm_noob_hpc[37] = {       /* and the babality's, at install */
    0x20010, 0x201000, 0x1, 0x0, 0x0 /* t_do_noob_shadow */, 0x1a,
    0x9, 0x9, 0x0, 0x0, 0x0, 0x0,
    0x8, 0x8, 0x0, 0x0, 0x0, 0x0,
    0x0,
};

static long noob_hp_close(MK3OBJ *obj, uint32_t arg)
{
    return secret_move_search(obj, arg, sm_noob_hpc);
}

/* Port, not in the binary: Noob's own Teleport Slam, after the MUGEN
 * character (Sp.st 1630..1643; var(57) there is the floor). The binary has
 * no teleport of Noob's -- D,U ran Scorpion's -- so this one is written from
 * MUGEN's states, 1:1 in pixels and ticks, with the binary's pieces for the
 * rest (animations, damage_to_me, t_land_on_my_back, take3):
 *   1630  up at -16 a tick, faster by 1 a tick, on his jump (0x16), until
 *         240 above the floor;
 *   1631  comes back from under the floor 60 behind the opponent (in front of
 *         him when his back is to a wall), turned to him: 200 under at tick
 *         0, 80 under at tick 1, up at 16, 0.9375 gravity above the floor,
 *         kept 60 from him for 6 ticks; at tick 3 the grab (0x23);
 *   1640  the catch: both 30 up, -4 then +2 a tick, the victim bound to him,
 *         until 80 under the floor;
 *   1642  both put 240 higher, falling +4 a tick to the floor;
 *   1643  160 of 1000 (27 of 166), the victim dropped, the screen shaken 6
 *         for 16 ticks, Noob back in control.
 * A blocked catch (1102, Noob bounced off) is not done: it always catches. */
long t_land_on_my_back(MK3THREAD *thread);
void damage_to_me(MK3OBJ *obj);
void shake_a11(MK3OBJ *obj);
void set_inviso(MK3OBJ *obj);
static int noob_gesture_frame(int gt);
void clear_inviso(MK3OBJ *obj);
void set_noedge(MK3OBJ *obj);
void clear_noedge(MK3OBJ *obj);
void air_init_special(MK3OBJ *obj);
void face_opponent(MK3OBJ *obj);
void take3(MK3OBJ *obj);
void rsnd_react_voice(MK3OBJ *obj);
void rsnd_func(MK3OBJ *unused, uint32_t which);
void get_char_ani(MK3OBJ *obj);

#define NOOB_TELE_DAMAGE 8              /* the UMK3 web game's */
#define NOOB_TELE_REACH  50             /* where he holds him, in pixels: Trilogy HD's snap */
#define NOOB_FATAL_SLAMS 10             /* Trilogy's hops, some 3 s of them */
#define NOOB_HOP_V       (16 << 16)     /* up at 16 a tick (Mary: higher, as Trilogy's) ... */
#define NOOB_HOP_DX      5              /* pixels a tick, across the stage */
#define NOOB_HOP_G       0x1c71c        /* ... falling 16/9: still 9 up, 9 down, some 72 high */

static struct {
    int32_t y, vy;                      /* 16.16, y down */
    int     phase, t, held, dropped, side, step;
    uint32_t flip0, hflip0;             /* the facing bits at the start */
    int     right0;                     /* he was right of Noob */
    int32_t reach;                      /* where the victim is held */
    int     fatal, slams, burst;        /* the fatality's: see below */
    int     voice;                      /* the victim's grunt, asked for */
    int32_t fx;                         /* his place through the hops */
    int hopdir;                         /* the fatality's hops: 1 / -1 */
} noob_tele[2];
static int noob_tele_fatal_req[2];      /* the next teleport is the fatality */

void set_nocol(MK3OBJ *obj);
void create_fx(MK3OBJ *obj);
void pounded_blood(MK3OBJ *obj);
void MKEvent_Add(long a, long b, long c, long d);
void death_blow_complete(MK3OBJ *obj);
void death_scream(MK3OBJ *obj);
long t_fatality_start_pause(MK3THREAD *thread);
long t_victory_animation(MK3THREAD *thread);
long t_wait_forever(MK3THREAD *thread);

/* The rise's trail: MUGEN's helper 1633 leaves explod 1703 every 3 ticks for
 * 12 (his last rising pose, dark, fading), Trilogy HD's after_image helper
 * (poderes.cns 11302) a frozen copy of his pose every 3 ticks. Here each is a
 * projectile with his body (create_proj_proc, as the Shadow Throw's shadow),
 * on his frame of the moment, drawn black (GameCode.c, port_noob_ghosts),
 * gone after 12 ticks. */
/* Noob's bursts asked to stay (Blood.c's event 24 takes one each) */
int port_noob_fx_hold;
int port_noob_ghosts[2];
int port_noob_tele_frame[2];            /* his frame while rising, or 0 */
static int noob_ghost_step[2];

static long t_noob_ghost_proc(MK3THREAD *thread)
{
    MK3OBJ  *obj   = (MK3OBJ *)thread->proc;
    uint32_t token = *mk3_frame(thread, thread->frame + 1);
    int      s     = obj->field00->field08 & 1;
    int      k;

    if (token == 0) {
        /* drawn on his frame of the moment (GameCode.c), as Trilogy HD's
         * after_image copies his pose; the jump only gives it something to
         * play */
        obj->field40 = 0x16;
        obj->field1c = NOOB_SAIBOT;
        borrow_char_ani(obj);
        for (k = 0; k <= noob_ghost_step[s]; k++)
            do_next_a9_frame(obj);
        *mk3_frame(thread, thread->frame + 1) = 0xec0;
        thread->fieldfc = 12;
        return 12;
    }
    if (token != 0xec0)
        return -3;
    if (port_noob_ghosts[s] > 0)
        port_noob_ghosts[s]--;
    return mk3_install(thread, (MK3THREADFUNC)tl_delete_proj_and_die);
}

static void noob_ghost(MK3OBJ *obj, int s)
{
    uint32_t a = obj->field1c, b = obj->field20, c = obj->field38;
    uint32_t d = obj->field30;
    MK3OBJ  *g;

    noob_ghost_step[s] = noob_tele[s].step;
    port_noob_ghosts[s]++;

    obj->field38 = (uint32_t)(uintptr_t)t_noob_ghost_proc;
    g = create_proj_proc(obj);          /* then put at him, as tl_do_robo_net */
    if (g != NULL) {
        obj->field1c = 0;
        obj->field20 = 0;
        obj->field30 = (uint32_t)(uintptr_t)g->field08;
        adjust_xy_a5(obj);
    }
    obj->field00->field64 = 0;          /* not his slave: see the shadow */
    obj->field00->slave   = 0;
    obj->field1c = a;
    obj->field20 = b;
    obj->field38 = c;
    obj->field30 = d;
}

static void noob_tele_place(MK3OBJ *o, int32_t x, int32_t y)
{
    o->field0c = (uint32_t)(x << 16);
    o->field10 = (uint32_t)y;
    o->field18 = 0;
    o->field1c = 0;
    o->field20 = 0;
}

/* Facing each other (MUGEN's turn and p2facing = 1): face_opponent did not
 * turn him here, so the parts' flip bits are set from the start's -- each
 * turned when the two have changed sides. Mary (2026-12-19): face to face
 * for the Teleport Slam too; 0.8.3 kept both facings for it, which left the
 * victim at Noob's back and his catch reaching away from him. */
static void noob_tele_face(int s, MK3OBJ *me, MK3OBJ *his, int32_t x,
                           int32_t hx)
{
    uint32_t turn = ((hx >= x) != noob_tele[s].right0) ? 0x10u : 0;

    me->field28  = (me->field28 & ~0x10u) | (noob_tele[s].flip0 ^ turn);
    his->field28 = (his->field28 & ~0x10u) | (noob_tele[s].hflip0 ^ turn);
}

static long noob_tele_park(MK3THREAD *thread, uint32_t token)
{
    *mk3_frame(thread, thread->frame + 1) = token;
    thread->fieldfc = 1;
    return 1;
}

/* the victim, held by Noob until he lets go on the floor */
static long t_r_noob_tele(MK3THREAD *thread)
{
    MK3OBJ  *obj   = (MK3OBJ *)thread->proc;
    uint32_t token = *mk3_frame(thread, thread->frame + 1);
    int      s     = (obj->field00->field08 & 1) ^ 1;   /* Noob's side */

    if (token == 0) {
        /* MUGEN 1641's 3,0 / 3,2 is only on coming back into it (the
         * fatality's bounces, below); the Teleport Slam's catch keeps the
         * binary's voice */
        if (!noob_tele[s].fatal)
            rsnd_react_voice(obj);
        /* held: the ninja throw's victim pose (ochar_slammed_anis, Scorpion's
         * entry, as t_noob_slam borrows it), frozen on its first frame --
         * Trilogy HD's 201 (AnimFreeze), MUGEN's 26 */
        obj->field40 = ochar_slammed_anis[0x12];
        get_char_ani(obj);
        do_next_a9_frame(obj);
        token = 0xea0;
    }
    if (token == 0xf90)                 /* the bounce is over */
        return mk3_install(thread, (MK3THREADFUNC)t_land_on_my_back);
    if (token == 0xf98) {               /* burst: Ermac's slam's end */
        ground_player(obj);
        return mk3_install(thread, (MK3THREADFUNC)t_wait_forever);
    }
    if (token < 0xea0 || token > 0xea0 + 1200)
        return -3;
    if (noob_tele[s].voice) {           /* 3055's targetstate 1641 again */
        noob_tele[s].voice = 0;
        rsnd_react_voice(obj);
    }
    if (noob_tele[s].fatal) {
        /* MUGEN 3056: on the sixth slam he bursts -- here the binary's own
         * burst, t_r_ermac_fatal_slam's end (inviso, fx 0x18, no collision,
         * grounded, waiting for good) */
        if (!noob_tele[s].burst && token < 0xea0 + 1200)
            return noob_tele_park(thread, token + 1);
        set_inviso(obj);
        obj->field1c = 0x18;
        port_noob_fx_hold++;            /* the remains stay on the floor */
        create_fx(obj);
        set_nocol(obj);
        death_scream(obj);              /* 3057's 4,1 */
        /* and its f5,35, played on each of its first 3 ticks: three at once */
        noob_sound("noob_remains");
        noob_sound("noob_remains");
        noob_sound("noob_remains");
        *mk3_frame(thread, thread->frame + 1) = 0xf98;
        thread->fieldfc = 3;
        return 3;
    }
    if (!noob_tele[s].dropped && token < 0xea0 + 240)
        return noob_tele_park(thread, token + 1);
    noob_tele[s].held = 0;
    clear_inviso(obj);
    ground_player(obj);
    obj->field1c = NOOB_TELE_DAMAGE;
    obj->a10     = NOOB_TELE_DAMAGE;
    damage_to_me(obj);
    obj->field48 = 0x40003;             /* 4 for 10 ticks: 3 flips of 3 */
    shake_a11(obj);
    rsnd_func(obj, 0xa);
    /* knocked off the floor and away (Trilogy HD 12546: -3, -10, then
     * the fall), on the knockdown */
    obj->field40 = 0x1e;                /* SCKNOCKDOWN */
    obj->field1c = 0x30000;             /* away from Noob */
    obj->field20 = 0xfff60000u;         /* -10 */
    obj->field24 = 0x8000;              /* 0.5 */
    obj->field28 = 5;
    *mk3_frame(thread, thread->frame + 1) = 0xf90;
    thread->frame = thread->frame + 1;
    mk3_frame(thread, thread->frame)[1] = (uint32_t)(uintptr_t)t_flight;
    *mk3_frame(thread, thread->frame + 1) = 0;
    return 0;
}

static long t_do_noob_tele(MK3THREAD *thread)
{
    MK3OBJ  *obj   = (MK3OBJ *)thread->proc;
    MK3OBJ  *me    = obj->field08;
    MK3OBJ  *his   = (MK3OBJ *)(uintptr_t)obj->field00->him;
    MK3OBJ  *vic   = obj->field00->field00;
    uint32_t token = *mk3_frame(thread, thread->frame + 1);
    int      s     = obj->field00->field08 & 1;
    int32_t  g     = (int32_t)(int16_t)obj->field00->field40 << 16;
    int32_t  x     = MK3_FIELD0E_S(me);
    int32_t  hx    = MK3_FIELD0E_S(his);
    int      k;

    if (token == 0xd90) {               /* the fatality's end */
        death_blow_complete(obj);
        return mk3_install(thread, (MK3THREADFUNC)t_victory_animation);
    }
    if (token == 0xd95) {               /* the Teleport Slam's: landed */
        ground_player(obj);
        return mk3_install(thread, (MK3THREADFUNC)t_local_reaction_exit);
    }
    if (token == 0) {
        memset(&noob_tele[s], 0, sizeof noob_tele[s]);
        noob_tele[s].fatal = noob_tele_fatal_req[s];
        noob_tele_fatal_req[s] = 0;
        air_init_special(obj);
        set_noedge(obj);
        obj->field1c = 0xc;
        if (noob_tele[s].fatal)
            noob_sound("noob_teleport");    /* MUGEN 3050's 20,35 */
        else
            ochar_sound(obj);
        /* the look is Trilogy HD's: its 54120 rising (24-4500..4505 at 1,
         * 2, 2, 2, 2 and 6 ticks), its 54121 / 54122 catching (24-4505 for
         * 3, then 57-4500..4503 at 2 a frame, the last held). Those poses are
         * his frames 341..346, 338 and 187, 267, 268 (Players.c,
         * port_noob_tele_poses) and the draw shows them (GameCode.c,
         * port_noob_tele_frame); no animation of his names them, so the
         * jump (0x16) runs underneath */
        /* the fatality stands where he is (Trilogy's, his arm raised up);
         * only the Teleport Slam jumps */
        if (!noob_tele[s].fatal) {
            obj->field40 = 0x16;
            get_char_ani(obj);
            port_noob_tele_frame[s] = 341;
            do_next_a9_frame(obj);
        } else
            port_noob_tele_frame[s] = 338;
        noob_tele[s].y  = (int32_t)me->field10;
        noob_tele[s].vy = -0x98000;     /* 9.5, and 0.5 more each tick */
        noob_tele[s].phase = 1630;
        noob_tele[s].flip0  = me->field28 & 0x10;
        noob_tele[s].hflip0 = his->field28 & 0x10;
        noob_tele[s].right0 = hx >= x;
        token = 0xe00;
    }
    if (token < 0xe00 || token > 0xe00 + 1200)
        return -3;
    noob_tele[s].t++;

    switch (noob_tele[s].phase) {
    case 1630:
        if (noob_tele[s].fatal) {
            int mt = noob_tele[s].t - 1;

            /* on his feet, his own teleport's start (the rise poses 341..346,
             * 1, 2, 2, 2, 2 ticks, then 346 held), then at once beside the
             * victim. The arm raised to the sky is the storm's gesture only
             * (Mary, 2026-12-11), and MUGEN 3050's rise out of sight had him
             * gone for some 15 ticks. */
            int k2 = (mt + 1) / 2;

            noob_tele[s].y = g;
            port_noob_tele_frame[s] = 341 + (k2 > 5 ? 5 : k2);
            noob_tele_place(me, x, noob_tele[s].y);
            if (mt >= 16) {
                noob_tele[s].phase = 1631;
                noob_tele[s].t = -1;
            }
            break;
        }
        noob_tele[s].y += noob_tele[s].vy;
        noob_tele[s].vy -= 0x8000;
        k = (noob_tele[s].t + 1) / 2;   /* 1, 2, 2, 2, 2, then held */
        port_noob_tele_frame[s] = 341 + (k > 5 ? 5 : k);
        noob_tele_place(me, x, noob_tele[s].y);
        if (noob_tele[s].t % 3 == 0 && noob_tele[s].t <= 12)
            noob_ghost(obj, s);
        if (noob_tele[s].t >= 15) {
            noob_tele[s].phase = 1631;
            noob_tele[s].t = -1;
        }
        break;
    case 1631: {
        int32_t lo = *(const int32_t *)(G_BYTES + 0x468);
        int32_t hi = lo + 0x18f;
        int     dir;

        if (noob_tele[s].t == 0) {
            /* the far side of him, or the near one when his back is to a wall */
            int off = noob_tele[s].fatal ? 60 : 50;

            dir = hx >= x ? 1 : -1;
            if (hx + dir * off < lo + 20 || hx + dir * off > hi - 20)
                dir = -dir;
            x = hx + dir * off;
            /* Trilogy HD: from 60 under the floor, at 9.5 */
            /* the fatality's: there at once, on the floor beside him
             * (Trilogy's), not out of the floor */
            noob_tele[s].y = noob_tele[s].fatal ? g : g + (60 << 16);
            noob_tele[s].vy = noob_tele[s].fatal ? 0 : -0x98000;
            noob_tele_place(me, x, noob_tele[s].y);
            if (!noob_tele[s].fatal)
                set_inviso(obj);
            noob_tele_face(s, me, his, x, hx);
            break;
        }
        if (noob_tele[s].t == 1) {
            noob_tele[s].y += noob_tele[s].vy;
            clear_inviso(obj);
            /* MUGEN's 1701 / Trilogy HD's 54121: reaching up, the grab's
             * first frame (0x23, his throw) */
            obj->field40 = 0x23;
            get_char_ani(obj);
            do_next_a9_frame(obj);
            port_noob_tele_frame[s] = 346;  /* 54121: 24-4505 for 3 */
        } else {
            noob_tele[s].y += noob_tele[s].vy;
            if (noob_tele[s].fatal) {
                if (noob_tele[s].y < g)
                    noob_tele[s].vy += 0xf000;      /* 0.9375 */
            } else if (noob_tele[s].t >= 3)
                noob_tele[s].vy += 0x8000;
        }
        if (noob_tele[s].t < 12) {
            dir = x >= hx ? 1 : -1;
            x = hx + dir * (noob_tele[s].fatal ? 60 : 50);
        }
        noob_tele_place(me, x, noob_tele[s].y);
        noob_tele_face(s, me, his, x, hx);
        /* the Teleport Slam's: as he comes up out of the floor beside him */
        if (noob_tele[s].fatal ? noob_tele[s].t == 3
                               : noob_tele[s].t >= 3 && noob_tele[s].y <= g) {
            port_noob_tele_frame[s] = 338;  /* then 57-4500, the guard */
            /* caught: 1640 / 1641 */
            noob_tele[s].held = 1;
            if (noob_tele[s].fatal)
                noob_sound("noob_catch");   /* 3051's hitsound, MKP 5,141 */
            /* held in his hands, ahead of him: MUGEN binds at 0,0 and its
             * sprites' axes put the victim in them; these models stand on
             * their feet, so the victim is set the grab's reach ahead */
            noob_tele[s].reach = (hx >= x ? 1 : -1) * NOOB_TELE_REACH;
            obj->field38 = (uint32_t)(uintptr_t)t_r_noob_tele;
            take3(obj);
            /* MUGEN 3052, the fatality's catch: up at 6, 1 forward a
             * tick, falling 3 a tick. The Teleport Slam's goes on up as he
             * was, falling 0.5 a tick (Trilogy HD) */
            if (noob_tele[s].fatal) {
                noob_tele[s].y  = g - (30 << 16);
                noob_tele[s].vy = -6 << 16;
            }
            noob_tele[s].phase = 1640;
            noob_tele[s].t = 0;
            noob_tele_place(me, x, noob_tele[s].y);
            noob_tele_place(his, x + noob_tele[s].reach, noob_tele[s].y + (15 << 16));
        }
        break;
    }
    case 1640:
        /* Trilogy HD's 54122: 57-4501..4503, 2 ticks each, the last held
         * through the drop */
        k = (noob_tele[s].t - 1) / 2;   /* 1640's ticks count from 1 */
        port_noob_tele_frame[s] = k <= 0 ? 187 : k == 1 ? 267 : 268;
        noob_tele[s].y += noob_tele[s].vy;
        if (noob_tele[s].t > 1)
            noob_tele[s].vy += noob_tele[s].fatal ? 3 << 16 : 0x8000;
        if (noob_tele[s].fatal)
            x += noob_tele[s].reach > 0 ? 1 : -1;
        if (noob_tele[s].fatal && noob_tele[s].vy > 0 && noob_tele[s].y >= g) {
            /* Mortal Kombat Trilogy's: he keeps him in his hands and they
             * hop on the floor, slammed each time -- always in sight, no
             * drop from over the screen */
            noob_tele[s].y = g;
            noob_tele[s].fx = x;        /* kept: the push between the two
                                         * fighters would walk him back */
            noob_tele_place(me, x, g);
            noob_tele_place(his, x + noob_tele[s].reach, g);
            noob_tele[s].phase = 3054;
            noob_tele[s].t = 0;
            break;
        }
        noob_tele_place(me, x, noob_tele[s].y);
        noob_tele_place(his, x + noob_tele[s].reach, noob_tele[s].y + (15 << 16));
        if (noob_tele[s].vy > 0 && noob_tele[s].y >= g + (80 << 16)) {
            /* under the floor, and in from over the screen as fast (3053:
             * 320 higher, from rest) */
            if (noob_tele[s].fatal) {
                noob_tele[s].y -= 320 << 16;
                noob_tele[s].vy = 0;
            } else {
                rsnd_func(obj, 0xa);
                noob_tele[s].y = g - (240 << 16);
            }
            noob_tele[s].phase = 1642;
            noob_tele[s].t = 0;
        }
        break;
    case 1642:
        noob_tele[s].vy += noob_tele[s].fatal ? 3 << 16 : 0x8000;
        noob_tele[s].y += noob_tele[s].vy;
        if (noob_tele[s].y >= g) {
            noob_tele[s].y = g;
            noob_tele_place(me, x, g);
            noob_tele_place(his, x + noob_tele[s].reach, g);
            if (noob_tele[s].fatal) {   /* MUGEN 3054 */
                noob_tele[s].phase = 3054;
                noob_tele[s].t = 0;
                break;
            }
            noob_tele[s].dropped = 1;   /* 1643 */
            noob_tele[s].phase = 1643;
            break;
        }
        noob_tele_place(me, x, noob_tele[s].y);
        noob_tele_place(his, x + noob_tele[s].reach, noob_tele[s].y + (15 << 16));
        break;
    case 3054:
        {   /* held together: Noob where the victim is (see 3055) */
            int32_t hxa = (int32_t)his->field0c >> 16;

            if (hxa != noob_tele[s].fx + noob_tele[s].reach)
                noob_tele[s].fx = hxa - noob_tele[s].reach;
        }
        x = noob_tele[s].fx;
        /* the fatality's slam on the floor (MUGEN 3054's sounds, Trilogy's
         * look): after the tenth he bursts (3056), else after 3 ticks both
         * hop up again (3055) */
        /* t 1 is 3054's time 0 */
        if (noob_tele[s].t == 1) {
            noob_tele[s].slams++;
            /* Trilogy's slams: blood off him as each lands (pounded_blood,
             * blood type 1); no white flash and no screen shake, which
             * MUGEN's 3054 has and Trilogy does not */
            noob_sound_v("noob_slam_hit", 80);  /* f5,0, volumescale 80 */
            pounded_blood(vic);
        }
        if (noob_tele[s].t == 2) {
            noob_sound_v("noob_slam", 200);     /* 30,12 at time 1, 200 */
            if (noob_tele[s].slams >= NOOB_FATAL_SLAMS) {
                noob_tele[s].burst = 1;
                noob_tele[s].held = 0;
                noob_tele[s].phase = 3056;
                noob_tele[s].t = 0;
                port_noob_tele_frame[s] = 0;
                clear_noedge(obj);
                ground_player(obj);
                /* 3056: crouched over the remains (his action 11) for 30
                 * ticks -- the duck, as t_joy_duck_entry takes it, two
                 * frames in */
                obj->field40 = 4;
                get_char_ani(obj);
                obj->field40 = obj->field40 + 8;
                do_next_a9_frame(obj);
                break;
            }
        }
        noob_tele_place(me, x, g);
        noob_tele_place(his, x + noob_tele[s].reach, g);
        if (noob_tele[s].t >= 4) {      /* selfstate 3055 at time 3 */
            /* MUGEN 3055: up at -12, 1 forward a tick, gravity 0.5 n; the
             * victim put in 1641 again, his grunt (3,0 or 3,2) */
            noob_tele[s].phase = 3055;
            noob_tele[s].t = 0;
            noob_tele[s].y = g;
            noob_tele[s].vy = -NOOB_HOP_V;
            noob_tele[s].voice = 1;
            noob_sound("noob_slam_up");             /* f5,15 */
        }
        break;
    case 3055: {
        /* a short hop, some 18 ticks from floor to floor as Trilogy's,
         * carrying him across the stage (Trilogy's, and MUGEN 3055's 1
         * forward a tick): NOOB_HOP_DX a tick toward the victim's side, and
         * no further than the stage's end -- there they hop in place, the
         * victim still in his hands (Mary: he let go when they turned) */
        int32_t lo = *(const int32_t *)(G_BYTES + 0x468);
        int32_t hi = lo + 0x18f;
        int32_t nx, vx;

        /* where the victim really is: the engine stops a fighter at the
         * stage's edge, and Noob went on hopping without him (Mary) -- so
         * Noob follows the victim, never the other way round */
        {
            int32_t hxa = (int32_t)his->field0c >> 16;

            if (hxa != noob_tele[s].fx + noob_tele[s].reach)
                noob_tele[s].fx = hxa - noob_tele[s].reach;
        }
        if (noob_tele[s].hopdir == 0)   /* the first hop: toward the victim */
            noob_tele[s].hopdir = noob_tele[s].reach >= 0 ? 1 : -1;
        nx = noob_tele[s].fx + noob_tele[s].hopdir * NOOB_HOP_DX;
        vx = nx + noob_tele[s].reach;
        if ((noob_tele[s].hopdir < 0 && vx < lo + 40)
            || (noob_tele[s].hopdir > 0 && vx > hi - 40))
            nx = noob_tele[s].fx;
        noob_tele[s].fx = nx;
        x = nx;
        noob_tele[s].vy += NOOB_HOP_G;
        noob_tele[s].y += noob_tele[s].vy;
        if (noob_tele[s].vy > 0 && noob_tele[s].y >= g) {
            noob_tele[s].y = g;
            noob_tele[s].phase = 3054;
            noob_tele[s].t = 0;
        }
        noob_tele_place(me, x, noob_tele[s].y);
        noob_tele_place(his, x + noob_tele[s].reach, noob_tele[s].y + (15 << 16));
        break;
    }
    case 3056:
        /* the remains (3057): flashed white again 8 ticks on; he stands
         * at 30 (selfstate 0); FATALITY after the pause */
        /* t 1 is 3056's time 0; stands at 30 */
        if (noob_tele[s].t == 31) {
            obj->field40 = 0;
            get_char_ani(obj);
            do_next_a9_frame(obj);
        }
        if (noob_tele[s].t >= 0x50) {
            noob_tele[s].phase = 0;
            *mk3_frame(thread, thread->frame + 1) = 0xd90;
            thread->fieldfc = 1;
            return 1;
        }
        break;
    default:                            /* 1643: a hop back to his feet */
        port_noob_tele_frame[s] = 0;
        clear_inviso(obj);
        clear_noedge(obj);
        noob_tele[s].phase = 0;
        obj->field1c = 0x10000;         /* 1 away, 8 up, 0.375 (Trilogy HD) */
        obj->field20 = 0xfff80000u;
        obj->field24 = 0x6000;
        obj->field28 = 5;
        obj->field40 = 0x16;
        return noob_push(thread, 0xd95, (MK3THREADFUNC)t_flight);
    }
    (void)vic;
    if (token >= 0xe00 + 1200) {        /* never: a guard */
        port_noob_tele_frame[s] = 0;
        clear_noedge(obj);
        ground_player(obj);
        return mk3_install(thread, (MK3THREADFUNC)t_local_reaction_exit);
    }
    return noob_tele_park(thread, token + 1);
}

/* FATALITY 1, "Teleport Slams" (MUGEN Finishers.st 3000 / 3050..3057; the
 * character's D,D,U,Run, StrategyWiki's and MK Warehouse's too): after the
 * binary's fatality pause, his Teleport Slam, but the drop is 320 rather than
 * 240 and falls 3 a tick, and on the floor both bounce up and slam again --
 * six slams, each shaking the screen harder -- until the victim bursts.
 * Reached as every fatality is: run's table (ochar_run_close) through
 * secret_move_search, then t_do_fatality_1 and ochar_fatalities1[23]. MUGEN
 * allows it from 60 to 320 away. */
extern uint32_t ochar_run_close[];          /* 25 entries */
extern uint32_t ochar_fatalities1[];        /* 0x00166e68, 26 entries */
extern uint32_t ochar_fatality_distances[]; /* the drone's, low half fatality 1 */
void q_fatal_dist(MK3OBJ *obj);
long t_do_fatality_1(MK3THREAD *thread);

static long t_noob_fatal_slams(MK3THREAD *thread)
{
    MK3OBJ  *obj   = (MK3OBJ *)thread->proc;
    uint32_t token = *mk3_frame(thread, thread->frame + 1);

    if (token == 0xd80) {
        noob_tele_fatal_req[obj->field00->field08 & 1] = 1;
        return mk3_install(thread, (MK3THREADFUNC)t_do_noob_tele);
    }
    if (token != 0)
        return -3;
    noob_preload(noob_slam_sounds);
    *mk3_frame(thread, thread->frame + 1) = 0xd80;
    thread->frame = thread->frame + 1;           /* push a level */
    mk3_frame(thread, thread->frame)[1] =
        (uint32_t)(uintptr_t)t_fatality_start_pause;
    *mk3_frame(thread, thread->frame + 1) = 0;
    return 0;
}

static void q_noob_slam_fatal(MK3OBJ *obj)
{
    obj->field30 = 60;
    obj->field34 = 320;
    q_fatal_dist(obj);
}

/* Scorpion's run-close entry (sm_scorp_rc: F,F,D,U, newest first, then the
 * other facing), with D,D,U */
static uint32_t sm_noob_rc[19] = {
    0x40000, 0x400000, 0x2, 0x0 /* q_noob_slam_fatal */,
    0x0 /* t_do_fatality_2 */, 0x30,
    0x6, 0x7, 0x7, 0x0, 0x0, 0x0,
    0x6, 0x7, 0x7, 0x0, 0x0, 0x0,
    0x0,
};

static long noob_run_close(MK3OBJ *obj, uint32_t arg)
{
    return secret_move_search(obj, arg, sm_noob_rc);
}

/* ------------------------------------------------------------ FATALITY 2
 *
 * Port, not in the binary, after the MUGEN character's Finishers.st as the
 * other finishers are; the binary's pieces where it has them (the fatality
 * pause, takeover_him, the white flash, shake_a11, create_fx's burst,
 * t_post_sliced_up's halves, death_blow_complete, t_victory_animation). */
void takeover_him(MK3OBJ *obj);
void death_scream(MK3OBJ *obj);
void port_noob_fx_storm(int victim, int t);
extern uint32_t ochar_hk_close[];
extern uint32_t ochar_fatalities2[];        /* 0x00166ed0, 26 entries */
long t_do_fatality_2(MK3THREAD *thread);

static struct {
    int burst;                          /* the victim bursts now */
    int held;                           /* the victim is placed by Noob */
    int32_t vx;                         /* where (whole pixels) */
    int shake;                          /* the victim's own shake, on */
    int gone;                           /* the victim unseen (3155's 888) */
    int bursts, burst_done;             /* bursts asked for, and made */
    int burst_h;                        /* at this height (pixels) */
} noob_fin[2];

/* the victim of both: parked, shaking when asked (MUGEN 3154's posadd, -4
 * and back every 2 ticks), screaming 45 ticks in (3154's 4,1 at its 30, the
 * hit 15 after the cloud's birth), unseen when asked (3155), and bursting
 * as FATALITY 1's does -- or, the storm's, as often as asked and at the
 * cloud's height: 6907..6909 thrown up out of the cloud */
#define NOOB_FIN_V0 0x2100
static long t_r_noob_fin(MK3THREAD *thread)
{
    MK3OBJ  *obj   = (MK3OBJ *)thread->proc;
    MK3OBJ  *me    = obj->field08;
    uint32_t token = *mk3_frame(thread, thread->frame + 1);
    int      s     = (obj->field00->field08 & 1) ^ 1;   /* Noob's side */
    int32_t  g     = (int32_t)(int16_t)obj->field00->field40 << 16;
    int      n;

    if (token == 0xf99) {
        ground_player(obj);
        return mk3_install(thread, (MK3THREADFUNC)t_wait_forever);
    }
    if (token == 0)
        token = NOOB_FIN_V0;
    if (token < NOOB_FIN_V0 || token > NOOB_FIN_V0 + 1500)
        return -3;
    n = (int)(token - NOOB_FIN_V0);
    if (noob_fin[s].gone == 1) {
        noob_fin[s].gone = 2;
        me->field10 = (uint32_t)g;
        set_inviso(obj);
        set_nocol(obj);
    }
    if (noob_fin[s].bursts > noob_fin[s].burst_done) {
        noob_fin[s].burst_done++;
        me->field10 = (uint32_t)(g - (noob_fin[s].burst_h << 16));
        obj->field1c = 0x18;
        port_noob_fx_hold++;            /* the remains stay on the floor */
        create_fx(obj);
        me->field10 = (uint32_t)g;
    }
    if (noob_fin[s].burst) {
        set_inviso(obj);
        if (noob_fin[s].bursts == 0) {  /* the storm's are made */
            obj->field1c = 0x18;
            create_fx(obj);
        }
        set_nocol(obj);
        *mk3_frame(thread, thread->frame + 1) = 0xf99;
        thread->fieldfc = 3;
        return 3;
    }
    if (noob_fin[s].held)
        noob_tele_place(me, noob_fin[s].vx, g);
    if (noob_fin[s].shake)              /* 3154: down 4 and back, by 2s */
        me->field10 = (uint32_t)(g + ((n % 4) < 2 ? (4 << 16) : 0));
    if (n == 45)
        death_scream(obj);
    if (n >= 1500)
        n = 1499;
    *mk3_frame(thread, thread->frame + 1) = NOOB_FIN_V0 + n + 1;
    thread->fieldfc = 1;
    return 1;
}

static long noob_fin_end(MK3THREAD *thread, int s, uint32_t token, int t, int last)
{
    MK3OBJ *obj = (MK3OBJ *)thread->proc;

    if (t >= last) {
        death_blow_complete(obj);
        return mk3_install(thread, (MK3THREADFUNC)t_victory_animation);
    }
    (void)s;
    *mk3_frame(thread, thread->frame + 1) = token + 1;
    thread->fieldfc = 1;
    return 1;
}

/* FATALITY 2, "Storm Cloud" (Finishers.st 3100, 3150..3155; B,B,F,F,HK at
 * 100..320): Noob raises his arm to the sky -- his action 3120, 1100-4 held
 * 30 ticks -- then points it ahead (1100-0) to the end (noob_gesture_frame), and
 * a storm cloud comes down over the victim -- 200 over his feet to 75, 2 a
 * tick -- that sits on him and strikes with a lightning column (drawn by
 * Particles.c, port_noob_fx_storm, from MUGEN's sprites). 3150 counts from
 * the gesture: 20,34 at 26, the cloud born at 36 (animelem 5), the hit at 51
 * (the Clsn1 of animelem 8), him standing again at 320. Times below from the
 * cloud's birth t; T = t - 62 once it is down, as 3153 counts:
 *   the victim shaking from t 36 (3154's time 21), screaming at t 45, gone
 *   at T 50 (3154 at its 97 to 3155, anim 888, life to nothing);
 *   the screen shaken 3 at T 10 for 80, 6 at T 90 for 90, 12 at T 180;
 *   MUGEN's white flash at T 60, 120, 150, 178, 182 -- not here;
 *   sounds: 30,26 looped to T 180, 20,34 at T 160, 30,15 at T 30 and 60,
 *   the column's 30,28 at T 60, 30,27 every 7 ticks T 140..180;
 *   bones and meat (6907..6909) thrown out of the cloud T 150..180 -- here
 *   the binary's burst there, at T 150, 160 and 170;
 *   the cloud gone at T 182; FATALITY after the binary's pause. */
/* 3150's action 3120, by its time: 200-12 for 2 (the guard, 338), 1100-1, -3
 * for 2 each, -4 held 30, -3, -2, -1 for 5 each, then 1100-0 to the end --
 * Players.c's port_noob_arm_poses, frames 93 (-1), 173 (-2), 203 (-3),
 * 329 (-4), 333 (-0) */
/* Mary, 2026-12-11: the arm held straight ahead (333, MUGEN's 1100-0) looked
 * wrong -- Trilogy's Noob keeps his hand raised to the sky while the storm
 * works. So 329 is held to the end and the arm comes down (203, 173, 93)
 * just before he stands at 321. */
static int noob_gesture_frame(int gt)
{
    if (gt < 2)   return 338;
    if (gt < 4)   return 93;
    if (gt < 6)   return 203;
    if (gt < 306) return 329;
    if (gt < 311) return 203;
    if (gt < 316) return 173;
    return 93;
}

#define NOOB_STORM_T0   0x1d00
#define NOOB_STORM_HOLD 0x1c00
static long t_noob_fatal_storm(MK3THREAD *thread)
{
    MK3OBJ  *obj   = (MK3OBJ *)thread->proc;
    uint32_t token = *mk3_frame(thread, thread->frame + 1);
    int      s     = obj->field00->field08 & 1;
    int      t, T;

    if (token == 0) {
        noob_preload(noob_storm_sounds);
        return noob_push(thread, 0xdbf, (MK3THREADFUNC)t_fatality_start_pause);
    }
    if (token == 0xdbf) {
        memset(&noob_fin[s], 0, sizeof noob_fin[s]);
        token = NOOB_STORM_HOLD;
    }
    if (token >= NOOB_STORM_HOLD && token < NOOB_STORM_HOLD + 36) {
        port_noob_tele_frame[s] = noob_gesture_frame((int)(token - NOOB_STORM_HOLD));
        if (token == NOOB_STORM_HOLD + 26)
            noob_sound_v("noob_disabler", 200);     /* 20,34 at 26, 200 */
        *mk3_frame(thread, thread->frame + 1) = token + 1;
        thread->fieldfc = 1;
        return 1;
    }
    if (token == NOOB_STORM_HOLD + 36) {
        obj->field38 = (uint32_t)(uintptr_t)t_r_noob_fin;
        takeover_him(obj);
        token = NOOB_STORM_T0;
    }
    if (token < NOOB_STORM_T0 || token > NOOB_STORM_T0 + 600)
        return -3;
    t = (int)(token - NOOB_STORM_T0);
    T = t - 62;
    if (t < 321 - 36)
        port_noob_tele_frame[s] = noob_gesture_frame(t + 36);
    /* to T 192: the column's end (3119, an explod that outlives the
     * cloud's helpers, gone at 182) plays its six frames out */
    port_noob_fx_storm(s ^ 1, T < 192 ? t : -1);
    if (t == 37)                        /* 3154's time 22, hit at t 15 */
        noob_fin[s].shake = 1;
    if (T == 50) {
        noob_fin[s].shake = 0;
        noob_fin[s].gone = 1;
    }
    /* 30,26 at 80: MUGEN's one looping sound on channel 0, stopped at
     * 3153's time 180 -- here the 40.6-tick clip again each 40 ticks, and
     * cut at T 180 rather than left to play on over the rest */
    if (T < 180 && t % 40 == 0)
        noob_sound_v("noob_storm_loop", 80);
    if (T == 180)
        lime_port_stop_sound(lime_port_sound("noob_storm_loop"));
    if (T == 160)
        noob_sound("noob_disabler");
    if (T == 30 || T == 60)
        noob_sound_v("noob_storm_thunder", 200);    /* 30,15 at 200 */
    if (T == 60)
        noob_sound("noob_storm_strike");
    /* 30,27: both of MUGEN's helpers play it, but two 36-tick clips
     * every 7 ticks pile up into noise (Mary: sounds over each other) --
     * one */
    if (T >= 140 && T <= 180 && T % 7 == 0)
        noob_sound("noob_storm_crackle");
    if (T == 10) {
        obj->field48 = (3u << 16) | 27;     /* 80 ticks, flips of 3 */
        shake_a11(obj);
    }
    if (T == 90) {
        obj->field48 = (6u << 16) | 30;     /* 90 ticks */
        shake_a11(obj);
    }
    if (T == 180) {
        obj->field48 = (12u << 16) | 20;    /* 60 ticks */
        shake_a11(obj);
    }
    /* MUGEN's EnvColor white at T 60, 120, 150, 178, 182 left out: the
     * screen does not flash (Mary, 2026-12-11) */
    /* one burst, as the binary's finishers make it (a single create_fx
     * 0x18): MUGEN's helpers threw bones every 5 ticks T 150..180, seven
     * bursts' worth -- far too many (Mary, 2026-12-11) */
    if (T == 150) {
        /* out of the cloud: 75 over his feet, risen 1 a tick from T 90 */
        noob_fin[s].burst_h = 75 + (T - 90);
        noob_fin[s].bursts++;
    }
    if (T == 181)
        noob_fin[s].burst = 1;          /* then the victim waits, unseen */
    if (t == 321 - 36) {                /* 3150's Time > 320: standing */
        port_noob_tele_frame[s] = 0;
        obj->field40 = 0;
        get_char_ani(obj);
        do_next_a9_frame(obj);
    }
    return noob_fin_end(thread, s, token, t, 62 + 190 + 0x50);
}

static void q_noob_storm_fatal(MK3OBJ *obj)
{
    obj->field30 = 100;
    obj->field34 = 320;
    q_fatal_dist(obj);
}

static uint32_t sm_noob_hkc[37] = {     /* and the animality's, at install */
    0x40, 0x4000, 0x2, 0x0 /* q_noob_storm_fatal */,
    0x0 /* t_do_fatality_1 */, 0x30,
    0x9, 0x9, 0x8, 0x8, 0x0, 0x0,       /* B,B,F,F, newest first */
    0x8, 0x8, 0x9, 0x9, 0x0, 0x0,
    0x0,
};

extern uint32_t sm_scorp_hkc[];
static long noob_hk_close(MK3OBJ *obj, uint32_t arg)
{
    return secret_move_search(obj, arg, sm_noob_hkc);
}

extern uint32_t sm_scorp_hpc[];
uint32_t *port_friend_table(uint32_t chr);      /* port_friend.c */
extern uint32_t ochar_lk_close[];
static long noob_lk_close(MK3OBJ *obj, uint32_t arg)
{
    return secret_move_search(obj, arg, port_friend_table(NOOB_SAIBOT));
}

/* For the FATALITY TRAINER (runtime/fatal_trainer.c): the secret-move table
 * each of his button routines hands to secret_move_search, as
 * fatal_trainer_map.h says for the binary's own. */
const uint32_t *port_noob_ft_table(uint32_t fn)
{
    if (fn == (uint32_t)(uintptr_t)noob_run_close)
        return sm_noob_rc;
    if (fn == (uint32_t)(uintptr_t)noob_lp_close)
        return sm_noob_lpc;
    if (fn == (uint32_t)(uintptr_t)noob_hk_close)
        return sm_noob_hkc;
    if (fn == (uint32_t)(uintptr_t)noob_hp_close)
        return sm_noob_hpc;
    if (fn == (uint32_t)(uintptr_t)noob_lk_close)
        return port_friend_table(NOOB_SAIBOT);
    return NULL;
}

/* lao_up (moves.c)'s D,U table and stick masks, with Noob's own teleport. */
static void noob_up(MK3OBJ *obj, MK3OBJ *other)
{
    if (stick_look_lr2(obj, (uint32_t)(uintptr_t)other,
                       (uint32_t)(uintptr_t)scom_lao_teleport,
                       0x00030070u, 0x00307000u)) {
        obj->field38 = (uint32_t)(uintptr_t)t_do_noob_tele;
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
    noob_clone_stk[5] = 2;              /* blocked, 2 (the web game's) */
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
    /* the damage: 5, and 2 through a block (the UMK3 web game's) -- byte 1
     * full, byte 0 chip, as strike_check_regs reads them. Ermac's zap does
     * 0x14 and 3. */
    noob_disabler_stk[5] = 0x0502u;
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
long t_flight(MK3THREAD *thread);
long t_reaction_start(MK3THREAD *thread);
long t_animate_a9(MK3THREAD *thread);


/* How long it lasts: 150 ticks from the end of the blow (Trilogy HD), or to
 * the round's end if that is sooner. By the cursed one's side. */
#define NOOB_CURSE_TICKS 150
#define NOOB_TICKS       (*(const uint32_t *)(G_BYTES + 0xa8))
static uint32_t noob_curse_until[2];

/* struck in the air (Trilogy HD): 3.5 away, 6 up, falling 0.5 a tick, and on
 * his back */
static long t_r_noob_disabler_air(MK3THREAD *thread)
{
    MK3OBJ  *obj   = (MK3OBJ *)thread->proc;
    uint32_t token = *mk3_frame(thread, thread->frame + 1);
    int      side  = obj->field00->field08 & 1;

    if (token == 0) {
        rsnd_func(obj, 7);
        rsnd_react_voice(obj);
        obj->field00->field18 = 0x619;
        obj->field1c = 0x38000;
        obj->field20 = 0xfffa0000u;
        obj->field24 = 0x8000;
        obj->field28 = 5;
        obj->field40 = 0x1e;            /* SCKNOCKDOWN */
        return noob_push(thread, 0xe74, (MK3THREADFUNC)t_flight);
    }
    if (token != 0xe74)
        return -3;
    noob_curse_until[side] = NOOB_TICKS + NOOB_CURSE_TICKS;
    return mk3_install(thread, (MK3THREADFUNC)t_land_on_my_back);
}

static long t_r_noob_disabler(MK3THREAD *thread)
{
    MK3OBJ  *obj   = (MK3OBJ *)thread->proc;
    uint32_t token = *mk3_frame(thread, thread->frame + 1);
    int      side  = obj->field00->field08 & 1;

    if (token == 0xe66) {
        rsnd_react_voice(obj);
        rsnd_func(obj, 7);
        dec_my_p_hit(obj);
        obj->field00->field18 = 0x509;
        obj->field1c = 0x509;
        obj->field40 = 0x3001c;
        return noob_push(thread, 0xe72, (MK3THREADFUNC)t_animate_a9);
    }
    if (token == 0xe72) {
        noob_curse_until[side] = NOOB_TICKS + NOOB_CURSE_TICKS;
        return mk3_install(thread, (MK3THREADFUNC)t_local_reaction_exit);
    }
    if (token != 0)
        return -3;
    noob_cloud_took[side ^ 1] = 1;
    port_noob_fx_curse(side ^ 1);
    noob_curse_until[side] = NOOB_TICKS + NOOB_CURSE_TICKS + 200;
    inc_p_block(obj);
    obj->field30 = (uint32_t)(uintptr_t)t_r_noob_disabler_air;
    obj->field34 = 1;
    obj->field38 = 0;                   /* he stays where he is */
    return noob_push(thread, 0xe66, (MK3THREADFUNC)t_reaction_start);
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

/* Port, not in the binary: the middle hits of Noob's kombos (Mary,
 * 2026-12-17: in HP,HP,LP,HK and HP,HP,HK,HK,B+HK the last hits often
 * missed). The engine answers a kombo hit with _t_r_combo1 (mkreact.c,
 * armv7 0x45ab0), whose t_combo1 sends the victim away at 2.0 a tick. The
 * binary's own trees never chain past three such hits, and its uppercut
 * (0xb01) always ends a string; Noob's go one hit further, so the push adds
 * up beyond the strike's reach (box 0x51 + 0x43). MUGEN's Kombos.st gives
 * these middle hits `ground.velocity = 0, 0` (states 2009 and 2107; only the
 * openers push, by 1). So the same two routines, state for state, with the
 * push left out: the victim stays where he is hit. The enders (_t_r_combo2,
 * the roundhouse's) are unchanged. */
void combo_setup(MK3OBJ *obj);
void set_no_block(MK3OBJ *obj);
void create_blood_proc(MK3OBJ *obj);
void away_x_vel(MK3OBJ *obj);
long t_combo_airborn_hit(MK3THREAD *thread);
long t_r_combo1(MK3THREAD *thread);

static long t_noob_combo1(MK3THREAD *thread)
{
    MK3OBJ *obj = (MK3OBJ *)thread->proc;
    uint32_t token = *mk3_frame(thread, thread->frame + 1);

    if (token == 0) {
        obj->field1c = 4;
        create_blood_proc(obj);
        /* diagnostic until Mary confirms: the hit's number in the string */
        printf("noob kombo: hit %u, no push\n", (unsigned)obj->field00->p_hit);
        obj->field1c = 0;               /* t_combo1: 2.0 */
        away_x_vel(obj);
        obj->field40 = 0x1c;
        get_char_ani(obj);
        obj->a10 = obj->field40;
        obj->field40 = obj->field40 + 0xc;
        do_next_a9_frame(obj);
        *mk3_frame(thread, thread->frame + 1) = 0xc77;
        thread->fieldfc = 3;
        return 3;
    }
    if (token == 0xc77) {
        obj->field40 = obj->a10;
        obj->field1c = 4;
        *mk3_frame(thread, thread->frame + 1) = 0xc7a;
        thread->frame = thread->frame + 1;
        mk3_frame(thread, thread->frame)[1] = (uint32_t)(uintptr_t)t_mframew;
        *mk3_frame(thread, thread->frame + 1) = 0;
        return 0;
    }
    if (token != 0xc7a)
        return -3;
    return mk3_install(thread, (MK3THREADFUNC)t_local_reaction_exit);
}

long t_r_noob_kombo(MK3THREAD *thread)            /* and Rain's, port_rain.c */
{
    MK3OBJ *obj = (MK3OBJ *)thread->proc;
    uint32_t token = *mk3_frame(thread, thread->frame + 1);

    if (token == 0xc66) {
        set_no_block(obj);
        rsnd_func(obj, 0xa);
        return mk3_install(thread, (MK3THREADFUNC)t_noob_combo1);
    }
    if (token != 0)
        return -3;
    combo_setup(obj);
    obj->field38 = 0;
    obj->field30 = (uint32_t)(uintptr_t)t_combo_airborn_hit;
    obj->field34 = 5;
    *mk3_frame(thread, thread->frame + 1) = 0xc66;
    thread->frame = thread->frame + 1;
    mk3_frame(thread, thread->frame)[1] = (uint32_t)(uintptr_t)t_reaction_start;
    *mk3_frame(thread, thread->frame + 1) = 0;
    return 0;
}

uint32_t port_noob_reaction(uint32_t idx, uint32_t fn, uint32_t chr)
{
    if (chr == NOOB_SAIBOT && fn == (uint32_t)(uintptr_t)t_r_combo1)
        return (uint32_t)(uintptr_t)t_r_noob_kombo;
    if (idx == NOOB_SLAM_REACTION)
        return (uint32_t)(uintptr_t)t_r_noob_slam;
    if (idx == NOOB_REACTION)
        return (uint32_t)(uintptr_t)t_r_noob_disabler;
    return fn;
}

int  port_noob_fx_cursed(void);
void port_noob_fx_uncurse(void);

static int32_t noob_curse_last[2] = { -1, -1 };

int port_noob_curse_side(void)
{
    int32_t *last = noob_curse_last;
    int32_t h0 = *(const int32_t *)(G_BYTES + 0x368);
    int32_t h1 = *(const int32_t *)(G_BYTES + 0x36c);
    int c = port_noob_fx_cursed();

    if (c == 0 || c == 1) {
        int32_t hc = c ? h1 : h0;

        if (h0 <= 0 || h1 <= 0 || (last[c] >= 0 && hc > last[c])
            || (int32_t)(NOOB_TICKS - noob_curse_until[c]) > 0) {
            port_noob_fx_uncurse();
            c = -1;
        }
    }
    last[0] = h0;
    last[1] = h1;
    return c;
}

/* Port, not in the binary: every round's start (mk3_init, logic/mk3.c).
 * Noob's state outside the engine's own memory -- which mk3_init clears --
 * cleared with it. The curse used to outlive its round: it ended only when
 * the cursed one's health went up between two strike checks, and a curse
 * laid at full health (a blocked cloud does no damage) never saw it go up,
 * so it went on into the next rounds and fights, and with it the misses
 * (port_noob_curse_misses, other.c). The shadow, the trail and the rise
 * the same: a round that ended during one left it set. */
void port_noob_fx_reset(void);

void port_noob_round_reset(void)
{
    port_noob_fx_reset();
    noob_curse_last[0] = noob_curse_last[1] = -1;
    noob_curse_until[0] = noob_curse_until[1] = 0;
    port_noob_shadow_out[0] = port_noob_shadow_out[1] = 0;
    port_noob_ghosts[0] = port_noob_ghosts[1] = 0;
    port_noob_tele_frame[0] = port_noob_tele_frame[1] = 0;
}

/* Noob's own kombos, after the MUGEN char's Kombos.st (its dial-a-combo
 * sets 1 and 2, states 2003 / 2009 and 2101 / 2107):
 *
 *      HP, HP, LP, HK          2201, 2006, 2210 (the uppercut's sprites),
 *                              2211 (the kick that knocks him off)
 *      HP, HP, HK, HK, B+HK    2201, 2006, 2007, 2215, 2004 (the roundhouse)
 *      HK, LK, LK, LK          2101, 2106, 2107, 2108
 *
 * in the engine's kombo-tree entries (combo_scan_a11 / t_comba, mkcombo.c;
 * the layout is in GameCode.c above PortKombosRead): the window, the strike's
 * animation and rate, the button with the frames to wait, the animation
 * left on, the strike (combo_strike_table), the next list or the end. The
 * values are the binary's own trees' for the same strikes -- Scorpion's
 * elbow, high kick, knee and roundhouse entries, Ermac's uppercut entry
 * (0xb01) -- only the buttons and their order are Noob's. The LP's uppercut
 * strikes as a plain kombo hit (stk_combo1, not stk_combo_upcut), as MUGEN's
 * 2210 does not launch: the HK after it must reach him. Filled in at install,
 * as the pointers are only known then. */
static uint32_t ct_noob_elbow2[6], ct_noob_elbow3[12], ct_noob_upkick[6],
                ct_noob_hikick2[6], ct_noob_knee2[6];

static void noob_kombo(uint32_t *e, uint32_t w0, uint32_t ani, uint32_t btn,
                       uint32_t left, uint32_t stk, uint32_t next)
{
    e[0] = w0; e[1] = ani; e[2] = btn; e[3] = left; e[4] = stk; e[5] = next;
}

static void noob_kombos(void)
{
    /* HP (second): Scorpion's elbow2 */
    noob_kombo(ct_noob_elbow2, 0x8009, 0x1003, 0x200, 0x1002, 0x100,
               (uint32_t)(uintptr_t)ct_noob_elbow3);
    /* then LP, the uppercut, or HK, the high kick */
    noob_kombo(ct_noob_elbow3, 0x9, 0xb01, 0x201, 0x1002, 0x100,
               (uint32_t)(uintptr_t)ct_noob_upkick);
    noob_kombo(ct_noob_elbow3 + 6, 0x8009, 0x1101, 0x103, 0x1002, 0x100,
               (uint32_t)(uintptr_t)ct_noob_hikick2);
    /* after the uppercut, HK ends it: Scorpion's last hit, stk_combo2 */
    noob_kombo(ct_noob_upkick, 0x8009, 0x1101, 0x103, 0x1102, 0x200, 0x10);
    /* after the high kick, HK again (his knee kick), then the roundhouse */
    noob_kombo(ct_noob_hikick2, 0x8009, 0x1304, 0x203, 0x1302, 0x100,
               (uint32_t)(uintptr_t)ct_scorp_rhouse);
    /* HK, then LK, LK, LK: Scorpion's knee2 on LK, into his knee3 / knee4 */
    noob_kombo(ct_noob_knee2, 0x8009, 0x1303, 0x304, 0x1302, 0x100,
               (uint32_t)(uintptr_t)ct_scorp_knee3);
}

/* Noob Saibot's biography and ending (Mary, 2026-12-11): pages the iOS game
 * kept empty for slot 23, given the port's own strings (text.c,
 * port_game_text: res/text/noob_bio.<LANG>.txt and noob_ending.<LANG>.txt,
 * the player's files). The ending is won as the others are -- the tower's
 * first prize after an arcade run with him -- into EndingsGained[23], which
 * the save file has no room for: it is kept in save/noob_ending.txt. */
/* (BioText[23] and EndingsText[23] point at them: gamecode_globals.c) */
extern long EndingsGained[27];
void port_save_path(char *out, size_t n, const char *file);

void port_noob_ending_save(void)
{
    char path[1024];
    FILE *f;

    port_save_path(path, sizeof path, "noob_ending.txt");
    f = fopen(path, "w");
    if (f) {
        fprintf(f, "%ld\n", EndingsGained[NOOB_SAIBOT] != 0 ? 1L : 0L);
        fclose(f);
    }
}

void port_noob_ending_load(void)
{
    char path[1024];
    FILE *f;
    long v = 0;

    port_save_path(path, sizeof path, "noob_ending.txt");
    f = fopen(path, "r");
    if (f) {
        if (fscanf(f, "%ld", &v) != 1)
            v = 0;
        fclose(f);
    }
    EndingsGained[NOOB_SAIBOT] = v != 0;
}

void port_noob_install(void)
{
    static int done;

    if (done)
        return;
    done = 1;

    sm_noob_lpc[4] = (uint32_t)(uintptr_t)t_do_noob_zap;
    sm_noob_hpc[4] = (uint32_t)(uintptr_t)t_do_noob_shadow;
    /* His babality and friendship. The binary has his baby and nothing that
     * asks for one, and its friendship for him is the one that does nothing
     * (t_f_null_friendship): he has the port's (port_friend.c). Both are
     * typed as Scorpion's. */
    memcpy(sm_noob_hpc + 18, sm_scorp_hpc + 18, 18 * sizeof(uint32_t));
    ochar_lk_close[NOOB_SAIBOT]     = (uint32_t)(uintptr_t)noob_lk_close;

    ochar_lp_close[NOOB_SAIBOT]     = (uint32_t)(uintptr_t)noob_lp_close;
    ochar_hp_close[NOOB_SAIBOT]     = (uint32_t)(uintptr_t)noob_hp_close;
    ochar_up[NOOB_SAIBOT]           = (uint32_t)(uintptr_t)noob_up;
    noob_kombos();
    sm_noob_rc[3] = (uint32_t)(uintptr_t)q_noob_slam_fatal;
    /* Mortal Kombat Trilogy's numbering (Mary, 2026-12-11): FATALITY 1 is
     * B,B,F,F + HK, the storm; FATALITY 2 is D,D,U + RUN, the slams */
    sm_noob_rc[4] = (uint32_t)(uintptr_t)t_do_fatality_2;
    ochar_run_close[NOOB_SAIBOT]    = (uint32_t)(uintptr_t)noob_run_close;
    ochar_fatalities2[NOOB_SAIBOT]  = (uint32_t)(uintptr_t)t_noob_fatal_slams;
    sm_noob_hkc[3] = (uint32_t)(uintptr_t)q_noob_storm_fatal;
    sm_noob_hkc[4] = (uint32_t)(uintptr_t)t_do_fatality_1;
    /* typed as Scorpion's: none of the references gives him one of his own */
    memcpy(sm_noob_hkc + 18, sm_scorp_hkc + 18, 18 * sizeof(uint32_t));
    ochar_hk_close[NOOB_SAIBOT]     = (uint32_t)(uintptr_t)noob_hk_close;
    ochar_fatalities1[NOOB_SAIBOT]  = (uint32_t)(uintptr_t)t_noob_fatal_storm;
    ochar_elbow_combos[NOOB_SAIBOT] = (uint32_t)(uintptr_t)ct_noob_elbow2;
    ochar_knee_combos[NOOB_SAIBOT]  = (uint32_t)(uintptr_t)ct_noob_knee2;
}
