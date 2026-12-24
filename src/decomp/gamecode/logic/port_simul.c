/*
 * port_simul.c -- SIMUL's fight state. **Port, not in the binary.** See
 * port_simul.h.
 */

#include <stdio.h>
#include <stdlib.h>
#include "mk3logic.h"
#include "port_tag.h"
#include "port_simul.h"

int PortSimul;

MK3THREAD *NewThread(void *owner, MK3THREADFUNC func);
void StartProcAt(MK3OBJ *obj, MK3THREADFUNC func);
void gravity_n_bounds(MK3OBJ *obj);
void face_opponent(MK3OBJ *obj);
void MKEvent_Add(long type, long subtype, long param, long player);

static int g_slot[2] = { -1, -1 };      /* each side's partner slot */
static int g_hp[2] = { TAG_FULL, TAG_FULL };
static int g_out[2];                    /* the partner is down */
static int g_spawned;                   /* this round's partners are in */
static int32_t g_vx[2];                 /* a partner's x velocity */
static MK3THREAD *g_ref;                /* the referee, t_one_on_one */
#define HIT_LOCK 45                     /* frames a fighter hit fights back */
static int g_lock[4];                   /* 0, 1, side 0's partner, side 1's */
static int g_lock_on[4];                /* whom he fights back */
#define AIM_HOLD   30                   /* frames a new target is kept */
#define AIM_MARGIN 0x30                 /* how much nearer to switch */
static int g_hold[4];
#define STAY_DOWN 0x40u                 /* Pp 0x10: t_check_stay_down */
static int g_down[2];                   /* a point fighter is down */
static void down_sync(void);

/* what simul_enter swapped, put back by simul_leave */
static struct {
    int active;
    int self_side, self_partner;        /* the running fighter, if a partner */
    int tgt_side, tgt_partner;          /* his target, if a partner */
    int referee;
    uint32_t bars[4];                   /* 0x368, 0x36c, 0x370, 0x374 */
    int hp0[2];                         /* the partners' health before */
} g_ctx;

static int log_on(void)
{
    static int on = -1;
    if (on < 0)
        on = getenv("UMK3_LOG_TAG") != NULL;
    return on;
}

static uint32_t *barw(int i)            /* 0x368 + i*4 */
{
    return (uint32_t *)(G_BYTES + 0x368) + i;
}

static char *grobj(int slot) { return GrObj + slot * GROBJ_STRIDE; }
static MK3OBJ *plyr(int slot) { return (MK3OBJ *)(void *)(Plyr + slot * PLYR_STRIDE); }

int simul_slot(int side) { return PortSimul ? g_slot[side & 1] : -1; }
int simul_health(int side) { return g_hp[side & 1]; }

void simul_dbg_full(void)
{
    int s;

    for (s = 0; s < 2; s++)
        if (g_hp[s] > 0)
            g_hp[s] = TAG_FULL;
}

void simul_round_start(void)
{
    g_slot[0] = g_slot[1] = -1;
    g_hp[0] = g_hp[1] = TAG_FULL;
    g_out[0] = g_out[1] = 0;
    g_vx[0] = g_vx[1] = 0;
    g_spawned = 0;
    g_ctx.active = 0;
    g_lock[0] = g_lock[1] = g_lock[2] = g_lock[3] = 0;
    g_hold[0] = g_hold[1] = g_hold[2] = g_hold[3] = 0;
}

void simul_referee(MK3THREAD *t)
{
    g_ref = t;
}

/* which of the four fighters a GrObj is: 0, 1, a partner's slot, or -1 */
static int fighter_of(uint32_t g)
{
    int s;

    for (s = 0; s < 2; s++)
        if (g == (uint32_t)(uintptr_t)grobj(s))
            return s;
    for (s = 0; s < 2; s++)
        if (g_slot[s] > 1 && g == (uint32_t)(uintptr_t)grobj(g_slot[s]))
            return g_slot[s];
    return -1;
}

static int is_partner(int slot, int *side)
{
    int s;

    for (s = 0; s < 2; s++)
        if (g_slot[s] > 1 && g_slot[s] == slot) {
            *side = s;
            return 1;
        }
    return 0;
}

