# HD MODELS: fighters from another Mortal Kombat

> The source is now the player's installed Mortal Kombat X (Steam). What follows
> still describes the PS Vita import; the state is in docs/PROGRESS.md, 2026-12-25.

Port tooling and port code, not in the binary. The study for Mary's request
(2026-12-25): the classic UMK3 costumes of Mortal Kombat (2011) for PS Vita in
place of the iOS models, from the player's own copy, switched in GRAPHICS.

## Where it stands

| Piece | State |
|---|---|
| Bone map (`.bones.txt`) in the model importer | built, tested on real skeletons |
| Choosing the PS Vita folder, and saying what it is | built, tested |
| HD MODELS in the game's and the launcher's GRAPHICS | built; see *Checks* |
| Reading the Vita's models | **blocked**: the dump at hand is encrypted |
| Package reader, PSK import, PSK to GLB | built, tested without MK9 files: [research/MK9-VITA-ASSET-EXTRACTION.md](../research/MK9-VITA-ASSET-EXTRACTION.md) |
| Import by itself: guide, progress, stop, install, turned on | built: `HdModels.svelte`, `VitaGuide.svelte`, `mods/hdrun.js`, `lib/hdmodels.js` `install`. Tested with made-up packages only |
| The reader of MK9's meshes and textures | **missing**: `mods/hdreader.js` is null and says what it must answer. Needs a readable package |
| Any actual HD model | none |

## The PS Vita files

What was read from the dump in `PS VITA/app/PCSE00023`:

- 1085 `.xxx` in `Asset`, by name one `CHAR_<name>[_variant]` a costume. The
  extension and names (`Core`, `Engine`, `Startup`) are an Unreal Engine 3
  game's.
- **All of it is encrypted.** No `.xxx` starts with Unreal's package tag;
  their first MB measures 7.99 to 8.00 bits a byte; `VITATOC.txt`, the
  `.ini` and the `.mp4` do not read either; `sce_pfs` is there. That is the
  console's file protection, not a format of the game.

The project does not decrypt it. It needs a copy with readable files, taken
from the player's own console. So these are **not known**, and nothing here
should be read as describing them: mesh and vertex layout, UVs, weights,
bone names and hierarchy, rest pose, axes, scale, texture and material
formats, animations, and whether the packages are compressed inside.

### Which costume is which

