/*
 * port_rain.c -- Port, not in the binary: Rain's moves.
 *
 * Rain (26, docs/research/RAIN.md) is not in the iOS game. He fought with
 * Scorpion's tables, copied to index 26 at build time; here he gets his own:
 *
 *      Lightning           B, B, HP
 *      Water orb           D, F, HP    the one it catches is steered with the
 *                                      stick
 *      Super roundhouse    B + HK      off one side of the screen, in by the
 *                                      other
 *      Kombos              HP,HP,LP,HP / HK,HK,LK,HK,B+HK / HK,HK,LP,HP
 *      FATALITY            D, D, B, F, HK  the storm
 *      ANIMALITY           the elephant (port_animal.c)
 *
 * Nothing of it comes from the binary, and nothing of it is copied from
 * another program: the code is the port's, on the engine's own routines, and
 * only what can be measured -- inputs, ticks, speeds, damage -- is taken from
 * the references the player has (docs/research/RAIN.md, section 6): the UMK3
 * web game's for the strikes, the repeats, the orb's flight and the
 * finishers, which are the arcade's, and Mortal Kombat Trilogy HD's for his
 * poses' times and how the victim reacts.
 *
 * His friendship is port_friend.c's; his stage fatality is still Scorpion's:
 * none of the references has one of his own.
 *
 * The state here is per side and lives in this file's statics, which the
 * rollback's snapshots take like the rest of the game's.
 */

#include <string.h>
#include "mk3logic.h"
#include "port_animal.h"
#include "port_friend.h"

#define RAIN 0x1a

/* strikes past every row of his (get_char_stk, other.c) */
#define RAIN_ORB_STK      0xc1
#define RAIN_ORB_NEAR_STK 0xc2
#define RAIN_BOLT_STK     0xc3
/* reactions: _t_r_dummy slots of _reaction_table no strike names */
#define RAIN_ORB_REACTION   0x20
#define RAIN_BOLT_REACTION  0x21
#define RAIN_ROUND_REACTION 0x22

#define TICKS        (*(const uint32_t *)(G_BYTES + 0xa8))
#define HEALTH(side) (*(const int32_t *)(G_BYTES + 0x368 + (side) * 4))
#define SCREEN_LEFT  (*(const int32_t *)(G_BYTES + 0x468))
#define SCREEN_RIGHT (SCREEN_LEFT + 0x18f)

#define STICK_UP    1u
#define STICK_DOWN  2u
#define STICK_LEFT  4u
#define STICK_RIGHT 8u

extern uint32_t ochar_hp_close[], ochar_lp_close[], ochar_hk_close[];
extern uint32_t ochar_block_close[], ochar_run_close[], ochar_lk_close[];
extern uint32_t ochar_elbow_combos[], ochar_knee_combos[];
extern uint32_t ochar_fatalities1[], ochar_fatalities2[];
extern uint32_t ochar_fatality_distances[];
extern uint32_t ochar_props[];
extern uint8_t  round_speeds[];
extern uint32_t sm_scorp_hpc[], sm_scorp_lpc[], sm_scorp_hkc[];
extern uint32_t ct_scorp_rhouse[];
extern uint32_t *P32 strike_tables[];

long secret_move_search(MK3OBJ *obj, uint32_t arg, uint32_t *table);
void zap_init_special_act(MK3OBJ *obj);
MK3OBJ *create_proj_proc(MK3OBJ *obj);
void borrow_char_ani(MK3OBJ *obj);
long do_next_a9_frame(MK3OBJ *obj);
void do_first_a9_frame(MK3OBJ *obj);
void get_char_ani(MK3OBJ *obj);
void adjust_xy_a5(MK3OBJ *obj);
void set_proj_vel(MK3OBJ *obj);
long strike_check_a0(MK3OBJ *obj);
long tl_projectile_flight(MK3THREAD *thread);
long tl_delete_proj_and_die(MK3THREAD *thread);
long t_local_reaction_exit(MK3THREAD *thread);
long t_reaction_start(MK3THREAD *thread);
long t_flight(MK3THREAD *thread);
long t_flight_call(MK3THREAD *thread);
long t_land_on_my_back(MK3THREAD *thread);
long t_r_roundhouse(MK3THREAD *thread);
long t_r_combo1(MK3THREAD *thread);
long t_r_combo2(MK3THREAD *thread);
long t_r_sonya_zap(MK3THREAD *thread);
long t_s_t_scroller(MK3THREAD *thread);
long t_shocker_shaker(MK3THREAD *thread);
long t_collapse_on_ground(MK3THREAD *thread);
long t_fatality_start_pause(MK3THREAD *thread);
long t_victory_animation(MK3THREAD *thread);
long t_do_fatality_1(MK3THREAD *thread);
MK3OBJ *NewThreadProc(MK3OBJ *obj, MK3THREADFUNC fn);
void shake_a11(MK3OBJ *obj);
void rsnd_func(MK3OBJ *unused, uint32_t which);
void rsnd_react_voice(MK3OBJ *obj);
void group_sound(MK3OBJ *obj);
void ground_player(MK3OBJ *obj);
void set_half_damage(MK3OBJ *obj);
void set_noedge(MK3OBJ *obj);
void clear_noedge(MK3OBJ *obj);
void set_noscroll(MK3OBJ *obj);
void player_normpal(MK3OBJ *obj);
void sans_repell_3(MK3OBJ *obj);
void create_fx(MK3OBJ *obj);
void death_scream(MK3OBJ *obj);
void death_blow_complete(MK3OBJ *obj);
void takeover_him(MK3OBJ *obj);
void get_his_p_hit(MK3OBJ *obj);
void q_fatal_dist(MK3OBJ *obj);
long is_he_right(MK3OBJ *obj);