static int alive(int slot)
{
    int s;

    if (slot == 0 || slot == 1)
        return (int)*barw(slot) > 0;
    if (is_partner(slot, &s))
        return g_hp[s] > 0 && !g_out[s];
    return 0;
}

static int xpos(int slot)
{
    return (int)(int16_t)MK3_FIELD0E((MK3OBJ *)(void *)grobj(slot));
}

static int lock_ix(int slot);

/* aim a fighter at the nearest enemy still standing, or at the one who
 * just hit him (turn_to) */
static void aim(int slot, int side)
{
    int cand[2], n = 0, best = -1, bd = 1 << 30, k, cur, curd = -1;
    MK3OBJPROC *pp = plyr(slot)->field00;
    int ix = lock_ix(slot);

    if (ix >= 0 && g_lock[ix] > 0) {
        g_lock[ix]--;
        if (alive(g_lock_on[ix])) {
            best = g_lock_on[ix];
            pp->him = (uint32_t)(uintptr_t)grobj(best);
            pp->field00 = plyr(best);
            return;
        }
        g_lock[ix] = 0;
    }

    cand[n++] = side ^ 1;
    if (g_slot[side ^ 1] > 1)
        cand[n++] = g_slot[side ^ 1];

    /* A target is kept a while, and given up only for one clearly nearer:
     * switching whenever the two enemies were about as far turned the
     * fighter about and changed the drone's plan every frame. */
    cur = fighter_of(pp->him);
    for (k = 0; k < n; k++)
        if (cand[k] == cur && alive(cur))
            curd = abs(xpos(cur) - xpos(slot));
    if (curd >= 0 && ix >= 0 && g_hold[ix] > 0) {
        g_hold[ix]--;
        return;
    }
    for (k = 0; k < n; k++) {
        int d = abs(xpos(cand[k]) - xpos(slot));
        if (alive(cand[k]) && d < bd) {
            bd = d;
            best = cand[k];
        }
    }
    if (best < 0)
        return;
    if (curd >= 0 && best != cur && bd + AIM_MARGIN >= curd)
        return;                         /* not clearly nearer: keep him */
    if (best != cur && ix >= 0)
        g_hold[ix] = AIM_HOLD;
    pp->him = (uint32_t)(uintptr_t)grobj(best);
    pp->field00 = plyr(best);
}

static void spawn(int side)
{
    MK3THREAD *th = NewThread((void *)plyr(side), (MK3THREADFUNC)t_simul_partner);
    MK3OBJ *p;

    if (th == NULL)
        return;
    p = (MK3OBJ *)th->proc;
    th->pid = PORT_SIMUL_PID + (uint32_t)side;
    g_slot[side] = (int)th->player;
    *(uint32_t *)(void *)((char *)p + 0x30) = (uint32_t)PortTagTeam[side][1];
    p->field08->field2c = plyr(side)->field08->field2c;     /* NewThread hides it */
    if (log_on())
        printf("simul: side %d partner %ld in slot %d\n", side,
               (long)PortTagTeam[side][1], g_slot[side]);
}

void simul_tick(void)
{
    int s;

    if (!PortSimul)
        return;
    if (!g_spawned) {
        g_spawned = 1;
        for (s = 0; s < 2; s++) {
            plyr(s)->field00->field10 &= ~STAY_DOWN;
            g_down[s] = 0;
            if (PortTagTeam[s][1] >= 0)
                spawn(s);
        }
    }
    /* A fighter out of health falls and stays down while his partner
     * fights on: the engine's own stay-down bit (Pp 0x10 bit 6), which
     * t_check_stay_down reads when he lands from the knockdown. The round
     * ends when the referee sees both of a team at 0. */
    for (s = 0; s < 2; s++)
        if (g_out[s] == 1 && g_slot[s] > 1) {
            g_out[s] = 2;
            plyr(g_slot[s])->field00->field10 |= STAY_DOWN;
        }
    for (s = 0; s < 2; s++)
        if (!g_down[s] && (int)*barw(s) <= 0 && g_slot[s] > 1 && !g_out[s]) {
            g_down[s] = 1;
            plyr(s)->field00->field10 |= STAY_DOWN;
            *barw(s) = (uint32_t)g_hp[s];
            *barw(s + 2) = (uint32_t)g_hp[s];
            if (log_on())
                printf("simul: side %d point fighter down, the partner fights on\n", s);
        }
    for (s = 0; s < 2; s++) {
        if (alive(s))
            aim(s, s);
        if (g_slot[s] > 1 && alive(g_slot[s]))
            aim(g_slot[s], s);
    }
}

