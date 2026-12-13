/* profiles.h -- the player's profile (profiles.ini); see profiles.c. Port,
 * not in the binary. */
#ifndef UMK3_PROFILES_H
#define UMK3_PROFILES_H

/* int64_t, not long long: the game's files on 64-bit Linux are compiled with
   savestate.h's `#define long int`, which makes `long long` invalid. There
   <sys/types.h> (included before the remap) already gives int64_t, and
   <stdint.h> is only safe to include while `long` is still `long`. */
#ifndef long
#include <stdint.h>
#endif

#define PROF_NAME_MAX  24               /* characters, not bytes */
#define PROF_ICONS     24

struct profile {
    char     id[16];                    /* XXXX-XXXX-XXXX */
    char     name[PROF_NAME_MAX * 4 + 1];   /* UTF-8 */
    int      icon;                      /* 0..23, a fighter's bio art */
    unsigned color;                     /* 0xRRGGBB */
    int      dark;                      /* the gradient: 0 light (color2,
                                           white by default, into the
                                           colour), 1 dark (the colour into
                                           color2, black by default), 2
                                           custom (the colour to color2) */
    unsigned color2;                    /* 0xRRGGBB, the gradient's other end */
    int      angle;                     /* custom: a straight gradient from the
                                           colour to color2 at this angle, in
                                           degrees as CSS has it (0 up, 180
                                           down; the launcher's gradient
                                           picker); -1 the older custom look */
    int      alt;                       /* the fighter's colour less one, 0..5:
                                           1 his second (<NAME>_VERSUS2.pvr),
                                           2..5 colours 3..6 (palettes.c) */
    int      fav;                       /* the favourite fighter, 0..23 as the
                                           icon, -1 none: a preference of its
                                           own, not the icon (the ONLINE
                                           screen's PROFILE, Mary) */
};

/* profiles.ini in the folder of `ini_path` (umk3.ini's path); with none,
 * the profile is made with `default_name` and a new id, and saved. */
void prof_load(const char *ini_path, const char *default_name);
void prof_save(void);
struct profile *prof_get(void);         /* NULL before prof_load */
/* name, icon and colour back to the defaults; the id stays */
void prof_reset(const char *default_name);
/* A name's length in characters. */
int  prof_name_len(const char *s);

/* The icon at S x S, RGBA, malloc'd: the fighter's bio and endings art
 * (res/Textures/<NAME>_VERSUS.PNG; alt: the second outfit's
 * <NAME>_VERSUS2.pvr, framed the same) over the colour's glossy gradient
 * (angle: see struct profile), the same as the launcher draws it. NULL when
 * the art cannot be read. */
unsigned char *prof_icon_rgba(int icon, int alt, unsigned color, int dark,
                              unsigned color2, int angle, int S);
/* color2's default for a gradient: white, black, blood red. */
unsigned prof_shade_default(int dark);
/* the fighter's VERSUS art alone, 256 square straight RGBA, NULL if absent */
unsigned char *prof_art_rgba(int icon, int alt);
/* every icon's colours 3..6 as res/Textures/<ART>_PROFILE<n>.png (after a
 * build); how many were written */
int prof_make_files(void);
#define PROF_ALTS 6                     /* colours a profile's fighter can wear */
/* Changes whenever the icon would look different. */
unsigned prof_look_key(const struct profile *p);

/* ---- the player's record (the ONLINE screen's PROFILE > MY RECORD): the
 * online fights' counts, KING OF THE HILL's, the last matches and the
 * player's message. Its own file beside the profile's: <profile file's
 * name>_record.ini (profiles_record.ini), this machine's. */
#define PROF_RECENT  10
#define PROF_MSG_MAX 40                 /* characters */

/* where a match was played; PM_FRIEND (2026-12-13): a friend's invite,
 * no lobby -- before, those fights were not recorded at all */
enum { PM_LOBBY, PM_QUICK, PM_PARTY, PM_KOTH, PM_FRIEND, PM_N };

struct prof_match {
    int64_t when;                       /* time(), seconds */
    int  kind;                          /* PM_* */
    int  team;                          /* online_rules.h's mode: 1 VS 1, TAG TEAM, SIMUL */
    char opp[64];                       /* the opponent's name, UTF-8 */
    int  mine, theirs;                  /* the two point fighters, -1 unknown */
    char res;                           /* 'W', 'L' or 'D' */
};

struct prof_record {
    int fights, wins, losses, draws;
    int streak, best_streak;            /* fights won in a row: now, the best */
    int koth_wins, koth_crowns;         /* KING OF THE HILL: fights won, times crowned */
    int koth_best;                      /* the longest reign, in fights won as king */
    int koth_respect;                   /* respect points the spectators gave */
    int kind_fights[PM_N];              /* fights by where they were played */
    int n;                              /* matches in recent[] */
    struct prof_match recent[PROF_RECENT];   /* the newest first */
    char msg[PROF_MSG_MAX * 4 + 1];     /* the message, UTF-8, "" none */
    int  bg;                            /* the banner's stage behind the gradient: 0..13
                                           (the room's stages, debug_menu.c), -1 none */
};

struct prof_record *prof_rec(void);     /* never NULL */
/* an online fight's end: the counts, the streaks, recent[], saved */
void prof_rec_match(int kind, int team, const char *opp, int mine, int theirs, char res);
/* KING OF THE HILL: a reign of `wins` fights ended (crowns +1 at the first),
 * respect points received */
void prof_rec_koth(int crowned, int reign, int respect);
void prof_rec_set_msg(const char *msg);
/* the banner's stage (-1 none), saved */
void prof_rec_set_bg(int bg);
void prof_rec_save(void);

#endif
