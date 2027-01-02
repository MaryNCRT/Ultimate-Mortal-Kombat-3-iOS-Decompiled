# Handoff: how to pick up the work

## 2027-01-01 (newest) -- EXTRAS, KOMBATANTS, the arcade panel; not released

PROGRESS's first entry. On main and in Mary's copy, waiting for Mary to play it. The branch `legacy` has Rain's fix too.

## 2027-01-01 -- 1.0.1

Fixes only, in PROGRESS's first entry: the select's poses, the white dot, SCISLAC's HD light, classic Sub-Zero HD. Installed in
Mary's copy; waiting for Mary to play it. Open: a video-driver crash in the select, seen twice (2026-12-26 and 2027-01-01, Sonya and Stryker).

## 2027-01-01 (later) -- 1.0.0 on main

main holds 1.0.0 as one commit, made from `claude/hd-fixes`. The installer is the GitHub release `1.0.0` (see 5, Releasing).
The HD models and the Dreamcast pad stay on the player's PC, never in the repository.

## 2027-01-01 -- GOLD, and Legacy's Rain, Noob and loads

The new mode is called GOLD (`make_gold.py`, `menu.gd`, `choice.gd`). Legacy has Rain and Noob Saibot whole, reads its
textures ahead and opens with no loading screen or fade; its code is on the branch `legacy`, pushed the same day. Installed,
waiting for Mary to play it. PROGRESS, same day, says what was and was not run.

## Newest of all, 2027-01-01 (later) -- the CPU and the rules in VERSUS, the photo mode's panel, win poses

PROGRESS, first entry: `godot/hold.gd`, `rules.gd`, `photo.gd`, `src/runtime/godot_photo.h`, `rain_win_q` in Players.c, `port_fatal_wait` in Blood.c.
No pull request yet: Mary wants to try it first.

## 2027-01-01 -- VERSUS for two, fatality practice, training's panels

PROGRESS, first two entries: `godot/hold.gd`, `finisher.gd`, `drill.gd`, `select.gd` for two, `options.gd`'s pad page, `src/runtime/godot_trainer.h`.
Waiting for Mary's test. Look first at: a duel with two real pads (never tried), and a pad and the keyboard. Test runs from the menu:
`UMK3_GODOT_MENU="versus 2!"` picks by itself (0 a duel, 1 training, 2 fatalities); training's panels exist only when it is entered that way.

## 2026-12-31 -- VERSUS with TRAINING

PROGRESS, first entry: `godot/stages.gd`, `select.gd` for two, `menu.gd`. Installed, waiting for Mary's test: VERSUS, TRAINING, both fighters, a stage, and
back to the menu from the fight. DUEL for two people would be the next mode of that page.

## Newest, 2026-12-31 -- CONTINUE / GAME OVER

`godot/over.gd` + `src/runtime/godot_over.h`: PROGRESS, first entry. Installed, waiting for Mary's test: lose a fight of the arcade, continue, and again with
GAME OVER and letting the clock run out. The same file has the screen of a run that was left; the new menu does not lead to it yet (survival will).

## Before it, 2026-12-31 -- KAHN'S KAVE's light, the pad's page, the pause's options

