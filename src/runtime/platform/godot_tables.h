/* godot_tables.h -- the tables the library takes from the player's own iOS
 * binary at each start (godot/tables.js makes the list). Port. */
#ifndef UMK3_GODOT_TABLES_H
#define UMK3_GODOT_TABLES_H
#include <stdint.h>

typedef struct { void *to; uint32_t from, n; } godot_copy;  /* from: an iOS address */
extern const godot_copy umk3_ios_copies[];
extern const unsigned   umk3_ios_ncopies;
extern const char       umk3_ios_uuid[];    /* of version 1.2.59's binary */

#endif
