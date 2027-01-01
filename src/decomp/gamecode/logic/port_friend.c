/*
 * port_friend.c -- Port, not in the binary: the friendships of Rain and Noob
 * Saibot, for whom the binary's does nothing (t_f_null_friendship).
 *
 *      Rain    lifts his arms, it rains on the rival and flowers come up
 *      Noob    bowls: five pins rise at the edge of the screen, and a strike
 *
 * What happens and when is the Mortal Kombat Project's (MUGEN: Finishers.st,
 * 3705, and 3707 with 3720..3723), and so are the distances they are allowed
 * at; the code is the port's. The objects are models of the port's
 * (tools/build/friends.py), drawn by port_rain_fx.h from what `port_friend`
 * says. The pause before, the tune and the sign are the engine's own.
 */

#include <string.h>
#include "mk3logic.h"
#include "port_friend.h"

long t_friendship_complete(MK3THREAD *thread);
long t_collapse_on_ground(MK3THREAD *thread);
void face_opponent(MK3OBJ *obj);
void sans_repell_for_good(MK3OBJ *obj);
void takeover_him(MK3OBJ *obj);
void get_x_dist(MK3OBJ *obj);
void q_friend(MK3OBJ *obj);
void q_close_friend(MK3OBJ *obj);

long lime_port_sound(const char *name);
void limePlaySound(long h, float v, float p, long f);
extern int   Settings[10];
extern float MusicVol[];
extern uint32_t sm_scorp_lkc[];

#define TICKS        (*(const uint32_t *)(G_BYTES + 0xa8))
#define SCREEN_LEFT  (*(const int32_t *)(G_BYTES + 0x468))
#define SCREEN_RIGHT (SCREEN_LEFT + 0x18f)

PORTFRIEND port_friend;
static uint32_t pose_at;
static int      pose;

static void friend_sound(const char *name)
{
    if (Settings[3] != 0)
        limePlaySound(lime_port_sound(name), MusicVol[Settings[3]] / 100.0f, 1.0f, 0);
}

static void friend_show(int frame)
{
    pose    = frame;
    pose_at = TICKS;
}

/* GameCode.c: the frame to draw him on, 0 his animation's */
int port_friend_frame(int s)
{
    return port_friend.kind != FRIEND_NONE && port_friend.side == (s & 1) && pose != 0
           && TICKS - pose_at <= 2u ? pose : 0;
}

int port_friend_pin_hit(int i)
{
    int far_ = (port_friend.pins - port_friend.x) * port_friend.dir + i * FRIEND_PIN_GAP - 13;

    return FRIEND_ROLL + (far_ > 0 ? far_ / FRIEND_SPEED : 0);
}

/* his arms going up (SCVICTORY2..7), then held */
static void flowers_tick(int t)
{
    if (t >= 5)
        friend_show(276 + (t < 30 ? (t - 5) / 5 : 5));
    if (t == 30)
        friend_sound("rain_shower");
}

/* the spear's throw (SCSPEAR1..4), the ball in his hand behind him */
static void bowls_tick(int t)
{
    friend_show(t < 60 ? 199 : t < 63 ? 200 : t < 67 ? 201 : 202);
    if (t == 0)
        friend_sound("noob_ball_up");
    if (t == FRIEND_ROLL)
        friend_sound("noob_ball_roll");
    if (t == port_friend_pin_hit(0))
        friend_sound("noob_strike");
}

#define FRIEND_T0 0x3c00
static long friend_run(MK3THREAD *thread, int kind)
{
    MK3OBJ  *obj   = (MK3OBJ *)thread->proc;
    uint32_t token = *mk3_frame(thread, thread->frame + 1);
    int      t;

    if (token == 0) {
        int x  = MK3_FIELD0E_S(obj->field08);
        int hx = MK3_FIELD0E_S((MK3OBJ *)(uintptr_t)obj->field00->him);
        int d  = hx >= x ? 1 : -1;

        sans_repell_for_good(obj);
        face_opponent(obj);
        memset(&port_friend, 0, sizeof port_friend);
        port_friend.side = obj->field00->field08 & 1;
        port_friend.dir  = d;
        port_friend.x    = x;
        port_friend.vx   = hx;
        port_friend.pins = (d > 0 ? SCREEN_RIGHT : SCREEN_LEFT)
                           - d * (13 + (FRIEND_PINS - 1) * FRIEND_PIN_GAP);
        port_friend.kind = kind;
        if (kind == FRIEND_FLOWERS)             /* read before they start */
            lime_port_sound("rain_shower");
        else {
            lime_port_sound("noob_ball_up");
            lime_port_sound("noob_ball_roll");
            lime_port_sound("noob_strike");
        }
        token = FRIEND_T0;
    }
    if (token < FRIEND_T0 || token > FRIEND_T0 + 600)
        return -3;
    t = (int)(token - FRIEND_T0);
    port_friend.t = t;
    if (kind == FRIEND_FLOWERS)
        flowers_tick(t);
    else
        bowls_tick(t);
    if (t == FRIEND_FALL) {
        obj->field38 = (uint32_t)(uintptr_t)t_collapse_on_ground;
        takeover_him(obj);
    }
    if (t >= (kind == FRIEND_FLOWERS ? FRIEND_RAIN_END : FRIEND_BOWL_END)) {
        port_friend.over = 1;
        return mk3_install(thread, (MK3THREADFUNC)t_friendship_complete);
    }
    *mk3_frame(thread, thread->frame + 1) = token + 1;
    thread->fieldfc = 1;
    return 1;
}

static long t_rain_friend(MK3THREAD *thread)
{
    return friend_run(thread, FRIEND_FLOWERS);
}

static long t_noob_friend(MK3THREAD *thread)
{
    return friend_run(thread, FRIEND_BOWLS);
}

/* t_do_friendship (mkfriend.c): theirs, or the one the table has */
MK3THREADFUNC port_friendship(uint32_t chr, MK3THREADFUNC h)
{
    if (chr == 0x1a)
        return (MK3THREADFUNC)t_rain_friend;
    if (chr == 0x17)
        return (MK3THREADFUNC)t_noob_friend;
    return h;
}

/* How far they may be: 320 at most, and for the bowling 90 at least. */
static void q_rain_friend(MK3OBJ *obj)
{
    get_x_dist(obj);
    if ((long)obj->field28 > 320)
        obj->field5c = 0;
    else
        q_friend(obj);
}

static void q_noob_friend(MK3OBJ *obj)
{
    get_x_dist(obj);
    if ((long)obj->field28 < 90 || (long)obj->field28 > 320)
        obj->field5c = 0;
    else
        q_friend(obj);
}

/* Scorpion's table for the low kick, its friendship asking for that distance */
#define ENTRY 18
uint32_t *port_friend_table(uint32_t chr)
{
    static uint32_t tab[2][2 * ENTRY + 1];
    uint32_t *to = tab[chr == 0x17];
    int e;

    if (to[0] == 0)
        for (e = 0; e < 2 && sm_scorp_lkc[e * ENTRY] != 0; e++) {
            memcpy(to + e * ENTRY, sm_scorp_lkc + e * ENTRY, ENTRY * 4);
            if (to[e * ENTRY + 3] == (uint32_t)(uintptr_t)q_close_friend)
                to[e * ENTRY + 3] = chr == 0x17 ? (uint32_t)(uintptr_t)q_noob_friend
                                                : (uint32_t)(uintptr_t)q_rain_friend;
        }
    return to;
}
