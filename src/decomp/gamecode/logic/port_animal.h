/* Port, not in the binary: Rain's and Noob Saibot's animalities, as the logic
 * (port_animal.c) tells them to what draws them (Particles.c,
 * runtime/port_animals.c). */
#ifndef PORT_ANIMAL_H
#define PORT_ANIMAL_H

enum { ANIMAL_NONE, ANIMAL_ELEPHANT, ANIMAL_CENTIPEDE };

/* a unit of the two models, in the engine's pixels: the fighters' own models
 * are that much larger than the arcade's drawings */
#define ANIMAL_PX(u) ((u) * 17 / 16)

typedef struct {
    int kind;
    int side;           /* whose it is */
    int t;              /* ticks since it began */
    int dir;            /* 1 facing right, -1 left */
    int x;              /* the elephant's feet, or where the centipede starts */
    int vx;             /* where the rival stood */
} PORTANIMAL;

extern PORTANIMAL port_animal;

/* the change, there and back: the fire's first tick, its length, the tick in
 * it the one is hidden and the other shown */
#define CHANGE_IN    62
#define CHANGE_LEN   42
#define CHANGE_SWAP  16

#define ELE_CATCH    137        /* the ball of water closes on him */
#define ELE_LIFT     142
#define ELE_UP       185
#define ELE_THROW    212
#define ELE_GONE     233
#define ELE_BURST    366
#define ELE_BACK     540

#define CEN_CRAWL    108
#define CEN_BITE     182
#define CEN_HOLE     244
#define CEN_SINK     289
#define CEN_DIVE     310
#define CEN_GONE     353
#define CEN_EATEN    391
#define CEN_SKULL    421
#define CEN_OUT      473
#define CEN_BACK     563

#endif
