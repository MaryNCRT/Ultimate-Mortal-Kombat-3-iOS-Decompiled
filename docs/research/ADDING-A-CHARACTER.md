# Adding or restoring a fighter: the Noob Saibot case

This file records how Noob Saibot (character 23, 0x17) went from a slot the
binary leaves empty to a playable fighter. It covers the roster, moves,
fatalities, text, voices, the save file and online play. The next fighter
(Rain, Shao Kahn, Motaro, ...) can follow the same path. The step-by-step
checklist is the `add-character` skill (`.claude/skills/add-character/SKILL.md`).
This file explains why each step exists. The process for attacks and skins,
and the story of how Noob was made, are in
[SKINS-AND-MOVES-GUIDE.md](SKINS-AND-MOVES-GUIDE.md).

Details, dates and captures for each piece are in docs/PROGRESS.md, in the
"Noob Saibot" entries from 2026-10-30 (0.1.18) to 2026-12-11. The research
behind it is in:

- [NOOB-ARCADE-POSES.md](NOOB-ARCADE-POSES.md)
- [NOOB-MUGEN-CHAR.md](NOOB-MUGEN-CHAR.md)
- [NOOB-MUGEN-DISABLER.md](NOOB-MUGEN-DISABLER.md)

## 0. Ground rules

- **The iOS binary is the only source of truth for code** (AGENTS.md).
  Everything Noob does is built from the binary's own routines: Ermac's
  projectile, Scorpion's teleport, the slam and throw machinery, `create_fx`
  and the select and VS screens. Every piece of port code is marked "not in
  the binary" in a comment and in PROGRESS.md.
- **Outside references are for behaviour and poses only, never code.** These
  are:
  - the arcade, played from Mary's own ROM;
  - a MUGEN Noob, used with its author's permission
    (`D:\MK3 PROJECT\mugen`);
  - MK Trilogy HD for visuals.

  We read timings, frame orders and sound ids from them and wrote our own C.
  The arcade itself is never copied.
- **Assets never enter the repository.** MUGEN sounds and sprites, HD pictures
  and Mary's models go to the player's folder (`Test\res\...`,
  `aditional textures\...`, `Test\mods\...`). Code loads them when present
  and does without when absent.
- **Never delete or move Mary's files without asking.**

## 1. Find out what the binary already has

Read the binary's tables first. For Noob, it turned out to have:

- **A slot in every per-character table** (bios, endings, sounds, fatality
  pointers, move tables), mostly holding 0, "" or Kano's values.
- **No special moves.** Every per-button input table holds 0 at index 23, and
  `DoASpecial` stops at 0x16.
- **Scorpion's clips as his frame list**, and his own victim scenes.
- **`CharacterAvailable[23] = 2`** in `SetupLockedCharacters`, but no cell in
  `CS_Layout` / `CS_Layout2`. The select slot loaded character 0's model and
  no idle list.

