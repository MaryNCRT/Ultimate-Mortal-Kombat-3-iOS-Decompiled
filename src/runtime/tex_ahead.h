/* tex_ahead.h -- a fight's textures read ahead (tex_ahead.c). Port only. */
#ifndef TEX_AHEAD_H
#define TEX_AHEAD_H
#include "lime/pvr.h"

/* side 0 or 1 will be fighter c in the added skin `skin` (0: the game's);
 * `base` his sheets' name ("KANO"). Again with the same does nothing. */
void tex_ahead_fight(int side, int c, int skin, const char *base);
void tex_ahead_stage(int stage);
void tex_ahead_skin(int skin, const char *base);        /* the character select shows him next */
int  tex_ahead_ready(void);             /* all that was asked for is on the card (or 10 s went by) */
int  tex_ahead_skin_ready(int skin);    /* nothing of that skin's is still being read */
void tex_ahead_loaded(void);            /* the fight's load is over */
void tex_ahead_tick(void);              /* once a frame */

/* load_texture's side */
int  tex_ahead_take(const char *path, LimeImage *img, int *ok);
void tex_ahead_missed(const char *path, double secs);   /* read by the game's thread */
int  lime_tex_read(const char *path, LimeImage *img);   /* draw_gl.c: a file read and decoded */
void lime_tex_trim(void);               /* lets go of skins no longer fighting, past the card's share */
void lime_tex_ahead(const char *path);                  /* loaded, its name not the game's own yet */
int  lime_tex_have(const char *path);                   /* and whether it is loaded */
#endif