Press from 2012 lists Ultimate Mortal Kombat 3 costumes in the Vita version
for Ermac, Noob, Rain, Reptile, Smoke, unmasked Sub-Zero and Scorpion
([Engadget](https://www.engadget.com/2012/04/27/mortal-kombat-vita-also-includes-exclusive-klassic-kostumes-for/),
[Complex](https://www.complex.com/pop-culture/2012/04/mortal-kombat-on-ps-vita-gets-exclusive-klassic-costumes)).
`CHAR_*_E` exists for exactly those seven and Mileena, so `_E` is **probably**
the UMK3 set. A guess from names until a package is opened.

| UMK3 fighter | Sheet name | Likely source |
|---|---|---|
| Scorpion | SCORPION | CHAR_Scorpion_E |
| Reptile | REPTILE | CHAR_Reptile_E |
| Ermac | ERMAC | CHAR_Ermac_E |
| Rain | RAIN (Scorpion's bones) | CHAR_Rain_E |
| Noob Saibot | NOOBSAIBOT | CHAR_Noob_E |
| Smoke, human | OLDSMOKE | CHAR_Smoke_E |
| Sub-Zero, unmasked | SUBZERO | CHAR_SubZero_E |
| Sub-Zero, classic | OLDSUBZERO | another variant, to be looked at |
| Shao Kahn | SHAOKAHN | CHAR_ShaoKahn |

Motaro stays with his iOS model: the dump has no file of his (Mary agrees).

Every other fighter with a `CHAR_` of his own can have one too. The rule
(Mary): the costume equal to UMK3's, else the one most like it, picked by
looking at every variant once they can be opened. Only the fighter's default
look is replaced, never the added skins.

## What the port already had

| Asked for | Already there |
|---|---|
| Formats | FBX, GLB, OBJ with their pictures (`modelin.js` `readModel`); PSK and PSKX added for this (`psk.js`) |
| Skeletal meshes, up to four weights a vertex | `buildSkin`, `writeSkin` |
| Different names and hierarchies | by name for Mixamo, Unreal, Unity, Biped, Source, Daz, Rigify (`retarget.js`) |
| Different rest poses | the model's arms and legs are turned to the fighter's rest, then fitted (`adjustments`, `conformers`), or its proportions kept (`proportions`) |
| Root, scale, joints, rotations, weights by hand | the importer's window |
| Several materials | `.mats` parts (`skin_mats.c`) |
| Animations from outside | an FBX take over one clip (`fbxin.js` `importAnim`) |
| Replacing, adding, priority, on and off | MOD MANAGER, `mods.c`, `type=skin` |
| Falling back | a file a mod does not have is the game's |

The game draws a skin with the fighter's own `.bones` and `.skinanim`, so an
imported model already plays every UMK3 animation. Hitboxes and moves are the
fight engine's and never look at the model.

**Missing**, and now added: a skeleton whose names are not understood lost all
its weights (`mapBones` answered null); there was no setting that turns a
whole set of models on; a replacement by file name could not tell Rain from
Scorpion; a damaged `.skin` was trusted.

## The bone map

`<model>.bones.txt` beside the model, over `skeleton.bones.txt` in the same
folder. `launcher/app/ui/src/lib/mods/bonemap.js` has the whole syntax:

```
[bones]
Spine_03   = chest
Arm_L_Roll = upperarm.L follow    moves with it, not its joint
Cape_*     = chest follow
Weapon     = -                    moves with its parent
[turn]
upperarm.L = 0 0 12
[options]
keep = on
```

(Comments go on their own line, with `#`.) Extra bones follow their parent;
missing ones leave the fighter's bone as it is; lines for bones a file does
not have are skipped, so one map serves a game's costumes. No build needed.

### Taken from Kingdom Hearts Days ReCompiled

[khdays-port](https://github.com/Yokimitsuro/khdays-port) (MIT) was studied
through its `docs/KH2_MODELS.md`: in full for the first two thirds, a summary
for the rest, and no example map was found. No code was copied.

| There | Here |
|---|---|
| `<model>.bones.txt`, bone to node | the same idea, above |
| unpaired bones follow their parent | the same |
| a mapped bone turned from its rest as the source is from its own, at the model's lengths | `keep = on` |
| read from the player's own copy, an on / off setting | HD MODELS |
| `.motions.txt`: which outside motion plays for each game one, else the game's | not built, see below |
| IK on the limbs | not needed while the game's own animations play |

## HD MODELS

- A model is a mod: `type=skin`, `hd=1`, `character=<sheet name>`. It is not in
  the SKIN box. `mods.c` `mods_skin_hd` puts it in where the game's own look
  was picked, in the select screen, fights and TAG TEAM. Another skin picked
  by the player wins.
- `hd_models=1` in umk3.ini. From the next load.
- One fighter: his mod on or off in the MOD MANAGER. All: the setting.
- Its `.skin` is walked before use (`skin_file_whole`); a damaged or missing
  one leaves the game's model.
- The launcher's IMPORT FOLDER (`lib/hdmodels.js`) keeps the folder's place in
  `graphics/hd_models.json` and copies nothing. The switch is off until a
  model is installed.

## Rig, weights and idle (Mary: keep the Vita's)

- **Rig and weights:** the mesh keeps its own weights; the map only says which
  UMK3 bone moves each of its bones. `keep = on` keeps its joints and
  proportions.
- **Online:** a match puts the game's bone lengths back, so `keep = on` models
  would be bent there. Either a second `.skin` fitted to the fighter for
  online, or the iOS model online. To be decided with a real model.
- **Idle:** the stance can be the Vita's if its animation is readable: its
  take on the stance's frames, through `importAnim`. The rest of the moves stay UMK3's, which carry the
  timing. The stance's first and last frames must meet the moves that leave
  and enter it. A `.skinanim` replaces by file name, so it would need to
  follow the HD MODELS setting; not built.
- **Fingers:** UMK3's fighters have finger bones; the map can name them.

## Next

1. A readable copy. The launcher says `readable` when it is one.
2. Read one package, CHAR_Scorpion_E: version, compression, exports. Write a
   format document in `docs/formats/` from the bytes.
3. A converter from the player's folder to GLB, finished in Blender (Mary:
   use Blender; it is the Steam one, `blender.exe --background --python`, so
   an open scene is never touched): axes, unit, materials, rig and weights
   kept, export. Then the map, then Scorpion checked as the skill's step 6 says, before the other fighters.

## Checks

2026-12-25, with no Vita model in any of them:

- `bonemap.test.mjs`: nine fighters' own meshes and skeletons, their bones
  renamed `x_00`.. so no name helps, imported through a map: every vertex
  within 0.0000 of the same import by names, none weighted again. Without the
  map all nine are refused. It proves the mapping, not a foreign rest pose.
- `hdmodels.test.js`, and the launcher's other tests: 48 pass, 2 skipped. The
  real dump is answered `encrypted`, another folder `not_mk9`.
- The game built (x64) and run in scripted fights with Noob Saibot's MK4 skin
  standing in as an HD model: Scorpion and Rain each take their own; with the
  setting off the iOS models are back; a `.skin` cut short for Shao Kahn is
  refused at start and he keeps his own; with an added skin picked for one
  Noob and the default for the other, the first keeps the skin and only the
  second takes the HD model.
- Not seen: the two GRAPHICS pages on screen, TAG TEAM, online, the select
  screen. Mary has not played it.
