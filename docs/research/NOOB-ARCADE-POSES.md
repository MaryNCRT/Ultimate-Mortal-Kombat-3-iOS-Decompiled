# Noob Saibot: arcade poses against the iOS clips

**Status: draft reference, not verified.** This file compares the 1995 arcade
sprite sheet (as published by MKWarehouse) with the clips in the iOS frame list
`res/framelists/noobsaibotframes.txt`. The iOS side comes from the binary's data;
the pairing is by sequence and frame count only. Each pairing holds only once the
clip is rendered with `tools/decomp/animate.py` and compared by eye.

No arcade image is in this repository. The sprites downloaded for comparison sit
outside the tree in `WORK/noob-arcade-ref/` (51 PNG, 203 KB, with `_sheet.png` as
a contact sheet). They are third-party rips: reference only, never shipped.

Sources read on 2026-12-10:
- https://www.mortalkombatwarehouse.com/umk3/noobsaibot/sprites/ (sprites)
- https://legacy.mortalkombatonline.com/content/games/umk3/noobsaibot/ (inputs)
- https://wiki.supercombo.gg/w/Ultimate_Mortal_Kombat_3/Noob_Saibot returned 403.

## Inputs (MKOnline)

| Move | Input |
|---|---|
| Shadow Toss | F, F, HP |
| Teleport Slam | D, U |
| Fireball | D, F, LP |
| Combos | HP HP LP HK · LK LK LK LK · HP HP D+LP LK |
| Fatality 1 (sweep) | B, B, F, F, HK |
| Fatality 2 (close) | hold BL, D, D, U, RUN |
| Animality (close) | B, F, B, F, HK |
| Babality | F, F, F, LP |
| Friendship | F, F, B, HP |
| Stage | F, D, F, BL |

MKOnline marks both fatalities, the animality, the friendship and the brutality
as not performable in the arcade or Saturn UMK3. Noob is playable there only
through cheats.

## Arcade sections against iOS clips

| Arcade (MKWarehouse id) | Frames | What the pose shows | iOS clip | Frames |
|---|---|---|---|---|
| stance 01–09 | 9 | guard, breathing | `SCSTANCE` | 9 |
| walk 01–09 | 9 | | `SCWALK` | 9 |
| run 01–12 | 12 | | `SCRUN` | 12 |
| dizzy 01–08 | 8 | | `SCSTUNNED` | 8 |
| throw 01–08 | 8 | grabs, sits back, rolls, feet up (judo roll) | `SCFLIP` | 8 |
| combos 09–31 | 22 | elbows, knees, high kicks | `SCCOMBO` + `SCKNEECOMBO` | 11 + 11 |
| combos 01–08 | 8 | throws a double-bladed hook forward and catches it back | `SCSPINHOOK` | 8 |
| special 101–103 | 3 | steps in, kneels, both palms forward | Fireball body (in `SCORPFIRE`?) | — |
| special 104–116 | 13 | the ball: pale-violet smoky skull that stretches into a trail, then fades | `SCORPFIRE` | 13 |
| special 201–204 | 4 | winds up, throws one arm straight out | Shadow Toss launch, or `SCSPEAR` | 9 |
| alt special a201–a204 | 4 | hunched forward, charging | the shadow clone running (`noob_p`, `delete_slave` in the binary) | — |
| alt special a301–a305 | 5 | kneels, reaches up and grabs overhead | Teleport Slam catch / `SCUPPERCUT` | 5 |
| alt special a401–a403 | 3 | arms up, then brings them down | Teleport Slam throw (`_t_noob_slam`) | — |
| alt special a101–a104 | 4 | straight punch then hands to face | `SCTELEPUNCH` | 1 |
| alt special a501–a502 | 2 | low lunge | `SCSWEEPKICK`? | 8 |
| alt special a601–a603 | 3 | knee up | ? | |
| finishers f101–f105 | 5 | points, raises arm overhead | `SCSUMMON`? | 5 |
| finishers f201–f207 | 7 | pulls the mask off, skull face, holds the mask | `SCMASKOFF` | 6 |
| finishers b01 | 1 | baby | `BABYSCORP`, `NOOBSAIBOTBABY.pvr` | 1 |
| finishers fr01–fr06 | 6 | holds a box | `SCJACKBOX` + `SCSKULLBOX*` | 7 |
| victory 101–106, 201–205, 301–303 | 14 | three victory poses | `SCVICTORY`, `SZVICTORY` | 3 + 3 |

Where the counts match (stance, walk, run, dizzy, throw, spin hook, the 13-frame
ball, summon), the iOS clip is most likely the same animation remade in 3D.

## The effects

- **The ball (special 104–116).** iOS has no Noob texture for it. `SCORPFIRE.pvr`
  is a single 64×64 PVRTC texture, not a sprite strip. The 13-frame `SCORPFIRE`
  clip in the frame list is the body. Candidates for drawing the ball from the
  game's own data: Reptile's `ORBBOOM` / forceball, recoloured dark violet, as
  the graphics work already did for the water bolt; `FIREBALL` / `FIREBALL2`
  scenes.
- **The spin hook (combos 01–08).** The weapon is the `SPINNER` entry in Noob's
  frame list, so iOS carries it.
- **The shadow clone.** `noob_p` and `delete_slave` at `0x162ea0` in the binary.
  The arcade draws it as a second, darker Noob running (alt a201–a204).

## What the binary says about him

- **No specials.** `DoASpecial` (armv7 0x000517f0, decompiled in
  `src/decomp/gamecode/logic/moves.c`) has 23 per-character arms, 0 to 0x16; a
  character above 0x16 falls out with no handler. Noob is 0x17.
- **No move table.** `tools/moves.py` finds 23 characters' tables; the list stops
  at `Humansmoke` (docs/engine/MOVES-TABLES.md).
- **A throw.** `t_noob_slam` (0x0004a34c) sets his number to 0x12, Scorpion,
  runs `body_slam_init`, and puts it back.
- **His clips are Scorpion's.** Every name in `noobsaibotframes.txt` uses
  Scorpion's `SC` prefix (`SCSPEAR`, `SCTELEPUNCH`, `SCSPINHOOK`, `SCORPFIRE`,
  `SCMASKOFF`), so the iOS Noob was given Scorpion's animation set on his own
  skin. None of them is proof of a Noob-only move.
- **`NOOBSAIBOT_DECAP` and `NOOBSAIBOT_FLOAT` are not his finishers.** There are
  24 `*_DECAP` and 24 `*_FLOAT` scenes, one per character: they are how each
  fighter dies to someone else's decapitation or float. HIDDEN-CONTENT.md and
  FRAMELISTS.md list them as "own finishers"; that line is wrong.
  `BABALITY_NOOBSAIBOT` is the same kind of per-character scene.

## Next step

Render each iOS clip named above with `tools/decomp/animate.py` beside the arcade
strip, and replace every `?` and "or" in the table with what the render shows.