/* the side and slot of a thread's own fighter; -1 when it is not one */
void simul_enter(MK3THREAD *t)
{
    MK3OBJ *obj;
    int s, tslot, ts;

    g_ctx.active = 0;
    if (!PortSimul || t == NULL)
        return;
    g_ctx.active = 1;
    g_ctx.self_partner = g_ctx.tgt_partner = g_ctx.referee = 0;
    for (s = 0; s < 4; s++)
        g_ctx.bars[s] = *barw(s);
    g_ctx.hp0[0] = g_hp[0];
    g_ctx.hp0[1] = g_hp[1];

    if (t == g_ref) {                   /* the referee: each team's best */
        g_ctx.referee = 1;
        for (s = 0; s < 2; s++) {
            int best = (int)g_ctx.bars[s];
            if (g_slot[s] > 1 && !g_out[s] && g_hp[s] > best)
                best = g_hp[s];
            *barw(s) = (uint32_t)best;
            *barw(s + 2) = (uint32_t)best;
        }
        return;
    }

    obj = (MK3OBJ *)t->proc;
    if (obj == NULL || obj->field00 == NULL)
        return;
    if (is_partner((int)t->player, &s) && !g_down[s]) {
        g_ctx.self_partner = 1;
        g_ctx.self_side = s;
        *barw(s) = (uint32_t)g_hp[s];
        *barw(s + 2) = (uint32_t)g_hp[s];
    }
    tslot = fighter_of(obj->field00->him);
    if (tslot > 1 && is_partner(tslot, &ts) && !g_down[ts]) {
        g_ctx.tgt_partner = 1;
        g_ctx.tgt_side = ts;
        *barw(ts) = (uint32_t)g_hp[ts];
        *barw(ts + 2) = (uint32_t)g_hp[ts];
    }
}

/* A side whose point fighter is down: bar_reducer refuses every hit while
 * either side's bar is 0 ("somebody is already down"), so the side's bars
 * hold the partner's health from then on, and the HUD's bar is sent the
 * point fighter's 0 back whenever a hit sent it the partner's. */
static void down_sync(void)
{
    int s, hp;

    for (s = 0; s < 2; s++) {
        if (!g_down[s])
            continue;
        hp = (int)*barw(s);
        if (hp != g_hp[s]) {
            g_hp[s] = hp;
            MKEvent_Add(3, 0, 0, s);
        }
        if (hp <= 0 && !g_out[s] && g_slot[s] > 1) {
            g_out[s] = 1;
            if (log_on())
                printf("simul: side %d partner down, the team is out\n", s);
        }
    }
}

void simul_leave(MK3THREAD *t)
{
    int s;

    (void)t;
    if (!g_ctx.active)
        return;
    g_ctx.active = 0;
    if (g_ctx.referee) {
        for (s = 0; s < 4; s++)
            *barw(s) = g_ctx.bars[s];
        return;
    }
    if (g_ctx.self_partner) {
        s = g_ctx.self_side;
        g_hp[s] = (int)*barw(s);
    }
    if (g_ctx.tgt_partner) {
        s = g_ctx.tgt_side;
        g_hp[s] = (int)*barw(s);
    }
    for (s = 0; s < 2; s++) {
        int swapped = (g_ctx.self_partner && g_ctx.self_side == s)
                      || (g_ctx.tgt_partner && g_ctx.tgt_side == s);
        if (!swapped)
            continue;
        *barw(s) = g_ctx.bars[s];
        *barw(s + 2) = g_ctx.bars[s + 2];
        /* the HUD's bar is the point fighter's: a partner's hit sent the
         * side's bar his value; send it back */
        if (g_hp[s] != g_ctx.hp0[s])
            MKEvent_Add(3, 0, (long)*barw(s), s);
        if (g_hp[s] <= 0 && !g_out[s] && g_slot[s] > 1) {
            g_out[s] = 1;
            if (log_on())
                printf("simul: side %d partner down\n", s);
        }
    }
    down_sync();
}