Write this up in `docs/research/<NAME>-*.md` before any code. It decides
what is restoration (the binary's own unused data) and what is new port
code.

## 2. Roster and select screen

| Piece | Where | What |
|---|---|---|
| Grid cell | FrontEnd.c `drawCharacterSelection` | `CS_Layout[1][6] = CS_Layout2[1][6] = GameMode != 2 ? 23 : -1;`. Both grids must match online. GameMode 2 is the one-character mode. |
| Select model and idle | FrontEnd.c select loader | Load his own model. His idle list is Human Smoke's (the same skeleton). |
| Portrait | `res/Textures/IPADNOOBSAIBOTPORTRAIT.PNG` (player's folder) | 128x128 "extra texture". |
| Name voice on select | FrontEnd.c click for `c == 23`, `PortNoobVoice` | `limeLoadSound("Sknoob")` the first time, only if `lime_port_tune_exists`. Freed with the front end's sounds. |
| Name voice on VS | FrontEnd.c `vs_announce`, `name[23] = "Sknoob"` | |

The roster toggle (`noob_saibot=` in umk3.ini, a settings row and a launcher
checkbox) existed until 0.4.x. Mary made Noob part of the game on
2026-12-11, so the toggle was removed. The ini key is no longer read.

## 3. Online

- The lobby protocol was bumped: `MPLOBBY_PROTO "3"` in `src/runtime/mp_eos.h`.
  Builds with and without the new fighter cannot meet in a lobby.
- `mods_online(1)` serves models and textures only, plus (0.8.0) the
  sounds and texts of an essential mod, which every player has. A mod's
  data.ini changes never reach a netplay match. The fighter's behaviour must be port
  code, not a mod.
- All port state that affects play lives in a logic state file
  (`logic/port_noob.c`), so rollback and save states carry it. No static
  variable in render or sound code may decide gameplay.

## 4. Animation: frames and poses

- **Missing frames make him invisible.** A routine borrowed from another
  fighter asks for frames his list lacks (Ermac's SKPRO, Sub-Zero's
  SZICEPRO). Players.c `port_noob_frames` writes substitutes from his own
  clips into his frame list and the remap. `UMK3_LOG_NOOB=1` prints every
  substitution and any frame still missing. **Run it after adding any move.**
- **Poses are rotations written at load** into his own animation, in memory
  only:
  - idle from Reptile's RPSTANCE with sprite-fitted arms (`noob_idle_q`);
  - fingers from Kano's KNSTANCE;
  - gestures in `noob_arm_q` and `port_noob_arm_poses`.

  Fit each arm from its own shoulder in the game's camera view. Fitting the
  whole body, or fitting at the sprite's 3/4 angle, twisted the torso.
- Bone hierarchies: Noob, Scorpion, Reptile and Smoke share a 48-bone
  skeleton. Kano has three extra bones at the end, so slots match up to 48.

## 5. Special moves and kombos

Install from `fight_runtime_init` (logic/port_noob.c):

- D,F,LP: Ermac's projectile via a `secret_move_search` entry on
  `ochar_lp_close[23]`.
- D,U: teleport, built on Scorpion's (`stick_look_lr2`, `scom_lao_teleport`),
  later his own Teleport Slam after MUGEN.
- Disabler, Shadow Throw and his own kombos (MUGEN's), on his tables.
- Moves page and trainer: `PortNoobFinishers` and the moves list rows in
  GameCode.c. `ft_row` returns his row for the FATALITY trainer, because he
  is not in `MovesListTab`.

## 6. Fatalities

- Hook them into the binary's empty slots:
  - `ochar_hk_close[23]` → `sm_noob_hkc`;
  - `ochar_fatalities2[23]` → `t_noob_fatal_storm`;
  - FATALITY 1: `sm_noob_rc`, run close.
- Read MUGEN's state files (`Finishers.st` 3000/3050..3057 and 3150..3155)
  for timings, helpers, explods and sound ids. Reproduce:
  - **sound loops and stops**, for example 30,26 looping and stopped at 3153
    T 180;
  - **how often each sound repeats**, for example 30,27 every 7 ticks;
  - **how long each effect outlives its helper**, for example explod 3119 at
    T 180, 20015,6..11 at 2 ticks each.

  Getting these wrong was the cause of "overlapping sounds" and "the storm
  doesn't finish".
- Effects are drawn in Particles.c (`pn_storm` and others). Remains that stay
  on the floor use a port flag (`port_noob_fx_hold` → Blood.c event 24).
- Victims: `t_r_noob_fin` and the victim scenes the binary already has.

## 7. Sounds

- The game's loader (`wav_load_u8`) takes **8-bit mono WAV only**. Convert
  MUGEN sounds to 16 kHz 8-bit (Python `wave` + `audioop`). A 16-bit file is
  silently not loaded.
- MUGEN `.snd` sounds are extracted with a small script by group and index.
  Name the files `res/audio/noob_*.wav`. `noob_preload` loads them during
  the fatality's pause.
- **The announcer's "X wins" is built the way the binary builds them**:
  `Kanowins.wav` is byte for byte `Skkano.wav` followed by `Skwins1.wav`, and
  Sonya's and Jax's are the same. So `Noobwins.wav` = `Sknoob.wav` +
  `Skwins1.wav`, with no gap. In MKP's sound file, 6,1 is "Noob Saibot",
  6,0 is "... wins" and 6,2 is "Noob Saibot shows mercy". 6,2 was used by
  mistake at first.
- triple_sndtab: the empty entry after Smokewins became
  `{ "Noobwins", 0xffffffff }`. Explain table edits **above** the table.
  `low32_static.js` splits rows at commas, and a comment inside a row breaks
  the 64-bit build (an addrspacecast error).

## 8. Text: biography and ending

- `port_game_text` (text.c) maps ids `PORT_TEXT_BASE` 0x7000 (bio) and 0x7001
  (ending) to `res/text/<name>.<LANG>.txt`. The file is UTF-8, falls back to
  EN, and is converted to UTF-16 at load.
- **The font has capitals only.** The loader uppercases a-z and Latin-1
  accents. Write the files in capitals anyway.
- `BioText[23] = 0x7000` and `EndingsText[23] = 0x7001` in gamecode_globals.c.
- Ending texts are original writing for the port, never copied from a game
  or a website. The ES and EN files live in the player's folder.

## 9. Ending unlock and the save file

- `EndingsGained` grew to `[26]` everywhere it is declared (FrontEnd.c,
  GameCode.c, debug_menu.c and gamecode_globals.c). `ENDINGS_PAGES` is 24.
- The binary's save holds 23 fighters, so Noob's flag lives in
  `save/noob_ending.txt` (`port_noob_ending_save` / `_load`). `_load` runs
  **before** `Load_SaveData`'s "no save" early return. `Reset_SaveData`
  clears it.

## 10. Launcher

- Remove or add settings rows in `launcher/app/src` (SecPlay.svelte) and the
  i18n strings (ES and EN).
- Rebuild with `npm ci`, the UI build and `electron-builder --win dir`, and
  copy it into `Test\launcher\bin`.

## 11. Skins

Alternative models, for example Noob's MK4, LIGHT BLACK and WHITE HOOD from
MK Gold, are `type=skin` mods built with `tools/mods/gold_skin.py`:

- fitted to his skeleton, with per-skin fixes in its `PRESETS`;
- checked offline with `tools/mods/preview/` before the game;
- since 0.8.0, carried inside ESSENTIALS (`Noob Saibot/skins/`), which mods.c
  reads as nested skins.

The whole process, with every problem met and its fix, is in
[SKINS-AND-MOVES-GUIDE.md](SKINS-AND-MOVES-GUIDE.md) Part 3.

## 12. Testing recipes

- Run test games muted (`music_volume=0`, `sfx_volume=0` in umk3.ini) and
  restore Mary's values afterwards.
- `--fight 23 0` puts Noob against Kano. Use `--fight 0 23` to make Noob the
  CPU (he wins against an idle Kano). Useful variables:
  - `UMK3_TWOUP=1` with `UMK3_KEYS` for a scripted player two;
  - `UMK3_PRACTICE=1`.
- `UMK3_FT="23,0,0,n"` with `UMK3_FT_FIRE`: trainer fatality n.
- `UMK3_LOG_SOUND=1` logs every sound, even when muted, so overlaps show up
  as text.
- `UMK3_SHOTS="t1,t2,..."` captures frames. Make a contact sheet with PIL.
- `UMK3_SCREEN=bios|endings|character_select`. Use `UMK3_HIDE_CONTROLS=1`
  and `UMK3_PADS` to turn pages.
- `--replay <file>` replays a recorded fight. Captures taken while the
  replay is seeking ("BUSCANDO") are not reliable.
- Mary's own logs are in `Test\logs\umk3-*.log`. They list every sound
  played (`sound: <name>`).
- Never build while `umk3-game64.exe` is running, because the link fails.
  Sessions that share the Test folder take turns.

## 13. What is still open for Noob (2026-12-11)

- **Invisible for a moment at a round's end.** Mary saw it. A replay capture
  showed his win pose drawn, but not the ticks around the last hit, where
  frames taken during replay seeking showed him missing. Not yet found.
- **The teleport's invisible ticks.** This follows MUGEN's design: he rises
  above the screen, and `set_inviso` comes back under the floor. One
  possible fix, not applied: a lower rise threshold and a return at floor
  level without inviso.
- **The storm fatality's fixes** (the loop cut at T 180, one crackle per 7
  ticks, the column's end played out) are in the code. The sound log
  confirms them. The visuals have not been seen in a capture.
- **Animality, friendship, babality and brutality**: not started.
- **Skins**: three are released in 0.8.0 (ESSENTIALS 1.3). LIGHT BLACK's
  parting shoulders and wedge boots were fixed in 0.8.1 (ESSENTIALS 1.3.1),
  not yet seen by Mary.
- **The win pose** (fixed in 0.8.0): he vanished as a round was won, on
  Scorpion's SCVICTORY2..4; held on his own 279.
