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
#include "port_simul.h"

int  PortTag;
int  PortTagStage;
int  PortTagTeam[2][2] = { { -1, -1 }, { -1, -1 } };
int  PortTagRegen = 1;
int  PortTagTimeTeam = 1;
int  PortDbgTag[2];

/* Online both machines play by the same rules, so umk3.ini's two TAG TEAM
 * settings (this machine's) give way to their defaults there: one side
 * healing its bench and not the other would part the fights */
extern int  GameMode;                    /* 0x0014faa4, 4 bytes everywhere */
#define TAG_REGEN     (GameMode == 1 ? 1 : PortTagRegen)
#define TAG_TIME_TEAM (GameMode == 1 ? 1 : PortTagTimeTeam)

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
static int g_xslot[2] = { -1, -1 };     /* the one going out's */
/* their x velocity while they flip: the engine keeps its fighters' in G's
 * two fighter blocks (G+0xb8 / 0x210, set_x_vel_player), so a clone's flip
 * rose and fell on the spot */
static int32_t g_avx[2], g_xvx[2];
void gravity_n_bounds(MK3OBJ *obj);
static int g_awhich[2];                 /* and which special */
static int g_breaker[2];                /* KOMBO BREAKER used this round */
static int g_hurt[2];                   /* frames since the bar last fell */
static int g_lastbar[2];
static uint32_t g_clock[2];             /* the clock's digits, high and low */
static int g_clock_resume;              /* a knock-out's partner came in */
static int g_fatal[2];                  /* TEAM FATAL BLOW used this match */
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
    if (PortSimul && member == 1)       /* SIMUL: the partner's own */
        return simul_health(side);
    if (member == g_active[side])
        return (int)*bar(side);
    return g_hp[side][member];
}

int tag_red(int side, int member)
{
    side &= 1;
    member &= 1;
    if (PortSimul && member == 1)
        return simul_health(side);
    if (member == g_active[side])
        return (int)*bar(side);
    return g_red[side][member];
}

void tag_match_start(void)
{
    g_fatal[0] = g_fatal[1] = 0;
    tag_round_start();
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

    if (!PortTag || !TAG_TIME_TEAM)
        return -1;
    t0 = tag_health(0, 0) + tag_health(0, 1);
    t1 = tag_health(1, 0) + tag_health(1, 1);
    return t0 > t1 ? 0 : t1 > t0 ? 1 : -1;
}

void tag_timeout_bars(int winner)
{
    uint32_t *w, *l;

    if (!PortTag || PortSimul || winner < 0 || winner > 1)
        return;
    w = bar(winner);
    l = bar(winner ^ 1);
    if (*l < *w)
        return;                         /* the engine's comparison says it already */
    if (*w < 2)
        *w = 2;
    *l = *w - 1;                        /* one point under, the bar barely moves */
    l[2] = *l;                          /* and the second copy (0x370 / 0x374) */
    w[2] = *w;
    if (tag_log())
        printf("tag: time out, the team of side %d has more health: bars %u / %u\n",
               winner, (unsigned)*bar(0), (unsigned)*bar(1));
}

int tag_assist_slot(int side)
{
    return g_aslot[side & 1];
}

void tag_assist_end(int side)
{
    g_aslot[side & 1] = -1;
    g_avx[side & 1] = 0;
}

void tag_exit_end(int side)
{
    g_xslot[side & 1] = -1;
    g_xvx[side & 1] = 0;
}

void tag_clone_vx(int side, int out, int32_t vx)
{
    if (out)
        g_xvx[side & 1] = vx;
    else
        g_avx[side & 1] = vx;
}

/* Every clone alive -- an assist coming in, a fighter going out -- by its
 * pid on the TList, not only the last one of each side: a second clone
 * made while the first was still on the stage left the first without
 * gravity, standing there or hanging in the air (Mary's replays, two
 * Sindels). Each keeps its own x velocity (tag_clone_vx_slot), and one
 * that has not left after CLONE_MAX_AGE frames is hidden. */
extern MK3THREAD *mytc;
#define CLONE_MAX_AGE 300
#define ASSIST_MAX_AGE 150
static int32_t g_cvx[30];
static int g_cage[30];

static int is_clone_pid(uint32_t pid)
{
    return pid == PORT_ASSIST_PID || pid == PORT_ASSIST_PID + 1
           || pid == PORT_EXIT_PID || pid == PORT_EXIT_PID + 1;
}

static int clone_on(int side)
{
    MK3THREAD *t;

    for (t = mytc[1].next; t != NULL; t = t->next)
        if (is_clone_pid(t->pid) && (int)(t->pid & 1u) == (side & 1)
            && (int)*(int32_t *)(void *)(GrObj + t->player * GROBJ_STRIDE + 0x2c) >= 0)
            return 1;
    return 0;
}

