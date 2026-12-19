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

## 4. What he does, by reference (not yet built)

From the MUGEN character (`1.CMD`, `Sp.st`, `Finishers.st`) and the
published move list:

| Move | Input | MUGEN state |
|---|---|---|
| Lightning | B, B, HP (arcade: B, B, B, HP) | 1400..1403 |
| Water orb (control) | D, F, HP | 1000, 1411..1415, 1430/1431 |
| Super roundhouse | B + HK | 1420 |
| Fatality: thunderstorm, far | D, D, B, F, HK (web: fatality 2) | 3000, 3030..3034 |
| Fatality: uppercut, close | F, F, D, HP held and released (web: fatality 1) | 3100, 3130..3132 |
| Fatality: "FAT-ality", waters | B, F, D, B, Run (MUGEN's own) | 3200, 3230..3233 |
| Friendship (rain) | D, F, F, F, LP (MUGEN: F, F, F, LP) | 3700/3705/3701 |
| Animality | BLK, BLK, RUN, RUN, BLK | 3800, 3830..3835 |
| Babality | F, B, B, HP | 3600 |

Plus his kombos (`Kombos.st`) and brutality (`brutality.st`). The full
review of every state, with timings and damage, is
[RAIN-MUGEN-CHAR.md](RAIN-MUGEN-CHAR.md). (This table had fatalities 1 and 2
the wrong way round and the third ending in LK until 2026-12-17; the CMD is
as above.)

## 5. Seen (2026-12-17, captures from the test folder)

- `--fight 26 0`: RAIN on the health bar, his purple suit, idle, walk, hit
  and knocked down; the round runs.
- `--fight 26 18`: Rain and Scorpion both drawn, every frame.
- The select screen: his portrait under Noob Saibot.

Not seen: the VS screen, his colours 2..6 in a fight, online.
