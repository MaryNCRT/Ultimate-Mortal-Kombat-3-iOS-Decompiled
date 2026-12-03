/*
 * port_tag.c -- TAG TEAM's fight state. **Port, not in the binary.** See
 * port_tag.h for what it is built on.
 *
 * The fighter who is in keeps his health where the engine keeps it, in G's
 * bar (G+0x368, one word a side -- named by `recharge_bars`). The one on the
 * bench keeps his here, with the most he can heal back to: the "red" part of
 * his bar, half of what he lost the last time he went out.
 */

#include <stdio.h>
#include <stdlib.h>
#include "mk3logic.h"
#include "port_tag.h"

int  PortTag;
int  PortTagStage;
int  PortTagTeam[2][2] = { { -1, -1 }, { -1, -1 } };
int  PortTagRegen = 1;
int  PortTagTimeTeam = 1;

void StartProcAt(MK3OBJ *obj, MK3THREADFUNC func);
long am_i_airborn(MK3OBJ *obj);
long plyrthread(MK3THREAD *thread);

static int g_active[2];                 /* which member is in */
static int g_hp[2][2];                  /* the bench's health */
static int g_red[2][2];                 /* and what it heals back to */
static int g_cool[2];                   /* frames before the next tag */
static long g_prev[2];                  /* last frame's word, for the edge */
static int g_acool[2];                  /* frames before the next assist */
static int g_entry[2];                  /* frames since the partner came in */
static int g_aslot[2] = { -1, -1 };     /* the assist's object slot */
static int g_awhich[2];                 /* and which special */
static int g_breaker[2];                /* KOMBO BREAKER used this round */
static int g_hurt[2];                   /* frames since the bar last fell */
static int g_lastbar[2];
static uint32_t g_clock[2];             /* the clock's digits, high and low */
static int g_clock_resume;              /* a knock-out's partner came in */
MK3THREAD *NewThread(void *owner, MK3THREADFUNC func);

#define TAG_COOLDOWN   45               /* frames between two tags a side */
#define ASSIST_COOLDOWN 240             /* and between two assists */
#define JOY_LP         0x020u           /* buttons[1] */
#define JOY_LK         0x100u           /* buttons[4] */
#define JOY_BL         0x040u           /* buttons[2] */
#define JOY_TOWARD     0x800u           /* GetReal6ButtonJoyBits */
#define JOY_AWAY       0x1000u
#define BREAKER_WINDOW 30               /* frames after a hit that count */
#define ENTRY_KICK_AT  12               /* the entry flip's kick, frames in */
#define TAG_HEAL_EVERY 6                /* a point of red life per 6 frames */
#define JOY_HP         0x010u           /* GetReal6ButtonJoyBits' buttons[0] */
#define JOY_HK         0x080u           /* and buttons[3] */

/* a test aid: UMK3_LOG_TAG=1, every HP+HK and why it did or did not tag */
static int tag_log(void)
{
    static int on = -1;
    if (on < 0)
        on = getenv("UMK3_LOG_TAG") != NULL;
    return on;
}

/* toward / away the opponent from the stick's left and right (1 up, 2
 * down, 4 left, 8 right), by where the two stand -- the word's own 0x800
 * and 0x1000 are not there with every layout */
static int toward(int side, long w)
{
    int mine = (int)(int16_t)MK3_FIELD0E(((MK3OBJ *)(void *)(GrObj + side * GROBJ_STRIDE)));
    int his  = (int)(int16_t)MK3_FIELD0E(((MK3OBJ *)(void *)(GrObj + (side ^ 1) * GROBJ_STRIDE)));
    return his >= mine ? (w & 8) != 0 : (w & 4) != 0;
}

static int away(int side, long w)
{
    int mine = (int)(int16_t)MK3_FIELD0E(((MK3OBJ *)(void *)(GrObj + side * GROBJ_STRIDE)));
    int his  = (int)(int16_t)MK3_FIELD0E(((MK3OBJ *)(void *)(GrObj + (side ^ 1) * GROBJ_STRIDE)));
    return his >= mine ? (w & 4) != 0 : (w & 8) != 0;
}

static uint32_t *bar(int side)
{
    return (uint32_t *)(G_BYTES + 0x368) + side;
}

