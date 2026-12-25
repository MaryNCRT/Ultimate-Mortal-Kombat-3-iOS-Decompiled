/* mkx_light.h -- ILUMINACION MKX: the fighters from Mortal Kombat X lit as
 * there. Port, not in the binary; see mkx_light.c. */
#ifndef UMK3_MKX_LIGHT_H
#define UMK3_MKX_LIGHT_H

extern int port_mkx_light;              /* umk3.ini mkx_light=1 */

/* the lights are here (the launcher made them from the player's own game)
 * and this renderer can: the option shows */
int  port_mkx_has(void);

/* <skin>.lit read with the skin, and forgotten with it */
void port_mkx_loaded(const void *skin, const char *filename);
void port_mkx_forget(const void *skin);

/* before a skin's parts are drawn (its positions in glVertexPointer), 1 when
 * they are lit so; then each part, 0 when it is not one; then the end */
int  port_mkx_begin(const void *skin, const unsigned short *tris, long nfaces);
int  port_mkx_part(long first, int palette);
void port_mkx_end(void);

/* what he wears that is not of his skin (xmas_hat.c): 1 when he is lit so;
 * then its draws between a sheet with its numbers and 0 */
int  port_mkx_lights(const void *skin);
void port_mkx_thing(unsigned sheet, const float mat[9]);

/* the stage is being drawn (GameCode.c RenderLevelBG), its floor this high */
void port_mkx_stage(int on, float floor);
/* the ground past a stage's floor, where nothing was drawn (mkx_fx.c) */
void port_mkx_ground(float floor);

/* the light the game gave the whole fighter (RenderMesh.c): how much, what is
 * added, its alpha */
extern float port_mkx_fade[4];

#endif
