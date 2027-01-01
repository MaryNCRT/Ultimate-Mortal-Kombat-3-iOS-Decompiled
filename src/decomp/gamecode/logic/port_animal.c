/*
 * port_animal.c -- Port, not in the binary: the animalities of Rain and Noob
 * Saibot, who have none there.
 *
 *      Rain    the elephant: catches the rival in a ball of water, lifts him
 *              with its trunk and throws him up into the lightning
 *      Noob    the centipede: bites him, a crack opens under him and it
 *              follows him down; his skull comes out, and then it does
 *
 * What happens and when is the UMK3 web game's (docs/research/RAIN.md,
 * section 7); the code is the port's, on the engine's own routines. The
 * animals are models of the port's (tools/build/animals.py), drawn by
 * runtime/port_animals.c from what `port_animal` says.
 */

#include <string.h>
#include "mk3logic.h"
#include "port_animal.h"

long t_animality_complete(MK3THREAD *thread);
long t_wait_forever(MK3THREAD *thread);
void animality_tune(MK3OBJ *obj);
void tsound_func(MK3OBJ *obj, uint32_t arg);
void face_opponent(MK3OBJ *obj);
void sans_repell_for_good(MK3OBJ *obj);
void set_inviso(MK3OBJ *obj);
void clear_inviso(MK3OBJ *obj);
void set_nocol(MK3OBJ *obj);
void set_noedge(MK3OBJ *obj);
void clear_noedge(MK3OBJ *obj);
void ground_player(MK3OBJ *obj);
void do_first_a9_frame(MK3OBJ *obj);
void takeover_him(MK3OBJ *obj);
void create_fx(MK3OBJ *obj);
long create_blood_proc(MK3OBJ *obj);
void shake_a11(MK3OBJ *obj);
void death_scream(MK3OBJ *obj);
void rsnd_func(MK3OBJ *unused, uint32_t which);

void port_rain_fx_bolt(int victim, int dx);     /* Particles.c */
long lime_port_sound(const char *name);
void limePlaySound(long h, float v, float p, long f);
extern int   Settings[10];
extern float MusicVol[];
extern int   port_noob_fx_hold;

PORTANIMAL port_animal;

static void animal_sound(const char *name)
{
    if (Settings[3] != 0)
        limePlaySound(lime_port_sound(name), MusicVol[Settings[3]] / 100.0f, 1.0f, 0);
}

static long animal_park(MK3THREAD *thread, uint32_t token)
{
    *mk3_frame(thread, thread->frame + 1) = token;
    thread->fieldfc = 1;
    return 1;
}

static void animal_place(MK3OBJ *part, int32_t x, int32_t y)
{
    part->field0c = (uint32_t)(x << 16);
    part->field10 = (uint32_t)y;
    part->field18 = 0;
    part->field1c = 0;
    part->field20 = 0;
}

static void animal_shake(MK3OBJ *obj, uint32_t how_far, uint32_t flips)
{
    obj->field48 = how_far << 16 | flips;
    shake_a11(obj);
}

/* the end of the elephant's trunk, in its units (animals.py) */
static void trunk_tip(int t, int *x, int *z)
{
    *x = 132;
    *z = 46;
    if (t >= ELE_THROW) {
        *x = 98;
        *z = 132 + (t - ELE_THROW) * 12;
    } else if (t >= ELE_UP) {
        *x = 108;
        *z = 100;
    } else if (t > ELE_LIFT) {
        *x -= 24 * (t - ELE_LIFT) / (ELE_UP - ELE_LIFT);
        *z += 54 * (t - ELE_LIFT) / (ELE_UP - ELE_LIFT);
    }
}

/* the rival: where the animal has him, until he is not seen again */
#define RIVAL_T0 0x3000
static long t_r_animal(MK3THREAD *thread)
{
    MK3OBJ  *obj   = (MK3OBJ *)thread->proc;
    MK3OBJ  *me    = obj->field08;
    uint32_t token = *mk3_frame(thread, thread->frame + 1);
    int32_t  g     = (int32_t)(int16_t)obj->field00->field40 << 16;
    int      t     = port_animal.t;
    int      n, x, z;

    if (token == 0) {
        set_nocol(obj);
        set_noedge(obj);
        obj->field40 = port_animal.kind == ANIMAL_ELEPHANT ? 0x1e : 0x1c;
        do_first_a9_frame(obj);
        death_scream(obj);
        token = RIVAL_T0;
    }
    if (token < RIVAL_T0 || token > RIVAL_T0 + 900)
        return -3;
    n = (int)(token - RIVAL_T0);

    if (port_animal.kind == ANIMAL_ELEPHANT) {
        if (t < ELE_GONE) {
            /* the knockdown lies some 40 over his feet: that much lower */
            trunk_tip(t, &x, &z);
            animal_place(me, port_animal.x + port_animal.dir * ANIMAL_PX(x),
                         g - ((ANIMAL_PX(z) - 40) << 16));
            return animal_park(thread, token + 1);
        }
        if (t < ELE_BURST) {            /* up there, where nobody sees him */
            set_inviso(obj);
            animal_place(me, port_animal.vx, g);
            return animal_park(thread, token + 1);
        }
    } else {
        if (t < CEN_GONE) {
            if (n == 0 || n == 22 || n == 48 || n == 80) {
                obj->field1c = 1;
                create_blood_proc(obj);
            }
            x = port_animal.vx + (n % 4 < 2 ? 2 : -2);
            z = t <= CEN_SINK ? 0 : (t - CEN_SINK) * 3;
            animal_place(me, x, g + (z << 16));
            return animal_park(thread, token + 1);
        }
    }
    set_inviso(obj);
    animal_place(me, port_animal.vx, g);
    ground_player(obj);
    if (port_animal.kind == ANIMAL_ELEPHANT) {
        obj->field1c = 0x18;
        port_noob_fx_hold++;            /* what is left of him stays there */
        create_fx(obj);
        rsnd_func(obj, 3);
    }
    return mk3_install(thread, (MK3THREADFUNC)t_wait_forever);
}

