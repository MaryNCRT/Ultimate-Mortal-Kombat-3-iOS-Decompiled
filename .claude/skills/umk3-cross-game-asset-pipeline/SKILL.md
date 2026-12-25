---
name: umk3-cross-game-asset-pipeline
description: Bring a character model from another Mortal Kombat game (MK9 / MK 2011 on PS Vita first) into the UMK3 port as a skin or an HD MODELS pack. Use when asked to analyse a game's model format, inspect or map a skeleton, write a .bones.txt, retarget or import animations, convert textures or materials, automate Blender for a model, or work on GRAPHICS > HD MODELS.
---

# Models from other Mortal Kombat games in the UMK3 port

From a `.xxx` to a PSK, GLB and a fight, with the tools in `tools/hdmodels/`:
`docs/research/MK9-VITA-ASSET-EXTRACTION.md`.
The study, what is built and what is open: `docs/mods/HD-MODELS.md`. Read it
first. The port already draws, loads and replaces fighters: extend that, never
write a second renderer, loader or mod manager.

## Rules

- Respond to Mary in Spanish. AGENTS.md applies: engine code comes from the
  iOS binary only; mark port code "not in the binary".
- Never commit or upload a game's assets, converted ones included. The player
  brings their own copy.
- Never break or script around a console's file protection. Files that are
  still encrypted are reported as such (`launcher/app/lib/hdmodels.js`
  `inspect`); a readable copy comes from the player's own console.
- A format is only described from bytes that were read. Mark anything else
  "not verified".
- No new dependencies or third-party skills without asking.
- Tests, captures and logs go in `D:\MK3 PROJECT\WORK\claude-tests\<topic>`.
  Game runs muted, no `res` argument, `UMK3_SKIP_INTRO=1`.

## What to reuse

| Job | Where |
|---|---|
| Read FBX / GLB / OBJ | `launcher/app/ui/src/lib/mods/modelin.js` `readModel` |
| Bones by their names | `mods/retarget.js` `humanoidRole`, `mapBones` |
| Bones by a written map | `mods/bonemap.js`, `<model>.bones.txt` |
| Fit to the fighter, or keep the model's proportions | `modelin.js` `buildSkin` (`keep`) |
| Write `.skin`, `.mats`, `.bones` | `buildSkin`, `matsText`, `bonesText` |
| Animations from Blender | `mods/fbxin.js` `importAnim` |
| A fighter's rig as JSON | `tools/mods/fighter_dump.mjs` |
| Rigid pieces, sealed joints | `tools/mods/gold_skin.py`, `tools/mods/preview/joint_gaps.py` |
| Skins that add, HD models | `src/runtime/mods.c` `skin_take`, `mods_skin_hd` |

Blender work: the `blender-*` skills already installed cover modelling, UVs
and export. Use them; this skill only adds what UMK3 needs.

## Steps

1. **Source.** `inspect` the folder. Stop at `encrypted` or `unknown` and say
   so.
2. **Format.** Write down from the bytes: container and version, mesh, vertex
   layout, UVs, weights (count, encoding), skeleton (names, parents, rest),
   axes, unit, textures (format, swizzle), materials, animations. A parser is
   right when its walk lands on the last byte for every file, not for one.
3. **Out as GLB or FBX**, the source's rig and weights untouched. Do not
   weight a mesh again that brings good weights.
4. **Map.** Try with no map. For what is not known or is wrong, write
   `skeleton.bones.txt` (one for the game's skeleton) and, only where a
   character differs, `<model>.bones.txt`. Twist and helper bones: `follow`.
   Two skeletons that look alike are not the same until step 6 says so.
5. **Import** (launcher, MODS > REPLACE MODEL). `keep = on` keeps the model's
   own proportions and is the default for HD models; it is put back to the
   game's lengths online, so the pack also needs checking there.
6. **Validate**, all of it:
   - no vertex left without its file's weights (`auto` 0);
   - every one of the fighter's frames looked at: elbows, shoulders, hips,
     neck, feet on the floor; joint gaps under ~1.5 units;
   - select screen, fight, mirror fight, frozen, babality, a fatality each
     way, colour 2, SMOOTH MODELS on and off;
   - the setting off gives the iOS model back; a damaged file does too.
7. **Pack.** A folder in `mods/` per fighter, `type=skin`, `hd=1`,
   `character=<sheet name>` (Rain is `RAIN`, on Scorpion's bones).

## Tests

```
node launcher/app/test/bonemap.test.mjs <game>/res
cd launcher/app && node --test test/*.js
```

## Traps

- Replacing `SCORPION_STANDARD.skin` by name changes Rain too: they share it.
- Classic Sub-Zero and human Smoke are `OLDSUBZERO` and `OLDSMOKE`; `SUBZERO`
  is the unmasked one and `SMOKE` the robot.
- Hitboxes, moves and timing never come from the model. If a pack changes a
  replay or an online fight, it is a bug.
- Motaro has no source model in MK9 on Vita. His bones have no names
  (`bone_00`..), so any model for him needs a full map.
