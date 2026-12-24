/* palettes.h -- colours 3 to 6, made from a fighter's own sheets. Port, not
 * in the binary (Mary 2026-11-13).
 *
 * The game has two colours a fighter: its sheets and their "2" twins
 * (KUNGLAO_DIFFUSE / _DIFFUSE2). EA made the second by turning the hue of
 * the clothes: Kung Lao's trousers are 49 degrees in the first, 196 in the
 * second, at the same saturation and value. Colours 3..6 do the same at
 * load time: aditional textures/palettes.ini says, per fighter, which sheet
 * they start from, which hues change, and each colour's hue, saturation and
 * value. A recoloured sheet is asked for under the "2" sheet's name with
 * "@P<n>@" in front ("@P3@KUNGLAO_DIFFUSE2.PNG"); the texture loader
 * (draw_gl.c) recolours it, and the cache keeps it apart from the others. */
#ifndef UMK3_PALETTES_H
#define UMK3_PALETTES_H

#include <stddef.h>
#include <stdint.h>

#define PAL_MAX 6

/* How many colours fighter `texBase` ("KUNGLAO") has: 2, or up to 6 with
 * palettes.ini. Motaro and Shao Kahn's one is the caller's business. */
int  pal_count(const char *texBase);

/* "@P3@X" -> 3 and *rest "X"; 0 for a name without the mark */
int  pal_strip(const char *name, const char **rest);

/* The mark for colour n (3..6) in out */
void pal_prefix(int n, char *out, size_t size);

/* Recolour a sheet in place, as colour n of the fighter its file `name`
 * belongs to (the longest palettes.ini section its base name starts with).
 * Returns 0 when nothing says how (the sheet is left as it is). */
int  pal_apply(const char *name, int n, uint8_t *rgba, int w, int h);
/* the PALETTE STUDIO's live colour: the sheet's changing pixels found once,
 * then only they recoloured as the colour moves */
typedef struct PalLive PalLive;
PalLive *pal_live_make(const char *name, const uint8_t *rgba, int w, int h);
int  pal_live_ref(const PalLive *L, float ref[3], float ref2[3]);
void pal_live_ref3(const PalLive *L, float ref3[3], float ref4[3]);
/* own: custom_palettes.h's CP_N numbers */
void pal_live_apply(const PalLive *L, const float *own, const uint8_t *base, uint8_t *out);
int  pal_preset(const char *texBase, int n, float out[3]);
int  pal_is_grey(const char *texBase);
int  pal_live_parts(const PalLive *L);
int  pal_zones(const char *name, char *n1, char *n2, size_t size);
/* the third part's words (palettes.ini name3); 1 when the sheet has one */
int  pal_zone3(const char *name, char *n3, size_t size);
int  pal_zone4(const char *name, char *n4, size_t size);   /* the fourth (WHITE HOOD's shoes) */
void pal_live_free(PalLive *L);

/* 1 when palettes.ini says which part of fighter `texBase`'s sheet changes
 * (the player's own colours can be made for it, custom_palettes.h) */
int  pal_recolourable(const char *texBase);

/* The fighter's sheet to start colour n from: 1 or 2 (palettes.ini base=,
 * 2 when it does not say). */
int  pal_base(const char *texBase);
/* 1 when palettes.ini has a section of exactly this name ("SONYA_ART") */
int  pal_known(const char *name);

/* The fighters palettes.ini names, for writing their colours out */
int  pal_fighters(void);
const char *pal_fighter(int i);

/* The file name of colour n of sheet `stem` (no extension):
 * KUNGLAO_DIFFUSE2 -> KUNGLAO_DIFFUSE3. 0 when it has none. */
int  pal_file_name(const char *stem, int n, char *out, size_t size);

/* Write a picture as PNG; 0 on failure */
int  pal_png_write(const char *path, const uint8_t *rgba, int w, int h);

#endif
