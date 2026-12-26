/* SPDX-License-Identifier: GPL-2.0-or-later
 * hd_rig.c: a model brought in with its own skeleton and idle. Port. */
#ifndef HD_RIG_H
#define HD_RIG_H

/* LoadAnimatedCharacter: <skinfile>.hdrig read, 1 when the model has one */
int  port_hdrig_loaded(const void *skin, const char *skinfile);
/* LIME_FreeSkin */
void port_hdrig_forget(const void *skin);
int  port_hdrig_has(const void *skin);
/* GenerateFrameVertsBySkinning, the fighter's bones just posed in `pal`
 * (MatrixPalette2) at `frame`: the model's own pose from it. The palette is
 * left where the model's joints are, for what hangs on them. */
void port_hdrig_pose(const void *skin, long frame, void *pal, int npal);
/* RenderAnimatedCharacter: this frame's body is a piece of his scene and he is
 * drawn himself. Where that has a whip of hair (Sindel's throw) his own goes
 * the way of it in the next pose */
void port_hdrig_whip(const void *skin, const void *scene, long frame);
/* RenderPlayer: player p about to be drawn with this skin, m his 4x4 place in
 * the world: how far he goes is how far his walk does */
void port_hdrig_ground(const void *p, const void *skin, const float *m);
/* RenderAnimatedCharacter: 1 when this skin is such a model and another tick
 * follows in this frame (port_tick_unseen): its bones are posed, for what rides
 * them, and nothing is drawn. Drawn in every catch-up tick, a late frame never
 * caught up: 15 ticks and 250 ms a frame, measured. */
int port_hdrig_unseen(const void *skin);
extern int port_hdrig_skipped;          /* it said so since this was cleared */
/* RenderExtras: a spear is out, and pulled back or not: whoever is on it
 * plays that */
void port_hdrig_speared(int pulled);
extern long port_hdrig_tick;            /* game_main.c: the game's ticks, what moves go by */
/* DrawSkinnedMesh2: the block's vertices in that pose, x y z each; NULL when
 * it is no such model */
/* a place on it as it is posed, as many of them at one height as at another */
int port_hdrig_somewhere(const void *skin, float (*rnd)(void), float out[3]);
/* the frame its fighter was last posed in, -1 without a .hdrig */
long port_hdrig_frame(const void *skin);
const float *port_hdrig_verts(const void *skin);
/* DrawSkinnedMesh2, lighting: how much light reaches each of the block's
 * vertices past the rest of the model, 0..255; NULL without it */
const unsigned char *port_hdrig_shade(const void *skin);
/* RenderExtras: 1 when he is on a spear just now, `out` his chest in the last
 * pose */
int port_hdrig_caught(const void *skin, float out[3]);
/* hd_spear.c: where bone `bone` of the model is in the last pose; 0 when there
 * is none */
int port_hdrig_bone_at(const void *skin, int bone, float out[3]);
/* xmas_hat.c: bone `bone` of the model in the last pose, three rows and a
 * place; 0 when there is none */
int port_hdrig_bone(const void *skin, int bone, float out[12]);
/* hd_hat.c: bone `bone` of the model as the fighter's bone `g` sees it in the
 * last pose, three rows and a place; 0 when there is none */
int port_hdrig_seen_from(const void *skin, int bone, int g, float out[12]);
#endif
