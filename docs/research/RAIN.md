# Rain (fighter 26): a fighter the binary does not have

Mary asked on 2026-12-17 for Rain to be added the way Noob Saibot was
([ADDING-A-CHARACTER.md](ADDING-A-CHARACTER.md)): Scorpion's model in
Rain's purples, his own portrait and VS picture, visuals and animations
after Mortal Kombat Trilogy HD, and behaviour and fatalities after the
MUGEN character in `D:\MK3 PROJECT\mugen\chars\rain`.

## 1. What the binary has for Rain: nothing

Noob Saibot was a restoration: index 23 has a slot in every per-fighter
table, his model and a 347-frame animation set. Rain is not in the iOS
game at all:

- every per-fighter table in the front end holds 26 entries, 0..25
  (`CharacterNames`, `PlayerDefs`, `IdleLists`, `MovesListTab`,
  `ochar_sound_tables`, `BioText`, `EndingsText`, `IntroLists`,
  `TheFECharacters` -- 0xa690 bytes, 26 * 0x668);
- the fight engine's per-fighter tables hold 24 to 26 (`ochar_hp_close` 24,
  `ochar_hk_close` 25, `ochar_fatalities2` 26, `character_anitabs1` 26). A
  read past the end lands in the next object, which the binary itself
  relies on for Motaro (24) and Shao Kahn (25);
- no model, sheet, portrait, sound or text names him;
- `TowerPortraitTexture` is 28 long, but 26 is the ENDURANCE card and 27 the
  "?" card.

So Rain is a new number, **26 (0x1a)**, and everything below is port code,
marked "not in the binary".

## 2. Every table grown to 27

### The fight engine (generated from the player's binary)

`tools/build/logic_tables.map` lists 55 per-fighter tables as
`chartab <symbol> <stride>`. `tools/build/logic_tables.py` (and its copy in
the launcher, `launcher/app/lib/extract/logic_tables.js`, which players'
builds run) grows each to 27 entries:

