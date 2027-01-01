/* Port, not in the binary: Rain's and Noob Saibot's friendships, as the logic
 * (port_friend.c) tells them to what draws them (port_rain_fx.h). */
#ifndef PORT_FRIEND_H
#define PORT_FRIEND_H

enum { FRIEND_NONE, FRIEND_FLOWERS, FRIEND_BOWLS };

typedef struct {
    int kind;
    int side;           /* whose it is */
    int t;              /* ticks since it began */
    int over;           /* he is done; what came up or fell stays there */
    int dir;            /* 1 facing right, -1 left */
    int x;              /* where he stands */
    int vx;             /* where the rival stood */
    int pins;           /* the first pin */
} PORTFRIEND;

extern PORTFRIEND port_friend;

#define FRIEND_RAIN_LEN  180            /* the last drop is let go */
#define FRIEND_RAIN_END  260
#define FRIEND_ROLL      60             /* the ball leaves his hand */
#define FRIEND_BOWL_END  210
#define FRIEND_FALL      150            /* the rival falls */
#define FRIEND_PINS      5
#define FRIEND_PIN_GAP   13
#define FRIEND_SPEED     4

/* the tick the ball gets to pin `i` */
int port_friend_pin_hit(int i);
#endif
