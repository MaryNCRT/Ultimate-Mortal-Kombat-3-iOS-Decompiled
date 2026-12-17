# Adding skins and attacks: the process, and how Noob Saibot was made

Port tooling and port code, not in the binary. This guide is written for the
next person, or the next agent, who adds a fighter, a move or an outfit. It
puts the whole path in one place, from the empty slot in the binary to
release 0.8.0. The other documents hold the details:

| Topic | File |
|---|---|
| The checklist for a new fighter | `.claude/skills/add-character/SKILL.md` |
| Why each step of a new fighter exists | [ADDING-A-CHARACTER.md](ADDING-A-CHARACTER.md) |
| The skin format, `.mats` parts, SMOOTH MODELS, colours 3 to 6 | [../mods/MULTI-TEXTURE-SKINS.md](../mods/MULTI-TEXTURE-SKINS.md) |
| Noob's MUGEN states, read for timings | [NOOB-MUGEN-CHAR.md](NOOB-MUGEN-CHAR.md), [NOOB-MUGEN-DISABLER.md](NOOB-MUGEN-DISABLER.md) |
| Noob's arcade poses | [NOOB-ARCADE-POSES.md](NOOB-ARCADE-POSES.md) |
| Each change, with dates and captures | [../PROGRESS.md](../PROGRESS.md), the "Noob Saibot" entries |

The rules in AGENTS.md come first. The binary is the only source of code.
Outside references give poses and timings only, and our own C is written
from them. Game, MUGEN, HD and model files never enter the repository. They
live in the player's folder or in a mod.

---

## Part 1. How Noob Saibot was made

### 1.1 The starting point

The iOS binary keeps a slot for Noob (character 23, 0x17) in every
per-character table, but most entries are 0, "" or Kano's values. He has no
special moves, Scorpion's clips serve as his frame list, and the select grid
has no cell for him. ADDING-A-CHARACTER.md §1 has the inventory. It was
written down before any code was, because it decides what is restoration of
the binary's unused data and what is new port code.

### 1.2 The order of the work

| Phase | What was built | Where |
|---|---|---|
| Roster (0.1.18, then 0.4.x as an option) | His cell on the grid, his select model and idle, his portrait, the announcer saying his name | FrontEnd.c |
| Idle and frames | An idle built from Reptile's stance with sprite-fitted arms. Substitutes for every frame a borrowed routine asks for and his list lacks, because a missing frame draws him invisible. | Players.c `port_noob_stance`, `port_noob_frames` |
| Specials (2026-12-10) | DISABLER, SHADOW THROW, TELEPORT SLAM, each after the MUGEN character's states and MK Trilogy HD's poses | logic/port_noob.c, Particles.c, Players.c |
| Kombos | His three kombos, after MUGEN's Kombos.st | port_noob.c `noob_kombos` |
| Fatalities (2026-12-10..11) | FATALITY 1, the Teleport Slams, and FATALITY 2, the Storm Cloud. Timings from MUGEN's Finishers.st, then polished after Mortal Kombat Trilogy. | port_noob.c `sm_noob_rc`, `t_noob_fatal_storm`, Particles.c `port_noob_fx_storm` |
| Part of the game (2026-12-11) | Always on the roster, online too (lobby protocol 3). His biography and ending, the ending unlock in its own save file. | FrontEnd.c, text.c, mp_eos.h |
| Polish (2026-12-11..12) | His crouch on the floor. The win pose on his own frame. The fatality's start on his teleport's rise. Colours 3 to 6. | Players.c `port_noob_duck_ground` and others |
| Outfits (2026-12-11..12) | MK4, LIGHT BLACK and WHITE HOOD, from MK Gold's models | tools/mods/gold_skin.py |
| Release 0.8.0 (2026-12-12) | All his files moved into the ESSENTIALS mod, version 1.3. The engine taught to find them there. | mods.c, draw_gl.c |

### 1.3 The working loop