/* Particles.c: what is seen of them */
void port_rain_fx_bolt(int victim, int dx);
void port_rain_fx_splash(int victim);
void port_rain_fx_reset(void);
long lime_port_sound(const char *name);
void limePlaySound(long h, float v, float p, long f);
extern int   Settings[10];
extern float MusicVol[];

static struct {
    int      orb;           /* 0 none, 1 flying, 2 it has the rival */
    int      let_go;        /* ... and lets him go */
    uint32_t orb_at, bolt_at;   /* the tick of the last one, 0 none yet */
    uint32_t pose_at;       /* the tick `port_rain_frame` was asked for */
    int      wrapped;       /* the super roundhouse's rival crossed over */
    int      dir;           /* where it sends him: 1 right, -1 left */
    int      smoke;         /* ticks since the lightning struck him */
    int      shocked;       /* the storm has him */
} rain[2];

/* the raised hand (0..4) and the orb's throw (5..7): frames of Scorpion's
 * model no list names, posed by Players.c (port_rain_poses) */
enum { RAY0, RAY1, RAY2, RAY3, RAY4, LUNGE0, LUNGE1, LUNGE2 };
static const short rain_pose[] = { 93, 173, 187, 203, 267, 340, 341, 342 };
static int rain_frame[2];

static void rain_show(int s, int pose)
{
    rain_frame[s] = rain_pose[pose];
    rain[s].pose_at = TICKS;
}

/* GameCode.c: the frame to draw him on, 0 his animation's. Asked for anew
 * every tick, so a blow that takes him out of the move ends it too. */
int port_rain_frame(int s)
{
    s &= 1;
    return rain_frame[s] != 0 && TICKS - rain[s].pose_at <= 2u ? rain_frame[s] : 0;
}

/* GameCode.c: his projectile is the orb or the lightning -- pictures of
 * Particles.c's --, not one the engine would draw on his body */
int port_rain_proj_hidden(int s)
{
    s &= 1;
    return rain[s].orb != 0 || (rain[s].bolt_at != 0 && TICKS - rain[s].bolt_at < 60u);
}

/* GameCode.c: is his projectile the orb, in flight? */
int port_rain_orb_out(int s)
{
    return rain[s & 1].orb == 1;
}

static void rain_sound(const char *name)
{
    if (Settings[3] != 0)
        limePlaySound(lime_port_sound(name), MusicVol[Settings[3]] / 100.0f, 1.0f, 0);
}

static long rain_push(MK3THREAD *thread, uint32_t back, MK3THREADFUNC f)
{
    *mk3_frame(thread, thread->frame + 1) = back;
    thread->frame = thread->frame + 1;
    mk3_frame(thread, thread->frame)[1] = (uint32_t)(uintptr_t)f;
    *mk3_frame(thread, thread->frame + 1) = 0;
    return 0;
}

static long rain_park(MK3THREAD *thread, uint32_t back, uint32_t n)
{
    *mk3_frame(thread, thread->frame + 1) = back;
    thread->fieldfc = n;
    return (long)n;
}

static long rain_pop(MK3THREAD *thread)
{
    if ((long)thread->frame > 0) {
        thread->frame = thread->frame - 1;
        return 0;
    }
    return mk3_install(thread, (MK3THREADFUNC)t_local_reaction_exit);
}

static void rain_place(MK3OBJ *part, int32_t x, int32_t y)
{
    part->field0c = (uint32_t)(x << 16);
    part->field10 = (uint32_t)y;
    part->field18 = 0;
    part->field1c = 0;
    part->field20 = 0;
}

static int32_t rain_ground(MK3OBJ *obj)
{
    return (int32_t)(int16_t)obj->field00->field40 << 16;
}

static int rain_ready(uint32_t last)
{
    return last == 0 || TICKS < last || TICKS - last >= 80;
}

/* his projectile made and let go of, as Noob's shadow is (port_noob.c): left
 * as his slave, the end of his move would end it too */
static MK3OBJ *rain_projectile(MK3OBJ *obj, MK3THREADFUNC f)
{
    MK3OBJ *p;

    obj->field38 = (uint32_t)(uintptr_t)f;
    p = create_proj_proc(obj);
    obj->field00->field64 = 0;
    obj->field00->slave   = 0;
    return p;
}

/* something for its part to play; it is not drawn (GameCode.c) */
static void rain_proj_ani(MK3OBJ *obj)
{
    obj->field40 = 0x16;
    obj->field1c = 0x12;
    borrow_char_ani(obj);
    do_next_a9_frame(obj);
}

