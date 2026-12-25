/* SPDX-License-Identifier: GPL-2.0-or-later
 * hd_spear.c: the 3D spear of a model brought in for Scorpion. Port. */
#ifndef HD_SPEAR_H
#define HD_SPEAR_H

/* LoadAnimatedCharacter and LIME_FreeSkin */
void port_hdspear_loaded(const void *skin, const char *skinfile);
void port_hdspear_forget(const void *skin);
/* RenderExtras: from `start` (his hand when the model has its
 * own skeleton) straight to `end` in the world, or at
 * its height too when it is `stuck` there; m his 4x4 place; tip 0 when
 * the head is not seen. 0 when this skin has none: draw the game's. */
int  port_hdspear_draw(const void *skin, const float *m, const float start[3], const float end[3], int stuck, int tip);
#endif
