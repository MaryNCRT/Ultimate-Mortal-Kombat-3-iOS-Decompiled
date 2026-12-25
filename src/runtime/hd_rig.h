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
/* DrawSkinnedMesh2: the block's vertices in that pose, x y z each; NULL when
 * it is no such model */
const float *port_hdrig_verts(const void *skin);
#endif