/* ------------------------------------------------------------- Lightning
 *
 * Mortal Kombat Trilogy HD's 11530: the arm raised, 2 ticks a pose and the
 * last held 22, the bolt at the rival's feet 10 ticks in. It strikes near the
 * floor, as there and in the arcade: a rival in the air is over it. */
static long t_rain_bolt_proc(MK3THREAD *thread)
{
    MK3OBJ  *obj   = (MK3OBJ *)thread->proc;
    uint32_t token = *mk3_frame(thread, thread->frame + 1);

    if (token == 0) {
        rain_proj_ani(obj);
        /* 2 and 2 ticks coming down (53111), then it is on the floor */
        return rain_park(thread, 0x2301, 4);
    }
    if (token < 0x2301 || token > 0x2306)
        return -3;
    obj->field18 = 0;
    obj->field1c = RAIN_BOLT_STK;
    strike_check_a0(obj);
    if (obj->field5c == 0 && token < 0x2306)
        return rain_park(thread, token + 1, 1);
    return mk3_install(thread, (MK3THREADFUNC)tl_delete_proj_and_die);
}

static long tl_do_rain_bolt(MK3THREAD *thread)
{
    MK3OBJ  *obj   = (MK3OBJ *)thread->proc;
    uint32_t token = *mk3_frame(thread, thread->frame + 1);
    int      s     = obj->field00->field08 & 1;
    int      n;

    if (token == 0) {
        obj->field20 = 0x11e;
        obj->a10     = 0;
        zap_init_special_act(obj);
        obj->field00->field18 = 0x11e;
        rain[s].bolt_at = TICKS;
        token = 0x2100;
    }
    if (token < 0x2100 || token > 0x2100 + 37)
        return -3;
    n = (int)(token - 0x2100);
    if (n == 10) {
        MK3OBJ *his = (MK3OBJ *)(uintptr_t)obj->field00->him;
        int32_t x   = MK3_FIELD0E_S(his);
        MK3OBJ *p   = rain_projectile(obj, (MK3THREADFUNC)t_rain_bolt_proc);

        if (p != NULL)
            rain_place(p->field08, x, rain_ground(obj->field00->field00));
        rain_sound("rain_bolt");
        port_rain_fx_bolt(s ^ 1, 0);
        obj->field48 = (4u << 16) | 3;          /* 4 for 10 ticks */
        shake_a11(obj);
    }
    if (n >= 37)
        return mk3_install(thread, (MK3THREADFUNC)t_local_reaction_exit);
    rain_show(s, n < 8 ? RAY0 + n / 2 : n < 30 ? RAY4
                 : n < 32 ? RAY2 : n < 34 ? RAY1 : RAY0);
    return rain_park(thread, token + 1, 1);
}

static long t_do_rain_bolt(MK3THREAD *thread)
{
    if (*mk3_frame(thread, thread->frame + 1) != 0)
        return -3;
    return mk3_push_handler(thread, (MK3THREADFUNC)tl_do_rain_bolt);
}

static void q_rain_bolt(MK3OBJ *obj)
{
    obj->field5c = rain_ready(rain[obj->field00->field08 & 1].bolt_at);
}

/* smoke off him for 25 ticks, one puff every 4 (11532): a hook of the
 * flight's, called once a tick (t_flight_loop) */
static long t_rain_smoke(MK3THREAD *thread)
{
    MK3OBJ *obj = (MK3OBJ *)thread->proc;
    int     s   = (obj->field00->field08 & 1) ^ 1;

    if (*mk3_frame(thread, thread->frame + 1) != 0)
        return -3;
    if (rain[s].smoke < 25 && rain[s].smoke % 4 == 0) {
        obj->field1c = 0x14;
        create_fx(obj);
    }
    rain[s].smoke++;
    return rain_pop(thread);
}

/* straight up: 12.25, falling 0.3125 a tick, so Rain can meet him */
static long t_r_rain_bolt(MK3THREAD *thread)
{
    MK3OBJ  *obj   = (MK3OBJ *)thread->proc;
    uint32_t token = *mk3_frame(thread, thread->frame + 1);

    if (token == 0) {
        rsnd_func(obj, 0xa);
        obj->field30 = 0;
        obj->field34 = 1;
        obj->field38 = 0;
        return rain_push(thread, 0x2310, (MK3THREADFUNC)t_reaction_start);
    }
    if (token == 0x2310) {
        rain[(obj->field00->field08 & 1) ^ 1].smoke = 0;
        rsnd_react_voice(obj);
        set_half_damage(obj);
        obj->field1c = 0;
        obj->field20 = 0xfff3c000u;
        obj->field24 = 0x5000;
        obj->field28 = 5;
        obj->field40 = 0x1e;                    /* the knockdown */
        obj->field34 = (uint32_t)(uintptr_t)t_rain_smoke;
        return rain_push(thread, 0x2311, (MK3THREADFUNC)t_flight_call);
    }
    if (token != 0x2311)
        return -3;
    return mk3_install(thread, (MK3THREADFUNC)t_land_on_my_back);
}

/* ------------------------------------------------------------- Water orb
 *
 * The throw is Trilogy HD's 10530 (Noob's Disabler's poses: 3, 3 and the
 * kneel held), the orb out on tick 9 from 71 ahead of him at the arcade's 8
 * a tick. Whoever it touches is its prisoner, and Rain keeps his hand out
 * and moves him with the stick until it lets go. */