- entries 24 and 25 of a table shorter than that keep the bytes the device
  reads there (the next object's), relocated by the same rule, so Motaro
  and Shao Kahn see exactly what they saw before;
- entry 26 is a copy of Scorpion's (0x12). Until the port's own code
  fills a slot, Rain fights as Scorpion does: his moves, reactions,
  slams, lineups and voice group.

`check_logic_tables.py` still passes: every object's own extent matches the
image byte for byte. Its layout check skips the grown tables, which no
longer touch the object after them. The Python and JavaScript generators
were checked to write the same file.

Not grown, because their 27th word is other data: `ochar_animalities`
(162), `ochar_friendships` (68), `ochar_dead_adjusts` (36). Rain's
animality and friendship must be hooked by port code before those inputs
are allowed for him, as Noob's fatalities were.

### The front end (gamecode_globals.c and the decompiled files)

Grown to 27, with Rain's entry: `CharacterNames` ("RAIN"), `PlayerDefs`
(Scorpion's model, frame list and scene; sheets `RAIN_*`),
`IdleLists`/`IdlesPerPlayer`/`SizeofIdleLists` and `IntroLists` (Scorpion's),
`MovesListTab` (Scorpion's row for now), `ochar_sound_tables` (the ninjas'),
`Versus_Names*` (`RAIN_VERSUS*.PNG`), `BioText` 0x7002, `EndingsText`
0x7003, `EndingsGained`, `CharacterAvailable` (26 = 2),
`CharacterVSTexture*`, `TheFECharacters` (`FE_CHARACTER_SLOTS` 27).
Every `< 26` fighter bound in the front end and runtime became `< 27`.

- **Portrait:** `TowerPortraitTexture` grew to 29; Rain's is slot 28
  (`PORT_PORTRAIT(c)` in FrontEnd.c maps 26 to 28).
- **Select screen:** the cell under Noob Saibot, `CS_Layout[2][6]`; the
  front end loads his model at load step 27.
- **Frames:** Rain plays Scorpion's frame list, so the frame remap's owner
  word stays Scorpion's (`PORT_FRAME_OWNER` in Players.c). Without it the
  second of the two to load would take the frame ids from the first, and
  Rain against Scorpion would draw one of them without frames.
- **Name voice:** `Skrain.wav` (player's file) on the select click
  (`PortRainVoice`) and in `vs_announce`.
- **Online:** `MPLOBBY_PROTO` "4".

## 3. His pictures (player's files, ESSENTIALS `Rain/Textures`)

`tools/mods/rain_colors.py` writes them:

- **Since 2026-12-18 his sheets are classic Sub-Zero's** (Mary: Sub-Zero's
  human eyes; Scorpion's are white). Sub-Zero's model is Scorpion's, with
  the same UVs, so the sheet fits Rain's model as it is. His blue (hue
  185..235) turns into the six purples of Mary's reference picture,
  measured from it. Colour 1 is her main one, the dark magenta.
  - `RAIN_DIFFUSE[n][_LITE|_LOW].png`, n = 1..6, and `RAIN_DIFFUSE_ICE.png`
    (ESSENTIALS): from the game's own `OLDSUBZERO_DIFFUSE.pvr` and its ice
    sheet, decoded to PNG; for players without the HD pack.
  - `RAIN_HD_DIFFUSE[n][_LITE|_LOW].png` and `RAIN_HD_DIFFUSE_ICE.png` (the
    HD pack, `HD NINJAS/Characters/Rain`): from the pack's
    `OLDSUBZERO_DIFFUSE.png`. `mods_find_texture` (runtime/mods.c) takes
    them first for any `RAIN_DIFFUSE*` the game asks for, so they are used
    when the HD pack is on.
  - `python tools/mods/rain_colors.py <OLDSUBZERO_DIFFUSE.png> <out>
    --subzero [--stem RAIN_HD_DIFFUSE] --ice <ice sheet>`.
  - Checked in game (`--fight 26 3 0`) with the HD pack on and off: the
    purple suit and the human face both times. The Scorpion-based sheets
    are kept in the Test folder, `backup-rain-sheets-2026-12-18`.
- Before 2026-12-18: Scorpion's HD sheet with his yellow turned into the
  purples.
- `RAIN_VERSUS[n][_LOW].png`: **Rain's own VS picture** (Mary's, from
  Mortal Kombat Trilogy; not Scorpion's), placed as the game's are, its
  magenta turned into each colour.
- `IPADRAINPORTRAIT.png` / `RAINPORTRAIT.png`: Mary's `rain.png` (48x59),
  at 2x in the 96x118 area the game's portraits use.

## 4. What he does

His own moves since 2027-01-01 (section 6). The MUGEN character was the first
reference ([RAIN-MUGEN-CHAR.md](RAIN-MUGEN-CHAR.md)); nothing of it is used
any more.

## 5. Seen (2026-12-17, captures from the test folder)

- `--fight 26 0`: RAIN on the health bar, his purple suit, idle, walk, hit
  and knocked down; the round runs.
- `--fight 26 18`: Rain and Scorpion both drawn, every frame.
- The select screen: his portrait under Noob Saibot.

Not seen: the VS screen, his colours 2..6 in a fight, online.

## 6. His moves (2027-01-01)

Port code, **not in the binary**: `logic/port_rain.c` (what happens) and
`port_rain_fx.h` (what is seen, part of Particles.c), on the engine's own
routines.

References, both the player's own copies and neither in this repository:
- a third party's UMK3 remake for the web, which has the arcade's numbers:
  times, speeds, damage, inputs. It carries no licence: its numbers were read
  and the C written anew; no code, picture, sound or text of it is here.
- Mortal Kombat Trilogy HD: the pictures of the orb, splash, drops, lightning.

| Move | Input |
|---|---|
| Lightning | B, B, HP |
| Water orb | D, F, HP |
| Super roundhouse | B + HK |
| Fatality: the storm | D, D, B, F, HK |
| Animality: the elephant | F, U, U, HK (after a MERCY) |

Babality, friendship and stage fatality take Scorpion's inputs. The baby is
Sub-Zero's in purple, and the friendship is Rain's own, after a MUGEN
character's. The reference has one fatality only, so both of his slots hold
the storm. The reference draws its projectile over the HP that throws the orb
and the lightning; the port does not draw that one.

His files, made by `tools/build/rain_fx.py <Trilogy HD> <web game> <pictures>
<sounds>` and `tools/build/animals.py <web game> <pictures>`, go in
`textures/rain_fx` (Godot) or `aditional textures/rain_fx`, and in
`res/audio`. Without them nothing is drawn. His biography and ending are
`res/text/rain_bio` and `rain_ending` (`.EN.txt`, `.ES.txt`), the player's;
text ids 0x7002 and 0x7003.

## 7. The two animalities (2027-01-01)

`logic/port_animal.c`: Rain's elephant and Noob Saibot's centipede, with the
web game's times in ticks (`port_animal.h`). One routine for the animal, one
for the rival; it ends in the game's own `t_animality_complete`.

- Elephant: the trunk takes the rival in a ball of water, lifts and throws
  him away.
- Centipede: crawls to the rival, bites, the floor opens, it drags him down;
  the skull comes back out and then it does.

The animals are the port's own low-poly models (elephant 1402 triangles and
20 shapes, centipede 1576 and 16), textured after the reference's drawings.
`src/runtime/port_animals.c` loads and draws them. The file is `PAN1`, then
uint32 vertices, triangles and frames, two floats of uv and one of light per
vertex, x ahead / y aside / z up per vertex and frame, and uint16 triangles.
A unit is 17/16 of the engine's pixels, 64 of those to a unit of the world.