Every piece followed the same loop, and Mary judged each round from the
captures:

1. **Read the reference.** MUGEN's state file gives the ticks, helpers,
   explods and sound ids. The HD sprites and the arcade give the poses.
2. **Write port code** on top of the binary's own routines: Scorpion's
   teleport, Ermac's projectile, the throw and slam machinery, `create_fx`.
   Mark it "not in the binary".
3. **Run a scripted fight**, muted, with `UMK3_SHOTS` captures of the game
   window only and `UMK3_LOG_SOUND=1` to check the sounds as text.
4. **Show the captures**, take the feedback, adjust, and repeat.
5. **Commit with a PROGRESS entry** that says what was seen and what was
   not.

### 1.4 Lessons that cost the most time

- **Missing frames make the fighter invisible.** Run `UMK3_LOG_NOOB=1` after
  adding any move: it lists every substitution and every frame still
  missing. The 0.8.0 win pose bug was this: Scorpion's victory starts on
  SCVICTORY2..4, which Noob's list does not have.
- **Sound timing is behaviour.** "Overlapping sounds" and "the storm does not
  finish" came from loops not stopped at MUGEN's tick and from repeats played
  too often. Copy the loop, the stop tick and the repeat interval, not only
  the sound id.
- **Screen shakes are counted in 3-tick flips** in the binary. A count read
  as ticks made every shake three times too long.
- **The game's sound loader takes 8-bit mono WAV only.** A 16-bit file is
  skipped without an error.
- **The announcer's "X wins" is two clips joined**: the name, then
  `Skwins1`, byte for byte, as the binary's own files are made.
- **Fit poses from each limb's own joint**, in the game camera's view. Fitting
  the whole body at once, or at the sprite's 3/4 angle, twisted the torso.

---

## Part 2. Adding an attack

A move is port code in the fighter's logic file. It is never a mod, because
online play only shares models, pictures, and an essential mod's sounds and
texts. Gameplay has to be the same on both machines.

### 2.1 Steps

1. **Pick the reference and read it whole.** For a MUGEN move, list its
   states, and for each state its ticks, velocity, hit definitions, helpers,
   explods and `PlaySnd` lines. Write them down in `docs/research/` first.
