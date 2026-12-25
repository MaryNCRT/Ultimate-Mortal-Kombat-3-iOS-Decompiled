/* SPDX-License-Identifier: GPL-2.0-or-later
 *
 * hd_cloth.h -- what hangs on a model from Mortal Kombat X. Port, not in the
 * binary. A place is twelve floats: a turn, rows first, and where. */
#ifndef HD_CLOTH_H
#define HD_CLOTH_H

#define CLOTH_NODES 128
typedef struct HdCloth HdCloth;
typedef struct {                        /* one player's */
    const HdCloth *of;
    long tick;
    float m[16];                        /* the player's place then */
    float p[CLOTH_NODES][3], was[CLOTH_NODES][3];
} HdHang;

/* rest: the bones' places at rest; at(ctx, v, p, &bone): a vertex and the bone
 * that moves it most, 0 past the last. NULL without a file of its own */
HdCloth *port_hdcloth_load(const char *skinfile, const float *rest, int bones,
                           int (*at)(const void *ctx, int v, float p[3], int *bone), const void *ctx);
void port_hdcloth_free(HdCloth *c);
/* world: where the animation has every bone, and where they are after; m the
 * player's place in the stage, whose floor is at `floor` */
void port_hdcloth_move(const HdCloth *c, HdHang *h, float *world, const float *m, long tick, float floor);

#endif