static long t_rain_orb_proc(MK3THREAD *thread)
{
    MK3OBJ  *obj   = (MK3OBJ *)thread->proc;
    uint32_t token = *mk3_frame(thread, thread->frame + 1);
    int      s     = obj->field00->field08 & 1;

    if (token == 0) {
        rain_proj_ani(obj);
        /* someone already against him */
        obj->field18 = 0;
        obj->field1c = RAIN_ORB_NEAR_STK;
        strike_check_a0(obj);
        if (obj->field5c == 0) {
            obj->field1c = 0x80000;
            obj->field20 = 3;
            set_proj_vel(obj);
            obj->field48 = RAIN_ORB_STK;
            return rain_push(thread, 0x2320, (MK3THREADFUNC)tl_projectile_flight);
        }
        token = 0x2320;
    }
    if (token != 0x2320)
        return -3;
    if (rain[s].orb == 1)               /* blocked: it breaks on him */
        rain[s].orb = 0;
    rain_sound("rain_orb_hit");
    port_rain_fx_splash(s ^ 1);
    return mk3_install(thread, (MK3THREADFUNC)tl_delete_proj_and_die);
}

#define ORB_T0   0x2400
#define ORB_HOLD 0x2500
#define ORB_END  0x2600
static long tl_do_rain_orb(MK3THREAD *thread)
{
    MK3OBJ  *obj   = (MK3OBJ *)thread->proc;
    uint32_t token = *mk3_frame(thread, thread->frame + 1);
    int      s     = obj->field00->field08 & 1;
    int      n;

    if (token == 0) {
        obj->field20 = 0x632;
        obj->a10     = 0;
        zap_init_special_act(obj);
        memset(&rain[s].orb, 0, sizeof rain[s].orb);
        rain[s].let_go = 0;
        rain[s].orb_at = TICKS;
        token = ORB_T0;
    }
    /* the reaction reads it: struck out of the move, he lets him go */
    obj->field00->field18 = 0x632;

    if (token >= ORB_T0 && token <= ORB_T0 + 47) {
        n = (int)(token - ORB_T0);
        if (n == 9) {
            MK3OBJ *p;

            rain[s].orb = 1;
            p = rain_projectile(obj, (MK3THREADFUNC)t_rain_orb_proc);
            if (p != NULL) {
                obj->field1c = 31;      /* its strike's middle 71 ahead */
                obj->field20 = 0;
                obj->field30 = (uint32_t)(uintptr_t)p->field08;
                adjust_xy_a5(obj);
            }
            rain_sound("rain_orb");
        }
        rain_show(s, n < 3 ? LUNGE0 : n < 6 ? LUNGE1 : LUNGE2);
        if (rain[s].orb == 2)
            return rain_park(thread, ORB_HOLD, 1);
        if (n < 47)
            return rain_park(thread, token + 1, 1);
        token = ORB_END;
    }
    if (token >= ORB_HOLD && token <= ORB_HOLD + 110) {
        n = (int)(token - ORB_HOLD);
        rain_show(s, LUNGE2);
        if (rain[s].orb == 2 && n < 110)
            return rain_park(thread, token + 1, 1);
        rain[s].let_go = 1;
        token = ORB_END;
    }
    if (token < ORB_END || token > ORB_END + 6)
        return -3;
    n = (int)(token - ORB_END);
    if (n >= 6) {
        if (rain[s].orb == 2)
            rain[s].orb = 0;
        return mk3_install(thread, (MK3THREADFUNC)t_local_reaction_exit);
    }
    rain_show(s, n < 3 ? LUNGE1 : LUNGE0);
    return rain_park(thread, token + 1, 1);
}

static long t_do_rain_orb(MK3THREAD *thread)
{
    if (*mk3_frame(thread, thread->frame + 1) != 0)
        return -3;
    return mk3_push_handler(thread, (MK3THREADFUNC)tl_do_rain_orb);
}

/* the arcade's: 80 ticks since the last, and not on someone hit more than
 * three times in a row */
static void q_rain_orb(MK3OBJ *obj)
{
    int s = obj->field00->field08 & 1;

    get_his_p_hit(obj);
    obj->field5c = (long)obj->field1c <= 3 && rain[s].orb != 2
                   && rain_ready(rain[s].orb_at);
}

static void q_rain_orb_five(MK3OBJ *obj)
{
    obj->field5c = 0;
    if ((int16_t)obj->field00->field7c != 0)    /* mk3_set_four_button */
        q_rain_orb(obj);
}

/* The one it holds (Trilogy HD's 10535): on his back in the air, trembling,
 * 3 a tick where Rain's stick says -- up to 150 over the floor, and not
 * nearer than 60 to Rain -- for 100 ticks; then he falls. */