int tag_active(int side)
{
    return g_active[side & 1];
}

int tag_health(int side, int member)
{
    side &= 1;
    member &= 1;
    if (member == g_active[side])
        return (int)*bar(side);
    return g_hp[side][member];
}

int tag_red(int side, int member)
{
    side &= 1;
    member &= 1;
    if (member == g_active[side])
        return (int)*bar(side);
    return g_red[side][member];
}

int tag_assist_which(int side)
{
    return g_awhich[side & 1];
}

int tag_take_clock(uint32_t *hi, uint32_t *lo)
{
    if (!PortTag || !g_clock_resume)
        return 0;
    g_clock_resume = 0;
    if (g_clock[0] + g_clock[1] == 0 || g_clock[0] * 10 + g_clock[1] >= 99)
        return 0;
    *hi = g_clock[0];
    *lo = g_clock[1];
    return 1;
}

int tag_timeout_winner(void)
{
    int t0, t1;

    if (!PortTag || !PortTagTimeTeam)
        return -1;
    t0 = tag_health(0, 0) + tag_health(0, 1);
    t1 = tag_health(1, 0) + tag_health(1, 1);
    return t0 > t1 ? 0 : t1 > t0 ? 1 : -1;
}

int tag_assist_slot(int side)
{
    return g_aslot[side & 1];
}

void tag_assist_end(int side)
{
    g_aslot[side & 1] = -1;
}

int tag_incoming(int side)
{
    return g_hp[side & 1][g_active[side & 1]];
}

long tag_char(int side, int member)
{
    return PortTagTeam[side & 1][member & 1];
}

void tag_round_start(void)
{
    int s, m;

    for (s = 0; s < 2; s++) {
        g_active[s] = 0;
        g_cool[s] = 0;
        g_acool[s] = 0;
        g_aslot[s] = -1;
        g_breaker[s] = 0;
        g_hurt[s] = 1000;
        g_entry[s] = 1000;
        g_lastbar[s] = TAG_FULL;
        g_prev[s] = 0;
        for (m = 0; m < 2; m++) {
            g_hp[s][m] = TAG_FULL;
            g_red[s][m] = TAG_FULL;
        }
    }
}

/* The member going out: what he has now, and half of what he lost since
 * his red ceiling is his to heal back on the bench. */
static void bench(int side)
{
    int a = g_active[side];
    int hp = (int)*bar(side);
    int red = g_red[side][a];

    if (hp > TAG_FULL)
        hp = TAG_FULL;
    if (red < hp)
        red = hp;
    g_hp[side][a] = hp;
    g_red[side][a] = hp > 0 ? hp + (red - hp) / 2 : 0;
}

/* the one going out, a clone that backflips away (other.c t_tag_exit),
 * made before the slot is cleared */
static void send_out(int side)
{
    MK3OBJ *obj = (MK3OBJ *)(void *)(Plyr + side * PLYR_STRIDE);
    MK3THREAD *th = NewThread((void *)obj, (MK3THREADFUNC)t_tag_exit);
    MK3OBJ *clone;

    if (th == NULL)
        return;
    clone = (MK3OBJ *)th->proc;
    th->pid = PORT_EXIT_PID + (uint32_t)side;
    clone->field08->field2c = obj->field08->field2c;    /* NewThread hides it */
}

static void bring_in(int side)
{
    MK3OBJ *obj = (MK3OBJ *)(void *)(Plyr + side * PLYR_STRIDE);

    g_active[side] ^= 1;
    g_cool[side] = TAG_COOLDOWN;
    g_entry[side] = 0;
    StartProcAt(obj, (MK3THREADFUNC)t_tag_in);
    /* read by t_tag_in when the thread first runs, as t_spawn_wingman
     * reads what t_spawn_endurance_guy leaves there */
    *(uint32_t *)(void *)((char *)obj + 0x30) =
        (uint32_t)PortTagTeam[side][g_active[side]];
}

/* A tag is taken from a fighter standing or walking in the round -- the
 * two states `plyrthread` parks in between frames (0x408 the stance read,
 * 0x46d the walk loop) -- never mid-move, in the air or hit. */
