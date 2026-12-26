/* xmas_hat.h -- the Christmas hat (xmas_hat.c). Port, not in the binary. */
#ifndef UMK3_XMAS_HAT_H
#define UMK3_XMAS_HAT_H

/* 1 when ESSENTIALS brings the hat (XMAS_HAT.obj, .png, .ini) */
int  xmas_hat_have(void);
/* 1 on 24 and 25 December, the PC's date */
int  xmas_hat_day(void);
/* online: the other side's day. Either one's is both's, so the two machines
 * see the same hats whatever their clocks and time zones say */
void xmas_hat_net_day(int day);
/* a palette's hat: the CPAL's flag (0 by the date, 1 on, 2 off) */
int  xmas_hat_worn(int flag);
/* the hat a sheet's palette asks for (n: 1..6, CP_LIVE, CP_BASE + uid):
 * worn or not */
int  xmas_hat_for(int n);
/* the model file a skin was loaded from ("@S2@NOOBSAIBOT_STANDARD.skin") */
void xmas_hat_skin(const void *skin, const char *file, int added);
/* GameCode.c RenderPlayer, his skeleton in MatrixPalette2: the hat on his
 * head's bone. who tells the fighters apart, model is PLAYERDEF's .skin.
 * Returns 1 when he wears one. */
int  xmas_hat_wears(const void *who, const char *model, const void *skin, const void *tex, const void *ice);
void xmas_hat_draw(const void *who, const char *model, const void *skin,
                   const float *bones, const float fade[3], float alpha);
/* how the hat sits on the model's head bone (7) when that hair is to be kept
 * under it and he has it on now, or NULL (hd_rig.c tuck) */
const float *xmas_hat_tucks(const void *skin);
/* 1 when the HD model `skin` has it on now: its own cap is not drawn then
 * (skin_mats.c, "cap" in its .mats) */
int  xmas_hat_on(const void *skin);
/* Kung Lao takes his hat off and throws it: with the Christmas one on, that
 * one is drawn wherever the scene has his own (RenderScene.c). prop_for is
 * his, before his scene; prop_of finds him by his sheet (a thrown hat's
 * event) and is 0 when it is nobody's; prop draws it in the mesh's place. */
void xmas_hat_prop_for(const void *who, const char *model, const void *skin, const void *tex,
                       void *scene, const float fade[3]);
void xmas_hat_prop_none(const void *who);
int  xmas_hat_prop_of(const void *tex);
void xmas_hat_prop(float alpha);
extern int port_scene_no_hat;           /* RenderScene.c */

#endif