/* ------------------------------------------------------------- the hits
 *
 * The engine's hit test (strike_check_regs, other.c) tests the strike
 * against the striker's target alone (Pp's `him`). In SIMUL a strike that
 * misses its target is tried against the other enemy too, so every fighter
 * can hit both of the other team. For the second try the striker is aimed
 * at him and the side's bars hold his health (simul_enter loaded the
 * first target's); a hit is resolved on him, his health is stored back,
 * and the bars and the aim are put back as they were.
 */
long strike_check_regs(MK3OBJ *obj, const uint32_t *p);

static int g_strike_busy;

typedef struct {                        /* what strike_check_regs changes */
    uint32_t f14, f18, f1c, f20, f24, f28, f2c, f30, f34, f38, f48, f54, f5c, a10;
} strike_regs;

static void regs_save(MK3OBJ *o, strike_regs *r)
{
    r->f14 = o->field14; r->f18 = o->field18; r->f1c = o->field1c;
    r->f20 = o->field20; r->f24 = o->field24; r->f28 = o->field28;
    r->f2c = o->field2c; r->f30 = o->field30; r->f34 = o->field34;
    r->f38 = o->field38; r->f48 = o->field48; r->f54 = o->field54;
    r->f5c = o->field5c; r->a10 = o->a10;
}

static void regs_load(MK3OBJ *o, const strike_regs *r)
{
    o->field14 = r->f14; o->field18 = r->f18; o->field1c = r->f1c;
    o->field20 = r->f20; o->field24 = r->f24; o->field28 = r->f28;
    o->field2c = r->f2c; o->field30 = r->f30; o->field34 = r->f34;
    o->field38 = r->f38; o->field48 = r->f48; o->field54 = r->f54;
    o->field5c = r->f5c; o->a10 = r->a10;
}

/* a point fighter's own health, wherever it is now */
static uint32_t *point_hp(int side, int copy)
{
    if (g_ctx.active && g_ctx.tgt_partner && g_ctx.tgt_side == side)
        return &g_ctx.bars[side + copy * 2];
    return barw(side + copy * 2);
}

/* the fighter (0, 1 or a partner's slot) whose Pp a striker runs on: the
 * fighter himself or his projectile */
static int striker_of(MK3OBJPROC *pp)
{
    int s;

    for (s = 0; s < 2; s++)
        if (plyr(s)->field00 == pp)
            return s;
    for (s = 0; s < 2; s++)
        if (g_slot[s] > 1 && plyr(g_slot[s])->field00 == pp)
            return g_slot[s];
    return -1;
}

static int lock_ix(int slot)            /* g_lock's index for a fighter */
{
    int s;

    if (slot == 0 || slot == 1)
        return slot;
    if (is_partner(slot, &s))
        return 2 + s;
    return -1;
}

/* the victim turns to whoever hit him and fights him for a while: the
 * engine's reactions send a fighter away from the one he faces, so one hit
 * from behind would throw him at his attacker */
static void turn_to(int victim, int attacker)
{
    MK3OBJ *v = plyr(victim);
    int ix = lock_ix(victim);

    if (attacker < 0 || v->field00 == NULL)
        return;
    v->field00->him = (uint32_t)(uintptr_t)grobj(attacker);
    v->field00->field00 = plyr(attacker);
    face_opponent(v);
    if (ix >= 0) {
        g_lock[ix] = HIT_LOCK;
        g_lock_on[ix] = attacker;
    }
}