2. **Choose the binary routine to build on.** A projectile starts from
   Ermac's or Sub-Zero's. A teleport starts from Scorpion's. A throw starts
   from the ninja throw (`t_njsl3`). The reaction table (`_reaction_table`)
   has free slots for a new victim reaction (Noob's Disabler uses 0x18).
3. **Hook the input.**
   - A special: an entry in the fighter's input table at his index, for
     example `secret_move_search` on `ochar_lp_close[23]`, installed from
     `fight_runtime_init`.
   - A kombo: his kombo table, as `noob_kombos` does.
   - A fatality: an empty slot such as `ochar_hk_close[23]` or
     `ochar_fatalities2[23]`, with distance and FINISH HIM checks. other.c
     `is_finish_him_allowed` had to let 0x17 through.
4. **Keep every gameplay variable in the logic file's state** (port_noob.c).
   Rollback and save states only carry that. A static variable in render or
   sound code must never decide gameplay.
5. **Animate it.**
   - Reuse his own clips where they fit. Otherwise, write fitted poses into
     his unnamed frames at load (Players.c `port_noob_tele_poses`,
     `port_noob_arm_poses`). The rotations are fitted offline to the HD
     sprites, one limb at a time.
   - Check that no frame he asks for is missing (`UMK3_LOG_NOOB=1`).
6. **Effects** go in Particles.c, drawn from sprites in the player's
   `aditional textures/` folder or in a mod (0.8.0: the file
   `noob_disabler_l3.png` in ESSENTIALS answers for
   `aditional textures/noob_disabler/l3.png`).
7. **Sounds**: convert them to 8-bit mono WAV, name them
   `<fighter>_<what>.wav`, put them in a mod's `audio/` folder or in
   `res/audio/`, and preload them in a pause (`noob_preload`). Play them
   only when the file exists (`lime_port_tune_exists`).
8. **List the move**: GameCode.c's moves page and trainer rows
   (`PortNoobSpecials`, `PortNoobFinishers`, `ft_row`), and the launcher's
   CHARACTER EDITOR (`ModEditor.svelte` `PORT_MOVES`).
9. **Test.** Use a scripted fight with `UMK3_PRACTICE=1` and `UMK3_KEYS`
   (with `buttons=6` in umk3.ini for hp/lp/hk/lk). For a fatality use the
   trainer (`UMK3_FT="23,0,0,n"`). Take window captures and the sound log.
10. **Document it**: a PROGRESS entry marked "port code, draft" until Mary
    has played it, and the move's line in ADDING-A-CHARACTER.md.

---

## Part 3. Adding a skin (an outfit from an outside model)

An outfit is a `type=skin` mod. It adds an entry to the SKIN box beside the
fighter's own models. The fighter's bones, frames and lighting stay the
game's. Only the mesh and its pictures change.

### 3.1 What you need

- **The fighter's rig:**
  `node tools/mods/fighter_dump.mjs <Test>/res NOOBSAIBOT 216 rig.json`.
  This dumps the bones, the bind pose, frame 216's pose and the launcher's
  T-pose, each with the mesh and every vertex's weights.
- **Every frame's skeleton, for offline checks:**
  `node tools/mods/fighter_poses.mjs <Test>/res NOOBSAIBOT poses.json`.
  Then, in the same folder, `python tools/mods/preview/idle_poses.py` adds
  his real in-game idle as frames 1000..1008. His idle is rewritten at load,
  so frame 216 is not what players see.
- **The model**, in the player's files and never in git. For MK Gold, each
  bone is one OBJ object, with a COLLADA `.dae` beside it carrying the
  skeleton, in a rest pose and a T-pose.

### 3.2 Build it

```
python tools/mods/gold_skin.py rig.json "<mk gold dir>" MK4 "<out dir>"
```

The output is the `.skin`, its `.skin.mats`, the sheet, the sheet's COLOR 2
and frozen copies, and the `mod.ini`. What the tool does, in order (the
details are in MULTI-TEXTURE-SKINS.md):

1. **Turns the file's axes onto the game's** (Z up to Y up, facing +Z). The
   sides are checked from the joints. A first try guessed and the model came
   out backwards.
2. **Fits joint to joint in the T-pose** with one similarity transform, then
   turns each limb about its own joint onto the fighter's bone and stretches
   it to its length.
3. **Weights.**
   - Limbs and the head are rigid on one bone.
   - Knee and elbow are hinges.
   - The torso, the pelvis and the cloth take the weights of the fighter's
     own mesh where they lie. The game's torso has five bones where MK
     Gold's has one, and a rigid torso would open at the waist.
4. **Gives each vertex one rest position** (per-bone local positions from one
   point). Otherwise a vertex shared by two bones lands in two places, which
   made the ankles thin.
5. **Applies per-skin fixes from `PRESETS`**, each requested by Mary:

   | Option | What it does | Used by |
   |---|---|---|
   | `head_pitch` | Bows the head this many degrees, about its base | MK4 12, LIGHT BLACK 22, WHITE HOOD 24 |
   | `head_world` | Keeps the head as first fitted, turned in world space and not the head bone's frame | WHITE HOOD |
   | `neck_widen` | Widens the neck around the neck/head joints | MK4 1.25 |
   | `neck_follows_head` | Keeps the original neck; only its top follows the head | LIGHT BLACK |
   | `clavicle` | How much of the clavicles' weight the torso takes (stops bare shoulders rising when the stance hunches) | LIGHT BLACK 0.5 |
   | `foot_like` | Seats the feet with another skin's foot | LIGHT BLACK (MK4's) |
   | `flat` | Pieces left out of SMOOTH MODELS (each triangle gets its own corners) | MK4's crotch flap |
   | `seam_weld` | Radius over which a limb's rim and the body's rim meet half-way in weights (shoulders, hips), so they cannot part | LIGHT BLACK 5 |
   | `top_blend` | How much of the upper arm's (or thigh's) top goes with the body, and over what fraction of the bone | LIGHT BLACK arms (0.9, 0.5) |
   | `mesh_like` | Pieces shaped as another rip's when both have the same mesh, keeping this skin's own UVs and picture | LIGHT BLACK's boots as MK4's |