PROGRESS, first entry. Installed, waiting for Mary's test. Look first, in a fight in KAHN'S KAVE: that each piece is lit where it stands (if the
lava's light is off its place, it is `from` in `mkx_roof`, mkx.hlsli) and the four flames. Then the pause's Buttons, Video and Audio, and back.

## Before it, 2026-12-31 -- The options screen, over THE STREET

`godot/options.gd` + `street.gd` + `src/runtime/godot_settings.h`: see PROGRESS. Installed, waiting for Mary's test. A new row of the settings
panel needs a name in `gs_name` and a place in `SETS` (options.gd), or it is not shown. Look first, in a fight: THE STREET's light and that the
bank casts no shadow.

## Before it, 2026-12-31 -- The pause and the moves list

PROGRESS, first entry. `godot/pause.gd` over the paused fight, with `src/runtime/godot_pause.h` on the game's side. Installed, **not played
yet**: Mary tries it.

## Before it, 2026-12-31 -- Life bars, music and the select

PROGRESS, first entry. `src/runtime/hud_bars.c` draws the bars, clock and coin; their pictures come from `tools/art/hud_eyes.py` and
`tools/art/hud_art.py` into the git-ignored `godot/base/`. Installed, **not played yet**: Mary tries it.

## Before it, 2026-12-31 -- The Godot version's own towers

`godot/tower.gd` over the game's FE_Task_Tower (`src/runtime/godot_tower.h`); models and stone from `tools/art/towers*.py`.
Installed, seen alone in Godot, **not played inside the game yet**: Mary tries it. Shao Kahn 16.6 units nearer. PROGRESS, same title.

## Before it, 2026-12-30 -- HD sizes, Jade and Mileena, faces of Stryker and Motaro, the select

Installed and not played yet: Mary tests. What changed and why is the first entry of PROGRESS.md. The faces, fists and feet of Stryker and Motaro
are put on the finished `.hdrig` by `tools/hdmodels/stryker_motaro/`: converting them again loses them. Next: pause menu and life bars.

## Before it, 2026-12-26 -- No limit of HD rigs in a session

PROGRESS, "HD fighters with the old skeleton". Installed; Mary tests it. Tell her before changing anything. To decide by her: whether the
walks the converter changed go back to what they were.

## Latest, 2026-12-26 -- Rigging and texture guides, checkers, and a plan that waits for Mary

Read [art/DIAGNOSIS-2026-12-26.md](art/DIAGNOSIS-2026-12-26.md) before touching an HD fighter: it has the list, worst first, and the
order agreed on or still to agree. Guides and tools are in [art/README.md](art/README.md). Nothing was changed in the game.

## Before it, 2026-12-26 -- A character select of its own, Kitana's uppercut, uppercuts that looked as if they hit

PROGRESS, same title. Installed; Mary tries it now. Next: install the DLL with Sheeva's skirt
(the game was open); the launcher's converter (`hdrig.js`, `hdmade.js`)
into the launcher she uses; other screen shapes, F4 and mouse in the select.

## Before it, 2026-12-26 -- Sheeva HD from Mortal Kombat 11, every HD fighter on time, portraits

PROGRESS, same title. Installed; Mary tries it now. To make Sheeva again: `tools/hdmodels/mk11/README.md`. Open: the front
of her skirt folds for an instant when she rises from a duck; the spear and hammer with HD off, not seen.

### Fixes to make (Mary's list; all first, then one review at the end)

1. ~~HD Kitana's uppercut~~ and 2. ~~uppercuts that miss~~: done, PROGRESS "a character select of its own". Sindel and Reptile
   still reach 34 and 46 units further than the original with theirs.
3. ~~HD Sheeva's skirt~~: done, not installed yet.

## Before it, 2026-12-26 -- One Rooftop, HD fighters on time, fans, buttons

PROGRESS, same title. Installed; Mary tries it now. Open: uppercuts that sometimes miss with HD models, a real pad in
the select and the pause.

## Before it, 2026-12-26 -- The new version's START and main menu

`godot/menu.gd` and `godot/rooftop.gd`; PROGRESS, same day, with what is not checked. Mary tries it now. Next: what
she finds, then the other modes into the menu, one by one, when she says (`items()` and `choose()` in menu.gd).

## Before it, 2026-12-25 -- Legacy apart

Legacy is the `legacy` branch (worktree `D:\MK3 PROJECT\LEGACY`): fix it there and only there. PROGRESS, same day.
Mouths of the MK Mobile and MK1 fighters are done (same entry). Installed in Mary's copy; next is what she finds playing.

## Before it, 2026-12-25 -- Godot: HD models' sizes and heads, Shao Kahn's death, MORE GAMES

Compiled, **not seen in the game yet**: PROGRESS, same title. Next: test it in
the game, show Mary the captures, then install in `Test\godot`.

## Latest, 2026-12-25 -- Godot: the first screen, no loading screens, a limit on video memory

- **First screen** (`godot/choice.gd`): ULTIMATE or iOS LEGACY, a 3D room; only ULTIMATE plays, LEGACY says it is
  not available yet. The game loads behind it (`UMK3Game.hold` / `booted`). Letters, stone and models are ours
  (`tools/godot_ui/make_art.py`, `make_models.py`, in `godot/ui`); the covers are the original art, made into
  `godot/base/ui` (git-ignored) by `make_covers.py <res/Textures>`; without them the objects are plain.
  8.8 ms a frame (36 before the letters became meshes). While the game loads (1.2 s) the room stands still.
- **No loading screens**: menus load in one go behind the first screen; a fight's load runs over black after the
  tower. Measured: 0.33 to 0.9 s with fighters already seen, 1.9 to 2.6 s the first time each is met.
- **Read ahead** (`tex_ahead.c`): the tower loads the next fight's sheets, and now its big files; what was learned
  is saved at the end of each load.
- **Video memory**: skins' sheets were never freed. Past 2/5 of the card's memory, those of skins not fighting are
  let go after each load (`lime_tex_trim`, tests: `UMK3_TEX_MB`). Seen working over two tower fights.
- **Overflow review**: read by hand: `tex_ahead.c`, the new parts of `draw_gl.c`, `godot_host.c`'s file reading. Clang's
  overflow warnings over the loading, drawing, sound, mods and settings files: none. **Not reviewed**: the rest of
  the runtime, the decompiled game code, main-memory growth over a long session.
- **Not checked**: the first run from an .ipa with this screen, online, a pad on the first screen, the launcher's PLAY.

## 1. Read first

1. [AGENTS.md](../AGENTS.md): the rules. The iOS binary is the only source
   of truth; a function is done only when it is checked against it; work is
   committed and the docs updated at both ends of every session.
2. [README.md](../README.md): what the project is and what the port has.
3. [PROGRESS.md](PROGRESS.md) → *Current state* and *Open problems*.
4. [METHODOLOGY.md](METHODOLOGY.md) and [VERIFICATION.md](VERIFICATION.md)
   before touching anything in `src/decomp/`.
5. [ARCHITECTURE.md](ARCHITECTURE.md) and
   [HOW-THE-GAME-WORKS.md](HOW-THE-GAME-WORKS.md) for the code's shape.

## 2. How the team works

- **Mary** is the project's owner and tester. She plays every build, reports
  problems (GitHub issues, messages, screenshots) and sends logs
  (`logs\umk3-*.log` in the game folder). Changes are not "done" until she
  has played them; the CHANGELOG says which ones she has.
- **Fix locally first.** A change is built into her test folder, she tries
  it, and only then is it released. Her test folder is
  `WORK\release-0.1.12\Test` on the project machine (updated in place).
  Its `src\` is the tree's with
  CRLF line endings: compare with `diff --strip-trailing-cr`.
- **Investigate before fixing.** A gameplay problem is traced to the
  binary's own mechanism (disassembly, the recompiled oracle, her logs)
  before any change. Several "bugs" were the original game's own rules
  (issue #114's kombo slide, for one), and the answer is then to say so.
- **The word list.** `tools/decomp/check_banned_words.py` runs in CI; some words
  may not appear in tracked files (the tester is named Mary in the repo).
- **Every session ends on `main`.** Commit, open a PR, let CI pass, merge.
  An open PR is not "updated". README, PROGRESS, HANDOFF and CHANGELOG
  are updated with every change, including what Mary saw that is not fixed.

## 3. Building

### The game, into the test folder

The test folder carries its own copy of `src/` (the launcher compiles from
the folder it lives in). Copy every changed source file there, then build
with the launcher's CLI from the repository:

```bash
cd launcher/app
node cli.js "<path to UltimateMortalKombat3v1259.ipa>" --arch x64 --root "<test folder>"
```

Check the result by its log and by a string you added (`grep -c "<text>"
umk3-game64.exe`). A build that did not take the new source compiles the
old one silently.

### The launcher's interface

```bash
cd launcher/app
npm run ui          # builds ui/ into renderer/ (not `vite build` inside ui/)
```

To put a new launcher in the test folder, the `app.asar` is repacked from a
staging folder (`WORK/asar-stage`: `main.js`, `cli.js`, `preload.js`,
`package.json`, `lib/`, `renderer/`, `build/icon.ico`):

```bash
node node_modules/@electron/asar/bin/asar.js pack <stage> "<test folder>/launcher/bin/resources/app.asar"
```

To look at the interface in an ordinary browser with real data (no
Electron), `node scripts/ui-harness.js "<game folder>" [port]` serves it
and answers the preload's calls over HTTP.

### From source without the launcher

`python3 build.py <ipa>` or CMake (see the README).

## 4. Checking

| What | How |
|---|---|
| A decompiled function against the binary | `tools/decomp/disasm_range.py <slice> <start> <end>` for the disassembly; `tools/decomp/armrecomp/recomp.py <slice> --file <file>.c --out <dir>` for the mechanical translation (the oracle); `tools/decomp/factdiff.py <oracle .c> <our .c>` compares stores, calls and handlers. Handler addresses it reports unresolved are pointer slots: resolve them with `OUTPUT/func-to-file.txt` before calling them differences. |
| Behaviour, many inputs | `tools/decomp/difftest/run.sh <stem> <rc_root> -n N` (thread functions). For a function that only reads globals, which difftest does not generate tests for, compile the oracle's `recompiled.c` with `src/runtime/arm_runtime.c` beside the C and compare both over random states (done for `repell_func`, 200,000 states). Set `UMK3_WORK` / `UMK3_SLICE` to the folder holding `UMK3.armv7`, `symbols.txt`, `func-to-file.txt`. |
| What the tools cannot reach | the game in touchHLE ([touchHLE patch](engine/TOUCHHLE-PATCH.md)). |
| The whole tree compiles | `bash tools/decomp/check.sh` |
| Launcher logic | `node --test test/*.js` and `node test/stageedit.test.mjs` in `launcher/app` |
| Renderers | `tests/rgl_test.c` on OpenGL, Vulkan and Direct3D 12 before shipping render changes |
| Words | `python3 tools/decomp/check_banned_words.py` |
| Online, two games on one PC | the host `UMK3_LOBBY_TEST=host` (with `UMK3_LOBBY_RULES`, `UMK3_LOBBY_ROOM`), the guest `UMK3_LOBBY_TEST=join` with `UMK3_EOS_NEW_DEVICE=1`, its own `UMK3_SAVE_DIR` and `UMK3_PROFILES=profiles_j.ini`; the online select screen's fighter and PLAY tapped by `UMK3_TAPS` (portrait 235,62, PLAY 240,303); scripted inputs `UMK3_KEYS`, an online side's input played by itself `UMK3_RB_MASH=<seed>` (with `UMK3_LOBBY_TEST` the online select screen picks and presses PLAY by itself); a bad line `UMK3_NET_LOSS` / `UMK3_NET_LAG` / `UMK3_NET_JITTER`. A desync: `UMK3_RB_SYNCTEST=1` (a frame run twice from one snapshot, the differing words named) and `UMK3_RB_DUMP=<frame>` (both games' memory at one frame, compared by name). Run test games with the sound off (`music_volume=0`, `sfx_volume=0` in umk3.ini). |
| Pad layouts | `tests/pad_db_test.c` (pad_db.h against `src/runtime/platform/gamecontrollerdb.txt`) |
| Linux compile, as the launcher does | `python3 tools/ci_compile_linux.py <cc> [args]` (zig works: `zig cc -target x86_64-linux-gnu`) |
| A heavy fatality, timed | `--fight scorpion kano 5` with `UMK3_TWOUP=1` (a two-player fight: FINISH HIM comes in the last round), `UMK3_DBG_KEY=400:0;1100:0`, `UMK3_DBG_FIN=400:2` (fatality 2's row); the log's `slow frame:` lines. Loads: `UMK3_LOG_LOADS=<ms>` and its `upload ...` lines |
| The launcher's start | `UMK3_ROOT=<game folder> UMK3_LAUNCHER_SHOT=<png>` on the test folder's `launcher\bin\UMK3-Launcher.exe` (the new code packed into its `app.asar`, above): `<png>.main.log` has the times |

## 5. Releasing

A release is a GitHub release (1.0.0 has the tag `1.0.0`: GitHub refuses `v1.0.0`, used once by an immutable release; up to 0.8.6, `v<version>-beta`) with two packages.
Since 1.0.0 the Windows one carries GOLD and Legacy (`copy_godot` in make_release.py; `UMK3_NO_GODOT=1` leaves them out):
`UMK3_GODOT_EXE` is the Godot 4.8 program, `UMK3_LEGACY` the `legacy` branch's worktree, and `node godot/build.js <ipa>`
has to have made the library. Nothing of the player's game or of other MK games goes in: `tools/godot/own_fx.py` draws
the effects, `godot/cabinet.gd` and `rain_make_files` (draw_gl.c) make the rest on the player's PC from the .ipa.
Rebuild both launcher folders after any change in src: they carry a copy.

1. Set the version in `launcher/app/package.json` (`0.2.1-beta`; a letter
   release is `0.1.14-beta.b`, read by the updater as 0.1.14b).
2. `npm run ui` in `launcher/app`.
3. Windows: `npx electron-builder --win dir --x64`, then
   `python launcher/make_release.py launcher/app/dist/win-unpacked <out> --zip`
   → `UMK3-PC-<version>.zip`.
4. Linux: `npx electron-builder --linux dir --x64`, then
   `python launcher/make_release_linux.py launcher/app/dist/linux-unpacked <out>.tar.gz`
   → `UMK3-PC-<version>-linux-x64.tar.gz`.
   Both scripts refuse to finish without the Epic Online Services SDK
   (`tools/eos`) and `eos.ini`.
   Before the Windows package: `python tools/neural/stage_dlss5.py <work folder>`
   (needs git and the Visual Studio Build Tools; stages DLSS 5's ReShade and
   feeder into launcher/dlss5, which make_release.py requires).
5. `gh release create v<version> --prerelease --title ... --notes ...` with
   both files. The notes say what is new, what is known broken, and that
   Mary has not played it yet when she has not.
6. CHANGELOG, README status and PROGRESS updated on `main`.
   On the project machine (0.4.4): run the packagers with `python`
   (Python312), not `python3` -- that one (3.15, the install manager's)
   does not see `%LOCALAPPDATA%\umk3-launcher\toolchain`, where the zig
   they need is; `UMK3_EOS_INI=D:\MK3 PROJECT\TOOLS\eos\eos.ini`. The
   GitHub CLI is not installed there: the release is made on the web
   (Releases > Draft a new release, tag `v<version>`, pre-release).
7. WHAT'S NEW: an entry for the version in `launcher/app/lib/whatsnew.json`
   (ES and EN, a few lines for players). The launcher shows it once per
   version (`seen_version=` in umk3.ini) and from UPDATES' button.

The packages hold no game data: the player's `.ipa` supplies it when they
press COMPILE.

## 6. Where things are

| Area | Files |
|---|---|
| Fight engine (decompiled) | `src/decomp/gamecode/logic/` (`mkreact.c` reactions, `mkcombo.c` kombos, `mkrepell.c` fighter spacing, `other.c` helpers, `moves.c`, `joy.c`, `mkdrone.c` AI) |
| Front end (decompiled) | `src/decomp/gamecode/FrontEnd.c`, `GameCode.c` (tasks, loading, fight setup) |
| Port's menus | `src/runtime/debug_menu.c` (settings / Esc menu, debug menu, STAGE SELECT), `online_ui.c`, `settings_menu.c` |
| Main loop, config, aspect | `src/runtime/game_main.c` |
| Audio | `src/runtime/lime_menu.c` (the game's calls), `platform/win32_audio.c`, `platform/sdl_audio.c` |
| Renderers | `src/runtime/render/` |
| Replays, rollback | `src/runtime/rollback*.c` |
| Pads | `src/runtime/platform/win32_gl.c` (XInput, WinMM), `sdl_gl.c` (Linux), `pad_db.h` + `gamecontrollerdb.txt` (SDL_GameControllerDB, zlib); port files name game globals with `umk3_long` (savestate.h) |
| Launcher STEAM section | `launcher/app/lib/steam.js`, `vdf.js`, `artwork.js`, `steamsync.js`, `ui/src/lib/sections/SecSteam.svelte` ([STEAM-INTEGRATION.md](STEAM-INTEGRATION.md)) |
| Mods in the game | `src/runtime/mods.c`, `skin_mats.c` |
| Launcher main process | `launcher/app/main.js`, `preload.js`, `lib/` (compile, update, mods, replays, `hub.js` the MOD HUB) |
| MOD HUB storage | the separate repository MaryNCRT/UMK3-IOS-Mod-Hub: `index.json`, covers in `mods/<id>/`, each mod a release zip; publish with its `publish.js` |
| Launcher interface | `launcher/app/ui/src/lib/sections/` (`mods/` holds the viewers and editors), `lib/mods/` (readers, exporters, `stagerun.js`, `stageedit.js`), `i18n.js` (Spanish and English) |
| Release packaging | `launcher/make_release.py`, `make_release_linux.py`, `launcher/stub/` |

## 7. Open work

The list of problems is [PROGRESS.md -> Open problems](PROGRESS.md#open-problems);
each entry says what is known and what is needed next (usually a log from
Mary of the moment it happens). What follows is work in progress and the
rules that go with it.

- **Custom palettes** (2026-12-18, EXTRAS > PALETAS PERSONALIZADAS): the
  studio is a front-end scene, never a fight -- Mary was firm about it.
  Test it with `UMK3_SCREEN=palettes UMK3_CP_STUDIO=<fighter>[,<id>]` and
  `UMK3_PADS`. Still to check: the select screen's PERSONALIZADA list, a
  fight in a custom palette, rename and delete. In the test runs on this
  machine the front end ran at about 4 ticks a second, so a pad script's
  ticks are far apart in time.

- **Online is on hiatus since 0.7.6.** Everything is built
  ([ONLINE.md](ONLINE.md); stage by stage in
  [research/ONLINE-PHASE-PLAN.md](research/ONLINE-PHASE-PLAN.md)) and checked
  with two or three copies on one PC. Left for after the hiatus: a match
  between two machines (stage 7), KING OF THE HILL on one PC.
  Not tried yet: kick, promote, a rules change in a room, ROUND 5, a series'
  rematch. In a rollback fight anything one machine reads that the other
  does not (a touch, an overlay, a packet, a setting) must not change the
  fight: the round summary's tap and packet 9 were that.
- **Pads**: SDL_GameControllerDB's layouts on Windows (WinMM) and Linux are
  in 0.5.4 but no such pad has been tried; a log's `pad:` lines name the
  layout taken. ISteamInput is not used (it needs the Steamworks SDK and an
  AppID; the game is a non-Steam game). Update `gamecontrollerdb.txt` from
  the upstream repository now and then.
- **Steam Deck**: the 6-button fix and the pad choice wait for a Deck. A
  report's log shows `pad: open ...` for each pad and which one player one
  took.
- **Colours 3-6 and outfits that add**: 23 fighters have colours 3-6
  (`palettes.c`, `aditional textures/palettes.ini`, `--make-colors`);
  online between two machines not tried. Asked by Mary: bake a colour into a
  texture file, added outfits growing to six colours with the player's own
  textures (launcher).
- **Discord Rich Presence** ([DISCORD-PRESENCE.md](DISCORD-PRESENCE.md)):
  joining a lobby from a friend's Join and Linux not tried.
- **TAG TEAM** ([research/TAG-TEAM.md](research/TAG-TEAM.md)) and **SIMUL**
  ([research/SIMUL.md](research/SIMUL.md)): released in 0.7.2 as
  experimental, online since 0.7.5. Mary has played TAG TEAM's first fights;
  SIMUL only in scripted fights. Open: finishers on partners, SIMUL with a
  human partner, the camera zooming out for four. The engine is wired to two
  fighters (targets, bars, camera, rules); TAG TEAM's extra fighters are
  drawn and animated through the renderer's TAG TEAM support. The test
  aids are `UMK3_TAG="p1b,p2b"` with `--fight`, `UMK3_TAG_SELECT=1` with
  `UMK3_SCREENS="150:character_select"`, and `UMK3_LOG_TAG=1` /
  `UMK3_LOG_RLP=1`.
- **The roadmap** is [GOALS.md](GOALS.md): the planned features patrons vote
  on (fully restored Noob Saibot, Rain, Shao Kahn, Motaro and Raiden; more
  game modes; MK Trilogy characters with their own models; new stages) and
  the new platforms (Android, macOS, Nintendo Switch). Mary's rule for the
  looks: every ONLINE section keeps its own UMK3 stage; the launcher and the
  ONLINE menu complement each other.
- **Open source**: the whole tree is GPL-2.0-or-later
  ([THIRD-PARTY-NOTICES.md](../THIRD-PARTY-NOTICES.md)). Third-party parts keep
  their own licences; the Epic Online Services SDK stays in `tools/eos`
  (Mary's decision: online needs it). `eos.ini`, NVIDIA's DLLs and the
  account server stay out, and the game's data comes from the player's
  `.ipa`.
- **Accounts server**: Mary's private repository
  (MaryNCRT-Universal-Game-Services, `umk3-accounts/`, a Cloudflare Worker;
  she deploys it). Never put server code or secrets here. The launcher's
  client is `launcher/app/lib/account.js`. Leaderboards go through the
  launcher (`leaderboards.txt`, `scores.txt`); a run with the debug menu's
  help is not posted (`PortDbgTainted`).
- **Performance**: [PERFORMANCE-AUDIT.md](PERFORMANCE-AUDIT.md). Measure
  with the slow-frame line and a scripted fight (`UMK3_ARCADE=0,0`,
  `UMK3_DBG_KEY`, `UMK3_DBG_FIN`); `UMK3_PROFILE=1` names a slow frame's
  places. A window behind another measures the machine, not the game.
- **Lighting and research**: ENHANCED LIGHTING, point lights and AO are in;
  per-stage `lighting/<scene>.ini` files are tuned by Mary one by one.
  Contact shadows are in (GRAPHICS QUALITY); the studies are in
  `docs/research/`.
- **Dynamic stage music** (`src/runtime/adaptive_music.c`, umk3.ini
  `dynamic_music=`, stretches in `music.ini` beside the game,
  `docs/music.ini.example`): in 0.5.5, Mary saw it work; the stretches per
  tune wait for her ear. The log's `music:` lines name every change. It reads
  the fight and writes nothing; keep it that way (online).
- **Fighters drawn indexed** (`rgl_ff.c` tris_indexed, `draw_indexed` in
  `rgl_d3d12.c` / `rgl_vk.c`): only fighters' meshes (`SH.caster`), never the
  stage or a glow, whose lights and notes read each corner. `UMK3_NO_INDEXED=1`
  compares. Vulkan's fatality still waits ~22 ms a frame on the GPU (open);
  `tests/rgl_test.c`'s 5 shadow checks need values for ENHANCED LIGHTING.
- **The launcher's compile**: `build\last-build.log` and the summary after
  EXIT CODE say which file failed; ask a player for that log. REPAIR keeps
  the .ipa's files. The player whose compile ended "EXIT CODE: -1" after
  omp_lite.c (0.5.4, an old version compiled before) has not sent a log.
- **Updates**: an installed update leaves `update\needs-build`; the game
  cannot be started from the launcher until a compile succeeds.
- **Building into the test folder without `node_modules`**: the folder's
  own launcher runs the CLI, as `build-game.cmd` does
  (`ELECTRON_RUN_AS_NODE=1`, `launcher\bin\UMK3-Launcher.exe
  launcher\bin\resources\app.asar\cli.js --root <Test> <ipa> --arch x64`);
  from PowerShell use `Start-Process -Wait`.
- Port diagnostics in the log for open or recent problems (`kombo push:`,
  `separate us:`, `corner trap:`, `death scream:`, `buttons: ... set
  outside the menus`, `stage select: the tune ...`) stay until Mary
  confirms.
