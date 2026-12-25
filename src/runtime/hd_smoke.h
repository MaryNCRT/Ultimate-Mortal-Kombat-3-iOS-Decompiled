/* SPDX-License-Identifier: GPL-2.0-or-later
 *
 * hd_smoke.h -- the smoke off a model from Mortal Kombat X. Port, not in the
 * binary. */
#ifndef HD_SMOKE_H
#define HD_SMOKE_H

void port_hdsmoke_loaded(const void *skin, const char *skinfile);
void port_hdsmoke_forget(const void *skin);
/* the game puffs its own off player who (0, 1), whose model and place these
 * are; 1: this one takes its place, the next particle is not to be seen */
int port_hdsmoke_puff(int who, const void *skin, const float *m);
/* AddParticles took a slot; is what is in it seen? */
void port_hdsmoke_slot(long slot);
int port_hdsmoke_hides(long slot);
void port_hdsmoke_draw(void);

#endif