6. **Seals every joint** (always, every skin). Where two pieces touch, the
   vertices of both take the same weights from one field. Vertices with
   equal weights cannot part in any pose, so the seams stay closed in every
   animation, the game's own written poses included. Rigid pieces (head,
   hands, feet, `flat` parts) keep theirs and the neighbour follows them.
   `seal_in` (4) and `seal_fade` (6) per preset; details and the measures in
   MULTI-TEXTURE-SKINS.md, "Every joint sealed". **Any model made of
   separate pieces needs this pass**: weights tuned joint by joint only
   narrow the gaps.

   To try a value before you change the preset, use the environment
   variables `GOLD_HEAD_PITCH`, `GOLD_NECK_WIDEN`, `GOLD_NOWIDEN`,
   `GOLD_DBGW`, `GOLD_TOP_ARM` (cap,frac), `GOLD_MESH_LIKE`
   (`MK4:foot_L,foot_R`), `GOLD_NO_FOOT_LIKE`, `GOLD_SEAL_IN`,
   `GOLD_SEAL_FADE` and `GOLD_NOSEAL`.

### 3.3 Check it offline, then in the game

- **Offline**, without starting the game, run from the folder holding
  poses.json:

  ```
  python tools/mods/preview/closeup.py "<out dir>/" NOOBSAIBOT_MK4 out.png 1000:0:158:26,1000:90:158:26
  ```

  Each view is `frame:angle:centre_y:half_size[:cx[:cz]]`. Check the idle
  (1000..1008), a crouch, a kick and the moves that bend the body most.
  `skinview.py` makes a contact sheet of whole bodies.
- **In the game**, muted, run a fight with `UMK3_SKIN=<n>,0` and
  `UMK3_SHOTS`, and crop window captures. The log line
  `mods: skin "MK4" for noobsaibot` confirms the mod was found.
- **Measure the joints** with `tools/mods/preview/joint_gaps.py` (rig.json
  and poses.json from fighter_dump.mjs / fighter_poses.mjs). It poses the
  skin on every frame and prints, at each joint, the worst growth of the
  distance from one piece's rim to the other piece's surface. Measure
  against the surface, not the nearest vertex: vertices slide past each
  other and read as gaps that are not there. `DIAG=a,b,frame` names the
  worst vertices and their weights. With the seal, every joint should read
  under about 1.5 except the crotch's middle (MULTI-TEXTURE-SKINS.md). Compare with a skin Mary
  likes; LIGHT BLACK's shoulders stood out at 10..18 units against MK4's
  4..8. Victim frames (SCBACKBREAK*) bend further than any move and can be
  left aside.
- **Show both to Mary and fix one thing at a time.** "If it isn't broken,
  don't fix it": a fix that changes something she liked (the head's place,
  2026-12-12) is undone, and the new fix becomes a per-skin option instead.

### 3.4 Problems seen on Noob's outfits, and their fixes

