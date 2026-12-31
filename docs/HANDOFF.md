# Handoff: how to pick up the work

## In progress (2026-12-31): the Godot version's options screen, over THE STREET

Asked for: the main menu's options as a new full screen after Mortal Kombat X's
(black, categories and submenus), THE STREET in 3D behind it under the menu's
light, and that light in the stage's fight too. The bank must cast no shadow
(it blacked the street out).

Written, NOT installed and NOT seen in the game:
- godot/street.gd and kinds 20 to 30 of rooftop.gdshaderinc: seen in a
  standalone scene, HD look and the game's own.
- the fight: rgl_ff.c roof_kind (STREET), mkx.hlsli mkx_roof (scale 0.7988 from
  (1.361, 1.045), worked out from the logs' mesh places), STREET's ini. Compiles;
  never looked at in a fight.
- src/runtime/godot_settings.h: the game's rows as JSON and Godot's orders (sel
  keys 80 to 82). Compiles; never run.
- godot/options.gd, plates.gd (the pause's pieces, shared), menu.gd's wiring:
  only the parse check. The screen has not been looked at yet.
Left: captures of every page, rebinding, ES/EN, 4:3; then install
(menu, options, plates, pause, street, rooftop files, ui/font.*, the DLL,
lighting/STREET_LEVEL_SCENE.ini) with a backup, README and PROGRESS.

**Last updated:** 2026-12-31 (the pause and moves list; before it, new life bars, music and select fixes, not played yet; before it, the Godot version's own towers; before it, **the modern version is called Reborn**; the plan of docs/art/DIAGNOSIS-2026-12-26.md is done and installed, BC7 pictures too, PROGRESS "Reborn, and the plan's fighters put right" and "The HD fighters' pictures compressed"; next: the towers. Before that, **the engine is Godot from here on**: the game runs inside Godot 4.8 as an extension, `godot/README.md`, PROGRESS "The game inside Godot"; everything new is made for that version only, part by part; its lag is fixed, PROGRESS "The Godot version's lag"; next: LEGACY / ULTIMATE as the first screen, no loading screens, Arcade's load behind the tower. Before that, ILUMINACION MKX on the stages, one at a time with Mary: the Graveyard and the Balcony approved, the Temple next; GRAPHICS > MORTAL KOMBAT X in the launcher, whose fighters still need a reader of that game's meshes; docs/PROGRESS.md top of the log. Before that, HD MODELS now come from an installed Mortal Kombat X, see the top of the log in PROGRESS.md; cloth and glows are in, its lighting is read but not used; next: MKX lighting, weapons, its own menu, conversion inside the launcher. Before that, MK9 Vita pipeline: `tools/hdmodels/`, PSK in REPLACE MODEL, docs/research/MK9-VITA-ASSET-EXTRACTION.md; waits for readable files. Before that, HD MODELS begun -- docs/mods/HD-MODELS.md, skill `umk3-cross-game-asset-pipeline`: the setting, the folder import and the bone map are built, no Vita model yet, the dump is encrypted; next, a readable copy, then CHAR_Scorpion_E's format. Before that, ESSENTIALS 1.4.1 published: Noob Saibot's added skins' legs, necks and arms weighted again, to be played by Mary: PROGRESS 2026-12-25. Before that, release 0.8.4 beta: docs/PROGRESS.md 2026-12-24 -- the Christmas hat, LAN MULTIPLAYER recovered (docs/LAN.md), TAG TEAM partners' looks, looks online, portraits by colour and locked silhouettes; 0.8.5 beta released the same day: TAG TEAM's partner and the time-out softlock fixed, to be played by Mary (PROGRESS "0.8.5 beta"); 0.8.6 beta the same day: palettes kept by fighter, Kung Lao's and Sonya's recolouring, the pause button, Jade's Desert's bloom (PROGRESS "0.8.6 beta"), its TAG TEAM part to be played by Mary; next, LAN and online between two PCs, the legs of Noob's skins, Stryker's gun. Before that, 2026-12-19: Noob's skins' colour parts -- WHITE HOOD four, MK4 and LIGHT BLACK one, SAME COLOUR ON ALL, custom palettes in their skin's list -- and online outfit, palette and button-count fixes, in Test only, not played: docs/PROGRESS.md 2026-12-19 "Noob's skins' colours". Before that, Noob Saibot's Teleport Slam looks flipped and worse in 0.8.3, Mary's report: commit 8ee5aeca, port_noob.c `noob_tele_face`, recorded, not fixed -- docs/PROGRESS.md 2026-12-19. Before that, release 0.8.3 beta published -- v0.8.3-beta; Kabal's hookswords not shown in his throw is the game's data (his scene frames 231..250, 272..277, 283..294, 308..313 carry his pieces, the throw's none), left as is by Mary -- docs/PROGRESS.md 2026-12-18. Before that, custom palettes, second round -- docs/PROGRESS.md 2026-12-18: two parts a fighter in palettes.ini, the studio's SKIN and base lists, Noob Saibot and his skins recoloured (skin_mats.c, custom_palettes.c `cp_is_live_sheet` past the skin mark), less lag; not sent online yet. Before that, Rain, fighter 26, branch claude/add-rain-character-5e3421: not in the binary, so every per-fighter table grows to 27 -- logic_tables.map `chartab` lines, both generators, entry 26 Scorpion's; front-end tables and bounds; portrait slot 28, select cell [2][6], frame remap shared with Scorpion, lobby protocol 4; sheets and VS art by tools/mods/rain_colors.py in ESSENTIALS Rain/Textures (player's files); seen in captures, not played; next: his own specials, kombos, finishers, voice, bio and ending -- docs/research/RAIN.md. Before that, Noob Saibot's added skins' pieces never part: tools/mods/gold_skin.py seals every joint (both pieces' touching vertices take the same weights from one field, rigid head/hands/feet keep theirs), measured with tools/mods/preview/joint_gaps.py over all 347 frames -- neck 12..16 units down to 0..1.4, shoulders 35 to 1.6; published in ESSENTIALS 1.3.2 on the MOD HUB (the launcher brings it at its next start). Before that, release 0.8.2 beta: the fixes below, compiled from zero on every machine by `CLEAN_EPOCH`; not yet played by Mary. Before that, online logs from the server read -- D1 net_logs with `wrangler d1 execute umk3-accounts --remote`: the crash as a watched fight ended fixed, game_main.c `char_name`; friends' fights recorded, profiles.h `PM_FRIEND`, FrontEnd.c `PortRecordFight`; not yet seen between two PCs. Before that, Noob Saibot's strikes and kombos missing fixed, not yet played: the Disabler's curse on the wrong side or past its round -- Particles.c `port_noob_fx_curse(owner)`, port_noob.c `port_noob_round_reset` called by mk3.c `mk3_init`; launcher lib/build.js `CLEAN_EPOCH`: the next update compiles from zero, change the string to force it again. Before that, release 0.8.1 beta: ESSENTIALS updated by the launcher at every start, main.js `autoEssentials`; the patrons column, PatronsCorner.svelte; LIGHT BLACK's shoulders and boots, ESSENTIALS 1.3.1. Before that, release 0.8.0 beta: Noob Saibot in the game, ESSENTIALS 1.3 on the MOD HUB carrying all his files and outfits -- mods.c nested skins and `online_essential`, draw_gl.c pictures from mods; the process for skins and attacks in docs/research/SKINS-AND-MOVES-GUIDE.md; next: LIGHT BLACK's parting pieces and front foot. Before that, Noob Saibot's MK Gold skins, branch claude/sleepy-bhabha-5bad7e: docs/mods/MULTI-TEXTURE-SKINS.md; the mods themselves only in Test/mods. Before that, how a fighter is added, learnt from Noob Saibot: docs/research/ADDING-A-CHARACTER.md and the `add-character` skill in .claude/skills; Noob's "wins" is Sknoob + the game's Skwins1, as the binary builds the others; the storm fatality's loop stopped at T 180, open: his moment unseen at a round's end. Before that, Noob Saibot made part of the game: always on the roster, online too, with lobby protocol 3; the ESSENTIALS mod is required; the switch removed from settings and the launcher; his BIOGRAPHY and ENDING pages through text.c `port_game_text` (ids 0x7000/0x7001, the player's res/text/noob_*.<LANG>.txt, capitals); his ending kept in save/noob_ending.txt, its text the port's own (ES/EN), in the player's files; the launcher rebuilt into Test. Before that, Noob Saibot's fatalities polished after Mortal Kombat Trilogy: FATALITY 1's slams are ten hops on the floor with the victim held, Noob unseen only a few ticks, no white flashes or shakes; FATALITY 2 without the white flashes; every Noob screen shake was 3x too long -- the binary's shake counts 3-tick flips; MKP sounds 20,35 / 5,141 / f5,0 and the victim's grunts, preloaded; next: the sounds. Before that, Noob Saibot's fatalities' last MUGEN pieces: f5,15 / f5,35 from MKP common.snd in FATALITY 1, and FATALITY 2's own arm-to-the-sky gesture (action 3120), five fitted poses in his unnamed frames 93, 173, 203, 329, 333 (Players.c `port_noob_arm_poses`, port_noob.c `noob_gesture_frame`). Before that, Noob Saibot's two fatalities brought closer to MUGEN's Finishers.st: FATALITY 1's rise, return and catch on 3050..3052's own numbers, 30,12 per slam (player's `res/audio/noob_slam.wav`), the burst's second flash and scream, the crouch over the remains; FATALITY 2's 30-tick gesture, the victim gone at T 50, the bursts out of the cloud at T 150/160/170 -- logic/port_noob.c only, seen in the trainer's captures. Before that, Noob Saibot's FATALITY 2, the Storm Cloud after MUGEN Finishers.st 3100/3150..3155 (B,B,F,F,HK, 100..320): logic/port_noob.c `t_noob_fatal_storm` / `sm_noob_hkc`, the cloud and lightning column drawn by Particles.c `port_noob_fx_storm` from MUGEN sprites (player's `aditional textures/noob_disabler/lN.png`, sounds `res/audio/noob_storm_*.wav`, not in the repo); in the trainer and the moves list; seen in the trainer's captures. Noob has two fatalities only (Mary): the stage fatality is the stage's own, already in the game. Before that, Noob Saibot's FATALITY 1, the Teleport Slams (D,D,U,RUN, 60..320): `t_noob_fatal_slams`; other.c `is_finish_him_allowed` lets 0x17 through (port change). Before that, Noob Saibot's own KOMBOS after MUGEN's Kombos.st: logic/port_noob.c `noob_kombos` (HP,HP,LP,HK; HP,HP,HK,HK,B+HK; HK,LK,LK,LK), seen in training; scripted tests of hp/lp/hk/lk need buttons=6 in umk3.ini. Before that, Noob Saibot's TELEPORT SLAM posed after Trilogy HD: Players.c `port_noob_tele_poses` writes nine fitted poses into his unnamed frames 341..346 (rise, HD 24-4500..4505) and 187, 267, 268 (catch, HD 57-4501..4503; 315..317 draw a glowing prop, avoid them); port_noob.c steps `port_noob_tele_frame` on HD's timing; the trail copies his current pose. Rough captures only, not played. Before that, Noob Saibot's own TELEPORT SLAM after MUGEN Sp.st 1630..1643: logic/port_noob.c `t_do_noob_tele` / `t_r_noob_tele` / `t_noob_ghost_proc`, the rise drawn on his SCVICTORY frames and the trail black via GameCode.c's `port_noob_tele_frame` / `port_noob_ghosts`; not done: a blocked catch. Before that, Noob Saibot's SHADOW THROW reworked after MK Trilogy HD: logic/port_noob.c `t_noob_clone_proc` walks Noob's ninja throw (t_njsl3) on the shadow -- `noob_double_step`, `t_noob_held`, `t_noob_thrown`, the shadow let go of as Noob's slave in `tl_do_noob_shadow` (or his move's end, back_to_normal's delete_slave, kills it), `port_noob_shadow_out` (GameCode.c draws it black); test with UMK3_PRACTICE=1 and F,F,HP repeated in UMK3_KEYS, the input's tick drifts with loading. Before that, Noob Saibot's SHADOW THROW and TELEPORT SLAM, port code, draft: logic/port_noob.c `tl_do_noob_shadow` / `t_noob_clone_proc` (the shadow, a projectile drawn with his body, dark: GameCode.c's Noob-projectile branch), `t_r_noob_slam` (reaction 0x1f, on Scorpion's teleport strike), `port_noob_strike_index` (other.c `get_char_stk`). Before that, Noob Saibot's DISABLER, port code, draft: logic/port_noob.c (the move, its strike override, the bloodless reaction in _reaction_table slot 0x18 through other.c `react_xfer_him`, the curse rules in other.c `strike_check_regs`), Particles.c (cloud, curse, white pulse), Players.c (the idle, low-passed with both feet planted; the throw's three poses 338..340 in profile, fitted to the HD sprites 100-4700..4702; his skin's small arm weights dropped at load), GameCode.c (moves page and training window). Tools in the session scratchpad, not in the repo: offline pose rendering and fitting. Notes: docs/research/NOOB-MUGEN-CHAR.md. Before that, release 0.7.10 beta: patrons shown (server /v1/patreon 503 without a token, launcher ignores an empty list), the patrons panel above the menu, THANKS page closing ABOUT's credits, running + its voice checked (UMK3_LOG_SOUND logs plays; with buttons=5 run is `r` in UMK3_KEYS). Before that, release 0.7.9 beta: every crash report sent with the logs, its addresses named by launcher lib/crashmap.js from the player's own build objects; the server deployed 2026-12-10 (net_logs, weekly cron); patrons by hand in SPONSORS.md, no Patreon token by Mary's decision; read the logs with the admin API or wrangler d1 (services repo README). Before that, 2026-12-10 (patrons tablet on the launcher's main menu, components/PatronsCorner.svelte; MY PROFILE's fighter fixed, FrontEnd.c OnArt "*" without a draft is the saved profile; online logs: launcher lib/netlogs.js -> POST /v1/logs, server src/netlogs.js in the private repo, a week kept, PR 3 there, **deploy pending** -- with it /v1/patreon goes live too, then PATREON_TOKEN). Before that, 2026-12-06, release 0.7.8 beta: Patreon live -- the account server's GET /v1/patreon (private repo, src/patreon.js, needs PATREON_TOKEN and a deploy), launcher lib/patrons.js server first then SPONSORS.md, PLAY's post cards with pictures and main.js `openPost`, the small browser kept on patreon.com; the game's PC PORT page in two columns, `port_patreon_post`, `port_open_patreon_post`; release 0.7.7 beta; last fixes before it: ABOUT > PC PORT lists every Patreon tier -- lib/patrons.js writes empty tiers, "$" as "USD" -- and the repo's whole address; the settings menu opaque (debug_menu.c base under the panel) and its banner whole (FrontEnd.c `PortSkinOn`); DLSS 5's neural rendering shown again -- the interface layer off by default, key `dlss5_hud_layer` (neural_mod.c, game_main.c; why the layer hides it is open), tools/neural/patch_aio.py #1-#3 NVIDIA's UI correction behind `Umk3NvUiCorrection`, #7 the hold timed in ms; PROFILE's view page and other players' profiles -- FrontEnd.c `PortOnlineView`, `PortMeEdit`, `PortViewCode`, gamecode_stubs.c `port_online_count` / `port_online_stats` / `port_online_player_*` (friends.txt `online|N` and `stats|...`, online_player.txt), launcher main.js `pushStats` / `statsLine` / `gamePlayer`, account.js `putStats` / `player`; the server side (PUT /v1/stats, GET /v1/player, `seen`) is in Mary's private accounts repo and must be deployed by her; test aid `UMK3_ONLINE_VIEW=<code>`. Before that, release 0.7.6 beta, **the last online update before a hiatus**: the ONLINE screen redesigned after Mary's MK Deception / Armageddon concepts -- FrontEnd.c `OnTabPlate`, `OnMedal` / `OnDragonMake` (the dragon cut round from res/Textures/FELOGO.pvr), `PortOnlineHeader`, `PortOnlineScenery`, `PortOnlineFooter` (BACK is the footer's first hint: the nav's back target), `OnSearchBox` (`TB_FIND`, the pad's keys), FRIENDS' search and `PortOnlinePeer`, MY PROFILE's banner stage (profiles.c record `bg=`, the look's 7th field, debug_menu.c `stage_room_thumb_cover`), MY RECORD's plaques and message window, LOBBIES' kinds / filters / order / cards and the CREATE LOBBY window (mp_eos.c lobby attribute `hl`, the host's look). KING OF THE HILL's own section and PROFILE > MY RECORD (koth branch). Test aids: `UMK3_ONLINE_TAB=<section>,<sub>`, `UMK3_ONLINE_WIN=1`. Left for after the hiatus: the hill on one PC, the two-PC test. Before that, release 0.7.5 beta: TAG TEAM and SIMUL online -- the rules' MODE, the partner pick, research/ONLINE-PHASE-PLAN.md; the TAG time-out freeze and the series count fixed. Before that, the second fight's desyncs checked closed: three copies in ROTATION, 11 fights, 0 desyncs; test aids `UMK3_RB_MASH` and the online pick. Before that, release 0.7.4 beta: QUICK MATCH and PARTY. PARTY, ONLINE stage 6: FrontEnd.c `PortParty*`, research/ONLINE-PHASE-PLAN.md. Before that, QUICK MATCH, ONLINE stage 5: `qm` lobbies in mp_eos.c, FrontEnd.c `PortQuick*`, research/ONLINE-PHASE-PLAN.md. Before that, release 0.7.3 beta: KOMBO SLIDE off keeps t_ccp3's separation in the air (issue #252); the launcher's REPLAYS by mode; TAG TEAM teams cleared after a fight (PortTagFought); `human_smoke_cell`; HD CHARACTERS 1.2 on the MOD HUB. Before that, release 0.7.2 beta: TAG TEAM and SIMUL, experimental -- `logic/port_tag.c`, `logic/port_simul.c`, docs/research/TAG-TEAM.md and SIMUL.md; replays carry the mode in setup word 17 and EXTRAS > REPLAYS has a page per mode; the AIO patch fades DLSS 5 in at its start. Before that, release 0.7.1 beta: the light steady as a fight starts -- rgl_ff.c sky/stage light measured once (SKY_SETTLE), AIO patch #7 fades DLSS 5 in after a scene cut; soft bloom in ff.hlsl/ff.frag/rgl_post.c; tessellated displacement off by default, `tess=1`. Before that, release 0.7.0 beta: RTX on Direct3D 12 -- `rt=1`, `src/runtime/render/rgl_d3d12.c` `dx_rt_scene`, `shaders/ff.hlsl` `UMK3_RT` built with dxc (`shaders/build.py <glslang> <fxc> <dxc>`), planar reflections `rgl_ff.c refl_pass`; DLSS 5 built in with our ReShade and AIO builds (`tools/neural/stage_dlss5.py` before make_release.py), the interface kept out, NEURAL RENDERING, presets, SCALING; the D3D12 present no longer waits for the GPU (`settle()`), the pacer counts the present's work. Before that, release 0.6.0 beta: PHOTO MODE complete. Earlier history: [CHANGELOG.md](CHANGELOG.md).

This is for whoever continues the project — a person or an AI agent — with
no context. It says what to read, how the pieces are built and checked,
how a release is made, and what is open. Where things stand is in
[PROGRESS.md](PROGRESS.md) (its *Current state*); what each release
changed is in [CHANGELOG.md](CHANGELOG.md).

---

## Newest, 2026-12-31 -- The pause and the moves list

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

A release is a GitHub pre-release `v<version>-beta` with two packages:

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
