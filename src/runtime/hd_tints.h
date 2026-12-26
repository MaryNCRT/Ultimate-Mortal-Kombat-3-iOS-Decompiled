/* hd_tints.h -- HD MODELS: a sheet's other colours, <sheet>.tints. Port, not
 * in the binary; see hd_tints.c. */
#ifndef UMK3_HD_TINTS_H
#define UMK3_HD_TINTS_H

/* 1 when the sheet has a .tints beside it */
int port_hd_tinted(const char *name);
/* the sheet's pixels turned to colour n (2..6, or one of the player's own,
 * custom_palettes.h). 0 when it has none, untouched */
int port_hd_tints(const char *name, int n, unsigned char *rgba, int w, int h);

#endif