static void clone_new(int slot)
{
    if (slot >= 0 && slot < 30) {
        g_cvx[slot] = 0;
        g_cage[slot] = 0;
    }
}

void tag_clone_vx_slot(int slot, int32_t vx)
{
    if (slot >= 0 && slot < 30)
        g_cvx[slot] = vx;
}

void tag_clone_gravity(void)
{
    MK3THREAD *t;

    if (!PortTag)
        return;
    for (t = mytc[1].next; t != NULL; t = t->next) {
        int slot = (int)t->player;
        MK3OBJ *o;

        if (!is_clone_pid(t->pid) || slot <= 1 || slot >= 30)
            continue;
        o = (MK3OBJ *)(void *)(Plyr + slot * PLYR_STRIDE);
        if (g_cvx[slot])
            o->field08->field18 = (uint32_t)g_cvx[slot];
        gravity_n_bounds(o);
        /* an assist still on after ASSIST_MAX_AGE leaves with the exit's
         * backflip: Sindel's levitation, as an assist, waits for a stick
         * nobody holds and hung in the air (Mary) */
        if ((t->pid == PORT_ASSIST_PID || t->pid == PORT_ASSIST_PID + 1)
            && g_cage[slot] + 1 == ASSIST_MAX_AGE) {
            int side = (int)(t->pid & 1u);
            StartProcAt(o, (MK3THREADFUNC)t_tag_exit);
            o->thread->pid = PORT_EXIT_PID + (uint32_t)side;
            tag_assist_end(side);
            g_cage[slot] = 0;
            if (tag_log())
                printf("tag: the assist in slot %d sent out, stuck\n", slot);
            continue;
        }
        if (++g_cage[slot] == CLONE_MAX_AGE) {
            o->field08->field2c = (uint32_t)-1;     /* never stays on */
            if (tag_log())
                printf("tag: a clone in slot %d hidden, stuck\n", slot);
        }
    }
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
        PortDbgTag[s] = 0;
        g_cool[s] = 0;
        g_acool[s] = 0;
        g_aslot[s] = -1;
        g_xslot[s] = -1;
        g_avx[s] = g_xvx[s] = 0;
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
    g_xslot[side] = (int)th->player;
    clone_new((int)th->player);
    clone->field08->field2c = obj->field08->field2c;    /* NewThread hides it */
}

