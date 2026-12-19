/* custom_palettes.h -- the player's own colours: EXTRAS > PALETAS
 * PERSONALIZADAS. Port, not in the binary (Mary 2026-12-18).
 *
 * A palette is the part of a fighter's sheet that palettes.ini says changes
 * between its colours (the clothes), turned to a colour the player picks:
 * its hue, saturation and value -- the colour the cloth's middle tone
 * becomes. The rest of the sheet is left as it is, as colours 3..6 do.
 *
 * Kept in aditional textures/custom_palettes.ini, one section a palette:
 *
 *     [palette 3]          its number, never reused
 *     name = MY KUNG LAO
 *     fighter = 6          the game's character number
 *     hue = 120            the first part's hue, degrees
 *     hue2 = 40            the second part's (palettes.ini hue2), -1 left
 *     satx = 1.00          ADVANCED: the first part's saturation x
 *     lightx = 1.00        ADVANCED: its light x
 *     satx2, lightx2       the second part's (Mary: each its own)
 *     strength, strength2  INTENSITY: how much the colour takes, 0..1
 *
 * (The first files had absolute "sat" and "light": read as 1, the hue only
 * -- Mary 2026-12-18.)
 *
 * and its photograph, if it has one, in aditional textures/custom_palettes/
 * <number>.png.
 *
 * The game loads a fighter in one of them as colour CP_BASE + its number:
 * "@P13@KUNGLAO_DIFFUSE2.PNG" is palette 3 of Kung Lao (draw_gl.c,
 * palettes.c pal_apply). CP_LIVE is the one being made, in the studio. */
#ifndef UMK3_CUSTOM_PALETTES_H
#define UMK3_CUSTOM_PALETTES_H

#include <stddef.h>

#define CP_MAX  128
#define CP_LIVE 9                       /* the studio's colour */
#define CP_BASE 10                      /* a saved one's: CP_BASE + uid */

typedef struct {
    int   uid;
    char  name[32];
    int   ch;                           /* the game's character number */
    float hue, sat, light;              /* the hue; ADVANCED's saturation x and light x */
    float hue2, sat2, light2;           /* the second part's: hue (-1 left), saturation x, light x */
    float str1, str2;                   /* each part's INTENSITY, 0..1 */
    int   from;                         /* made from colour n's own sheet (3..6), 0 the fighter's */
} CPAL;

int         cp_count(void);
const CPAL *cp_at(int i);
const CPAL *cp_find(int uid);
/* the palettes of fighter ch, newest first; their count */
int         cp_of(int ch, int *uid, int max);
/* a new one (its uid), or 0 when the list is full */
/* c: hue, saturation x, light x; the second part's hue, saturation x,
 * light x (cp_live's) */
int         cp_add(int ch, const char *name, const float c[8]);
void        cp_set(int uid, const float c[8]);
void        cp_rename(int uid, const char *name);
/* gone from the list; its photo is kept, renamed .deleted (Mary: never
 * delete the player's files without asking -- the list asked) */
void        cp_remove(int uid);
/* aditional textures/custom_palettes/<uid>.png */
void        cp_photo_path(int uid, char *out, size_t n);
int         cp_photo_exists(int uid);

/* the colour n (CP_LIVE, or CP_BASE + uid) asks for: 1 and hue, sat,
 * light; 0 when n is neither */
int         cp_colour(int n, float out[8]);
/* the colour sheet n was made from (cp_live_from in the studio), 0 his own */
int         cp_from_of(int n);
extern int  cp_live_from;

/* the studio's colour, and the cloth's own (palettes.c measures it when it
 * recolours the studio's sheet: ORIGINAL puts it back) */
extern float cp_live[8];                /* hue, sat x, light x; hue2, sat2 x, light2 x; intensity 1, 2 */
extern float cp_ref[3];
extern float cp_ref2[3];                /* the second part's own (palettes.c) */
extern int   cp_ref_known;
/* the studio fighter's sheets' name ("KUNGLAO"): only its sheets are
 * the studio's -- another's left in the cache from before is not measured */
extern char  cp_live_base[32];
int         cp_is_live_sheet(const char *name);

/* The PALETTE STUDIO: a scene of its own in the front end, no fight
 * (FrontEnd.c FE_Task_CustomPalettes) -- the fighter in his stance, the
 * studio's panel over him (palette_studio.c). */
typedef struct {
    int on;                             /* up */
    int ready;                          /* its first frame done, the panel up */
    int ch, stage;                      /* the fighter, the backdrop's stage */
    int uid;                            /* the palette edited; 0 a new one */
    int quit;                           /* the panel: back to the list */
} CP_STUDIO;
extern CP_STUDIO cp_studio;

#endif