int simul_strike(MK3OBJ *obj, const uint32_t *p, long *ret)
{
    MK3OBJPROC *pp;
    int first, side, other, hit, me, k;
    uint32_t keep_him;
    MK3OBJ *keep_plyr;
    strike_regs in;
    uint32_t bar0, bar1;
    long r;

    if (!PortSimul || g_strike_busy || obj == NULL || obj->field00 == NULL)
        return 0;
    pp = obj->field00;
    first = fighter_of(pp->him);
    if (first < 0)
        return 0;
    if (first <= 1)
        side = first;
    else if (!is_partner(first, &side))
        return 0;
    if (first <= 1)                     /* the other one of his team */
        other = (g_slot[side] > 1 && g_hp[side] > 0 && !g_out[side]) ? g_slot[side] : -1;
    else
        other = (int)*point_hp(side, 0) > 0 ? side : -1;
    if (other >= 0
        && (((MK3OBJ *)(void *)grobj(other))->field30 & MK3F_NOCOL) != 0)
        other = -1;

    g_strike_busy = 1;
    regs_save(obj, &in);
    keep_him = pp->him;
    keep_plyr = pp->field00;

    /* which of the two it touches: asked first, so a miss changes nothing.
     * His own target first, as ever. */
    hit = -1;
    for (k = 0; k < 2 && hit < 0; k++) {
        int c = k == 0 ? first : other;
        if (c < 0)
            continue;
        regs_load(obj, &in);
        pp->him = (uint32_t)(uintptr_t)grobj(c);
        pp->field00 = plyr(c);
        obj->field14 = 1;
        strike_check_regs(obj, p);
        if (obj->field5c != 0)
            hit = c;
    }
    regs_load(obj, &in);
    pp->him = keep_him;
    pp->field00 = keep_plyr;

    if (hit < 0 || in.f14 != 0) {       /* a miss, or asked and not told */
        r = strike_check_regs(obj, p);
        if (hit >= 0) {
            r = 1;
            obj->field5c = 1;
        }
        g_strike_busy = 0;
        *ret = r;
        return 1;
    }

    me = striker_of(pp);
    turn_to(hit, me);
    if (hit == first) {                 /* his own target: the engine's */
        pp->him = (uint32_t)(uintptr_t)grobj(hit);
        pp->field00 = plyr(hit);
        r = strike_check_regs(obj, p);
        pp->him = keep_him;
        pp->field00 = keep_plyr;
        g_strike_busy = 0;
        *ret = r;
        return 1;
    }

    /* the other one: his health in the side's bars while it is resolved */
    pp->him = (uint32_t)(uintptr_t)grobj(hit);
    pp->field00 = plyr(hit);
    bar0 = *barw(side);
    bar1 = *barw(side + 2);
    if (hit <= 1) {
        *barw(side) = *point_hp(side, 0);
        *barw(side + 2) = *point_hp(side, 1);
    } else {
        *barw(side) = (uint32_t)g_hp[side];
        *barw(side + 2) = (uint32_t)g_hp[side];
    }
    r = strike_check_regs(obj, p);
    if (hit <= 1) {
        /* the hit sent the HUD the point fighter's value: right */
        *point_hp(side, 0) = *barw(side);
        *point_hp(side, 1) = *barw(side + 2);
        *barw(side) = bar0;
        *barw(side + 2) = bar1;
    } else if (g_down[side]) {
        down_sync();                    /* the bars are his already */
    } else {
        int hp = (int)*barw(side);
        int was = g_hp[side];
        g_hp[side] = hp;
        *barw(side) = bar0;
        *barw(side + 2) = bar1;
        if (hp != was)                  /* the hit sent the HUD his value */
            MKEvent_Add(3, 0, (long)*point_hp(side, 0), side);
        if (hp <= 0 && !g_out[side]) {
            g_out[side] = 1;
            if (log_on())
                printf("simul: side %d partner down\n", side);
        }
    }
    if (log_on())
        printf("simul: a strike on the other enemy (slot %d)\n", hit);
    pp->him = keep_him;
    pp->field00 = keep_plyr;
    g_strike_busy = 0;
    *ret = r;
    return 1;
}

int simul_set_x_vel(MK3OBJ *obj)
{
    int slot, s;

    if (!PortSimul)
        return 0;
    slot = fighter_of((uint32_t)(uintptr_t)obj->field08);
    if (slot > 1 && is_partner(slot, &s)) {
        g_vx[s] = (int32_t)obj->field1c;
        return 1;
    }
    return 0;
}