static int can_tag(int side)
{
    MK3OBJ *obj = (MK3OBJ *)(void *)(Plyr + side * PLYR_STRIDE);
    MK3THREAD *t = obj->thread;
    uint32_t token;

    if (*(const uint16_t *)(const void *)(G_BYTES + 0x44e) == 0)
        return 0;                       /* the round has not started */
    if (g_cool[side] || g_hp[side][g_active[side] ^ 1] <= 0)
        return 0;
    if ((int)*bar(side) <= 0 || (int)*bar(side ^ 1) <= 0)
        return 0;
    if (t == NULL || mk3_frame(t, t->frame)[1] != (uint32_t)(uintptr_t)plyrthread)
        return 0;
    token = *mk3_frame(t, t->frame + 1);
    if (token != 0x408 && token != 0x46d)
        return 0;
    return am_i_airborn(obj) == 0;
}

/* KOMBO BREAKER's own test: in the round, both still standing, the
 * partner too, and the fighter NOT free (that is a plain tag) */
long plyrthread(MK3THREAD *thread);
static int breaker_ok(int side)
{
    MK3OBJ *obj = (MK3OBJ *)(void *)(Plyr + side * PLYR_STRIDE);
    MK3THREAD *t = obj->thread;

    if (*(const uint16_t *)(const void *)(G_BYTES + 0x44e) == 0)
        return 0;
    if (g_hp[side][g_active[side] ^ 1] <= 0)
        return 0;
    if ((int)*bar(side) <= 0 || (int)*bar(side ^ 1) <= 0)
        return 0;
    return t != NULL && mk3_frame(t, t->frame)[1] != (uint32_t)(uintptr_t)plyrthread;
}

/* The ASSIST: LP+LK pressed together, or the ASSIST key (PORT_JOY_ASSIST),
 * from a fighter standing or walking, with his partner still standing and
 * no assist in the last ASSIST_COOLDOWN frames. The partner comes in as a
 * clone of the point fighter in a free object slot (NewThread, mk3_clone)
 * and t_tag_assist turns the clone into him. */
static void assist_tick(long *joy, int s, long prev)
{
    MK3THREAD *th;
    MK3OBJ *clone;
    int fresh = ((joy[s] & (JOY_LP | JOY_LK)) == (JOY_LP | JOY_LK)
                 && (prev & (JOY_LP | JOY_LK)) != (JOY_LP | JOY_LK))
                || ((joy[s] & PORT_JOY_ASSIST) && !(prev & PORT_JOY_ASSIST));

    if (!fresh || g_acool[s] || !can_tag(s))
        return;
    th = NewThread((void *)(Plyr + s * PLYR_STRIDE), (MK3THREADFUNC)t_tag_assist);
    if (th == NULL)
        return;
    clone = (MK3OBJ *)th->proc;
    th->pid = PORT_ASSIST_PID + (uint32_t)s;
    g_aslot[s] = (int)th->player;
    /* the stick picks the special: toward or none, away, up, down */
    g_awhich[s] = (joy[s] & 1) ? 2 : (joy[s] & 2) ? 3 : away(s, joy[s]) ? 1 : 0;
    *(uint32_t *)(void *)((char *)clone + 0x30) =
        (uint32_t)PortTagTeam[s][g_active[s] ^ 1];
    joy[s] &= ~(long)(JOY_LP | JOY_LK);
    g_acool[s] = ASSIST_COOLDOWN;
    if (tag_log())
        printf("tag: side %d assist, %ld\n", s, (long)PortTagTeam[s][g_active[s] ^ 1]);
}