| Seen | Cause | Fix |
|---|---|---|
| Crouch floats (the original model too) | Scorpion's crouch frames on Noob's skeleton | Players.c `port_noob_duck_ground` writes a ground height into each SCDUCK* frame |
| Thin ankles in the idle | Two rest positions for one vertex | One rest position per vertex, then `ankle_fix` widens the ankle column |
| Spikes at the toe | Depth scaled above the ankle but not below it | Depth fades below the ankle, limited to the ankle column |
| Feet tilted | The seat was fitted on the whole foot | Fit only below the ankle; `foot_like` borrows a good foot |
| The head dragged the neck | The head turned about its centre | It turns about its base, and the collar follows part of the turn |
| Neck odd and deformed | The torso's neck weights | Neck vertices blend towards the game's neck/chest weights by height |
| Crotch flap looked wrong when smoothed | Catmull-Clark rounds the thin flap | `flat`: the piece is left out of smoothing |
| Pieces parting in motion (LIGHT BLACK, shoulders) | Its bare shoulders: the rigid arm top pulled out of the torso | `top_blend` and `seam_weld`; measured with the scratch `gaps.py` (each joint's worst opening over every frame), the right shoulder went from 10 to 4 units, at MK4's level |
| Head parted from the neck, all three skins; shoulders, hips, waist (Mary, 2026-12-17) | MK Gold's pieces share no vertices and each kept its own weights where it touches the next: neck 12..16 units, shoulder up to 35 in the worst frame | The joints sealed: both pieces' touching vertices take the same weights from one field (rigid pieces' own), so they move together in any pose. Neck 0..1.4, shoulder 1.6 |
| Front foot a wedge (LIGHT BLACK) | Its boot is MK4's mesh (the same faces and vertex numbers) bent into a straight heel and a flat pointed toe | `mesh_like`: MK4's shape under LIGHT BLACK's own picture. Smoothing the boot shrank it, and MK4's shin as well scrambled the shin guard's picture |

### 3.5 Shipping a skin

A stand-alone skin is a folder in `mods/` with its `mod.ini`:

```
type=skin
skin=MK4
character=NOOBSAIBOT
model=NOOBSAIBOT_MK4.skin
```

From 0.8.0 a mod can also carry skins **in sub-folders**. mods.c `walk`
hands any sub-folder whose `mod.ini` says `type=skin` to `skin_take`.
ESSENTIALS 1.3 holds Noob's three outfits under
`Noob Saibot/skins/<name>/`. A skin that every player should have goes
there.

The launcher's MOD MANAGER still lists only top-level skin folders, so the
outfits inside ESSENTIALS do not show there as skins. The game's SKIN box
has them.

---

## Part 4. Shipping it all: ESSENTIALS and the release

Since 0.8.0, everything the new fighter needs is in the ESSENTIALS mod
(`essential=1`, always on, installed by COMPILE):

```
Essentials/Noob Saibot/
  audio/            noob_*.wav, Sknoob.wav, Noobwins.wav
  text/             noob_bio.<LANG>.txt, noob_ending.<LANG>.txt
  Textures/         NOOBSAIBOT_DIFFUSE3..6.png
  noob_disabler/    noob_disabler_<a|s|l>N.png
  skins/            Noob Saibot MK4, Light Black, White Hood
```

Why each kind of file works from a mod:

- **Sounds and texts** are opened through `lime_platform_resolve`, which looks
  in mods first. Online, `mods_find` normally serves only models and
  pictures; `online_essential` also lets `.wav`, `.mp3` and `.txt` files
  from an essential mod through, because every player has the same
  ESSENTIALS.
- **Colours**: `pal_count` / `port_tex_exists` find `<CHAR>_DIFFUSE<n>` in
  mods.
- **Effect sprites**: draw_gl.c `load_picture` looks for
  `aditional textures/<dir>/<file>.png` in mods under the name
  `<dir>_<file>`.

Publishing:

1. Raise the version in ESSENTIALS' `mod.ini`.
2. In a clone of MaryNCRT/UMK3-IOS-Mod-Hub, run
   `node publish.js "<Test>/mods/Essentials" --id essentials --essential`.
   It needs `gh` on PATH. Then commit and push its `index.json`.
3. Release the game as HANDOFF.md §5 describes: version, WHAT'S NEW,
   CHANGELOG, `npm run ui`, electron-builder, `make_release*.py` with
   `UMK3_EOS_INI`, then `gh release create v<version>-beta --prerelease`.
