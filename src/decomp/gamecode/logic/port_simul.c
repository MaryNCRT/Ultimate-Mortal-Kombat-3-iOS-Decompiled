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
void MKEvent_Add(long type, long subtype, long param, long player);

static int g_slot[2] = { -1, -1 };      /* each side's partner slot */
static int g_hp[2] = { TAG_FULL, TAG_FULL };
static int g_out[2];                    /* the partner is down */
static int g_spawned;                   /* this round's partners are in */
static int32_t g_vx[2];                 /* a partner's x velocity */
static MK3THREAD *g_ref;                /* the referee, t_one_on_one */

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

void simul_round_start(void)
{
    g_slot[0] = g_slot[1] = -1;
    g_hp[0] = g_hp[1] = TAG_FULL;
    g_out[0] = g_out[1] = 0;
    g_vx[0] = g_vx[1] = 0;
    g_spawned = 0;
    g_ctx.active = 0;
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

/* aim a fighter at the nearest enemy still standing */
static void aim(int slot, int side)
{
    int cand[2], n = 0, best = -1, bd = 1 << 30, k;
    MK3OBJPROC *pp = plyr(slot)->field00;

    cand[n++] = side ^ 1;
    if (g_slot[side ^ 1] > 1)
        cand[n++] = g_slot[side ^ 1];
    for (k = 0; k < n; k++) {
        int d = abs(xpos(cand[k]) - xpos(slot));
        if (alive(cand[k]) && d < bd) {
            bd = d;
            best = cand[k];
        }
    }
    if (best < 0)
        return;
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
        for (s = 0; s < 2; s++)
            if (PortTagTeam[s][1] >= 0)
                spawn(s);
    }
    for (s = 0; s < 2; s++)             /* a partner down leaves the stage */
        if (g_out[s] == 1 && g_slot[s] > 1) {
            g_out[s] = 2;
            tag_send_out_slot(s, g_slot[s]);
            g_slot[s] = -1;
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
    if (is_partner((int)t->player, &s)) {
        g_ctx.self_partner = 1;
        g_ctx.self_side = s;
        *barw(s) = (uint32_t)g_hp[s];
        *barw(s + 2) = (uint32_t)g_hp[s];
    }
    tslot = fighter_of(obj->field00->him);
    if (tslot > 1 && is_partner(tslot, &ts)) {
        g_ctx.tgt_partner = 1;
        g_ctx.tgt_side = ts;
        *barw(ts) = (uint32_t)g_hp[ts];
        *barw(ts + 2) = (uint32_t)g_hp[ts];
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
    return slot <= 1 || alive(slot);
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
        if (g_slot[s] > 1 && alive(g_slot[s]))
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