void tag_tick(long *joy)
{
    int s;

    if (tag_log()) {
        static int last = -1;
        if (last != PortTag)
            printf("tag: PortTag %d\n", PortTag);
        last = PortTag;
    }
    if (!PortTag)
        return;

    for (s = 0; s < 2; s++) {
        int b = g_active[s] ^ 1;
        long w = joy[s], prev;
        int both, was;

        if (PortTagRegen && g_hp[s][b] > 0 && g_hp[s][b] < g_red[s][b]
            && *(const uint32_t *)(const void *)(G_BYTES + 0xa8) % TAG_HEAL_EVERY == 0)
            g_hp[s][b]++;
        if (g_cool[s] > 0)
            g_cool[s]--;
        if (g_acool[s] > 0)
            g_acool[s]--;

        /* the partner's entry flip: high kick at its top, the engine's own
         * jump kick (other.c t_tag_in) */
        if (g_entry[s] < 1000)
            g_entry[s]++;
        if (g_entry[s] >= ENTRY_KICK_AT && g_entry[s] < ENTRY_KICK_AT + 3)
            joy[s] |= (long)JOY_HK;

        /* the clock, while it runs, for after a knock-out (t_clock3) */
        if (*(const uint16_t *)(const void *)(G_BYTES + 0x460)
            + *(const uint16_t *)(const void *)(G_BYTES + 0x45e) != 0) {
            g_clock[0] = *(const uint16_t *)(const void *)(G_BYTES + 0x460);
            g_clock[1] = *(const uint16_t *)(const void *)(G_BYTES + 0x45e);
        }

        /* KOMBO BREAKER: toward + block, pressed while being hit (the bar
         * fell in the last BREAKER_WINDOW frames and he is not standing
         * free), once a round: the partner cuts in */
        if ((int)*bar(s) < g_lastbar[s])
            g_hurt[s] = 0;
        else if (g_hurt[s] < 1000)
            g_hurt[s]++;
        g_lastbar[s] = (int)*bar(s);
        if (!g_breaker[s] && g_hurt[s] < BREAKER_WINDOW && !(w & 0x400)
            && (w & JOY_BL) && toward(s, w)
            && !(g_prev[s] & JOY_BL) && breaker_ok(s)) {
            g_breaker[s] = 1;
            g_prev[s] = w;
            joy[s] &= ~(long)JOY_BL;
            if (tag_log())
                printf("tag: side %d kombo breaker\n", s);
            bench(s);
            send_out(s);
            bring_in(s);
            continue;
        }

        if (tag_log() && (w & 0x3f0) != (g_prev[s] & 0x3f0))
            printf("tag: side %d word 0x%lx\n", s, (unsigned long)w);
        if (w & 0x400)                  /* a special-move request: not ours */
            continue;
        /* HP+HK, or the CHANGE key (PORT_JOY_TAG) */
        both = (w & (JOY_HP | JOY_HK)) == (JOY_HP | JOY_HK) || (w & PORT_JOY_TAG);
        was = (g_prev[s] & (JOY_HP | JOY_HK)) == (JOY_HP | JOY_HK)
              || (g_prev[s] & PORT_JOY_TAG);
        prev = g_prev[s];
        g_prev[s] = w;
        if (both && !was && tag_log()) {
            MK3OBJ *o = (MK3OBJ *)(void *)(Plyr + s * PLYR_STRIDE);
            MK3THREAD *t = o->thread;
            printf("tag: side %d HP+HK, clock %u, bars %d/%d, bench %d, cool %d, "
                   "top %s token 0x%x, air %ld\n", s,
                   (unsigned)*(const uint16_t *)(const void *)(G_BYTES + 0x44e),
                   (int)*bar(s), (int)*bar(s ^ 1), g_hp[s][b], g_cool[s],
                   t && mk3_frame(t, t->frame)[1] == (uint32_t)(uintptr_t)plyrthread
                       ? "plyrthread" : "other",
                   t ? (unsigned)*mk3_frame(t, t->frame + 1) : 0u, am_i_airborn(o));
        }
        if (!both || was || !can_tag(s)) {
            assist_tick(joy, s, prev);  /* LP+LK / ASSIST, below */
            continue;
        }

        joy[s] &= ~(long)(JOY_HP | JOY_HK);
        bench(s);
        send_out(s);
        bring_in(s);
    }
}


int tag_ko_possible(unsigned winner)
{
    int loser;

    if (!PortTag || winner > 1)
        return 0;
    loser = (int)(winner ^ 1);
    if ((int)*bar(loser) > 0)
        return 0;                       /* a time-out, not a knock-out */
    return g_hp[loser][g_active[loser] ^ 1] > 0;
}

void tag_ko_spawn(unsigned winner)
{
    int loser = (int)(winner ^ 1) & 1;

    g_clock_resume = 1;                 /* the clock goes on (t_clock3) */

    g_hp[loser][g_active[loser]] = 0;
    g_red[loser][g_active[loser]] = 0;
    bring_in(loser);
}