#define HELD_T0 0x2700
static long t_r_rain_orb(MK3THREAD *thread)
{
    MK3OBJ  *obj   = (MK3OBJ *)thread->proc;
    MK3OBJ  *me    = obj->field08;
    MK3OBJ  *his   = (MK3OBJ *)(uintptr_t)obj->field00->him;
    uint32_t token = *mk3_frame(thread, thread->frame + 1);
    int      s     = (obj->field00->field08 & 1) ^ 1;   /* Rain's side */
    int32_t  g     = rain_ground(obj);
    int32_t  x, y;
    uint32_t stick;
    int      n;

    if (token == 0) {
        if (HEALTH(s ^ 1) <= 0)                 /* it was the last of it */
            return mk3_install(thread, (MK3THREADFUNC)t_r_sonya_zap);
        rain[s].orb    = 2;
        rain[s].let_go = 0;
        rsnd_func(obj, 0xa);
        obj->field48 = 0x60006;
        shake_a11(obj);
        obj->field30 = 0;
        obj->field34 = 1;
        obj->field38 = 0;
        return rain_push(thread, 0x2331, (MK3THREADFUNC)t_reaction_start);
    }
    if (token == 0x2331) {
        rsnd_react_voice(obj);
        set_half_damage(obj);
        obj->field40 = 0x1e;
        do_first_a9_frame(obj);                 /* and held on it */
        token = HELD_T0;
    }
    if (token == 0x2332)
        return mk3_install(thread, (MK3THREADFUNC)t_land_on_my_back);
    if (token < HELD_T0 || token > HELD_T0 + 100)
        return -3;
    n = (int)(token - HELD_T0);
    if (n < 100 && !rain[s].let_go && rain[s].orb == 2
        && obj->field00->field00->field00->field18 == 0x632) {
        int32_t d;

        x = MK3_FIELD0E_S(me);
        y = (int32_t)me->field10;
        d = x - MK3_FIELD0E_S(his);
        stick = ((const uint32_t *)G)[s] & 0xf;
        if ((stick & STICK_LEFT) && (d <= 0 || d > 60))
            x -= 3;
        else if ((stick & STICK_RIGHT) && (d >= 0 || d < -60))
            x += 3;
        if ((stick & STICK_UP) && y > g - (150 << 16))
            y -= 3 << 16;
        else if ((stick & STICK_DOWN) && y < g - (3 << 16))
            y += 3 << 16;
        if (n % 3 == 0)
            x += n % 6 == 0 ? 2 : -2;
        rain_place(me, x, y);
        return rain_park(thread, token + 1, 1);
    }
    rain[s].orb = 0;
    if ((int32_t)me->field10 >= g - (3 << 16)) {
        ground_player(obj);
        return mk3_install(thread, (MK3THREADFUNC)t_local_reaction_exit);
    }
    obj->field1c = 0;
    obj->field20 = 0;
    obj->field24 = 0x8000;
    obj->field28 = 5;
    obj->field40 = 0x1e;
    return rain_push(thread, 0x2332, (MK3THREADFUNC)t_flight);
}

/* ------------------------------------------------------ Super roundhouse
 *
 * Every roundhouse of his. The rival is thrown 8.75 back and 11 up, falling
 * 0.535 a tick; once 25 past the edge of the screen he comes in by the other,
 * 400 away (Trilogy HD's 12531 and 12532), the screen staying on Rain. One
 * already flying like that is only knocked away by the next. */
#define ROUND_ACTION 0x215              /* Scorpion's teleport's: the scroller
                                         * below follows whoever is in it */
static long t_rain_wrap(MK3THREAD *thread)
{
    MK3OBJ *obj = (MK3OBJ *)thread->proc;
    int     s   = (obj->field00->field08 & 1) ^ 1;
    int32_t x   = MK3_FIELD0E_S(obj->field08);

    if (*mk3_frame(thread, thread->frame + 1) != 0)
        return -3;
    sans_repell_3(obj);
    if (!rain[s].wrapped
        && (rain[s].dir > 0 ? x > SCREEN_RIGHT + 25 : x < SCREEN_LEFT - 25)) {
        x -= rain[s].dir * 400;
        obj->field08->field0c = (obj->field08->field0c & 0xffffu) | ((uint32_t)x << 16);
        rain[s].wrapped = 1;
        clear_noedge(obj);
    }
    return rain_pop(thread);
}

static long t_r_rain_round(MK3THREAD *thread)
{
    MK3OBJ  *obj   = (MK3OBJ *)thread->proc;
    uint32_t token = *mk3_frame(thread, thread->frame + 1);
    int      s     = (obj->field00->field08 & 1) ^ 1;
    MK3OBJ  *scroll;

    if (token == 0) {
        if (obj->field00->field18 == ROUND_ACTION)
            return mk3_install(thread, (MK3THREADFUNC)t_r_roundhouse);
        obj->field1c = 2;
        group_sound(obj);
        rsnd_func(obj, 0xa);
        obj->field48 = 0x60006;
        shake_a11(obj);
        obj->field30 = 0;
        obj->field34 = 1;
        obj->field38 = 0;
        return rain_push(thread, 0x2340, (MK3THREADFUNC)t_reaction_start);
    }
    if (token == 0x2340) {
        rain[s].wrapped = 0;
        rain[s].dir = is_he_right(obj) ? -1 : 1;
        obj->field00->field18 = ROUND_ACTION;
        scroll = NewThreadProc(obj, (MK3THREADFUNC)t_s_t_scroller);
        if (scroll != NULL)
            scroll->field48 = (uint32_t)(uintptr_t)obj;
        set_half_damage(obj);
        set_noedge(obj);
        set_noscroll(obj);
        obj->field1c = 0x8c000;
        obj->field20 = 0xfff50000u;
        obj->field24 = 0x8900;
        obj->field28 = 5;
        obj->field40 = 0x1e;
        obj->field34 = (uint32_t)(uintptr_t)t_rain_wrap;
        return rain_push(thread, 0x2341, (MK3THREADFUNC)t_flight_call);
    }
    if (token != 0x2341)
        return -3;
    clear_noedge(obj);
    obj->field08->field30 &= ~(uint32_t)MK3F_NOSCROLL;
    obj->field00->field18 = 0x503;              /* and the screen is let go */
    return mk3_install(thread, (MK3THREADFUNC)t_land_on_my_back);
}

