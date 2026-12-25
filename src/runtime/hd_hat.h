/* SPDX-License-Identifier: GPL-2.0-or-later
 * hd_hat.c: the hat of a model brought in for Kung Lao. Port. */
#ifndef HD_HAT_H
#define HD_HAT_H
/* LoadAnimatedCharacter: <skinfile>.hat read, when the model has one */
void port_hdhat_loaded(const void *skin, const char *skinfile);
/* LIME_FreeSkin */
void port_hdhat_forget(const void *skin);
/* a fighter's body drawn: the texture he wears tells his hat in the scenes */
void port_hdhat_wears(const void *skin, const void *tex);
/* one of his hat's meshes about to be drawn, `worn` on the head: 1 when this
 * one was drawn in its place */
int  port_hdhat_draw(const void *tex, int worn, const float tint[3], float alpha);
#endif
