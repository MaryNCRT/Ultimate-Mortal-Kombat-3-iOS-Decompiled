/* SPDX-License-Identifier: GPL-2.0-or-later
 * hd_statue.c: Shao Kahn's death with a model brought in for him. Port. */
#ifndef HD_STATUE_H
#define HD_STATUE_H
/* LoadAnimatedCharacter: <skinfile>.statue read, when the model has one */
void port_hdstatue_loaded(const void *skin, const char *skinfile);
/* LIME_FreeSkin */
void port_hdstatue_forget(const void *skin);
/* LIME_RenderMesh: mesh `index` of `set` about to be drawn. 1 when it was his
 * body in SK_LOOP and the HD model was drawn in its place; else *tex may be
 * the sheet the game's own body wears */
struct TEXTURE;
int  port_hdstatue_draw(const void *set, int index, struct TEXTURE **tex);
#endif
