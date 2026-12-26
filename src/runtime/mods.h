/* mods.h -- the player's mods, laid over res/ (mods.c). Port, not in the
 * binary. */
#ifndef UMK3_MODS_H
#define UMK3_MODS_H

#include <stddef.h>

/* Reads <game>/mods/mods.ini and indexes every file of the mods it turns
 * on; `res_root` is the game's res/ folder. Called again, it starts over. */
void mods_init(const char *res_root);

/* The mod file that replaces `rel` (a path the engine asks for: "KANO.skin",
 * "res/audio/x.wav"), matched by its file name alone, any case. 1 and the
 * full path in `out`; 0 when no mod has it. */
int  mods_find(const char *rel, char *out, size_t n);

/* The mod picture for a texture named `stem` (no extension: "KANO_DIFFUSE"),
 * whatever its extension in the mod (.png or .pvr). The smaller copies the
 * game takes by quality are served by a mod's full one when it has no copy
 * of its own: X_LOW and X_LITE by X, X_LITE2 and X_LOW2 by X2. */
int  mods_find_texture(const char *stem, char *out, size_t n);

/* How many mods are on and how many files they replace, for the log. */
int  mods_count(int *files);

/* each mod's data.ini over the fight engine's tables, lowest first; returns
 * how many words it wrote */
int  mods_apply_data(void);

/* 1 for an online fight: the CHARACTER EDITOR's numbers go back to the
 * game's and only models and textures are taken from the mods, so both
 * machines run the same fight. 0 after it puts the mods back. */
void mods_online(int on);

/* Skins that add instead of replacing (mod.ini type=skin, mods.c): another
 * outfit for one fighter, with its own model and sheets, beside the game's.
 *
 * mods_skin_list: the skins for the fighter whose files are named
 * `texbase` ("SONYA"), their ids (1..) in `ids`; returns how many.
 * mods_skin_title: the SKIN box's word for one.
 * mods_skin_prefix: what goes in front of a file's name ("@S1@") so that
 * mods_find and mods_find_texture answer it from that skin, and with the
 * game's own file where the skin has none.
 * mods_real_name: a name without that prefix (the game's file). */
int         mods_skin_list(const char *texbase, int *ids, int max);
const char *mods_skin_title(int id);
/* skin id's model name in capitals, no extension: its palettes.ini section */
void        mods_skin_stem(int id, char *out, size_t n);
/* how many colours skin `id` has, 1..6 (mod.ini color1..6 or its
 * <NAME>_DIFFUSE<n> sheets) */
int  mods_skin_colors(int id);
int  mods_skin_is_hd(int id);
int  mods_skin_has(const char *name, int tex);   /* "@S8@X.meshset", a sheet "@S8@X": the skin has it itself */
void        mods_skin_prefix(int id, char *out, size_t n);
/* HD MODELS (mod.ini type=skin, hd=1): the setting, the skin that stands in
 * for the game's look of the fighter whose sheets are `texbase` (0: none, or
 * off), and how many such models are installed */
extern int  port_hd_models;
extern int  port_hd_seen;               /* 1: HD MODELS are what is seen; 0: F4, the game's own */
int         mods_skin_hd(const char *texbase);
int         mods_skin_hd_count(void);
const char *mods_real_name(const char *name);
int  mods_skin_sheet(int id, int i, char *out, size_t n);   /* the i-th picture of its folder, as the game asks for it; 0 past the last */

/* Online: a skin named to the other machine ("sonya|MKX|540648": fighter,
 * name, model size) and the local skin that answers to such a name, 0 none
 * -- the other player is then shown in the game's. */
void        mods_skin_key(int id, char *out, size_t n);
int         mods_skin_by_key(const char *key);

/* EXTRAS > MODS and TEXTURE PACKS (port, FrontEnd.c): every mod in the
 * order mods.ini gives, what its mod.ini says of it, and one turned on or
 * off (mods.ini written; the game takes it at its next start). An
 * ESSENTIAL mod is always on and mods_set refuses it (0). */
typedef struct {
    char folder[128], name[64];
    char author[48], version[16], category[16], desc[200];   /* the launcher's card */
    int  on, essential, pack, skin;     /* pack: category=textures */
} MODS_ITEM;
int  mods_list(MODS_ITEM *out, int max);
int  mods_set(const char *folder, int on);
int  mods_changed(void);                /* 1 once mods.ini was written */

/* The first mod that is on whose mod.ini says type=<type> ("dlss5"), in
 * mods.ini's order, from <game_dir>mods (game_dir ends in a slash); works
 * before mods_init. 1 and the mod's folder in `out`. */
int  mods_find_typed(const char *game_dir, const char *type, char *out, size_t n);

#endif