/* -------------------------------------------------------------- Strikes
 *
 * Seven words, as the binary's rows: how far ahead the box ends, how far
 * down it starts, its width and height, the reaction and the block's, the
 * damage and the chip's, the flags. */
static uint32_t rain_orb_stk[7]   = { 62, 60, 46, 18, RAIN_ORB_REACTION << 8 | 4, 19 << 8 | 3, 1 };
static uint32_t rain_near_stk[7]  = { 62, 60, 74, 18, RAIN_ORB_REACTION << 8 | 4, 19 << 8 | 3, 1 };
static uint32_t rain_bolt_stk[7]  = { 18, 100, 42, 43, RAIN_BOLT_REACTION << 8 | 0x12, 18 << 8 | 2, 1 };
static uint32_t rain_round_stk[7] = { 91, 0, 70, 54, RAIN_ROUND_REACTION << 8 | 1, 14 << 8 | 4, 1 };

/* get_char_stk (other.c): his own for these, 0 for the ninjas' */
uint32_t port_rain_strike_index(uint32_t chr, uint32_t idx)
{
    if (chr != RAIN)
        return 0;
    switch (idx) {
    case RAIN_ORB_STK:      return (uint32_t)(uintptr_t)rain_orb_stk;
    case RAIN_ORB_NEAR_STK: return (uint32_t)(uintptr_t)rain_near_stk;
    case RAIN_BOLT_STK:     return (uint32_t)(uintptr_t)rain_bolt_stk;
    case 0xd:               return (uint32_t)(uintptr_t)rain_round_stk;
    }
    return 0;
}

long t_r_noob_kombo(MK3THREAD *thread);         /* port_noob.c */

/* react_xfer_him (other.c). His kombos' middle hits leave the rival where he
 * is, as Noob's do, or the fourth would miss; the one that ends in a
 * roundhouse -- the only _t_r_combo2 of his -- throws him as it does. */
uint32_t port_rain_reaction(uint32_t idx, uint32_t fn, uint32_t chr)
{
    if (chr != RAIN)
        return fn;
    if (idx == RAIN_ORB_REACTION)
        return (uint32_t)(uintptr_t)t_r_rain_orb;
    if (idx == RAIN_BOLT_REACTION)
        return (uint32_t)(uintptr_t)t_r_rain_bolt;
    if (idx == RAIN_ROUND_REACTION || fn == (uint32_t)(uintptr_t)t_r_combo2)
        return (uint32_t)(uintptr_t)t_r_rain_round;
    if (fn == (uint32_t)(uintptr_t)t_r_combo1)
        return (uint32_t)(uintptr_t)t_r_noob_kombo;
    return fn;
}

/* ---------------------------------------------------- FATALITY: the storm
 *
 * The arm up, and sixteen bolts on him, each sooner than the one before and
 * shaking the screen harder, and a last one of three together. */
static const unsigned char storm_waits[16] = {
    34, 28, 24, 20, 17, 14, 12, 10, 9, 8, 7, 6, 6, 5, 5, 5
};
#define STORM_T0    0x2800
#define STORM_FIRST 24                  /* 8 to raise it, 16 held */

static long t_r_rain_storm(MK3THREAD *thread)
{
    MK3OBJ  *obj   = (MK3OBJ *)thread->proc;
    uint32_t token = *mk3_frame(thread, thread->frame + 1);
    int      s     = (obj->field00->field08 & 1) ^ 1;

    if (token == 0)
        death_scream(obj);
    else if (token != 0x2351)
        return -3;
    if (token == 0 || rain[s].shocked) {
        obj->field48 = 1;
        return rain_push(thread, 0x2351, (MK3THREADFUNC)t_shocker_shaker);
    }
    player_normpal(obj);
    return mk3_install(thread, (MK3THREADFUNC)t_collapse_on_ground);
}