static void elephant_tick(MK3OBJ *obj, int s, int t)
{
    switch (t) {
    case ELE_CATCH:
        obj->field38 = (uint32_t)(uintptr_t)t_r_animal;
        takeover_him(obj);
        break;
    case 147:
        animal_sound("rain_orb_hit");
        break;
    case 190:
        animal_sound("rain_elephant");
        break;
    case ELE_THROW:
        animal_sound("rain_orb");
        break;
    case 274:
    case 302:
    case 332:
        port_rain_fx_bolt(s ^ 1, t == 274 ? -34 : t == 302 ? 30 : -12);
        animal_sound("rain_bolt");
        animal_shake(obj, t == 274 ? 3 : t == 302 ? 5 : 7, 2);
        break;
    case 354:
        port_rain_fx_bolt(s ^ 1, 0);
        animal_sound("rain_bolt");
        animal_shake(obj, 10, 4);
        break;
    }
}

static void centipede_tick(MK3OBJ *obj, int t)
{
    switch (t) {
    case CEN_BITE:
        obj->field38 = (uint32_t)(uintptr_t)t_r_animal;
        takeover_him(obj);
        rsnd_func(obj, 3);
        animal_shake(obj, 4, 3);
        break;
    case CEN_HOLE:
        animal_shake(obj, 3, 11);
        rsnd_func(obj, 0xa);
        break;
    case CEN_EATEN:
        tsound_func(obj, 0x24);         /* the snake's two, when it has eaten */
        tsound_func(obj, 0x25);
        animal_shake(obj, 6, 4);
        break;
    case CEN_SKULL:
        animal_sound("noob_skull");
        break;
    }
}

#define ANIMAL_T0 0x3800
static long animal_run(MK3THREAD *thread, int kind)
{
    MK3OBJ  *obj   = (MK3OBJ *)thread->proc;
    uint32_t token = *mk3_frame(thread, thread->frame + 1);
    int      s     = obj->field00->field08 & 1;
    int      back  = kind == ANIMAL_ELEPHANT ? ELE_BACK : CEN_BACK;
    int      t;

    if (token == 0) {
        int x  = MK3_FIELD0E_S(obj->field08);
        int hx = MK3_FIELD0E_S((MK3OBJ *)(uintptr_t)obj->field00->him);

        sans_repell_for_good(obj);
        face_opponent(obj);
        animality_tune(obj);
        memset(&port_animal, 0, sizeof port_animal);
        port_animal.side = s;
        port_animal.dir  = hx >= x ? 1 : -1;
        port_animal.vx   = hx;
        /* the elephant stands where its trunk reaches him */
        port_animal.x    = kind == ANIMAL_ELEPHANT
                           ? hx - port_animal.dir * ANIMAL_PX(132) : x;
        port_animal.kind = kind;
        if (kind == ANIMAL_ELEPHANT) {          /* read before it starts */
            lime_port_sound("rain_orb_hit");
            lime_port_sound("rain_elephant");
            lime_port_sound("rain_orb");
            lime_port_sound("rain_bolt");
        } else
            lime_port_sound("noob_skull");
        token = ANIMAL_T0;
    }
    if (token < ANIMAL_T0 || token > ANIMAL_T0 + 900)
        return -3;
    t = (int)(token - ANIMAL_T0);
    port_animal.t = t;
    if (t == CHANGE_IN || t == back)
        tsound_func(obj, 0x8c);                 /* the others' change */
    if (t == CHANGE_IN + CHANGE_SWAP)
        set_inviso(obj);
    if (t == back + CHANGE_SWAP)
        clear_inviso(obj);
    if (kind == ANIMAL_ELEPHANT)
        elephant_tick(obj, s, t);
    else
        centipede_tick(obj, t);
    if (t >= back + CHANGE_LEN) {
        port_animal.kind = ANIMAL_NONE;
        return mk3_install(thread, (MK3THREADFUNC)t_animality_complete);
    }
    return animal_park(thread, token + 1);
}

static long t_rain_animal(MK3THREAD *thread)
{
    return animal_run(thread, ANIMAL_ELEPHANT);
}

static long t_noob_animal(MK3THREAD *thread)
{
    return animal_run(thread, ANIMAL_CENTIPEDE);
}

/* t_do_animality (mkanimal.c): theirs, or the one the table has */
uint32_t port_animality(uint32_t chr, uint32_t h)
{
    if (chr == 0x1a)
        return (uint32_t)(uintptr_t)t_rain_animal;
    if (chr == 0x17)
        return (uint32_t)(uintptr_t)t_noob_animal;
    return h;
}