/* ------------------------------------------------------------ the bodies
 *
 * The engine's repell_func (mkrepell.c) holds apart only its two fighters:
 * closer than 0x3c and overlapping in height, each is driven away from the
 * other at 3.0 a frame. simul_repell runs the same rule for every pair with
 * a partner in it, right after repell_func and before gravity, and keeps
 * each partner inside the camera's box (G+0x468 / 0x470), which follows
 * the point fighters only. Off while G+0x456 holds the repel off (a
 * fatality, a slam, a thrown prop), as repell_func is.
 */
#define NEAR_GAP   0x3c
#define PUSH_VEL   0x30000
#define CAM_MARGIN 0x20

static long box(int slot, int off)
{
    return *(long *)(void *)(grobj(slot) + off);
}

static int solid(int slot)
{
    if ((*(uint32_t *)(void *)(grobj(slot) + 0x30) & 0x400u) != 0)
        return 0;                       /* off the arena (a pit fall) */
    return alive(slot);                 /* one down lies where he fell */
}

static void push_pair(int a, int b)
{
    long xa = xpos(a), xb = xpos(b);
    long ya = (int16_t)*(uint16_t *)(void *)(grobj(a) + 0x12);
    long yb = (int16_t)*(uint16_t *)(void *)(grobj(b) + 0x12);
    long d = xb - xa;

    if (!solid(a) || !solid(b) || d > NEAR_GAP || d < -NEAR_GAP)
        return;
    if ((box(a, 0x40) - 0x30) + ya < box(b, 0x38) + yb)
        return;                         /* a is over b */
    if (ya + box(a, 0x38) > (box(b, 0x40) - 0x30) + yb)
        return;                         /* b is over a */
    *(int32_t *)(void *)(grobj(a) + 0x18) = xa >= xb ? PUSH_VEL : -PUSH_VEL;
    *(int32_t *)(void *)(grobj(b) + 0x18) = xa >= xb ? -PUSH_VEL : PUSH_VEL;
}

static void keep_in_view(int slot)
{
    char *g = grobj(slot);
    long lft = *(int32_t *)(void *)(G_BYTES + 0x468) + CAM_MARGIN;
    long rgt = *(int32_t *)(void *)(G_BYTES + 0x470) - CAM_MARGIN;
    long x = xpos(slot);
    int32_t *vx = (int32_t *)(void *)(g + 0x18);

    if ((*(uint32_t *)(void *)(g + 0x30) & 0x400u) != 0 || lft >= rgt)
        return;
    if (x < lft) {
        *(uint16_t *)(void *)(g + 0x0e) = (uint16_t)lft;
        if (*vx < 0)
            *vx = 0;
    } else if (x > rgt) {
        *(uint16_t *)(void *)(g + 0x0e) = (uint16_t)rgt;
        if (*vx > 0)
            *vx = 0;
    }
}

void simul_repell(void)
{
    int s, n = 0, f[4];

    if (!PortSimul)
        return;
    for (s = 0; s < 2; s++)             /* the partners' own velocity */
        if (g_slot[s] > 1)
            plyr(g_slot[s])->field08->field18 = (uint32_t)g_vx[s];
    if (*(uint16_t *)(void *)(G_BYTES + 0x456) != 0)
        goto view;
    f[n++] = 0;
    f[n++] = 1;
    for (s = 0; s < 2; s++)
        if (g_slot[s] > 1)
            f[n++] = g_slot[s];
    for (s = 2; s < n; s++) {           /* each partner against the rest */
        int k;
        for (k = 0; k < s; k++)
            push_pair(f[k], f[s]);
    }
view:
    for (s = 0; s < 2; s++)
        if (g_slot[s] > 1)              /* standing or down: in view */
            keep_in_view(g_slot[s]);
}

void simul_gravity(void)
{
    int s;

    if (!PortSimul)
        return;
    for (s = 0; s < 2; s++)
        if (g_slot[s] > 1)
            gravity_n_bounds(plyr(g_slot[s]));
}