static long t_rain_fatal_storm(MK3THREAD *thread)
{
    MK3OBJ  *obj   = (MK3OBJ *)thread->proc;
    uint32_t token = *mk3_frame(thread, thread->frame + 1);
    int      s     = obj->field00->field08 & 1;
    int      n, k, at;

    if (token == 0) {
        lime_port_sound("rain_bolt");           /* read before it starts */
        return rain_push(thread, 0x2352, (MK3THREADFUNC)t_fatality_start_pause);
    }
    if (token == 0x2352)
        token = STORM_T0;
    if (token < STORM_T0 || token > STORM_T0 + 600)
        return -3;
    n = (int)(token - STORM_T0);

    if (n == STORM_FIRST) {
        rain[s].shocked = 1;
        obj->field38 = (uint32_t)(uintptr_t)t_r_rain_storm;
        takeover_him(obj);
    }
    for (k = 0, at = STORM_FIRST; k < 16; at += storm_waits[k++]) {
        if (n != at)
            continue;
        port_rain_fx_bolt(s ^ 1, k == 0 ? 0 : (k * 37) % 61 - 30);
        rain_sound("rain_bolt");
        obj->field48 = ((uint32_t)(4 + k / 2) << 16) | 3;
        shake_a11(obj);
    }
    at += 18;                                   /* the last */
    if (n == at) {
        for (k = -1; k <= 1; k++)
            port_rain_fx_bolt(s ^ 1, k * 26);
        rain_sound("rain_bolt");
        obj->field48 = (16u << 16) | 8;
        shake_a11(obj);
    }
    if (n == at + 40)
        rain[s].shocked = 0;
    if (n < at + 46)
        rain_show(s, n < 8 ? RAY0 + n / 2 : n < at + 40 ? RAY4
                     : n < at + 42 ? RAY2 : n < at + 44 ? RAY1 : RAY0);
    if (n >= at + 64 + 0x50) {
        death_blow_complete(obj);
        return mk3_install(thread, (MK3THREADFUNC)t_victory_animation);
    }
    return rain_park(thread, token + 1, 1);
}

static void q_rain_storm(MK3OBJ *obj)
{
    obj->field30 = 0;
    obj->field34 = 160;
    q_fatal_dist(obj);
}

/* ---------------------------------------------------------------- Inputs
 *
 * secret_move_search's entries (moves.c), newest direction first and once
 * for each facing: 9 and 8 are toward and away in the first six words, the
 * other way round in the last six; 7 is down. The entries of Scorpion's that
 * Rain keeps are added at install. */
#define ENTRY 18
static uint32_t sm_rain_hpc[3 * ENTRY + 1] = {
    0x10, 0x1000, 0, 0, 0, 0x10,                /* D, F: the orb */
    9, 7, 0, 0, 0, 0,   8, 7, 0, 0, 0, 0,
    0x10, 0x1000, 0, 0, 0, 0x10,                /* B, B: the lightning */
    8, 8, 0, 0, 0, 0,   9, 9, 0, 0, 0, 0,
};
static uint32_t sm_rain_hkc[2 * ENTRY + 1] = {
    0x40, 0x4000, 2, 0, 0, 0x40,                /* D, D, B, F: the storm */
    9, 8, 7, 7, 0, 0,   8, 9, 7, 7, 0, 0,
};
/* with five buttons the punch is the low one while toward is held
 * (FourButtonMoves), so the orb is there too; then the stage's */
static uint32_t sm_rain_lpc[2 * ENTRY + 1] = {
    0x10000, 0x100000, 0, 0, 0, 0x10,
    9, 7, 0, 0, 0, 0,   8, 7, 0, 0, 0, 0,
};

static long rain_hp_close(MK3OBJ *obj, uint32_t arg)
{
    return secret_move_search(obj, arg, sm_rain_hpc);
}

static long rain_hk_close(MK3OBJ *obj, uint32_t arg)
{
    return secret_move_search(obj, arg, sm_rain_hkc);
}

uint32_t *port_friend_table(uint32_t chr);      /* port_friend.c */
static long rain_lk_close(MK3OBJ *obj, uint32_t arg)
{
    return secret_move_search(obj, arg, port_friend_table(RAIN));
}

static long rain_lp_close(MK3OBJ *obj, uint32_t arg)
{
    return secret_move_search(obj, arg, sm_rain_lpc);
}

/* the FATALITY TRAINER's (runtime/fatal_trainer.c) */
const uint32_t *port_rain_ft_table(uint32_t fn)
{
    if (fn == (uint32_t)(uintptr_t)rain_hp_close)
        return sm_rain_hpc;
    if (fn == (uint32_t)(uintptr_t)rain_hk_close)
        return sm_rain_hkc;
    if (fn == (uint32_t)(uintptr_t)rain_lp_close)
        return sm_rain_lpc;
    if (fn == (uint32_t)(uintptr_t)rain_lk_close)
        return port_friend_table(RAIN);
    return NULL;
}

/* t_do_zap (mkzap.c): what the computer's Rain throws where its Scorpion
 * throws the spear -- the orb, or the lightning while the orb is not ready.
 * 0 when neither is: he lets the chance go. */
MK3THREADFUNC port_rain_zap(MK3OBJ *obj)
{
    int s = obj->field00->field08 & 1;

    q_rain_orb(obj);
    if (obj->field5c != 0 && (TICKS & 3) != 0)
        return (MK3THREADFUNC)tl_do_rain_orb;
    if (rain_ready(rain[s].bolt_at))
        return (MK3THREADFUNC)tl_do_rain_bolt;
    return (MK3THREADFUNC)t_local_reaction_exit;
}

/* The engine's tables with no place for him (RAIN.md, section 2):
 * how he lies is Scorpion's. */