void tag_send_out_slot(int side, int slot)
{
    MK3OBJ *obj = (MK3OBJ *)(void *)(Plyr + slot * PLYR_STRIDE);

    StartProcAt(obj, (MK3THREADFUNC)t_tag_exit);
    obj->thread->pid = PORT_EXIT_PID + (uint32_t)(side & 1);
    g_xslot[side & 1] = slot;
    clone_new(slot);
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
    if (clone_on(side))                 /* his assist or exit still on: no */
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
static int spawn_assist(int s, int which)
{
    MK3THREAD *th;
    MK3OBJ *clone;

    if (clone_on(s))                    /* one of his still on the stage */
        return 0;
    th = NewThread((void *)(Plyr + s * PLYR_STRIDE), (MK3THREADFUNC)t_tag_assist);
    if (th == NULL)
        return 0;
    clone = (MK3OBJ *)th->proc;
    th->pid = PORT_ASSIST_PID + (uint32_t)s;
    g_aslot[s] = (int)th->player;
    clone_new((int)th->player);
    g_awhich[s] = which;
    *(uint32_t *)(void *)((char *)clone + 0x30) =
        (uint32_t)PortTagTeam[s][g_active[s] ^ 1];
    g_acool[s] = ASSIST_COOLDOWN;
    if (tag_log())
        printf("tag: side %d assist %d, %ld\n", s, which,
               (long)PortTagTeam[s][g_active[s] ^ 1]);
    return 1;
}

static void assist_tick(long *joy, int s, long prev)
{
    int fresh = ((joy[s] & (JOY_LP | JOY_LK)) == (JOY_LP | JOY_LK)
                 && (prev & (JOY_LP | JOY_LK)) != (JOY_LP | JOY_LK))
                || ((joy[s] & PORT_JOY_ASSIST) && !(prev & PORT_JOY_ASSIST));

    if (!fresh || g_acool[s] || !can_tag(s))
        return;
    /* the stick picks the special: toward or none, away, up, down */
    if (spawn_assist(s, (joy[s] & 1) ? 2 : (joy[s] & 2) ? 3 : away(s, joy[s]) ? 1 : 0))
        joy[s] &= ~(long)(JOY_LP | JOY_LK);
}

/* The CPU's side (no human drives the slot: Pp 0x10 bit 0 clear). Every
 * second it looks at the bars: low on health, with a partner clearly
 * healthier, it tags; and now and then it calls an assist -- never while
 * being hit or in the air. On the engine's frame counter, so a rollback
 * replays the same choices. */
void MKEvent_Add(long type, long subtype, long param, long player);

static int is_cpu(int s)
{
    return (((MK3OBJ *)(void *)(Plyr + s * PLYR_STRIDE))->field00->field10 & 1u) == 0;
}

static int cpu_free(int s)
{
    MK3OBJ *obj = (MK3OBJ *)(void *)(Plyr + s * PLYR_STRIDE);

    if (*(const uint16_t *)(const void *)(G_BYTES + 0x44e) == 0)
        return 0;
    if (g_hp[s][g_active[s] ^ 1] <= 0 || (int)*bar(s) <= 0 || (int)*bar(s ^ 1) <= 0)
        return 0;
    if (g_hurt[s] < 40 || g_entry[s] < 60)
        return 0;
    return am_i_airborn(obj) == 0;
}

static int cpu_tick(int s)
{
    uint32_t f = *(const uint32_t *)(const void *)(G_BYTES + 0xa8);
    int b = g_active[s] ^ 1, hp = (int)*bar(s);

    if (f % 60 == (uint32_t)s * 30 && !g_cool[s] && cpu_free(s)
        && hp * 100 < TAG_FULL * 35 && g_hp[s][b] > hp + 40 && !clone_on(s)) {
        if (tag_log())
            printf("tag: side %d (cpu) tags\n", s);
        bench(s);
        send_out(s);
        bring_in(s);
        return 1;
    }
    if (f % 90 == 45 && (f / 90) % 3 == (uint32_t)s && !g_acool[s] && cpu_free(s))
        spawn_assist(s, (int)((f / 270) % 4));
    return 0;
}

/* TEAM FATAL BLOW: block + LP + LK (or block + ASSIST) at 30% health or
 * less, once a match: a white flash, the partner's assist, and a quarter
 * of the opponent's bar -- never his last point. */
static int fatal_tick(long *joy, int s, long prev)
{
    long w = joy[s];
    int o = s ^ 1, nb;
    int now = (w & JOY_BL) && ((w & (JOY_LP | JOY_LK)) == (JOY_LP | JOY_LK) || (w & PORT_JOY_ASSIST));
    int was = (prev & JOY_BL) && ((prev & (JOY_LP | JOY_LK)) == (JOY_LP | JOY_LK) || (prev & PORT_JOY_ASSIST));

    if (!now || was || g_fatal[s] || (int)*bar(s) * 100 > TAG_FULL * 30 || !can_tag(s))
        return 0;
    g_fatal[s] = 1;
    joy[s] &= ~(long)(JOY_BL | JOY_LP | JOY_LK);
    MKEvent_Add(3, 6, 0, s);                    /* the flash (Blood.c) */
    g_acool[s] = 0;
    spawn_assist(s, 0);
    nb = (int)*bar(o) - TAG_FULL / 4;
    if (nb < 1)
        nb = 1;
    *bar(o) = (uint32_t)nb;
    MKEvent_Add(3, 0, nb, o);
    if (tag_log())
        printf("tag: side %d TEAM FATAL BLOW\n", s);
    return 1;
}

void tag_dbg_full(void)
{
    int s;

    for (s = 0; s < 2; s++) {
        *bar(s) = TAG_FULL;
        g_lastbar[s] = TAG_FULL;
        g_hp[s][0] = g_hp[s][1] = TAG_FULL;
        g_red[s][0] = g_red[s][1] = TAG_FULL;
    }
    simul_dbg_full();
}

void tag_dbg_out(int side)
{
    int m = g_active[side & 1] ^ 1;

    g_hp[side & 1][m] = g_red[side & 1][m] = 0;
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
    if (!PortTag || PortSimul)          /* SIMUL: port_simul.c */
        return;

    for (s = 0; s < 2; s++) {
        int b = g_active[s] ^ 1;
        long w = joy[s], prev;
        int both, was;

        if (TAG_REGEN && g_hp[s][b] > 0 && g_hp[s][b] < g_red[s][b]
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
        if (PortDbgTag[s] > 0) {        /* the debug menu's TAGS NOW */
            PortDbgTag[s]--;
            if (can_tag(s)) {
                PortDbgTag[s] = 0;
                g_prev[s] = w;
                bench(s);
                send_out(s);
                bring_in(s);
                continue;
            }
        }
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
            if (!fatal_tick(joy, s, prev))  /* block + LP+LK first */
                assist_tick(joy, s, prev);  /* LP+LK / ASSIST */
            if (is_cpu(s))
                cpu_tick(s);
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

    if (PortSimul)                      /* both fight already */
        return 0;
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