uint32_t port_rain_as(uint32_t chr)
{
    return chr == RAIN ? 0x12u : chr;
}

/* every round's start (mk3_init, logic/mk3.c) */
void port_rain_round_reset(void)
{
    memset(rain, 0, sizeof rain);
    rain_frame[0] = rain_frame[1] = 0;
    port_rain_fx_reset();
    port_animal.kind = 0;
    port_friend.kind = 0;
}

/* ---------------------------------------------------------------- Kombos
 *
 * In the engine's entries (GameCode.c, above PortKombosRead): the window, the
 * strike's animation, its button and ticks, the animation left, the strike,
 * and the next list or the end. The values are the ninjas' own for the same
 * strikes; the buttons and their order are Rain's. */
static uint32_t ct_rain_hp2[6], ct_rain_lp3[6], ct_rain_hp4[6];
static uint32_t ct_rain_hk2[6], ct_rain_hk3[12], ct_rain_hk4[6];

static void rain_kombo(uint32_t *e, uint32_t w0, uint32_t ani, uint32_t btn,
                       uint32_t left, uint32_t stk, const uint32_t *next)
{
    e[0] = w0;
    e[1] = ani;
    e[2] = btn;
    e[3] = left;
    e[4] = stk;
    e[5] = next ? (uint32_t)(uintptr_t)next : 0x10;
}

static void rain_kombos(void)
{
    /* HP, HP, LP, HP: two elbows, the other arm's, the uppercut */
    rain_kombo(ct_rain_hp2, 0x8009, 0x1003, 0x200, 0x1002, 0x100, ct_rain_lp3);
    rain_kombo(ct_rain_lp3, 0x8009, 0x1004, 0x201, 0x1002, 0x100, ct_rain_hp4);
    rain_kombo(ct_rain_hp4, 0x8009, 0x0b01, 0x200, 0x1002, 0x500, NULL);
    /* HK, HK, then LK, HK and the super roundhouse, or LP, HP */
    rain_kombo(ct_rain_hk2, 0x8009, 0x1303, 0x303, 0x1302, 0x100, ct_rain_hk3);
    rain_kombo(ct_rain_hk3, 0x0009, 0x1304, 0x204, 0x1302, 0x100, ct_rain_hk4);
    rain_kombo(ct_rain_hk3 + 6, 0x8009, 0x1004, 0x201, 0x1302, 0x100, ct_rain_hp4);
    rain_kombo(ct_rain_hk4, 0x8009, 0x1101, 0x103, 0x1302, 0x100, ct_scorp_rhouse);
}

void port_rain_install(void)
{
    static int done;

    if (done)
        return;
    done = 1;

    sm_rain_hpc[3] = (uint32_t)(uintptr_t)q_rain_orb;
    sm_rain_hpc[4] = (uint32_t)(uintptr_t)t_do_rain_orb;
    sm_rain_hpc[ENTRY + 3] = (uint32_t)(uintptr_t)q_rain_bolt;
    sm_rain_hpc[ENTRY + 4] = (uint32_t)(uintptr_t)t_do_rain_bolt;
    /* each of Scorpion's tables has a move of his first, then the one kept:
     * the babality, the stage fatality, the animality */
    memcpy(sm_rain_hpc + 2 * ENTRY, sm_scorp_hpc + ENTRY, ENTRY * 4);
    sm_rain_lpc[3] = (uint32_t)(uintptr_t)q_rain_orb_five;
    sm_rain_lpc[4] = (uint32_t)(uintptr_t)t_do_rain_orb;
    memcpy(sm_rain_lpc + ENTRY, sm_scorp_lpc + ENTRY, ENTRY * 4);
    sm_rain_hkc[3] = (uint32_t)(uintptr_t)q_rain_storm;
    sm_rain_hkc[4] = (uint32_t)(uintptr_t)t_do_fatality_1;
    memcpy(sm_rain_hkc + ENTRY, sm_scorp_hkc + ENTRY, ENTRY * 4);

    ochar_hp_close[RAIN]    = (uint32_t)(uintptr_t)rain_hp_close;
    ochar_hk_close[RAIN]    = (uint32_t)(uintptr_t)rain_hk_close;
    ochar_lp_close[RAIN]    = (uint32_t)(uintptr_t)rain_lp_close;
    ochar_lk_close[RAIN]    = (uint32_t)(uintptr_t)rain_lk_close;
    ochar_run_close[RAIN]   = 0;        /* a fatality of Scorpion's */
    ochar_block_close[RAIN] = 0;        /* and his throw in the air */

    rain_kombos();
    ochar_elbow_combos[RAIN] = (uint32_t)(uintptr_t)ct_rain_hp2;
    ochar_knee_combos[RAIN]  = (uint32_t)(uintptr_t)ct_rain_hk2;

    ochar_fatalities1[RAIN] = (uint32_t)(uintptr_t)t_rain_fatal_storm;
    ochar_fatalities2[RAIN] = (uint32_t)(uintptr_t)t_rain_fatal_storm;  /* the computer's */
    ochar_fatality_distances[RAIN] = 0x00400080;
    ochar_props[RAIN]  = 0xffffffffu;   /* the computer's teleport: none */
    round_speeds[RAIN] = 2;             /* the others' 3 */
}
