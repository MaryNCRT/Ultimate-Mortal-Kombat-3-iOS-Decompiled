# Project Status & Progress

**Last updated:** 2027-01-01 (after 1.0.1: EXTRAS and KOMBATANTS, the arcade panel of controls, SCISLAC's light, HD feet, Rain grabbed. Before that, 1.0.1: the select's poses, the white dot, SCISLAC's HD light, classic Sub-Zero HD. Before that, The new mode is called GOLD; Rain, Noob Saibot, quick loads and no loading screen in Legacy. Before that, the CPU and the rules in VERSUS, the photo mode's new panel, win poses of Rain and Noob Saibot, a fatality's two tunes. Before that, VERSUS for two, fatality practice and training's panels in the Godot version, the pad's page by button. Before that, KAHN'S KAVE's new light, the pad in three dimensions, the pause's options over the fight. Before that, the Godot version's own options screen over THE STREET, with the menu's light there and in the fight. Before that, the Godot version's own pause and moves list, bars at Mortal Kombat X's size. Before that, new life bars, clock and coin; music that no load cuts; the select never stands still. Before that, the new towers. Before that, HD sizes, Jade, Mileena, Stryker, Motaro, the select. Before that, Godot: one Rooftop, HD fighters in the game's own time, Kitana's fans, new buttons. Before that, the Godot version's START screen and main menu. Before that, release 0.8.6 beta: palettes kept by fighter, the pause button, Jade's Desert's bloom. Before that, 0.8.5 beta: TAG TEAM's partner and the time-out that never ended. Before that, 0.8.4 beta: the Christmas hat, LAN MULTIPLAYER, TAG TEAM partners' looks, looks online, portraits. Before that, Noob Saibot's added skins' pieces never part: tools/mods/gold_skin.py seals every joint (both pieces' touching vertices take the same weights from one field, rigid head/hands/feet keep theirs), measured with tools/mods/preview/joint_gaps.py over all 347 frames -- neck 12..16 units down to 0..1.4, shoulders 35 to 1.6; published in ESSENTIALS 1.3.2 on the MOD HUB (the launcher brings it at its next start). Before that, release 0.8.2 beta: the fixes below, compiled from zero on every machine by `CLEAN_EPOCH`; not yet played by Mary. Before that, online logs read from the server: the crash as a watched fight ended -- game_main.c `char_name`; friends' fights now in the PROFILE record, `PM_FRIEND`. Before that, Noob Saibot's strikes missing: the Disabler's curse could land on Noob himself or outlive its round -- Particles.c `port_noob_fx_curse(owner)`, port_noob.c `port_noob_round_reset` from mk3.c `mk3_init`; the launcher's `CLEAN_EPOCH` makes the next update compile from zero. Before that, Noob Saibot's three added skins (MK4, LIGHT BLACK, WHITE HOOD) from Mary's MK Gold rips: tools/mods/gold_skin.py rebuilds the fighter's T-pose on MK Gold's and welds the pieces with the original's weights at the joints, head, hands and feet rigid; FrontEnd.c skins_of offers Noob his own skins (it looked up Kano's); mods.c COLOR 2 for skins made of parts; opt-in `smooth` keyword in a .mats; rig.js tPose keeps head and feet as in the rest pose and lines up the hands; the last version not yet seen in the game; shoulder and hip closed to about 3 units in the most extreme frames, the head fully rigid; docs/mods/MULTI-TEXTURE-SKINS.md. Before that, release 0.7.6 beta: the ONLINE screen redesigned, KING OF THE HILL, PROFILE > MY RECORD; the last online update before a hiatus. After it: the repository documented as open source -- THIRD-PARTY-NOTICES.md, docs/HOW-IT-WAS-MADE.md, docs/ONLINE.md, the roadmap in GOALS.md with Android, macOS and Nintendo Switch; Patreon linked to GitHub) · Release history: [CHANGELOG.md](CHANGELOG.md) · How to pick up the work: [HANDOFF.md](HANDOFF.md) · How it was made: [HOW-IT-WAS-MADE.md](HOW-IT-WAS-MADE.md) · How the game is built: [HOW-THE-GAME-WORKS.md](HOW-THE-GAME-WORKS.md)

This file has two parts. **Current state** says where everything stands
today, for someone who knows nothing of the project. **Detailed log** is
the record written as the work was done, newest first: every finding with
its binary addresses and the checks that were run. A later entry can
correct an earlier one; the current state is always the summary to trust.

---

## 2027-01-01 (after 1.0.1) -- EXTRAS and KOMBATANTS, the arcade panel, SCISLAC's light, HD feet, Rain grabbed

Not released. Installed in Mary's copy.

- **Rain.** `ani_fetch` (`logic/other.c`) gave only Noob Saibot Scorpion's reactions when the one who grabs brings the animation;
  Rain (25 in that table) found none and stood still. Both take Scorpion's now. The same line in the branch `legacy`.
- **HD feet.** In the basic blows the HD soles were up to 16 units over or under the floor. `hd_rig.c` finds the legs once
  (`find_legs`) and, where the game's own foot is on its floor, moves the body and bends the other knee (`plant`). A need over 24 is
  left alone: a move of his own with the legs up. Measured pose by pose, the soles are within about half a unit, 2 to 5 where the
  original's own foot is 18 to 20 under the floor.
- **SCISLAC.** `scis_look`, `scis_fighter` rewritten (`rooftop.gdshaderinc`): relief, GGX highlights, the vortex reflected in the floor and
  the rock, two lights, deeper shadows. Only with the stage lit for HD models.
- **EXTRAS** in the main menu, with **KOMBATANTS** and the fatality practice, which was in VERSUS. `fighters.gd` over `kave.gd`
  (KAHN'S KAVE in 3D, the background of that page): the grid, then a page each with the story and the ending. The texts are the
  game's (`BioText`, `EndingsText`, by `godot_select_tales`); the original shows an ending only once it is won, here all are open.
  The binary has no story of Mileena, Ermac, classic Sub-Zero and Human Smoke: only their ending.
- **Arcade panel** (`options.gd`, `draw_arcade`): the keyboard's pages, and the pads' with Y / O (kept in `godot-controls.ini`). Both players
  are seen, a button is assigned on it, and what a cabinet has no button for is under it. Its pictures are ours (`tools/godot_ui/arcade_panel.py`).
  First in white marble; Mary wanted nothing white, so it is black stone with gold.
- Checked in scripted runs: Jax's gotcha and throw and Sonya's throw on Rain; SCISLAC and KAHN'S KAVE in HD and with F4; KOMBATANTS with its
  order, both texts, F4 and the way back; the practice from EXTRAS and back; the panel for keys and pads, in 5 and 6 buttons.
- Not checked: a person playing it; assigning a button to the end on the panel (seen only as far as it waits for it); the panel with the mouse or over a fight's pause; Rain's grabs in Legacy.

## 2027-01-01 (1.0.1) -- the select's poses, the white dot, SCISLAC's HD light, classic Sub-Zero HD

- **Select.** `AnimateFECharacters` plays 40 ticks behind, from a ring of 64 frames (`PlayerAutoSmoothAnims`). GOLD enters its
  select with that ring empty, so a fighter was drawn in frame 0 of his table until it filled: a huge bent body, then a kick.
  `godot_select.h` runs 64 steps of the stances before drawing anyone (`sel_warm`, once per visit). Also, both HD fighters shared
  one record in `hd_rig.c` (blend weights, clock, cloth): now left, right and the pictures have one each.
- **White dot.** One pixel that was not a number, spread by the bloom. `fighter.gd` guards the normals, the light and the
  result. It was not reproduced at will in two marked runs, so the fix covers every output and not one proven line.
- **SCISLAC.** `scis_look` and `scis_fighter` (`rooftop.gdshaderinc`, kinds 60 floor and 61 rock in `roof_kind`), only with the
  stage lit for HD models.
- **Classic Sub-Zero HD.** He was set back by his outstretched hand: 39 units, now 10 (`GUARD_BACK`). `put_right` brings his
  front hand to guard by two-bone IK in his stance, walk and jumps; his other moves are his own.
- Checked: the select's entry every 0.14 s (right pose from the first frame) and on to VERSUS; SCISLAC with Sonya, Sindel, both Sub-Zeros,
  Scorpion and Shao Kahn in HD, Direct3D 12, and with the originals (F4); THE ROOFTOP; no shader or script errors in the logs.
- Not checked: a person playing it; Sub-Zero's block pose.

## 2027-01-01 (after the release) -- STAGE SELECT's pictures in GOLD and Legacy

Seen by Mary: a blue card with SCORPION'S LAIR's name instead of its picture. The game has sheets for five stages;
the launcher renders the others (`stagepics.js`) into its own `aditional textures/stages`, and nothing took them to
`godot/game` or `godot/legacy`. Now `lib/godot.js stagePictures` copies the missing ones at every start, after the
launcher has finished rendering them, and `godot/stages.gd` reads them from there too. Legacy's code is unchanged.

- Checked: launcher tests 58 (56 pass, 2 skipped); the 16 pictures seen in Legacy's window and GOLD's own page, in the
  test package. Put in Mary's copy. Not clicked through from the launcher itself.
- **The published 1.0.0 does not have this fix.**
- Seen, not looked into: with the HD Kitana mod alone in a package without Essentials, a white ball over her in GOLD's
  select. Without the mod it is not there.

## 2027-01-01 (release) -- 1.0.0's installer

Asked by Mary. **Not yet played by her from the installer.**

- The Windows package was opened as a new player has it (no Essentials, no HD models). Found and fixed: Rain black
  (his sheets were only in Essentials: now `rain_make_files` in draw_gl.c, both games, from classic Sub-Zero's), the select
  with no portraits (now the game's own), the arcade machine with no pictures (`godot/cabinet.gd`), touch buttons on screen.
- `mods.gd add_file`: GOLD > HD MODELS > INSTALL FROM A FILE, .zip and .rar through Windows' tar. Tried with small
  files, a damaged one and a 4.3 GB .rar (31 mods, 70 s); Kitana from it seen in a fight. The choosing window was not
  clicked through. A mod with `from=` still needs its game on the PC.
- Checked: launcher opens, first screen, .ipa taken, menu, select, a Rain fight, Legacy compiled (74 s) and in a fight.
- Not checked: an update from 0.8.6 by the launcher, the Linux package on a Linux machine.

---

## 2027-01-01 (last) -- The new mode is GOLD; Legacy gets Rain, Noob Saibot and quick loads

Asked by Mary. **Installed in her build; not yet played by her.**

- **GOLD** is the new mode's name (it was Reborn). Her logo (a PSD), its box and START in amber fire:
  `tools/godot_ui/make_gold.py <psd>` writes the pictures to `godot/base/ui` (git-ignored). GAME OVER keeps the red skulls.
- **Legacy** (branch `legacy`): Rain's and Noob's specials, finishers, animalities, babalities,
  friendships and win poses. Their pictures, sounds and texts are the player's own files, copied beside it.
- **Legacy's loads**: textures read ahead (`tex_ahead.c`), loads run whole, no loading screen drawn. The menus load
  before the logos, with the window made but hidden (`plat_held`, `win32_gl.c`); it is shown with its first whole frame,
  and the menus come with no fade. `UMK3_OPENED` names a file written then.
- **From the first screen**: `play_legacy()` in `main.gd` stays up saying "Opening..." until that file is there.
- Measured with her settings, two runs each, before -> after: menus 2.69/1.39 s -> 1.37/0.84 s; fight 0.64/0.71 s ->
  0.47/0.39 s; slow frames 16/10 -> 3/3; work of a frame 10.3/11.3 ms -> 8.6/8.5 ms.
- Seen in captures: each fighter's fatality (Rain 0, Noob 1), animality, friendship and babality; the hand-over.
  Not run in Legacy: Noob's fatality 0, the stage fatality, specials by hand, the return by MORE GAMES; sound was muted.

## 2027-01-01 (later) -- The CPU and the rules in VERSUS, the photo mode's panel, win poses, a fatality's two tunes

**State: new version only. Seen in scripted runs (muted); not played by Mary yet.** Port code, none of it in the binary, except where said.

- **The CPU as player two** (`godot/hold.gd`, set_sel key 100): one more device on the page of whose pad is whose, for player two's side only, its
  difficulty (1 to 10) in his panel. It is the old select's `PortVsCpu` and `PortVsCpuLevel`, kept in umk3.ini as before; player one chooses the rival.
- **The rules** (`godot/rules.gd`, keys 101 to 106, `vs_rules_put` in debug_menu.c): rounds, fights, time, the push apart in a kombo and nine kodes, from
  the foot of that page. They are the old panel's, in the same `vs_rules=`. That panel no longer opens under Godot's menu: the game waited behind it.
- **VERSUS's select**: both fighters smaller and each in the middle of his side (`PAIR`, `PAIR_SIZE`).
- **The photo mode's panel** (`godot/photo.gd`, `src/runtime/godot_photo.h`, keys 200 to 203): slim, at the left; the mode itself is photo_mode.c's. A
  replay's free camera and its player's panel stay the game's. Tests: `UMK3_PHOTO=<tick>` opens it, `UMK3_GODOT_PHOTO="2:cat3 4:more2"` clicks.
- **Win poses**: Noob Saibot held one pose for the first three of his six, which his frame list lacks; they are now the ones fitted for his teleport,
  the same drawings. Rain won as Scorpion; he has five of his own, posed in Blender after Trilogy HD's 24-4600..4604 (`rain_win_q`, Players.c), in the
  frames of Scorpion's spear in Rain's copy of them (the jack-in-the-box's show the box).
- **The friendships' sounds** were never heard: the files are 16 bits and `wav_load_u8` took only 8. It takes both now.
- **A fatality's music**: compared with the arcade's recordings, `Fatal1.mp3` is the tune of its start (sound 0x36) and `Fatal2.mp3` the one of its end
  (0x37). iOS plays one of the two at random at the start and ignores 0x37 (Blood.c, event 2/4). The new version plays each in its place; LEGACY does not.

## 2027-01-01 -- VERSUS for two, fatality practice, training's panels, the pad's page by button

**State: new version only, seen in the game by scripted runs (muted); not played by Mary yet.** All of it is port code: none of it is in the binary.

- **VERSUS** (`godot/menu.gd`): two players, training, fatality practice ("fatality" is not translated: Mary).
- **Whose pad is whose** (`godot/hold.gd`): before a duel, every pad connected and the keyboard's two sets of keys; each pad moves itself with its own
  stick. The game is told for those fights only (`godot_pads_set`, game_main.c, keys 96 to 99); the options keep what they say.
- **The select with two** (`godot/select.gd`): both fighters drawn by the game stand on the roof (`rgl_catch` has two buffers, rgl_ff.c; the second one is
  mirrored), the portraits larger between them (five by five), then the stage, then the two face to face. One chooses after the other, not both at once.
- **Fatality practice** (`godot/finisher.gd`; `src/runtime/godot_trainer.h`, keys 112 to 175): every finisher the fighter has with its inputs, the old screen's
  four helps, the controls; a finisher done comes back here. In the fight (`godot/drill.gd`): its name and inputs, how far to stand, restart and next.
- **Training** (`godot/drill.gd`): the moves at the left with how far into each kombo the player is, what is pressed at the right, hits, damage and the best
  one below. The game's own panels and its hit count are not drawn meanwhile (`PORT_TRAIN_OVER`).
- **The pad's page** (`godot/options.gd`, `lay_pad`): a label beside each button at its height, so the lines do not cross; what the chosen one does, at the foot.
- **SOUL CHAMBER's picture**: its sheet in the game, CS_BG2, shows THE PIT III. `stages.gd` takes `base/textures/stages/SOULCHAMBER.png` when it is there,
  made with `UMK3_STAGE_ALONE=1` (a fight with nobody and no bars in it, photo_mode.c). It is not in git.
- **Not checked**: two real pads (there is none on the test runs); online; 21:9 and 4:3. Two people who both press at once in the select: only the one
  whose turn it is is heard.

## 2026-12-31 -- Rain and Noob Saibot with moves of their own; HD Scorpion, Kano and the two Sub-Zeros

**State: in the same build. Seen in scripted runs.** Code in `src/runtime/port_rain*`, `port_noob.c` and the files named in commits 245bd73b, beca0ccb and 8791f742.

- Timings, speeds, damage and inputs follow a web remake and MUGEN characters Mary owns copies of; the code is ours, and none of their files, pictures or sounds are in git.
- Babality, animality, friendship and stage fatality use Scorpion's inputs. Rain's baby is Sub-Zero's in purple. Friendships come from MUGEN.
- Rain has one fatality (the source has no second one); Noob Saibot keeps the ones he had.
- With five buttons, Rain's back and kick is his super roundhouse, not the sweep. A P up close throws half of the time, as the binary has it.
- The four HD fighters are as tall as the originals, with their feet on the floor; converted again into Mary's mods, the 23 files before kept in `claude-tests/gigantes`.
- **Not checked**: the friendships' sounds were never listened to; Rain's story and ending pages were not seen; the added moves with the original models after the last change.

## 2026-12-31 -- VERSUS in the Godot menu, with TRAINING

**State: installed in Mary's copy (before: `menu/instalado antes 19`), new version only. Seen in Godot by itself with a fake game; not played.**

- `godot/menu.gd`: VERSUS after ARCADE, with TRAINING in it (`game.go(3)`; FrontEnd.c, `PortGodotMenu`: GameMode 6 and `PortPractice`, as the old PLAY menu).
- `godot/select.gd` goes through twice there, the player's fighter and then the rival's, each with his own outfit and colour (`SEL_SIDE`,
  `src/runtime/godot_select.h`); the player's waits at the top left and has a mark in the roster. Back undoes one step at a time.
- `godot/stages.gd`: the stage, as Mortal Kombat X has it (its own scripts and a menu guide): two rows, the random one among them, the stage under the
  cursor behind it all, its name. The fight takes it without opening the old STAGE SELECT (`stage_menu_preset`, debug_menu.c).
- MKX also has a vote when two people choose different stages: not made, there is no mode for two people in the new menu yet.
- **Known**: the pictures are 480x320 (the launcher's) or the game's sheets, so they are soft behind; the VERSUS screen that follows is the old one.
- **Not checked**: in the game; with a pad; at 21:9 and 4:3; coming back from the fight.

## 2026-12-31 -- The Godot version's own CONTINUE / GAME OVER

**State: installed in Mary's copy (before: `menu/instalado antes 17`), new version only. Seen in Godot by itself with a fake game; not played.**

- `godot/over.gd` over `FE_Task_Continue_Screen` (29), with `src/runtime/godot_over.h` (keys 48 to 53): the start screen's bones in red, nearly dark; the
  fallen fighter's portrait in a gold frame (HD or original, as he is drawn), which loses its colour as the seconds go; the seconds in the clock's gold,
  red in the last ones; two plates. The countdown, what each answer does and the fade are the game's. Back only moves to GAME OVER, it does not take it.
- The letters got `?` and `¿` (`tools/godot_ui/make_art.py`); the others are where they were.
- **A run that was left** (`FE_Task_Single_Player`, 2) has the same screen (before: `menu/instalado antes 18`): no clock, the fight he was at (or a
  survival's wins), go on or a new one, which is asked again there instead of in a system window, and back. The new main menu has Continue and New game
  in its own Arcade page and does not come here: it is reached only from the old PLAY menu (`FE_Task_Play`), so for the modes still to be put in the new one.
- **Not checked**: in the game, after a real defeat; with a pad; at 21:9 and 4:3.

## 2026-12-31 -- KAHN'S KAVE's new light, the pad in three dimensions, the pause opens the new options

**State: installed in Mary's copy (before: `menu/instalado antes 15`), new version only. Nothing was played: Mary tests it.**

- **KAHN'S KAVE** (HD models and ILUMINACION MKX on; off, it is drawn as it was). Kinds 40 to 49 of `godot/rooftop.gdshaderinc` (`cave_look`): the
  lava flows and lights the dais, the rocks and the stairs from below; the two torches light the throne; rock where the hall had a flat red picture or
  nothing; the floor's stone goes on past its picture's edges, so no band divides them. The fighters there get their own light (`cave_fighter`; the
  stage is told by `mkvig[1] = -2`). No model was removed. Seen in Godot with the stage's own meshes from three places, and brightened x3: no lines.
  The four moving flames (`newfire`) were not in that preview.
- **Controls, Pad** (`godot/pads3d.gd`, `options.gd`): the model of the pad in use (PS5, PS4, Xbox, Switch, Dreamcast), turned with the mouse or the right
  stick, each action beside its button with what it does. Models and credits: `godot/ui/pads/CREDITS.md`; made by `tools/godot_ui/pads_free.py`,
  `pad_dreamcast.py` and `pads_out.py`.
- **Pause**: Buttons, Video, Audio and the game's settings open the new options over the fight, see-through (`over_fight`). C side: `PAUSE_SETS`,
  `godot_pause_esc`, `godot_pause_busy`. Checked with a fake game, 1500 random orders included; the C side compiles, not run in a fight.
- **Fixed after Mary's first look** (before: `menu/instalado antes 16`): the cave still had its old light in the fight. The light needs Mortal Kombat
  X's red sky, which was read only on THE ROOFTOP; `mkx_fx.c` now reads it on KAHN'S KAVE and THE STREET too. Not seen again in a fight yet.
- **Not checked**: all three in a real fight; the cave's light against the game's own place of each piece (worked out from Mary's log); a real pad.

## 2026-12-31 -- The Godot version's own options screen, over THE STREET

**State: installed in Mary's copy (before: `menu/instalado antes 14`), new version only. The screen was seen in Godot by itself with the
game's real rows; nothing was played: Mary tests it.**

- **Screen** (`godot/options.gd`, over `street.gd`; pieces shared with the pause in `plates.gd`), after Mortal Kombat X's: a wide black panel, the
  six categories as tabs always at the top (Q/E, the pad's shoulders or the mouse), submenus in Graphics and Controls. It replaces the main menu's
  six options with all of the settings panel's. The pause still opens the old panel.
- **Bridge** (`src/runtime/godot_settings.h`): the game writes its rows as JSON and does what it is asked (`sel` keys 80 to 82); nothing is decided
  in Godot. Run against the real DLL without a window: values go up and come back, a key is assigned, a pad's wait starts and is cancelled, keys reset.
- **THE STREET** under the main menu's light, in the menu and in the fight (HD models and ILUMINACION MKX on). The bank casts no shadow there
  (Mary: it was in the way); the building itself is whole. The original look is not touched.
- **Fixed on the way**: two screens unpacking textures at once shared one file, and a texture could come out white; letters were let go while still
  being drawn when many sizes had been used ("mesh is null").
- **Not checked**: the street's light in a real fight; a real pad; APPLY with a real window; Tag Team's time rule, which the menu shows disabled.

## 2026-12-31 -- The Godot version's own pause and moves list; smaller bars

**State: installed in Mary's copy (before: `menu/instalado antes 13`), new version only. The pause was seen by itself in Godot with a made-up
fighter's moves and a fake game; nothing was played: Mary tests it.**

- **Pause** (`godot/pause.gd`), after Mary's three pictures of Mortal Kombat X's: the fight dark behind, the fighter's key moves and two finishers,
  the menu under them, leaving asked beside its row. **Moves list**: special moves, finishers and kombos in tabs, his portrait (HD or original, as he is
  drawn), and the rival's (or the four of TAG TEAM). Keys are drawn as the menus' own caps, not with the round pictures; a pad has its buttons' pictures.
- `src/runtime/godot_pause.h` does what is picked and writes everybody's moves to a file from the game's own tables. The game keeps `GamePaused`; it only
  stops drawing its panel. A network game and the on-screen controls keep the old menu.
- **Bars** at the size of Mortal Kombat X's: thinner, a small window for the eyes, the name beside it, the coins under it. The win streak and
  KING OF THE HILL's crown went under the bars.
- **Not checked**: the file of moves the game writes, the pause in a fight, with a pad, TAG TEAM, SIMUL and training; the bars in a fight and in TAG TEAM.

## 2026-12-31 -- New life bars, music that no load cuts, the select's looks page

**State: installed in Mary's copy (before: `menu/instalado antes 12`), new version only. Bars, looks page and sound were each checked by
themselves outside the game; nothing was played: Mary tests it.**

- **The music stopped and the select froze** for the same reason (her log of 00:11): the game's thread waited for each HD fighter's sheets, 0.2
  to 1 s and 10 s on Liu Kang, and the same thread fed the sound. Now `win32_audio.c` has a thread that refills the buffers (with the
  game's stuck for 3 s: 33 buffers written, longest wait 109 ms of the 372 they hold). `tex_ahead.c`: a sheet the card already had under
  another spelling was never taken off the list and held up the rest; it is let go, and `lime_tex_have` knows both spellings.
  `godot_select.h` `sel_ready`: no waiting; the fighter before stays on the roof until the new one's sheets are there (6 s at most).
- **"Choose the look"** (`select.gd`): a column of 500 instead of 900, no plate behind, the outfit a name between two arrows (he already stands on
  the roof), one line when nothing was created. The small pictures saved with the game's dark line across made him a speck: cut
  off (`only_him`), pictures made again (`LOOKS` v7).
- **The bars** (`runtime/hud_bars.c`, called by GameCode.c under `PORT_HUD_BARS`), after Mary's pictures of Mortal Kombat Trilogy's: drawn from
  shapes, muted blue a little see-through, muted red hardly so, the green one longer than the window under it, his eyes with a moving
  fire behind. HD and classic have eyes of their own, by colour (`PortHudEyes`). TAG TEAM keeps its portraits and has the bars without the window.
- **Clock and coin** in the same gold: `tools/art/hud_art.py`, with the MK3 font. Eyes: `tools/art/hud_eyes.py`, cut from the portraits. Both write
  to `godot/base/textures/` (`ui/`, `portraits/eyes/`), git-ignored as the portraits are: a release needs them made there first.
- **Not checked**: all of it inside a fight, TAG TEAM, SIMUL, 4:3, endurance, an outfit from a mod (it takes the original's eyes).

## 2026-12-31 -- The Godot version's own towers; Shao Kahn nearer

**State: installed in Mary's copy (before: `menu/instalado antes 9`), new version only. The scene was seen by itself in Godot with made-up
opponents, in both lights; not played inside the game: Mary tests it.**

- **The towers** (`godot/tower.gd`), after Mary's two pictures of the arcade's: dark stone blocks with the opponents sunk in them, the player on
  a plaque that climbs, a red vortex with a dark hole, the moon, rock at their feet, older towers fallen far away.
- **The game goes on under them** (`runtime/godot_tower.h`): opponents, times, what is touched, the camera's way and the fade are
  FE_Task_Tower's. In that build it draws black there and Godot adds its picture, so messages and the options still show.
- **Two lights**: HD look, lamps, shadows and Mortal Kombat X's red clouds (`MKX_FX.fx`, when the player has it) in the vortex; the game's own
  (F4), light painted on the stone, no shadows, and the portraits of the original models.
- Farthest, Godot's camera is 27 units back and not 22.4, to show ground and sky; `Tower_X` follows it, so mouse and pad reach the towers where they are.
- Models: `tools/art/towers.py` (Blender). Stone: `tools/art/towers_painter.py` (Substance 3D Painter 12.2, driven by its remote scripting; baked from
  the detailed models; its project is `claude-tests/torres/torres.spp`). Without colour management Painter's scripts can not set a plain
  colour: it goes in as a small picture.
- **After Mary's first look in the game** (before: `menu/instalado antes 10`): endurance windows were white, their picture is a .PNG and Godot
  only asked for .pvr (`plain_picture`, `godot_host.c`; a mod's own first, as the game). The select's music goes on until a tower is
  picked. Stone nearly black, crimson sky with a burning ring, far ridges, low smoke, rays, red light from behind: the START screen's
  look. 1.7 ms of the card a frame at 1080p with the HD look, 0.6 with the game's own (RTX 5070).
- **Then, also as she asked** (before: `menu/instalado antes 11`): torn rock at the towers' feet, another at each of the four
  (`tools/art/tower_crags.py`, Blender alone, its colour laid on from the spikes' Painter pictures); the moon smaller, whole, without a
  line round it; the sky with heaped cloud, combed threads and a few stars. 2.1 ms with the HD look, 0.8 with the game's own.
- **Not checked**: inside the game, a real pad, going on with a tower halfway, survival, an endurance cell, 4:3.
- **Shao Kahn** stood 16.6 units deeper than his original in the stance (`nearer` in `mkmtry.mjs`): every clip of his own comes that much towards who looks.
  Along the fight he was already in place (1.4 units).

## 2026-12-30 -- HD fighters: sizes, Jade's back and walk, Mileena's hair, faces of Stryker and Motaro; the select

**State: installed in Mary's copy (before: `menu/instalado antes 7`), new version only. Checked in Blender and by numbers, not played: Mary tests it.**

- **Sizes** (`mkxlooks.js size`, `mkmtry.mjs TALL`), stance beside the original in Blender: Ermac 1.1 to 0.925, Reptile and Liu Kang
  1.1 to 1.0, Jade 0.953 to 1.017. Ermac stays a little over the original: his stance is upright, off the floor. Every clip of the first three
  is the one they had, only its size changes.
- **Jade's and Mileena's back.** A helper beside the spine (`Spine2Base`, `Spine3Base`, the breasts') was taken for the chest, and in every pose
  that is the game's own the back bent: 97 degrees off on Jade, 24 on Mileena; 8 and 5 now (`notSpine`). Kitana and
  others with that skeleton have the same helper and were left as they are: nobody has complained of them.
- **Jade's walk by hand** (`launcher/app/test/madewalk.mjs`): that game's is a lunge of 21 frames. From her own stance, feet still on the floor.
  She also has the moves the other HD fighters had and she lacked (blocks, sweeps). Her model has a jaw and no lids: no expressions to give her.
- **Mileena's hair**: not inverted normals. Her material's strand shade (`StrandAO_Blend`) was not used, and a relief her material turns
  off (`Normal_Blend` 0) was (`strands`). Its look in the game's light is still to be seen.
- **Stryker's face** at rest is MK1's `IdleAnim`, which blinks; **Motaro's** blink is MK1's `Blink`, every four seconds. The full face is
  moved by that game's animation and what each point travels goes in the `.hdrig` as morphs.
- **Stryker's fingers** in the game's own poses are his own fist, held to the hand; his feet in the victory look ahead as the original's.
- These four are made by `tools/hdmodels/stryker_motaro/` on the finished `.hdrig` (paths of Mary's computer), **not by the converter yet**.
- **Reptile gone for a few ticks**: frame 2637 (the end of his elbow combo) is in no fighter's list, his included. The Godot build holds
  his last pose for that one only; other missing frames are hidden on purpose.
- **Select**: coming back to it no longer shows the fighter before (the last draw was taken as new), and every HD fighter stands with his hips
  over the same spot, in the select only.
- Sheeva's MK11 faces (11: rest, blink, attacks, pains, smirk) were already in. The seven of MK Mobile have no lids: no blink, as Mary asked.
- The converter again matches what is installed (loops closed only in stance and duck; Sonya, Stryker and Shao Kahn as given back), but for Ermac's whole eyes.
- Installed on 12-26 and not written then: the speed fix, the walks given back, Ermac's eyes. Shao Kahn's hips stretch as he walks is back with his own walk.
- Seen, not looked into: a crash in the select inside the video driver (`crash-20261226-163937.log`, Sonya and Stryker).

## 2026-12-26 -- HD fighters with the old skeleton after going through the select

**State: installed in Mary's copy (before: `menu/instalado antes 5`), new version only; Mary tests it. Not seen past 12 fighters in one session yet.**

- Mary saw almost every HD fighter in the old game's stance. Her log: 12 `.hdrig` loaded, then `left out (too many)` for
  Stryker, Kano, Sindel, both Sub-Zeros, Ermac, Mileena, Jade and Scorpion. `hd_rig.c` had room for 12 (`RIGS`), and the new
  character select loads each fighter the cursor passes. Without a rig a model moves on the game's own skeleton.
- The table is a list now, as long as it has to be. No pose, model or file of a mod was touched.
- Checked: it builds, 8 fighters gone through in the select and a fight, each with its own rig. A run through all 25 was not completed.
- **Mary's rule:** every HD fighter keeps the stance, walk and rig of its own game, and nothing is changed without telling her first.
- Open, for her to decide: the converter's work of today did change the walk of Kabal, Old Smoke, Sonya, Stryker and Shao Kahn and
  the run of Ermac, Old Smoke and Old Sub-Zero (closed loops, feet held or levelled). The files from before are in `menu/instalado antes 3`.

## 2026-12-26 -- The HD fighters' pictures compressed (BC7)

**State: installed in Mary's copy (`Test\godot`, before: `menu/instalado antes 4`), new version only; seen in captures.**

- `godot/bc7.gd` makes them with Godot's own `Image.compress` (editor builds only, which is what the game runs on), in a thread
  behind the first screen and the menus, never in a fight, into `<game>/bc7`. The mods' files are not touched. Each is
  known by its folder and name, and made again if the picture's size or date changes.
- Each is unpacked and compared: under 42 dB, or a 4x4 patch 12/255 off as a whole, and it stays whole. Of 269 pictures of 512
  or more, 233 compressed, 36 whole. The worst accepted ones were looked at enlarged four times: no difference seen.
- `draw_gl.c bc7_read` takes them where the picture only goes to the card (recolours get the picture itself); `rgl_ff.c
  rgl_tex_bc7`, `rgl_vk.c` (levels under 0), `fighter.gd` for the select.
- Stryker against Shang Tsung: 264 MB of fighters' pictures to 124; each compressed one takes a quarter. 536 MB of disk.

## 2026-12-26 -- Reborn, and the plan's fighters put right

**State: installed in Mary's copy (`Test\godot`), new version only; seen in captures of the game, not yet played by her.**
What was there before: `WORK\claude-tests\menu\instalado antes 3` (62 files; `menu/instala.sh` put the new ones).

- **Reborn** is the modern version's name. Its logo at START over skulls in the sky's red, its own box and spine on the first
  screen (`tools/godot_ui/make_reborn.py`; the older pictures are kept), and the room there turns red while it is the one
  under the light, blue again on Legacy (`choice.gd place()`). Legacy's line says it is ready; it only complains if its
  folder is missing.
- **Shang Tsung**: head and hands, faces (made with the points themselves, `test/shangface.mjs`), his own guard and getting
  up, the game's own victory pose with the green flame. **Jax, Sub-Zero, Old Sub-Zero**: 1.001, 1.007 and 1.000 times the
  original's height (sizes 0.96, 1.03, 0.925).
- **Stryker**: the original's victory by hand (`hdmade.js`): draws, fires up, blows, crosses his arms, at the original's
  ticks, with a face. Mortal Kombat 1's pistol and nightstick on the HD model only; with F4 the original's come back. His soles
  leaned 43 degrees in the original's poses: flat now. **Kabal's** the same (37).
- **Converter, for all** (`hdrig.js`): loops closed over their last frames; `plant` holds the foot on the floor (Sonya's
  slide ahead 16% to 2%, back 14% to 1%); a point with no bone takes its neighbour's. **Shao Kahn** takes only the hips'
  place from his clips.
- **Kung Lao's portraits**: Mortal Kombat X's PC art.
- **Seen in the game**: blows, duck, uppercut, jump and special of the eleven fighters made again (Shao Kahn: stance and
  taunt only); both victories; F4 on Stryker's; START, the select, the first screen on both versions.
- **Not done**: the launcher Mary has open has the old converter (converting there undoes all this); Noob's eyes and glow
  were put right in her files, not in the converter; screens other than 16:9; F4 and the mouse in the select; a real pad.
- **Left as they are**: Sonya's HD uppercut is Mortal Kombat X's one-hand handstand (about a second upside down); Kano's left
  foot leans 24 degrees by the numbers, not looked at.

## 2026-12-26 -- Rigging, animation and textures: skills, guides, checkers, a diagnosis

**State: study only. No fighter, texture or game file was changed; the plan waits for Mary's yes.**

- Skills added to `.claude/skills`: `keyframe-coach`, `blender-animation-rigging`, `substance-3d-texturing` (MIT, read before
  copying). Which others were read and why they were left out: [art/README.md](art/README.md).
- Guides: [art/RIGGING-ANIMATION.md](art/RIGGING-ANIMATION.md), [art/TEXTURING.md](art/TEXTURING.md).
- Tools in `tools/hdmodels`: `rig_check.py`, `texture_check.py` (read only, run on the 27 installed HD fighters);
  `painter_to_game.py` (tested on made pictures; its material opens in Godot 4.8); `painter_export.py`
  (**not run inside Painter yet**).
- Found: [art/DIAGNOSIS-2026-12-26.md](art/DIAGNOSIS-2026-12-26.md). The sheets of `<skin>.lit` are DirectX (green down);
  Godot's own materials want OpenGL.
- In the converter and **not installed**: Shang Tsung's head and hands (`clips.nod`, `clips.wrists`), sizes of Jax and both Sub-Zeros.

## 2026-12-26 -- Godot: a character select of its own, Kitana's uppercut by hand, uppercuts that looked as if they hit

**State: installed in Mary's copy (`Test\godot`), new version only; seen in captures, not yet played by her.** What was
there before: `WORK\claude-tests\menu\instalado antes 2` (scripts, DLL, the 24 `.hdrig`).

- **Character select** (`godot/select.gd`, `godot/fighter.gd`, `fighter.gdshaderinc`, `src/runtime/godot_select.h`): in the
  Rooftop of the menu, the camera goes in and the first fighter walks in; browsing dissolves one into the next. He is a mesh in
  the scene, posed by the game each frame (`rgl_catch` in `rgl_ff.c`, `him`/`lend` in `godot_host.c`), under the stage's light
  and with his shadow on the floor. Three rows; then his page: outfit, colours and created palettes apart, the last with a
  window of their own. The pictures are made from the models in use (`game/looks`). Original graphics: original models and the
  portraits made from them, never mixed with HD. CharacterSelect.mp3 comes by itself. The old select is still in the code.
- **Options**: language (at once, the select too) and resolution. Going back to START is covered by START.
- **HD Kitana's uppercut** (`launcher/app/ui/src/lib/mods/hdmade.js`, kind 15 in `hd_rig.c`): the original's five frames,
  246-250, by hand in Blender (`WORK\claude-tests\gancho`), and the same worked out by the converter (0.03 units apart). It
  follows the game's frame: in at tick 714 and out at 782, as the original.
- **Uppercuts that miss**: with the same keys, 11 uppercuts at 11 distances gave the same frames on the same ticks with HD on
  and off; one missed in both. What was wrong was the picture: Mortal Kombat X steps in with its uppercut, so the fist was seen
  up to 63 units past the fight's (Cyrax, Sektor, Smoke; Liu Kang 50). Every HD fighter's hips now go where the original's
  are. Left over: 20 or less for most, Sindel 34, Reptile 46 (`alcance.py`). Cyrax and Liu Kang seen in the game.
- **Sheeva's skirt** (`hd_cloth.c`, only hers): rising, it was put where she stands while her thighs still came from the duck
  and threw it up for four ticks; they go there with it now. Seen by tick. **Not installed yet**: the game was open.
- **Not done**: the launcher Mary has open still has the old converter, so converting the models again there
  brings the old uppercuts back; screens other than 16:9; F4 and the mouse in the select; a real pad.

## 2026-12-26 -- Godot: Sheeva HD from Mortal Kombat 11, every HD fighter on time, portraits

**State: installed in Mary's copy (`Test\godot`), new version only (Legacy has none of it); seen in captures, not yet
played by her.** What was there before is in `WORK\claude-tests\mk11` (`instalado antes`, `retratos antes`).

- **Mortal Kombat 11 as a source** (`godot/sources.gd`, `choice.gd`): found by itself in Steam's libraries, shown under
  HD MODELS with the fighters it gives. `mods.c hd_model()` now compares whole names ("mk1" is inside "mk11").
- **Sheeva** (`tools/hdmodels/mk11`, `launcher/app/test/mk11try.mjs`): her fifth costume, 35k points and 62k triangles
  (thinned from 131k), four arms on this game's four, her stance, walk, run, duck, block, uppercut, getting up and
  victory from that game. Maroon, as in Mary's picture: the package has the red palette alone, so the maroon and
  colours 2 to 6 are tinted, the maroon measured on that game's own pictures of the costume.
- **Her faces** are not bones there: `hd_rig.c` ("MRPH" in the .hdrig) moves the points themselves. At rest, blinking,
  three of attack, five of pain, victory. `UMK3_LOG_RIG` prints `hd_face`.
- **Her skirt** is a net of ours on that game's bones, since its cloth files are in a newer form that is not read. On
  rising from a duck the front piece is folded for about a fifth of a second.
- **Size** 1.04: her stance is upright and the original's bent; as tall as her in both would be impossible.
- **Settings apart by source**: `mkxtry.mjs` (Mortal Kombat X), `mkmtry.mjs` (Mobile, and Mortal Kombat 1's Stryker),
  `mk1motaro.mjs`, `mk11try.mjs`: what is put right in one does not reach the others. The engine's own part is shared.
- **Time**: `Rig.timed` is every HD fighter's now. Measured, 27 of them (Shao Kahn and Motaro have few blows to
  measure): a blow in 1-2 ticks, the stance in 3-4, no pose that lasts one tick alone.
- **HD objects** (fans, spear, hammer) only on HD models: the fans seen right with HD on and off; the spear and the
  hammer were not caught in a capture with it off.
- **Portraits** (`portraits/<ID>.png`, HD on only; off, `portraits/original`): Kitana's is Mortal Kombat X's picture of the
  costume she wears, Stryker's Mortal Kombat 1's own, Sheeva's a render of her model (that game's is 128x256).

## 2026-12-26 -- Godot: one Rooftop, HD fighters in the game's own time, Kitana's fans, new buttons

**State: installed in Mary's copy (`Test\godot`); seen in captures of the worktree's build, not yet by her.** What was
there before is in `WORK\claude-tests\rooftop` (`instalado antes`, `HD KITANA antes`, `HD SCORPION antes`).

- **One Rooftop**: `godot/rooftop.gdshaderinc` lights it under the menu and in the fight (`mkx.hlsli` takes it in;
  `rgl_ff.c roof_kind()` says which piece is which). Mortal Kombat X's red sky with Mary's clouds over it, prelit
  stone, `roof_fighter` for who stands there. Its vortex burns and sways (`roof_burn`, `roof_from`) on stage and fighters
  alike, and the fight's moving lights reach the stone and the floor. Its smoke is a scene of its own, drawn when
  `MK.stage` is off: `MK.lit` is what tells.
- **Intro**: with HD models on it is the fight's `RenderPlayer` with the fight's matrix and another camera
  (`port_intro_player`). Before, both fighters shared one state, and the second began crouched, hair up.
- **Time** (Kitana and Scorpion only, `Rig.timed`): every change of pose took 7 ticks. Now a blow is on the game's pose in
  1-2 and the stance is back in 3-5; rising from a duck or a block no longer goes down again for one tick. The
  uppercut ends within 3 ticks of the original's. `UMK3_LOG_RIG` prints `hd_lag`: each tick's frame, clip and distance
  to the original's joints. `UMK3_HD_UNTIMED=1` is the old blend. (All of them since the entry above.)
- **Hair and cloth** of those two: carried with the head when it goes more than 4 units a tick, and never thrown up on.
- **In front of the original**: an HD stance, its walk, duck and block stand back one fixed distance (`lean()`), so they are
  never before the original model. The fight's hit boxes are the game's and were never the models'.
- **Sizes**: Kitana 1.07, Scorpion 0.955 (he was a sixth too tall). **Kitana's fans** are her MKX ones (`hdfan.js`): each of the
  game's fan pieces, as open and as large, in `KITANA_STANDARD.meshset` of her HD folder. Made by
  `launcher/app/test/mkxtry.mjs`; the launcher's own conversion does not make rigs yet.
- **Subway to Street**: the cloth's floor was the street's while he was still under it.
- **F4 in the menus**: the original light and the portraits made from the original models; again, the new ones.
- **Pad in every menu**, choice of buttons, sounds. **Buttons** for PlayStation and Xbox drawn by
  `tools/godot/glyphs.py` into `godot/ui/glyphs`, taken before the old set.
- **Checked** (scripted, by tick): Kitana's and Scorpion's punch, kick, uppercut, duck kick, jump kick, special, block; the intro;
  Subway to Street; first screen, menu and options with a pretend pad; Linux compiles.
  **Not checked**: a real pad, the select and the pause with it, F4 pressed in the open menu (both looks were seen apart), CONTINUE.
- **Known: uppercuts sometimes miss with HD models on** (Mary). The likely cause is HD stances reaching out in front of
  where the fight has them; that is corrected, but no miss has been reproduced, so it stays open. The menu's embers are not in the fight.
- **Tests on a locked PC**: Windows presents four frames a second; run Godot with `--disable-vsync --max-fps 120`.

## 2026-12-26 -- The Godot version's own START screen and main menu

**State: installed in Mary's copy (`Test\godot`); START seen there, the rest in the worktree's build. She has seen
it on screen while it was made (she likes the sky's red: leave it) and tries it next.**

- **START** (`godot/menu.gd`): the logo in pieces, the skeletons and the light behind the 3 drawn by a shader. Its art
  is made by `tools/godot_ui/make_start.py <res/Textures>` from the .ipa's logo and pictures downloaded by hand to
  `godot/base/ui/art`; both git-ignored, as all original art. Without them the screen has no logo.
- **The menu**: a cloth banner at the left (Mortal Kombat 1's layout), over THE ROOFTOP empty and in 3D
  (`godot/rooftop.gd`: the player's own .meshset, .scene, .events and textures; sky, vortex, smoke, lights live).
  Entries: ARCADE (go on or new, when a tower is halfway), OPTIONS (language, music, effects, screen), GAME SELECTION
  (back to the first screen). The profile is above it. **The other modes are still in the game and will be put in this menu
  one by one, when Mary says.** `UMK3_GODOT_MENU=none` shows the old menu.
- **With the game** (`FrontEnd.c PortGodotMenu`, `godot_host.c menu/go/arcade/picture`): the game waits at its own main
  menu, which draws nothing and reads no keys; ARCADE takes the binary's own path to the select or the tower.
- **The publisher's logo** no longer shows: its one frame stayed up while the menus loaded. Nothing of the game is shown
  until `booted() == 2`. Legacy keeps it.
- **Two faults met**: a canvas sheet whose material got its Shader before the shader's code stayed white (give it
  the code first); a billboard without `billboard_keep_scale` loses the stage's scale and covered the sky in red.
- **Checked**: first screen, START, menu, ARCADE, back from the select, GAME SELECTION; keys and mouse with real
  events, the menu alone. **Not checked**: a real pad, CONTINUE with a tower halfway, back from a finished fight,
  options kept after closing, other window shapes.

## 2026-12-25 -- Legacy apart, the first screen's menus, Nightwolf's face

**State: installed in Mary's copy (`Test\godot`) and opened there: first screen, a fight, Legacy and back.** What was
there is in `Test-respaldo-antes-Legacy-2026-12-25_2243`.

- **Legacy's code is its own**: branch `legacy`, from `v0.8.6-beta`, in the worktree `D:\MK3 PROJECT\LEGACY`; local,
  not pushed. `node build-legacy.js <ipa>` compiles it into its `game/`. Nothing of this branch reaches it. Its
  repository, the new version's and the first screen's will be three, later.
- **Legacy's select screen** is the binary's 7 x 4 with the .ipa's portraits, always; `select_grid=` is ignored there.
  ESSENTIALS stays, whole (Rain's and Human Smoke's portraits are in it).
- **Playing Legacy** (`main.gd play_legacy`): another program, in `godot/legacy/` with its own `umk3.ini`, mods, saves and
  `res/` (copied the first time). The first screen closes; `play.cmd` opens it again when Legacy ends, by MORE GAMES
  or closed. Seen working both ways. Each version's graphics settings go to its own `umk3.ini`: checked.
- **The first screen is the whole screen**, without borders; the game's own window settings are worn after it.
- **Version pages**: categories, options on the other side; REQUIRED FILES (.ipa shared; MKX, MK1 and MK Mobile's APK for
  the new version, optional: `sources.gd`, `UMK3_HD_SOURCES`); HD MODELS all together, no switch each.
- **Nightwolf's face, as MK Mobile has it**: measured in his 124 animations, no lid or brow ever moves, nor in the
  shared reactions; his mesh has no morphs. The jaw alone does, 20 degrees, in his specials (`mkmtry.mjs mouth`,
  `hdrig.js clips.mouth`: arrow, lightning, reflect, shoulder). Seen in a fight with the arrow. He stands and walks as
  there: `pies.py` is no longer run on him.
- **The other mouths** (Mary: as MK Mobile has them, no blinking; only in specials). Shang Tsung: his jaw, from his
  Supermove (`SHT1_Supermove`, 12 degrees), throwing fire or a ground blast. Jade is masked: left as she was.
- **Stryker and Motaro have Mortal Kombat 1's own mouths** (Mary: teeth and tongue too, as that game does it). There
  the upper teeth hang from the skull, the lower from `Jaw_lod`, the tongue is four bones under it, and lips and chin
  have bones of their own; the light models had them all on the head. `claude-tests/mk1/arma_boca.py` and
  `arma_mot_boca.py` keep those 32 bones (the points are the same, byte for byte); `gesto.py` puts a face of
  `<fighter>/Facial/Expressions` on them. Stryker: gun Attack1 (lips shut), low baton Attack2, grenade and baton rush
  (`OBAIRSTICK`) Attack3, `OBSTICKFLIP` Attack4 (a yell). Motaro: tail shot Attack4, grab Attack5 (teeth shut).
  Seen in fights: Stryker's grenade and baton rush, Shang Tsung's fire, Motaro's grab. Not seen: Stryker's gun with
  this face, `OBSTICKFLIP`, Motaro's tail shot, Nightwolf's other three.
- `mk1motaro.mjs` came from another worktree; with the old model it gives the installed Motaro byte for byte.
- `hdface.js` puts Mortal Kombat X's face bones on a model without them (blinks, brows, lips). It works in the viewer
  and is used by nobody: Mary chose no blinking.
- Seen in fights, with the MKX lighting: Sub-Zero's and Kabal's heads up, Shao Kahn's height. F4 in the middle
  of a fight, both ways (`hdview` in `UMK3_KEYS`). MORE GAMES from the new version goes back to the first screen (Mary saw it).
- Conversion from MKX, MK1 and the APK is still done by the tools, not by the game.

## 2026-12-25 -- Godot: HD models' sizes and heads, Shao Kahn's death, MORE GAMES

**State: compiled; none of it seen in the game yet.** Poses and sizes were
measured and looked at in Blender only.

- **Shao Kahn's death** does not draw the fighter: `SK_LOOP.meshset` has his
  body as one still mesh, `Object01`, SHADEAD's last frame a little moved.
  `hdstatue.js` poses the HD model on it, bone by bone, into `<skin>.statue`;
  `runtime/hd_statue.c` draws it from `LIME_RenderMesh`. With F4 or HD MODELS off
  the game's mesh is drawn, in palette 2 if he fought in it.
- **CPU Stryker in Endurance**: `Preload1Character` asks for the HD skin too.
- **Original Shao Kahn grey**: the CPU gave him palette 2, which he has not got.
  `tools/mods/kahn_palette2.py` paints `SHAOKAHN_GAME_DIFFUSE2.png` (player's files).
- **Heads and heights**: `clips.upright` / `clips.stands` in `hdrig.js`; the feet
  of Kabal by `tools/mods/hd_blender/pies.py`, to be run again
  each time he is converted.
- **MORE GAMES**: `EASDK_GetMoreGames` raises `port_choose_version`; `main.gd`
  stops the game's ticks and opens the first screen again.
- Open: KANO, SINDEL, LIUKANG, KITANA, MILEENA and KUNGLAO HD look down too.

## 2026-12-25 -- Godot: the first screen, no loading screens, a limit on video memory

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

## Current state

### The decompilation

| Area | Functions | Transcribed (`src/decomp/`) | Checked by |
|---|---:|---:|---|
| **LIME 3D engine** (`src/decomp/lime/`) | 109 | 109 (100%) | differential tests against the recompiled oracle (`tests/test_*_diff.c`) |
| **Front end & scenes** (`src/decomp/gamecode/`) | 291 | 291 (100%) | running natively (51 front-end screens, HUD, audio, blood) |
| **Arcade fight engine** (`src/decomp/gamecode/logic/`) | 2,172 | 2,172 (100%) | file-by-file differential tests (`tools/decomp/difftest/`), 229 data tables by `ctest` |
| **Total** | **2,572** | **2,572 (100%)** | `tools/decomp/progress.py` |

Every function was written from the armv7 disassembly of the player's own
copy of the game (`OUTPUT/armv7/UMK3.armv7`), never from other sources
([AGENTS.md](../AGENTS.md)). Findings made since are fixes to individual
transcriptions, each one checked against the binary before it went in --
the most recent: `repell_func` (2026-10-30, below).

### The PC port (`src/runtime/`)

Playable from start to end on Windows and Linux. What the port provides
around the decompiled game:

- **Renderers:** OpenGL, Vulkan, Direct3D 12 (`src/runtime/render/`; Vulkan and
  Direct3D 12 through one fixed-function layer, `rgl_ff.c`, fighters drawn
  indexed since 0.5.5), HD textures, MSAA, ENHANCED LIGHTING (real-time
  shadows, relief, dynamic lights, ambient occlusion, contact shadows),
  GRAPHICS QUALITY presets, VSYNC, LOW LATENCY pacing, pipeline caches.
- **RTX** (0.7.0, Direct3D 12 with DXR 1.1, `rt=1`): the casters in an
  acceleration structure each frame (rgl_d3d12.c `dx_rt_scene`), traced
  inline from the pixel shader (ff.hlsl `UMK3_RT`, built with dxc):
  shadows of the sun and the lights, occlusion and one light bounce;
  planar reflections (rgl_ff.c `refl_pass`), parallax relief, light glow.
  No NVIDIA SDK in the game.
- **DLSS 5** (0.7.0, Direct3D 12, NVIDIA RTX 50): our ReShade and DLSS5
  ReShade AIO builds (`tools/neural/`), NVIDIA's DLLs added by the player;
  the interface kept out of the neural pass ([DLSS5-MOD.md](DLSS5-MOD.md)).
- **Screens:** 3:2 (the iPhone's), 4:3 (the iPad build's layout), 16:9,
  21:9; the port's own menus (settings, debug, STAGE SELECT, online,
  replays) fit each.
- **Sound:** a Win32 mixer and an SDL one, MP3 music, the game's 497 WAVs.
- **Input:** keyboard and pads, remappable for fights and menus; LOW
  LATENCY (one frame at most between a tick and the screen).
- **Online** (finished for now; on hiatus since 0.7.6): LAN and internet
  through Epic Online Services, rollback netcode with an input delay from
  the ping, spectators, LOBBIES, QUICK MATCH, PARTY, KING OF THE HILL,
  profiles and records ([ONLINE.md](ONLINE.md)). Checked with two and three
  copies on one PC; not yet between two machines.
- **Modes added:** TAG TEAM and SIMUL (experimental since 0.7.2, online
  since 0.7.5), STAGE SELECT, the training display, duels against the CPU.
- **Replays:** every local fight recorded and played back with a player.
- **Smoothing:** SMOOTH ANIMATIONS and SMOOTH MODELS (Blender's code,
  `src/thirdparty/blender`, which makes the project GPL).
- **Mods:** `mods\<mod>\` overlays on the game's files, `data.ini` over the
  fight tables; online uses only models and textures from mods.
- **Debug menu** (`F2`): fighters (bosses included), stages, rounds,
  hitboxes, save states, logs.

### The launcher (`launcher/`)

Electron + SvelteKit (`launcher/app/ui`, built with `npm run ui`). It
compiles the game from the player's `.ipa` with a bundled `zig cc`, keeps
`umk3.ini`, updates itself from GitHub releases, and has the MODS section:
MOD MANAGER, MOD HUB (mods from the companion repository
MaryNCRT/UMK3-IOS-Mod-Hub, installed and updated), CHARACTER VIEWER (with REPLACE / EDIT MODEL: retargeting,
weight paint, Blender-style bones, shape keys, corrective animation
layers), STAGE VIEWER (the engine's stage playback, Blender-style element
editing with keyframes and shape keys, texture replacement), CHARACTER
EDITOR, TEXTURES and EXPORT (FBX, GLB, USD, OBJ). STEAM
([STEAM-INTEGRATION.md](STEAM-INTEGRATION.md)) adds the launcher to the
Steam library as "Ultimate Mortal Kombat 3 IOS Decomp", a non-Steam game
with SteamGridDB artwork (game 38752), and closes and reopens Steam
itself to do it.

### What the tester has and has not played

Mary plays every build in a test folder (`WORK\release-0.1.12\Test` on her
machine) before it is released, and reports by GitHub issues, messages and
logs; the [CHANGELOG](CHANGELOG.md) says for each release whether she has
played it. 0.5.4's online fixes were played by scripts with two games on one
PC (no second machine yet); she watched those windows. Not on a Steam Deck
or with a non-Xbox pad yet. In 0.5.5's test folder she saw the dynamic music
and Scorpion's fatality without its lag.

### Open problems

Closed problems are in the detailed log and the CHANGELOG, not here.

| Problem | State |
|---|---|
| DLSS 5: a strange, flickering light in fights (Mary, 2026-12-04) | Mary saw it while scripted fights ran for the Patreon screenshots (0.7.6, Direct3D 12, RTX on, DLSS 5 CINEMATIC; The Balcony, The Street, Rooftop) and put it down to DLSS 5; not investigated yet. Planned fix: the same fights with DLSS 5 on and off, then RTX's glow and the dynamic lights off in turn, to find what the neural pass is lighting |
| Online between two machines | 0.5.4's fixes checked with two games on one PC over a bad line made on purpose (`UMK3_NET_LOSS/LAG/JITTER`): 0 desyncs; **waits for a match between two PCs** |
| Steam Deck: the fight's 5-button layout (issues #171, #253) | **fixed in 0.5.4**; waits for a Deck |
| Pads through SDL_GameControllerDB, player two's pad on Linux | **built in 0.5.4**, `tests/pad_db_test.c` passes; waits for such a pad |
| KOMBO SLIDE OFF not enough (issue #252) | **changed in 0.5.4**; waits for the reporter |
| Scorpion's fatality lag on **Vulkan** | the CPU side 45 -> 14 ms, the frames still wait ~22 ms on the GPU there; Direct3D 12 is smooth |
| SEGA DREAMCAST button icons | the game's pictures not yet seen with a pad connected |
| `tests/rgl_test.c`: 5 shadow checks fail on Vulkan and Direct3D 12 | the expected values predate ENHANCED LIGHTING's shading; the test needs new values |
| A pad's X glyph over START when joining online (Mary, once) | not reproduced |
| THE STREET and other stages pause up to ~1.3 s on their first frames | open: their events load then |
| DLSS 5's first model | NVIDIA makes it once a session, 4-6 s in a Present; our AIO build now does it while the game starts (1.5 s guard, was 15 s) |
| A seam on THE STREET (Mary, 2026-11-26) | not seen in the current captures; may have been the parallax stripes fixed in 0.7.0; waits for Mary |
| Real displacement (tessellation) of the stages (Mary's spec, 2026-11-26) | **parked by decision with Mary** after steps 1-2 (pipeline, displacement in the domain shader): in a side-view fighting game it shows only at the floor's front edge, parallax gives nearly all of the look, and it costs ~2 ms of GPU. Kept off by default, `tess=1` (with `rt=1`) to experiment; adaptive LOD, recomputed normals and displaced shadows not done |
| PHOTO MODE's presets, HEIGHT and depth order (0.7.0) | built, not yet played by Mary |
| TAG TEAM and SIMUL (experimental) | released in 0.7.2, online in 0.7.5; Mary played TAG TEAM's first fights, SIMUL only in scripted fights; not tried between two machines; SIMUL's camera does not zoom out for four |
| The redesigned ONLINE screen and KING OF THE HILL (0.7.6) | checked with screenshots of every section and three copies on one PC; not yet played by Mary |

### Where to look next

The [HANDOFF](HANDOFF.md) lists how to build, test, verify and release.
New work comes from Mary's reports (GitHub issues and her logs); each is
traced to the binary's own mechanism before anything is changed.

**The roadmap** is [GOALS.md](GOALS.md). The planned features, in the order
patrons vote for: fully restored Noob Saibot, Rain, Shao Kahn and Motaro
plus Raiden (his model is in the game); more game modes; MK Trilogy
characters with their own models; new stages. New platforms: Android, macOS
and Nintendo Switch. Online is on hiatus; the two-machine test and KING OF
THE HILL on one PC wait for after it.

**Open source:** everything in the tree is GPL-2.0-or-later
([THIRD-PARTY-NOTICES.md](../THIRD-PARTY-NOTICES.md)). The Epic Online Services SDK
stays in `tools/eos` under Epic's licence (Mary's decision: online needs it);
`eos.ini`, NVIDIA's DLLs and the account server stay out.
---


## Detailed log (newest first)

### 2026-12-25 -- The Godot version's lag: the GPU does the shadows, nothing waits

Mary: "a horrible lag", with HD MODELS and every light on. Measured on a
Ryzen 7 / RTX 5070, 1080p, the user's settings, Kano against Kitana:

| | before | after |
|---|---|---|
| a fight's frame (Mary's own log: 24.1 ms) | ~41 fps | 60 fps, 9-10 ms of work |
| the scene's draws, shadows, occlusion | 10 ms | 0.9 ms |
| waiting for the GPU at the end of a frame | ~10 ms, menus too | 0.1 ms |
| a menu's frame, work | ~12 ms | ~2 ms |
| a fight's load | 1.5-1.7 s | 0.8 s (textures learnt) |
| stops of ~0.5 s in the intro | 2 | none; one or two of 0.1-0.2 s left |

- **Two frames in flight** (`rgl_vk.c` `vk_set`, Godot only). The queue is
  Godot's too, and its last submit waits there for the screen; the game
  waited for its own commands behind it. A present is not waited for now;
  anything freed, and a read back, waits for both sets.
- **The shadow casters go to the GPU once** (`casters`, `draw_casters`,
  `shaders/cast.vert`): world triangles, 16 bytes a vertex, a matrix per
  instance. The CPU placed 64,000 triangles for the sun's map and twelve cube
  faces each frame. Runs of 1,024 triangles with a box say what a face sees.
- **The scene's vertices are sent once** (`geometry`), for the occlusion's
  depth and for the draws; big copies on several cores.
- The well's and the lava's picture (`mkx_fx.c`) is made on several cores.
- **The log** is emptied by its own thread: a slow frame printed that it was
  slow, and that write made the next one slow.
- **A fight's textures are read ahead** (`tex_ahead.c`) from the tower, the
  VERSUS screens and the fight's first step, on up to 12 low priority
  threads. An HD MODELS fighter's sheets are his folder's; the rest is learnt
  in `umk3-fight-ahead.txt`, so the first fight with someone new is slower.
- **The crash on closing**: Godot unloaded the library while its threads ran.
  It is pinned now (`stay_loaded`); no crash in the dozen runs since.
- Diagnostics: `UMK3_LOG_LOAD=1` times each loading step, `UMK3_PROFILE`
  works in Godot, slow frames say how much was Godot's.
- Read for this: Godot 4.8's pages on threads, WorkerThreadPool, CPU, the
  renderers, RenderingDevice, compute, MultiMesh, occlusion, godot-cpp,
  background loading and pipelines. MultiMesh and occlusion culling do not
  apply: two fighters and one stage, drawn by the game's own renderer.
- Not checked: Mary's own run, LAN with HD MODELS, other stages than the
  Balcony, the read-ahead from the tower itself (fights were started straight).
- Next, asked for by Mary: LEGACY / ULTIMATE as the first screen, no loading
  screens, Arcade's load behind the tower.

### 2026-12-25 -- The game inside Godot

Mary's order: Godot is the engine from now on, not LIME alone; first everything
as it is, then each part made again with Godot's own nodes. The 2.5D GDScript
remake of before is not used. How it is built: [godot/README.md](../godot/README.md).

- **As it is:** the C code as a GDExtension, on Godot's window and Vulkan
  device. The merge brought in all of the unpublished Mortal Kombat X work.
- **The first screen** takes the `.ipa` once; nothing is compiled, and the
  library holds no table of the game's (`godot/tables.js`: 1,120 arrays, 162 KB,
  filled from the player's binary at each start). Checked: the 5,092 files of
  `res/` equal the `.ipa`'s, in 3 to 4 s; another version's binary and a file
  that is no `.ipa` are refused with their message.
- **Built in** (Mary): the launcher's added textures and Essentials.
- **The launcher:** PLAY IN GODOT beside PLAY (`lib/godot.js`), its folder a
  copy made once of the player's own things, `res/` with the painted colours
  included. Put in Mary's copy (`app.asar.before-godot` is the one before);
  she has opened it from there.
- **Seen in captures:** the menus, select screen, loading pictures, a fight with
  HD MODELS and MKX LIGHTING at 1080p, and one without mods at 180 fps. The
  window's X closes the game in half a second.
- **Online:** two copies on one PC met on the local network, and the fight
  started with rollback on (`UMK3_RB_SYNCTEST`: about 200 frames run twice,
  differences in two names, on frames 0 and 1 only, not looked into). Not
  seen: a whole fight at full speed, or one with HD MODELS on both sides (the
  run was cut short).
- **The black screen** (Mary): three likely causes changed. A swap with nothing
  drawn, as when the game pauses out of focus, gave Godot an empty picture
  (`rgl_vk.c present`): the last one stays now. The game drew on the image Godot
  was showing: two take turns. The seconds before the first picture were black:
  a screen says the game is opening. Captures while opening and out of focus
  show a picture; Mary has not confirmed it.
- **Not checked:** sound (the tests were muted), pads, the internet's online
  between two PCs, replays, fullscreen changes from OPTIONS.
- **Open:** closing Godot while the game still runs (the tests' own way out)
  crashed once; one texture is reported leaked at the end.
- The MOD HUB's repository was made private by Mary's order while tests go on:
  the hub and Essentials' updates fail for everyone until it is public again.

### 2026-12-25 -- HD MODELS: hats, Cyrax's net, finishers' speed

Built; **not run in a fight by the agent** (Mary asked for it straight in her
copy). Only the hats of Cyrax and Ermac had been seen in the game, before the
hat's light was added.

- **Christmas hats on HD models**: fitted head by head in Blender
  (`tools/mods/xmas_hat_hd.py`) on the model's own head bone, in
  `XMAS_HAT_HD.ini`; the normal models' `XMAS_HAT.ini` is untouched. Under MKX
  LIGHTING the hat takes the fighter's light and has a shade of its own, made
  as it loads (`xmas_hat.c shade_hat`, `mkx_light.c port_mkx_thing`). Sindel's mane is
  kept under the brim while she wears it, frame by frame (`hd_rig.c tuck`).
- **The old model for a moment** (Cyrax's net): iOS hides the skin in frames
  279 and 280 and draws a scene mesh that is the whole robot. For an HD model
  such pieces are skipped and he is drawn himself (`RenderScene.c himself`,
  `Players.c`): also Sektor, Smoke, Jax, Mileena, Reptile. Pieces whose pose is
  not the skeleton's in that frame (shocked, swollen, the fall to the knees)
  still show the old model.
- **Cyrax's net throw** is Mortal Kombat X's `Specialmove_Crx_Net`: 53 ticks,
  the net out at tick 8, as here (`hdrig.js` MOVES); HD CYRAX made again.
- **Finishers at ~4 FPS**: not polygons. A late frame ran up to 12 ticks and
  drew the whole picture in each, though one is shown. Unseen ticks draw
  nothing now (`rgl_unseen`). The gain is not measured yet.
- **Changing fighter**: a mod's light is baked a frame at a time as it is
  drawn, not all 500 at once (0.3-0.9 s) (`Players.c port_bake_frame`).
- **MK Mobile 7.4.1**: both `.pak` have an AES-encrypted index; no OBB and
  nothing unencrypted. Left there.

### 2026-12-25 -- THE BALCONY done; Mortal Kombat X in the launcher; cold starts

**THE BALCONY** (ILUMINACION MKX), approved by Mary: two standing torches at the
arch, the hall behind almost black, the well's liquid and flames, soft shadows
(`soft_at` in ff.hlsl / ff.frag, only where a stage sets `mkx_body`). Its
shadows flickered: the well's moving picture was uploaded in the middle of a
frame, which let the held stage go before its fighters were in the shadow map.
`held_flush` (rgl_ff.c) now lets the held draws go only when one of them uses
that texture. Direct3D 12 and Vulkan run; ENHANCED LIGHTING off, the frame time
and the camera at the stage's ends were not checked.

**The launcher**: GRAPHICS > MORTAL KOMBAT X (`lib/mkx.js`,
`HdModels.svelte`) finds the player's own copy through Steam's libraries, has
the HD MODELS and MKX LIGHTING switches, and makes the stages' lights from that
copy by itself, once. It does NOT make the fighters yet: that conversion
(`test/mkxtry.mjs`) starts from meshes and pictures exported with another
program, so a player without those mods has none. Next: read the skeletal
meshes, materials and textures from the packages (`mkxpkg.js`) and run the
conversion in the window. The PS Vita page and its texts are no longer used.

**Slow starts**: Mary's log had the menus at 60 s. Warm they take 1.4 s; from
her hard disk, cold, 9 s, a fight 6 s; that day an extraction was using the
same disk. `lib/warm.js` reads the game's files once while the launcher is
open, and stops when the game starts.

**Mortal Kombat Mobile 7.4.1** (UE4, two .pak version 11): index and entries
are AES encrypted. Not opened, and no key looked for: left out, as MK1 is.

### 2026-12-25 -- ILUMINACION MKX: the stages, one by one; THE GRAVEYARD done

The option lights fighters and stages with the data of the player's own
Mortal Kombat X. Each stage keeps this game's colours (ENHANCED LIGHTING's
path) and takes what its lighting file asks for (`launcher/lighting/README.txt`,
the `mkx_*` keys). Mary goes stage by stage; the Graveyard is approved, the
others have only a first pass. What she taught is in her skill
`umk3-stage-lighting`.

What that game's data says of its light (`WorldInfo`, light components): the
static light is baked; ONE spot a stage casts shadows (maps of 1020 to 2020);
the fighters take the lights 1.3 to 3 times stronger; bloom, a vignette about
two centres, a table of colours; range fog only in the Pit.

Built from it, own code: `shaders/mkx.hlsli` (`mkx_form` a prelight for what
stands, `mkx_fog` the mist walked per pixel, the dark of distance, horizon,
vignette), `mkx_fx.c` (that game's sky, moon, fire, lava, water by texture
name; the ground past a floor), `rgl_ff.c` (`mkx_caster`, the shadows from
that light; `mkx_spot`), `hdfx.js` and `hdlight.js` (the pictures and rigs).
Fixed on the way: `TempRGBS` overflowed and stages lost their fires and mist.

Checked on the Graveyard: Direct3D 12 and Vulkan alike, no flicker over 8
frames, 18.5 ms a frame (17.5 before), off as it was. Not checked: the other
stages with their final look, ENHANCED LIGHTING off, the menu's row, the
launcher's tests; `rigBytes` and `fxBytes` run only from `test/mkxrigs.mjs`,
the launcher does not call them yet.

### 2026-12-25 -- HD MODELS: Mortal Kombat X's cloth and glows; its lighting read

Port tooling and port code, not in the binary. Everything comes from the
player's own installed game; nothing of it is in this repository.

- **Cloth** (`hd_cloth.c`, `hdcloth.js`): the mesh, capsules, radii, stiffness,
  gravity and friction are that game's (Havok setup data in `ClothAsset`). The
  step that moves it is ours, and so are: damping per tick, 0.2 of a fighter's
  travel left behind, capsules grown up to a quarter to the skin, a cloth that
  goes with the leg it is by when that jumps, and the side kept on a raised leg.
  A capsule whose channel is of kind 3 hits all the points but the fixed ones.
  Seen standing, walking, ducking and after an uppercut. Left: for a frame or
  two of a quick move cloth is still up to 13 cm (Kano) in the capsule; the
  cyborgs' dreads up to 7 cm.
- **Glows** (`skin_mats.c`, `hdglow.js`): the mask's green in `EmissiveColor`
  (eyes) or `GLOW_Color`: Ermac, Mileena, Sindel, bearded Sub-Zero, Jax's arms.
  How an emission becomes a colour on screen (`1 - exp(-1.5 e)`) and the small
  light round the eyes are ours. That game's particles (Ermac's hands) are not in.
- **Its lighting, read and not used yet.** `mkxdump.mjs BGND_<x> WorldInfo .`:
  bloom strength/threshold, vignette, fog bands, `ColorCorrectionLUT`,
  `LightingScaleBoost_Fighters` (Pit 1.35, LinKueiTemple 1.85, SkyTemple 2.65),
  `NonDirVertLightingIntensity`, a cube array for reflections. The lights that
  reach fighters are in each stage's `*_DynLighting` level. UE3's page on colour
  grading has the filmic curve, its Bloom page the three gaussians.
- Next: MKX LIGHTING (fighters, then stages), weapons, its own menu, conversion
  inside the launcher.

### 2026-12-25 -- MK9 Vita pipeline: package reader and PSK import (still no Vita model)

[research/MK9-VITA-ASSET-EXTRACTION.md](research/MK9-VITA-ASSET-EXTRACTION.md) has
the formats, the steps and every check. Port tooling, not in the binary.

- `tools/hdmodels/ue3pkg.py`: UE3 packages, zlib and LZO; opens 2033 of 2033 of
  HOMEFRONT's, and none of the Vita dump's 1085 (still encrypted). MK9's header
  follows UE Viewer's source and was only run on made-up files.
- REPLACE MODEL opens `.psk` / `.pskx` (`psk.js`); eight fighters go out and back
  with every weight. A stand-in PSK with foreign bone names and a bone map was
  seen in a fight as Scorpion's HD model.
- `tools/hdmodels/psk2glb.mjs` for Blender.
- The UE Viewer with Vita support found: spiritovod's `umodel_materials` build,
  2026-02-02 (meshes) and 02-03 (textures), forum topic 775; the public one has
  none. It runs here (switch `-vita`), so far only on HOMEFRONT. PSK normals (`VTXNORMS`) are read.
- `tools/hdmodels/check_vita.py` judges the first readable file; the steps on the
  console (VitaShell, Open decrypted) are in the study.
- The import runs by itself in the launcher (guide, progress, stop, install);
  its reader is missing (`mods/hdreader.js` null). Tested with made-up packages.
- Step by step on Windows, with what is checked, reported and unknown:
  research/MK9_VITA_EXTRACTION_PIPELINE.md. 0 of 1085 packages readable.
- Open: readable files from Mary's console; whether that build exports a rigged PSK;
  a PSK written by UE Viewer itself. Kano uses MK9's default look (Mary).

### 2026-12-25 -- HD MODELS from Mortal Kombat X: shade, faces, colours, glow, smoke

The source is now the player's own installed Mortal Kombat X (Steam), not the
MK9 Vita copy: the fighters below are converted outside the launcher's window
by `launcher/app/test/mkxtry.mjs`; the launcher still offers the Vita import.
**Not done:** automatic conversion in the launcher, the MKX menu, MKX lighting.

- **Shade** (`hdshade.js`, end of `.hdrig`): the game's meshes carry no baked
  prelight (no vertex colours in the 404 exported), so this one is ours, 48
  rays a vertex, the mouth with the face open. Sindel has none.
- **Faces** (`hdrig.js` FACES, clip kind 13): the game's expressions; which
  UMK3 move plays each is our choice. At rest the mouth is `Blink`'s, shut.
- **Colours 2-6** (`hdtints.js`, `hd_tints.c`, `<sheet>.tints`): 2 is the
  game's own `*_AP_MIC` tint, 3-6 UMK3's colours the same way.
- **Triborg** (`mkxlooks.js` plates): each cyborg's own variant tints; the
  colours painted over them before are gone (Mary: too saturated).
- **Glow** (`hdglow.js`, `skin_mats.c`, `.glow`): the `*Glow*` materials, each
  spot a light of its own. Kano's (red set) burns brighter in his LASER frames;
  that brighter case is written and **not yet seen in the game**.
- **Smoke** (`hdsmoke.js`, `hd_smoke.c`, `.smoke`): both Smokes, with the
  numbers of TB_SM_AmbientSmoke_Spline_FX. Our choices: the two sheets (its
  emitters name no material), four times its opacity, puffs a centimetre. The
  game's own particles are still made, unseen: their random numbers are the fight's.
- Checked: all 19 seen standing in practice mode, colours 2-6 on Liu Kang and
  Scorpion and some on eight others; launcher tests 50 pass, 2 skipped.
- No revenant Smoke animations found in the packages searched.

### 2026-12-25 -- HD MODELS: the study, the bone map, the setting (no Vita model yet)

Mary asked for the classic UMK3 costumes of Mortal Kombat (2011) for PS Vita in
place of the iOS models, from the player's own copy. The whole study is
[mods/HD-MODELS.md](mods/HD-MODELS.md); the way of working is the skill
`.claude/skills/umk3-cross-game-asset-pipeline`.

- **Blocked:** the dump in `PS VITA/` is encrypted throughout (the console's
  file protection), so no model, rig, weight or animation of it has been read
  and no HD model exists. It needs a readable copy from the player's console.
- **Bone map:** `<model>.bones.txt` / `skeleton.bones.txt` beside a model say
  which fighter bone each of its bones moves with (launcher `bonemap.js`,
  `retarget.js` `mapBones`). Before, an unreadable skeleton lost its weights.
- **HD MODELS** (GRAPHICS, `hd_models` in umk3.ini): mods with `type=skin`,
  `hd=1` stand in for a fighter's default look, never for an added skin
  (`mods.c` `mods_skin_hd`). A damaged `.skin` is refused.
- **IMPORT FOLDER** in the launcher's GRAPHICS (`lib/hdmodels.js`): says whether
  the folder is the game and whether its files can be read.
- Checked in scripted fights with Noob's MK4 skin standing in. Not seen: the
  settings pages, the select screen, TAG TEAM, online. Not played by Mary.

### 2026-12-25 -- Noob Saibot's added skins: legs, necks and arms weighted again (ESSENTIALS 1.4.1)

Mary asked for the legs' weights to be fixed in Blender, each skin by itself,
then for everything left to be finished before publishing.

- **Cause, legs**: at the knee the weights went 0, then half over a wide band,
  then 1 (two hard steps); the thigh's top kept most of the pelvis's weight for
  30 units and was drawn to a point in a crouch; and each piece of a joint had
  weights of its own.
- **Cause, necks and arms**: the skins of ESSENTIALS 1.4 were built on
  2026-12-18 on a branch without the joints' seal of 2026-12-17
  (`GOLD_NOSEAL=1` gave them back byte for byte), so they came apart again.
- **Fix**: `tools/mods/noob_legs.py`, one smooth field a joint that both
  pieces read, its figures each skin's own (`LEGS`); and the skins built again
  with the seal. The seal as it was drew WHITE HOOD's shirt up over the face
  when the head is thrown back (it closed every gap: the gap's measure alone
  did not show it). `neck_seal` in gold_skin.py's presets now keeps it to the
  neck, by skin.
- **Measured**, every sixth frame, MK4 / LIGHT BLACK / WHITE HOOD, the worst
  gap: knee 6.7 / 6.7 / 9.5 to 1.0 / 1.0 / 2.3, ankle 8.9 / 8.8 / 7.5 to 1.5 /
  1.3 / 1.7, shoulder 11.1 / 2.8 / 11.4 to 2.2 / 0.9 / 1.6, neck (only what
  lies over its joint) 5.8 / 4.8 / 8.6 to 0.0 / 0.0 / 3.5. Rays that see the
  inside of the head: MK4 127 to 21, WHITE HOOD 33 to 18.
- **Left**: thin places where the inside shows for a few pixels in extreme
  poses; MK4's front flap is a single sheet in the rip.
- **Seen** in Blender and in muted fights, each skin: stance, crouch, jump,
  kick, run. Not played by Mary. The old files are in Test's
  `backup-noob-skins-2026-12-25`.
- **Published**: ESSENTIALS 1.4.1 on the MOD HUB (`essentials-v1.4.1`): against
  1.4 only the three .skin files and mod.ini change; the zip downloaded back
  matches its SHA-256. Installed in Test.

### 2026-12-24 -- 0.8.6 beta: palettes by fighter, the pause button, a bloom by stage

All of it port code; the fight's logic is not touched, so `RB_VERSION` stays 4.

- **A palette stayed on after changing fighter; TAG TEAM's partner lost his.**
  Mary's log: KABAL picked as partner after wearing KABAL 1, loaded with
  "palette 1". `tag_pick` cleared the partner's colour at every pick. Now
  `g_pick` (FrontEnd.c, `pick_of`) keeps the pick of each fighter by side and
  kind of fight (alone, online, VS); the partner reads it directly, the point
  fighter gets it in `pick_follows`; `own_pick` ignores a custom palette made
  for another fighter. Not saved between sessions. The first version (a plain
  reset) was seen working in the select screen; this one compiles, and its
  scripted select test was not completed. Not tested online nor in TAG TEAM.
- **Kung Lao's trousers:** palettes.ini's two `keep` boxes covered 5% of them;
  they are `keep2` now (the red only). **Sonya's hair:** `rect2` cut the
  ponytail's tip and `soft2` reached over the hair by the headband; boxes and
  ovals measured again on her HD sheet, the ears and the neck kept out. Both
  seen in a fight.
- **The pause button** (game_main.c `hud_keys`): a press is kept up to 60 ticks
  while a fade, another touch or a tap is on (the game dropped it); RESUME's
  tap was 44 units short on 16:9; at ARE YOU SURE the key answers NO. Opened
  and closed every time in training and a fight; the fade and the ARE YOU SURE
  cases were not reached by the tests.
- **Jade's Desert:** `bloom=0.15` in its lighting file, a new key (rgl_ff.c
  `rgl_stage_bloom`, multiplied in gfx_preset.c), 1 where a stage has none.
- **TAG TEAM's moves list** (GameCode.c `PortMvTagRow`): it gave PUNCH + KICK
  for both the switch and the assist with 5 buttons. That layout has no LP nor
  LK (game_main.c `keys5`: HP, BL, HK, RUN), and the word comes through
  `GetArcadeJoyBits` as HP + HK, the switch; the assist is its button alone.
  Read in the code and its tables, not looked at on screen.

### 2026-12-24 -- 0.8.5 beta: TAG TEAM's partner, the time-out that never ended

**Not played yet.** Mary asked for no more test runs: the causes come from the
log of a scripted LAN fight already recorded (SHANG TSUNG + SONYA vs SUB-ZERO +
CYRAX), the code and the binary. It compiles and is built into Test.

- **The partner became Shang Tsung.** `t_tag_in` (logic/other.c) put back the
  whole Pp flag word after `Endurance_ClearPlayer`, and with it 0x200, "I am
  Shang Tsung" (`shang_begin`). Sonya landed, `t_back_to_shang_check` found him
  "in another form" and wrote 12 into her character: the morph sound right
  after the tag, in the log. Endurance's `t_spawn_wingman` leaves the word
  cleared. Now only bit 0 (who drives) is kept, and `ochar_begin_calls` sets
  Shang's bit for the one coming in. The same bit is cleared on an assist's and
  a SIMUL partner's clone.
- **The model that was not swapped, and the invisible fighter.**
  `PortTagSetModel` (Players.c) told who was drawn by the PLAYER's first word,
  which the renderer overwrites with the object's character. With that word
  already the incoming one's it did nothing: one fighter's frames on another's
  model, -1 for most (not drawn). It goes by the model held now, and
  `PortTagSync` sets each side's model from the tag state every frame.
- **Shang Tsung's forms.** The binary's `LightPlayers` (0x1c0a6-0x1c0c0,
  0x1c336-0x1c34a) takes the sheet from player two's record when player one
  is in his form; the port described it and did not do it, so a copied body
  wore Shang's sheet, in every mode. Written now. TAG TEAM also draws a form
  on either side and of any of the four (`PortTagForm`): with player two, or
  once the copied fighter had gone out, the binary's rule finds no model.
- **The softlock: a round lost on time by player one never ended**, in every
  mode. The HUD's time-out (GameCode.c) called `RoundEndedAgainst(0)`, the
  knock-out's, which asks for a bar at 0. The binary (0x2a1be-0x2a1fc) counts
  the round with no such test; so does the port now. In TAG TEAM the engine
  gives the round to the team with more health while the HUD compared the two
  bars, so they could name different winners; the HUD asks
  `tag_timeout_winner` too.
- **Rollback:** the snapshots hold the program's data and heap, the tag's state
  included, and the recorded fight counted no desync: these faults were the
  same on every machine. No change there.
- **Online, both players need the same version:** the fight's logic changed, so
  `RB_VERSION` (rollback.c) went from 3 to 4 (Mary's decision): a fight between
  0.8.4 and 0.8.5 is refused before it starts instead of drifting apart.
- **Released** as v0.8.5-beta, a full GitHub release and no longer a
  pre-release (Mary).
- Ruled out: the palette memo of draw_gl.c returning a freed sheet (textures
  are never freed).

### 2026-12-24 -- 0.8.4 beta: LAN, partners' looks, portraits, the hat

- **LAN MULTIPLAYER** ([LAN.md](LAN.md)) was written on 2026-12-06 and never
  committed: the session ran out and its worktree was cleaned. Its source was
  still in the test folder WORK/lan-test (base 533cb234); merged back three
  ways (one conflict, the OB_ button list). PLAY's second button opens it
  (`PortLanOpen`), where it opened the binary's Bluetooth list.
- **Partners' looks** (FrontEnd.c "the partner's own colour"): `drop_side`
  hands the lists the partner once he is in (`drop_mem`); `skin_of` /
  `partner_pal` read his; `PORT_PKT_LOOK` 30 carries the palette whole and the
  skin's name; `PORTLOOKS` (rollback.h, 640 bytes in SP_SETUP) the four looks
  for a spectator. Players.c `tag_load` loads him in it, one model a side
  (`g_tag_model`), so the same partner on both teams keeps two looks. The
  renderer asks for the side's own model first.
- **Portraits** (launcher portraits.js, PORTRAIT_VERSION 5): `mainColour`, the
  hue his clothes have most of, skin tones left out; `<ID>_S.png`, the
  silhouette under a padlock, drawn where the binary has the "?" card.
- **The hat**: xmas_hat.c, tools/mods/xmas_hat.py; Mary's own placements are in
  the mod's XMAS_HAT.ini and must not be generated over.
- **Settings menus**: the Esc box and OPTIONS' marble panel share
  settings_menu.c; `struct ui_extra` (platform.h) carries the first row shown,
  the help line and the bar of actions; `g_ln` is the list's length, the
  actions come after it. A value `\0041` / `\0040` is drawn as a switch
  (`UI_SWITCH_ON`). `UMK3_SETTINGS` and `UMK3_DBG_PAGES`
  ("tick:page.row;tick:x") show any page in one run. Seen: every category in
  Spanish 16:9, GRAPHICS and VIDEO in English 4:3; not 21:9.
- **Launcher**: Setting.svelte (a row), Switch.svelte, help.svelte.js; texts in
  i18n.js `st`. Page.svelte keeps a `head` and a `foot` out of the scroll. The
  .ipa is kept in appData/umk3-launcher/ipa.json (main.js `rememberIpa`).
- **Debug menu**: `DBG_MODE` / `dbg_mode_can` / `debug_mode` (game_main.c),
  port_tag.c `PortDbgTag`; `UMK3_DBG_MODE="tick:n"` runs a row.
- **Issue 318**: debug_menu.c `st_pic` asked GL for a picture's size; Linux
  has no loader entry for it, so it takes the 3:2 shape there. Checked by
  cross-compiling and linking for x86_64-linux-gnu with an empty SDL2: only
  SDL's own names are missing. Not run on a Linux PC.
- **TAG TEAM's wrong textures and softlock** (Mary's picture): fixed for 0.8.5,
  the section above.
- **The CPU's level** (FrontEnd.c `p2_slot`): small, in the middle over OK and
  BACK; seen in 16:9 Spanish and 4:3 English.
- **Released**: v0.8.4-beta (Windows zip, Linux tar.gz) and ESSENTIALS 1.4 on the
  MOD HUB (the hat, Rain's pictures, Noob's outfits), PR #324.
- **LAN checked** with games on one PC: two TAG TEAM fights in a row, no
  desync; between two PCs not yet.
- **Checked**: two games on one PC in a TAG TEAM fight online, custom palettes,
  hats and partners the same on both, 1,442 frames, no desync. Test aids:
  `UMK3_CP_FILE` (another palette list), `UMK3_NET_PAL=<n>` (the n-th custom
  palette of the fighter picked), `UMK3_XMAS=0/1`.

### 2026-12-19 -- Noob's skins' colours, online outfits and palettes (in Test, not released)

Built into WORK/release-0.1.12/Test and seen in the studio's captures
(WORK/claude-tests/palettes); not yet played by Mary, nothing online tested.

- **Teleport Slam face to face again**: port_noob.c `noob_tele_face`, the
  `turn = 0` for the plain slam removed.
- **Up to four colour parts** (palettes.c, custom_palettes.c CP_N 16,
  palette_studio.c tabs, draw_gl.c): `name3/grey3/box3` and
  `name4/grey4/box4`; a box's optional fifth number is the least light taken
  there; `vmin` for part 1. Custom palettes keep hue4..strength4.
- **WHITE HOOD**: hood, shirt, trousers, shoes (the shoes' pieces and the
  boots' shafts; the gloves share the boots' big piece, so they follow the
  shoes). **MK4**: one colour on the mask (under the eyes), the front flap
  and the vest, as Mary marked them; belt, hood and legs stay. **LIGHT
  BLACK**: one colour. The pieces were found by drawing MK Gold's rip in
  T-pose from front and back and reading each pixel's place on the sheet
  (WORK/claude-tests/palettes/frontview.py, not in the repo).
- **SAME COLOUR ON ALL** button in the studio (`act_all`).
- **The studio reads the parts of the skin being coloured** (`zones_read`,
  mods.c `mods_skin_stem`).
- **Custom palettes in their skin's list**: FrontEnd.c `drop_items` shows
  CUSTOM for the outfit worn, only the palettes made on it; Players.c no
  longer drops a custom palette on a skin to colour 1.
- **Online**: `PortSkinOf` reads this machine's online pick; Noob's sheets
  no longer looked up under Kano's name (`PlayerDefs[ch]`); the last
  opponent's colour and outfit forgotten on BACK (`PortNetPicksReset`); a
  custom palette is sent whole (PORT_PKT_CPAL 28, limeMPGameSpecific.c,
  custom_palettes.c `cp_net_set`); the guest's keys read with its own button
  count (game_main.c `keyboard_buttons`: Stryker's LP/LK lost when the counts
  differed, seen as "buttons 5 / 6" in the log). Noob's weight fix only on
  his own model, not his skins (Players.c). The online OK/BACK buttons drawn
  as in the other modes (FrontEnd.c `cs_button_col`).
- Not done: Stryker's gun in the air, the server's net_logs, tag partners'
  and spectators' skins.

### 2026-12-19 -- Noob Saibot's Teleport Slam reported worse in 0.8.3

Mary, playing 0.8.3: Noob Saibot's grab got worse, the animation is flipped.
The only change to it in 0.8.3 is commit 8ee5aeca (2026-12-18, "the Teleport
Slam takes the opponent from behind"): in `src/decomp/gamecode/logic/port_noob.c`
`noob_tele_face` sets `turn = 0` when it is not the fatality, so neither
fighter's flip bit changes after Noob comes up on the far side. Before it, both
turned and the catch was face to face, as MUGEN and Trilogy do it. Only
recorded; nothing changed. Undoing those lines brings back the 0.8.2 catch.

### 2026-12-18 -- Release 0.8.3 beta; Kabal's throw checked against the data

- **0.8.3 beta published** (v0.8.3-beta, prerelease): custom palettes, Rain
  on the roster, MKX select rows, Noob's Teleport Slam and kombos. Windows
  zip and Linux tar.gz, DLSS 5 staged, EOS from TOOLS/eos/eos.ini. Mary has
  played parts (the palette studio), not the whole package.
- **Kabal's objects in his throw** (Mary: the hookswords do not show when
  he grabs a fighter). Checked: the fighter scene is drawn by
  RenderLevelPlayers (0x23ee8..0x250c4, `bl 0x5f7a4` LIME_RenderScene at
  0x24aee). Kabal's pieces exist (WEAPON1/2, Cylinder001 + ALPHA_blade001..6,
  TRTUBE, WEAPON2/Cylinder002), but only on scene frames 231..250, 272..277,
  283..294 and 308..313; the rest are EVENT meshes. The throw's frames carry
  no pieces, so nothing is missing in the port. Mary decided not to change
  it. A scripted throw test did not work: with `buttons=5`, `hp` in
  UMK3_KEYS does nothing -- use `p` or set `buttons=6`.

### 2026-12-18 -- Custom palettes, second round: parts, bases, skins, lag

Port code, not in the binary. Uncommitted work of the day, committed together:

- **Two parts a fighter** (palettes.ini `name1`/`name2`, `hue2`/`grey2`,
  `rect2`, `keep`/`keep2`/`soft2` masks, `part2_sheet`): Kabal's trousers
  and jacket, Kung Lao's red, Liu Kang's trousers, the female ninjas',
  Sindel's (her hair model's own sheet, `[SINDEL_HAIR] part = 2`) and
  Sonya's hair. Each part its own INTENSITY, LIGHT and SATURATION
  (ADVANCED). Sindel's HD sheen evened (`spread`, `flat`).
- **Two lists in the studio** (Mary): SKIN (his own model or an added skin)
  and, under ORIG., the palette to start from on it -- ORIGINAL, his colours
  3..6 (palettes.ini hue, or the colour's own sheet for Noob), a skin's own
  colours. Saved as `from = skin * 16 + colour` in custom_palettes.ini; the
  select screen and the fight wear that skin and sheet (PortSkinOf,
  pal_sheet_of, Players.c).
- **Noob Saibot** in the studio (`[NOOBSAIBOT]`, grey cloth) and his three
  skins, each its own entry (`[NOOBSAIBOT_MK4]` ...): their part sheets
  (skin_mats.c) recoloured with the palette (`@P<n>@` on the sheet drawn);
  cp_is_live_sheet looks past the skin mark so they follow the colour live.
- **Lag:** a sheet whose part did not move is not redone; small sheets are
  not upscaled while the colour moves; sheets over 1024 are redone at half
  size while it moves, whole 8 frames after it stops. Measured: Sindel's
  suit 8 ms colour + 15 ms upload whole, the hair-only move ~7 ms.
- Rain: a note on the select screen that he is not finished.

Not verified yet: Noob's skins' look tinted (Mary saw the MK4 one flat green
with a forced test colour), Sonya's hair, a fight in a skin palette. Not
online yet: the palettes are not sent to the other player.

### 2026-12-18 -- EXTRAS > PALETAS PERSONALIZADAS: the custom palette studio

Port code, not in the binary (Mary, after MK4's CUSTOMIZE and SKIN
PICTURE). FrontEnd.c `FE_Task_CustomPalettes` (front-end task 56):

- **The list:** the palettes made, newest first, with their photo (or the
  fighter's portrait), the name typed over in a box, EDITAR, BORRAR (a
  second press; the photo is renamed `.png.deleted`, never removed) and
  NUEVA PALETA -- the fighters whose sheet palettes.ini can recolour, and
  the backdrop's stage. Kept in `aditional textures/custom_palettes.ini`,
  photos in `aditional textures/custom_palettes/<id>.png`
  (runtime/custom_palettes.c).
- **The studio** is a scene of its own in the front end, no fight and
  nothing before it (Mary: "crea una estancia aparte no la de pelea"). The
  fighter is the one the select screen has loaded (`TheFECharacters`), in
  his idle, drawn like `RenderFECharacters` with his own camera and a turn;
  the stage's picture behind (debug_menu.c `stage_level_thumb_cover`).
  The panel is runtime/palette_studio.c: a saturation/light square and a
  hue strip, COLOR / LUZ / SATURACION bars, GIRAR, GUARDAR, ORIGINAL, FOTO,
  SALIR; pad, keys and mouse. The live colour is colour 9 (`CP_LIVE`),
  re-uploaded from a kept copy of the sheet as it moves
  (draw_gl.c `port_pal_refresh`); a saved palette is colour `10 + id`.
  palettes.c measures the cloth's own colour and maps the picked one onto
  it, the shading kept.
- **The photo page** frames him in the middle in a 3:4 frame; the photo is
  the next frame drawn without the panel, cropped (photo_mode.c
  `photo_fe_shot`).
- **The select screen:** COLOR's list ends in PERSONALIZADA when the
  fighter has palettes (his own outfit, not online); it opens their list,
  with names and photos.

The first version ran inside a training fight (round intro, warm-up);
Mary rejected it and it is gone.

Checked by scripted runs (UMK3_SCREEN=palettes, UMK3_CP_STUDIO, UMK3_PADS)
with window captures: the fighter visible, the colour changing live, the
turn, a palette saved, edited and photographed, the list showing the photo.
**Not checked:** the PERSONALIZADA list on the select screen (built, not
reached by script), a fight in a custom palette, rename and delete.

### 2026-12-17 -- The two MUGEN references documented: MKP (MUGEN 1.1) and Trilogy HD (Ikemen GO)

Read only. docs/research/MUGEN-ENGINES.md: what each install is, how a
fighter is built in each (MKP: own state files plus data/MKP; HD: data-only
fighters, all logic in chars/shared keyed by var(52), Rain 53 and Noob 54 as
swaps of Scorpion 45), units (HD = x4.8, life 168), and the engine facts from
the official MUGEN 1.1 docs and the Ikemen GO wiki. RAIN-MUGEN-CHAR.md and
NOOB-MUGEN-CHAR.md gained the HD side (specials, kombos; no finishers wired
there) and implementation notes. Found: the HD Disabler stops the victim's
specials for 150 ticks, where MKP's makes Noob unhittable; both Rain
references wrap a roundhoused opponent to the far side of the screen.

### 2026-12-17 -- Rain's and Noob's MUGEN characters reviewed in full

Read only, nothing built. Rain's MUGEN character, every state with its timings,
damage, distances and sounds: docs/research/RAIN-MUGEN-CHAR.md. It found
RAIN.md's table wrong: MUGEN's 3000 (thunderstorm) is D,D,B,F,HK and 3100
(uppercut) F,F,D,HP, the web's fatalities 2 and 1; the third ends in Run.
Noob's report, docs/research/NOOB-MUGEN-CHAR.md, gained the same for what it
lacked (body, distances and test shortcuts, kombos, brutality, clone kills,
bowling friendship, ape animality) and its stale "finishers: to do" row.

### 2026-12-17 -- Rain (26), a fighter the binary does not have: on the roster, fighting as Scorpion

Mary asked for Rain the way Noob Saibot was made. Unlike Noob, the binary
has no slot for him: every per-fighter table stops at 25. Rain is fighter
26, and every table grew to 27 (docs/research/RAIN.md):

- the fight engine's 55 per-fighter tables, generated from the player's
  binary, through `chartab` lines in tools/build/logic_tables.map
  (logic_tables.py and the launcher's logic_tables.js, checked to write the
  same file; check_logic_tables.py passes). Entries 24/25 keep what the
  device reads there; entry 26 is Scorpion's, so Rain fights as Scorpion
  until his own moves are written;
- the front end's tables and every `< 26` fighter bound; his portrait in
  `TowerPortraitTexture[28]`; his select cell under Noob (`CS_Layout[2][6]`);
  Scorpion's frame remap shared (Players.c `PORT_FRAME_OWNER`); the lobby
  protocol 4.

His pictures, player's files in ESSENTIALS `Rain/Textures`, made by
tools/mods/rain_colors.py: Scorpion's HD sheet in Mary's six purples, and
Rain's own VS picture (Mary's, not Scorpion's) in each colour.

Seen in captures: `--fight 26 0` and `--fight 26 18` (both fighters drawn),
the select screen. Not seen: the VS screen, colours 2..6, online. Not done:
his specials, kombos and finishers (MUGEN's, listed in RAIN.md), his bio and
ending (ids 0x7002/0x7003 reserved, no text yet), `Skrain.wav` and
`Rainwins.wav`, his moves page (Scorpion's row), the ESSENTIALS release.
Not played by Mary.

### 2026-12-17 -- Noob Saibot's skins: every joint sealed, the pieces never part

Mary sent a capture of an added skin with its head apart from its neck and
asked for the model's parts to be joined so they never show apart in any
animation.

- **Cause.** MK Gold's rips are one object per bone with no shared
  vertices. gold_skin.py's joint-by-joint weights narrowed the gaps, but
  where two pieces touch each still had weights of its own, so a bend
  opened the seam. Measured with the new `tools/mods/preview/joint_gaps.py`
  (every frame, rim to the other piece's surface): MK4 neck 11.9, shoulder
  35.1, waist 18.0, hip 12.5 in the worst frame; the neck 12..16 in all three.
- **Fix** (tools/mods/gold_skin.py, the last pass of `fit`): the touching
  vertices of both pieces take the same weights from one field. Vertices
  with equal weights stay as close as in the T-pose in any pose, so the seam
  cannot open in any frame, the game's written poses included. Rigid pieces
  (head, hands, feet, `flat` parts) keep their weights and the neighbour
  takes them. Contact measured to triangles, not vertices; one field over
  all meeting pieces (pair-by-pair sealing undid itself where three met).
  `seal_in` 4, `seal_fade` 6.
- **Result**, worst frame, MK4 / LIGHT BLACK / WHITE HOOD: neck 1.4 / 0.0 /
  0.3; shoulder 1.5 / 1.6 / 1.6; elbow, wrist under 0.5; waist 2.4 / 2.7 /
  1.1; knee 0.8 / 0.8 / 3.1; ankle 2.2 / 1.1 / 1.5; hip 4.0 / 3.3 / 4.6, all of
  it the crotch's middle, weighted to both thighs, which cannot stay on
  both in a split. Table in docs/mods/MULTI-TEXTURE-SKINS.md.
- **Seen**: offline closeups of the neck and shoulder before and after (no
  stretching), and a muted fight with LIGHT BLACK against WHITE HOOD: both
  drawn whole. Not yet seen by Mary.
- **Installed** in Test's ESSENTIALS (the three .skin files; the old ones
  kept in the session scratchpad). The .mats and pictures are unchanged.
  Published as **ESSENTIALS 1.3.2** on the MOD HUB (release
  `essentials-v1.3.2`, index.json 3f85f15): against 1.3.1 only the three
  .skin files and mod.ini's version change, checked file by file, and the
  zip downloaded back matches its SHA-256. A `Rain/` folder that appeared
  in Test's ESSENTIALS the same day (not from this work) was left out.
  GitHub answered HTTP 500 twice while publishing; the release was made a
  draft and finished by hand (`gh release edit --draft=false`, index.json
  written by hand). The launcher's `autoEssentials` brings it to players.
- **Documented** for the next outfit: SKINS-AND-MOVES-GUIDE.md (step 6, the
  measure, the problem table) and the add-character skill (12c).

### 2026-12-13 -- Online logs read: a crash as a fight ends, friends' fights never recorded

The server's net_logs (D1 `umk3-accounts`, read with `wrangler d1 execute
--remote`) held 6 entries, 2026-12-11..13: four sessions of 0.7.10 and 0.8.1
between Angel-Versus, CryoSting520 and E21, and one crash report.

- **Crash as an online fight ended** (0.7.10, LIU KANG vs KABAL, watched
  from SPECTATORS; Mary also sees crashes "at the end of certain fights"):
  the session log ends with `debug: fight over, ` and the report is
  ucrtbase reading 0xffffffff, called from game_main.c's main. When a debug
  or watched fight is over, game_main.c puts Character1/2 back, and they
  were -1 (none picked): `CharacterNames[Character1 % 26]` -- C's remainder
  keeps the sign -- read before the table, and printf's %s crashed on it.
  Every such lookup in game_main.c now goes through `char_name()`, "?" for
  anything that is no fighter.
- **Friends' fights were never recorded.** FRIENDS' INVITE / JOIN connect
  with no lobby; FrontEnd.c `PortRecordFight` returned when there was no
  lobby, so those fights went into no PROFILE record and printed no "ended"
  line: 0.8.1's logs show 12 fights with CryoSting520 and "fights 0". Now
  they are recorded as the new kind `PM_FRIEND` (profiles.h; profiles.ini's
  `kinds=` has a fifth field, older games read the first four), the
  opponent's name from the connection (`mpnet_peer`), the log line
  `online: friend: the fight ended W1`; MY RECORD has a fifth plaque,
  FRIENDS, and the recent list says FRIEND. The launcher's netlogs.js counts
  those lines as fights.
- Seen and not a bug of ours: one 0.7.10 lobby fight lost its link
  (1059 holds, the other side 17 frames behind, then X0), and in 0.8.1 the
  guest's "the other player is gone" after each friend's fight is the host
  going back to ONLINE first. No desyncs in any session.

Compiled in the test folder. Not yet seen in play: a friend's fight in
MY RECORD (needs two machines), and the end of a watched fight.

### 2026-12-13 -- Noob Saibot: his strikes missing, the Disabler's curse stuck (port code, draft)

Mary's tests of 2026-12-12: Noob sometimes did not connect his kombos or
his attacks. Every strike of his goes through `strike_check_regs`
(other.c), where `port_noob_curse_misses` turns a touching strike into a
miss when the striker carries the Disabler's curse. The curse
(Particles.c `pn_cursed`) could land on Noob himself, and once laid it
could outlive its round:

- **Self-curse by the owner's side.** `port_noob_fx_curse` cursed
  `pn_owner ^ 1`, and `pn_owner` is set only by the cloud's *draw*
  (`port_noob_fx_cloud`, GameCode.c). A cloud that struck before being
  drawn -- or while the side's `port_noob_shadow_out` was left at 1, which
  draws Noob's projectiles as the black shadow and skips the cloud --
  left `pn_owner` at its start value 0, and a Noob on side 1 cursed
  himself. Now the projectile's proc passes its thrower's side
  (`obj->field00->field08 & 1`, as tl_do_noob_zap reads it).
- **The second cloud's bounce.** MUGEN's Sp.st 1604/1605 send a second
  cloud into the cursed one back onto Noob. In play that made Noob unable to
  hit anything for the rest of the round. Removed: a second cloud renews
  the curse on the victim.
- **The curse outliving its round.** It ended only when the cursed one's
  health went *up* between two strike checks (`port_noob_curse_side`'s
  static `last[]`). A curse laid at full health (a blocked cloud does no
  damage) never saw it go up, and went on into the next rounds and fights.
  Now `mk3_init` (logic/mk3.c, every round's start, where the engine's own
  memory is cleared) calls `port_noob_round_reset` (port_noob.c): the
  curse, its health record, `port_noob_shadow_out`, `port_noob_ghosts`,
  `port_noob_tele_frame` all cleared.

The kombo trees (`noob_kombos`) were read again: their lists end where the
engine expects (`w0 & 0x8000`) and their values are Scorpion's and Ermac's
own; nothing found there.

**Compiled from zero next update.** launcher/app/lib/build.js
`CLEAN_EPOCH` / `cleanForEpoch`: when build/clean-epoch.txt does not name
the current epoch, everything in build/ but last-build.log is removed before
compiling, and the mark is written only after a compile that finished. The
first epoch, `2026-12-13-noob-curse`, makes the update after 0.8.1 compile
the whole game from nothing on every player's machine. Change the string to
force it again in a later update.

Checked: the game compiled from zero in the test folder with the new
launcher code (below). **Not yet played**: Mary to confirm in game that his
kombos and strikes connect, with and without the Disabler. Open: the port's
Noob state (the curse) lives outside the engine's memory, so online
rollback does not save or restore it -- not seen to matter yet, worth
checking when Noob is played online.

### 2026-12-12 -- 0.8.1: ESSENTIALS updates itself, the patrons column, LIGHT BLACK's shoulders and boots

- **ESSENTIALS kept up to date** (launcher/app/main.js `autoEssentials`):
  four seconds after the launcher opens, when the game is compiled, umk3.ini
  has `essentials=1` and the game is not running, `hub.essentials` brings
  every essential mod of the MOD HUB up to its version. apply.ps1 starts the
  launcher after an update, so an update gets its ESSENTIALS that way.
  Failures go to the debug log only. Not run against the hub yet in this
  session: the code path is the one COMPILE has used since 0.4.11.
- **Patrons** (components/PatronsCorner.svelte): a column x 24..276, from
  y 50 to above the bottom bar (y 760), left of the menu's orb (x 283), one
  name a line at 22 units, long names wrapped. Before, a 400-wide tablet held
  above the menu at y 150 cut the second name. Seen in a launcher capture
  (1920x1080, UMK3_LAUNCHER_SHOT, with seen_version set for the capture and
  Mary's umk3.ini restored byte for byte).
- **LIGHT BLACK** (tools/mods/gold_skin.py): measured each joint's worst
  opening over every frame against MK4: its shoulders opened 10..18 units
  (MK4 4..8). `top_blend` upperarm (0.9, 0.5), `seam_weld` 5 (the limb's
  rim and the body's rim meet half-way in weights), right shoulder now 4.0,
  hips 6.4/7.0 (were 8.5/5.4 and MK4's 8.6/5.3). The boot is MK4's mesh --
  the same faces on the same vertex numbers -- bent into a wedge; `mesh_like`
  gives it MK4's places under its own UVs. Rejected: Laplacian smoothing of
  the boot (it shrank), MK4's shin too (the shin guard's picture scrambled).
  Seen offline and in a muted fight; installed in Test's ESSENTIALS, 1.3.1.
- tools/mods/preview/skinview.py read the `smooth` line of a .mats as a part
  and failed; fixed.

### 2026-12-12 -- Release 0.8.0 beta: Noob Saibot in the game, ESSENTIALS 1.3; the skins and moves guide

- **Released** v0.8.0-beta (GitHub pre-release, Windows zip and Linux
  tar.gz), with PR #310 (Noob part of the game) and #311 (his MK Gold skins)
  merged into main. Not played by Mary as a package yet. Her Test build was
  at the merged state except for the win-pose fix in Players.c: her game was
  open, so Test was not rebuilt after it.
- **ESSENTIALS 1.3** on the MOD HUB (MaryNCRT/UMK3-IOS-Mod-Hub,
  `essentials-v1.3`): Noob's sounds, bio and ending texts, colours 3..6, the
  Disabler's sprites, and his three outfits in `Noob Saibot/skins/`. The
  res/ originals in Test were left in place.
- **Engine, for content inside a mod** (mods.c, draw_gl.c): nested
  `type=skin` folders (`walk` hands them to `skin_take`; the log says
  `mods: 4 added skins` with Sonya's MKX); online, `online_essential` lets an
  essential mod's .wav/.mp3/.txt through; `load_picture` finds
  `aditional textures/<dir>/<file>` in mods as `<dir>_<file>`. Seen in a
  muted fight: the three skins listed from ESSENTIALS, LIGHT BLACK drawn,
  `Noobwins` loaded.
- **LIGHT BLACK**: its neck as the original's, the top following the head
  (`neck_follows_head`), skull bowed 22 deg after Mary's MK Gold picture.
  Still open (Mary): pieces part in motion and the front foot looks bad.
- **Docs**: docs/research/SKINS-AND-MOVES-GUIDE.md -- how Noob was made, the
  process for an attack, the process for an outfit with every problem met,
  and shipping through ESSENTIALS. The offline previewers are now in
  tools/mods/preview/ (closeup.py, skinview.py, objview.py, idle_poses.py).

### 2026-12-12 -- Launcher: the character editor lists Noob Saibot's moves

Mary saw the launcher's CHARACTER EDITOR still say Noob Saibot (0x17) had no
special moves and every finisher EMPTY. The page reads `seq_<fighter>_*` and
the kombo lists from the binary's tables, which have none for him: his moves
are port code. `launcher/app/ui/src/lib/sections/mods/ModEditor.svelte`
`PORT_MOVES` now adds them, named as the game's moves page names them
(GameCode.c `PortNoobSpecials` / `PortNoobFinishers`): DISABLER, SHADOW THROW,
TELEPORT SLAM; FATALITY 1 and FATALITY 2; his three kombos from port_noob.c
`noob_kombos`. ANIMALITY, BABALITY, FRIENDSHIP and STAGE stay EMPTY: he has
none of his own. A note (i18n `edPortMoves`) says they are listed but cannot
be edited there. The UI builds (`npm run ui`); not yet seen in the launcher.

### 2026-12-11 -- How a fighter is added: docs/research/ADDING-A-CHARACTER.md and the add-character skill

- Everything learnt restoring Noob Saibot is in one place for the next fighter:
  [research/ADDING-A-CHARACTER.md](research/ADDING-A-CHARACTER.md) (why each
  step) and `.claude/skills/add-character/SKILL.md` (the checklist), with
  Noob's open items: the moment he goes invisible at a round's end, the
  teleport's unseen ticks, the storm's visuals not yet captured, no animality.
- The storm fatality (port_noob.c, Particles.c): the loop sound is stopped at
  T 180 as MUGEN's 3153 does, the crackle plays once per 7 ticks, the
  column's end (20015,6..11) plays out to T 192. The sound log confirms it;
  the picture has not been captured.

### 2026-12-11 -- Noob Saibot is part of the game: always on the roster, online too; his biography and ending (port code)

- Mary's decision: from this update Noob Saibot is part of the game and the
  ESSENTIALS mod is required. His cell under Scorpion is always there,
  online too; only the one-character mode 2 leaves it out
  (FrontEnd.c `drawCharacterSelection`). The switch is gone from the
  settings menu and the launcher's PLAY page; umk3.ini `noob_saibot=` is
  read and ignored. The lobby's protocol is now 3 (mp_eos.h `MPLOBBY_PROTO`),
  so builds without him never meet builds with him. His fight logic was
  already installed in every fight and his statics are in the decomp's
  sections the rollback snapshots take. **Not played online yet.**
- His BIOGRAPHY and ENDING pages, which the iOS game kept empty for slot
  23: `BioText[23] = 0x7000`, `EndingsText[23] = 0x7001`
  (gamecode_globals.c). text.c `GameText` hands those two ids to
  `port_game_text`, which reads the player's `res/text/noob_bio.<LANG>.txt`
  and `noob_ending.<LANG>.txt` (UTF-8; English when the language has none),
  converts them to capitals because the game's font has only capitals,
  and returns UTF-16 as the game's strings are. The texts are not in the
  repository. Seen in captures: the biography in Spanish and English.
- His ending is won like the others: the tower's first prize after an
  arcade run with him sets `EndingsGained[23]`. The array is 26 in the port;
  the save file holds 23, so his is kept in `save/noob_ending.txt`
  (port_noob.c `port_noob_ending_save` / `_load`, called from
  Write_SaveData / Load_SaveData and cleared by Reset_SaveData). The endings
  gallery walks 24 pages. Seen in a capture: his page in the gallery.
  Its text (Spanish and English) is the port's own, written for it rather
  than Trilogy's, in the player's `res/text/`; seen scrolling in a capture.
- The announcer says his name: on the select screen when his cell is
  picked (FrontEnd.c `drawCharacterSelection`, c == 23; the binary's
  `SFXHandle[4] + c` would play another sound) and on the VS screen
  (`vs_announce`). The voice is the player's `res/audio/Sknoob.wav`, MKP's
  Noob sound 6,1 (the one its mugenhook announcer uses), not in the repo;
  silent without it. Compiled; **not heard or linked yet** -- the game was
  open when the build linked.
- Later the same day: the name clip must be 8-bit mono (the game's loader
  refuses 16-bit; converted to 16 kHz) -- then heard in the log as played.
  His "wins": triple_sndtab's empty slot after Smokewins is "Noobwins"
  -- `res/audio/Noobwins.wav` is `Sknoob.wav` followed by the game's own
  `Skwins1.wav`, byte for byte, as Kanowins/Sonyawins/Jaxwins are built
  (checked). MKP 6,2, used first, says "shows mercy". Mary confirmed the
  voice is right.
  The FATALITY TRAINER's band shows his inputs (ft_row reads
  PortNoobFinishers); seen in a capture.
- The storm, after MUGEN 3150..3153: its 30,26 loop is now cut at T 180
  (3153's stopsnd) instead of playing on; the crackle (30,27) once every
  7 ticks, not two at once; the column's end (3119, 6 frames x 2) now plays
  to T 192 -- it was cut at T 182 after two ticks, the cloud still gone at
  182. Compiled, **not seen** (the game was open at link time).
- Still open: Mary sees Noob invisible for a moment at a round's end; not
  found yet (the scripted trainer resets at FINISH HIM, so no round end was
  captured). The Teleport Slam's rise leaves the top of the screen for a
  few ticks and he comes back from under the floor -- by MUGEN's design, a
  candidate for "invisible".

### 2026-12-11 -- Noob Saibot: the gesture faces the camera, hops held at the stage's end (port code, draft)

- **Gesture pose** (Players.c noob_arm_q): standing on straight legs set apart
  (it kept the guard's stance), the body turned -45/-70/-90 degrees to face
  the camera -- Mary picked the offline front render as "la pose ideal".
- **FATALITY 2 hops** 16 up with gravity 16/9: still 9 ticks up and 9 down,
  some 72 high (Mary: higher, as Trilogy's). At the stage's end they no
  longer swap places (Noob seemed to let go): they stop there and hop in
  place, the victim held.
  The engine also stops a fighter at the stage's edge on its own, and Noob
  went on hopping without Kano: now, in 3054 and 3055, Noob is placed from
  where the victim really is each tick (Noob follows him). Checked in a
  capture to the burst at the statue end: together on every frame.
- Mary reports Noob "disappears for a second": a capture of every tick from
  205 to 236 of FATALITY 2 shows him drawn on every one; the one jump is the
  camera cutting to the pair as he teleports (224 to 225). Not changed yet.
- All of Noob's sound files are present in the test build's res/audio and
  the storm's are logged as played (muted run, so not heard).

### 2026-12-11 -- Noob Saibot: Trilogy's numbering, one burst, the other arm raised (port code, draft)

- **Numbering swapped** to Mortal Kombat Trilogy's (Mary's move list):
  FATALITY 1 is B,B,F,F + HK, the storm; FATALITY 2 is D,D,U + RUN, the
  slams (logic/port_noob.c's install, GameCode.c's PortNoobFinishers).
  Below this entry, "FATALITY 1" means the slams and "FATALITY 2" the storm.
- **One burst** in the storm, as the binary's finishers make it (a single
  create_fx 0x18), not MUGEN's seven -- too many bones.
- **Pieces hidden in the air** are put down on the floor (RenderScene.c,
  kept nodes at y 2): some floated where they were last shown.
- **The gesture** (Players.c, noob_arm_q, frames 93/173/203/329/333) refitted
  offline: the other arm raised (bones 10-11-12), the near one hanging, the
  head pitched back 10..34 degrees about the shoulders' axis (neck and head
  half each -- aiming the head bone turned it, "cabeza mal volteada"), the
  raised hand open along the arm with its finger tips straight (the idle's
  fist, then the guard's claw, bent them). The storm keeps the hand up (329) to
  the end instead of pointing ahead (333, "that arm looks strange").
- Checked in trainer captures, muted.

### 2026-12-11 -- Noob Saibot: the remains stay on the floor, FATALITY 1 across the stage (port code, draft)

Mary's notes on the build: the bones vanished after the burst; Noob blinked
out for a second and his model bent at the start of FATALITY 1; he should
raise his arm to the sky (her reference image) and drive the victim across the
whole stage, as Trilogy's does.

- **Remains stay.** A port flag, not in the binary: `port_noob_fx_hold`
  (logic/port_noob.c) asks Blood.c's event 24 (GENERICBODYEXPLODE) to hold
  its effect; `port_event_hold` (lime/Events.c) passes it to every event the
  burst fires (BODYPARTS3, the BLOODSPLATs), which then stop on their next to
  last frame instead of being killed. In lime/RenderScene.c,
  `port_scene_keep_last` keeps a held piece at its last shown key when its
  node is hidden and stops it at y 2 -- BODYPARTS3's bones fall on through
  the floor to y -390 (logged), which is why they vanished. Ordinary effects
  are untouched (the flag is 0).
- **FATALITY 1 start.** No rise off screen: Noob stays on his feet, his arm
  raised (the storm's gesture, frames 338, 93, 203, 329) for 30 ticks, then
  is at once beside the victim. The Teleport Slam's jump animation no longer
  runs under it (it bent the model).
- **Across the stage.** Each hop moves 5 pixels a tick toward the victim's
  side; at the screen's edge (the camera stops at the stage's end) the two
  swap places and go back the other way.
- Checked in trainer captures, muted: F1's pose, the hops crossing the stage
  to the statue end and back, bones on the floor to the end; F2's bones on
  the floor to FATALITY. Sounds still not heard (muted runs).

### 2026-12-11 -- Noob Saibot: both fatalities polished after Mortal Kombat Trilogy (port code, draft)

Mary watched the fatalities and asked for Trilogy's look (the PS1 video
youtube.com/watch?v=uO7LxL-7zcI from 0:31; N64/arcade youtube.com/watch?v=gO2NxUpa2Jg)
where MUGEN's differs, every MUGEN number checked again (MKP: `mugen/` is the
MK Project itself, its common states in `data/MKP`). logic/port_noob.c only.

- **Screen shake length fixed:** the binary's shake (Blood.c, event 13) counts
  flips of 3 ticks, not ticks, so every Noob shake lasted three times MUGEN's
  (the slams ran into one long tremor). Counts are now ticks / 3, the Teleport
  Slam's too (`0x60005`). One left: line ~1542 `0x60010` (not a fatality).
- **FATALITY 1:** Noob is unseen a few ticks, not ~40 (1630 leaves for 1631
  over 240, as Trilogy's teleport); after the catch he keeps the victim in his
  hands and they hop on the floor ten times (`NOOB_FATAL_SLAMS`, up at 13,
  falling 1.5, ~21 ticks a hop, Trilogy's ~0.35 s), always in sight -- no
  drop from over the screen, no white flash, no shake; his x pinned
  (`noob_tele.fx`), as the fighters' push walked him back and let the victim
  go. Then the burst (bones thrown, left on the floor) and his crouch.
- **FATALITY 2:** the victim's shake down into the floor (3154's +4), from
  t 37; standing at 3150's Time > 320; bones and meat out of the cloud every
  5 ticks T 150..180 (the helpers' gametime%5), the end at T 181; MUGEN's
  white flashes left out (no flicker, Mary); shake lengths fixed.
- **Sounds (MKP's own, in the player's `res/audio`, not in the repo):** 3050's
  20,35 (`noob_teleport`), the catch's hitsound 5,141 (`noob_catch`, MKP
  common.snd -- a HitDef's sound is the common file's without `S`), each slam's
  f5,0 at 80 (`noob_slam_hit`) and 30,12 a tick later at 200, f5,15 per hop,
  f5,35 three times at the burst; the victim's grunt (1641's 3,0/3,2, the
  binary's `rsnd_react_voice`) at each hop, none at the catch; the storm's
  volumescales (20,34 and 30,15 at 200, 30,26 at 80, 30,27 from both helpers).
  `noob_sound_v` scales; `noob_preload` loads them all in the fatality's pause
  so none is first read from the disk mid-fatality.
- Seen in the trainer's captures (both, muted); sounds not heard -- with the
  volume at 0 the port's sounds do not play. Next, by Mary: the sounds.

### 2026-12-11 -- Noob Saibot: the fatalities' last MUGEN pieces (port code, draft)

- FATALITY 1: 3055's f5,15 on every bounce and 3057's f5,35 at the burst,
  from MKP's common.snd (`res/audio/noob_slam_up.wav`, `noob_remains.wav`,
  player's Test folder only).
- FATALITY 2: Noob's own gesture, action 3120 -- 1100-1, -3, -4 held 30,
  -3, -2, -1, then 1100-0 pointing ahead to 3150's 320. Five poses fitted
  offline from the guard (the near arm at 35, 50, 62, 78 and 4 degrees over
  the horizontal), written at load by Players.c `port_noob_arm_poses` into
  frames his list never names (93, 173, 203, 329, 333 -- the unnamed ones
  left besides 315..318, which carry a prop), drawn through
  `port_noob_tele_frame` by port_noob.c `noob_gesture_frame`. The
  Disabler's 338/339 no longer stand in.
- Seen in the trainer's captures, not played by hand. The raised hand is
  his idle's fist; MUGEN's sprite points with an open hand.

### 2026-12-11 -- Noob Saibot: both fatalities brought closer to MUGEN's code (port code, draft)

- FATALITY 1 (Finishers.st 3050..3057), where it used to borrow the
  ordinary Teleport Slam's numbers: the rise is 3050's -- still 4 ticks,
  then up at 13.125 gaining 0.6875 a tick, 60 ticks in all, an
  after-image every 2 ticks from 2 to 22; he comes back from 120 under the
  floor at 13.125 (3051); the catch goes up at 6, falls 3 a tick and moves
  1 forward a tick (3052). Each slam plays 30,12 (`res/audio/noob_slam.wav`,
  player's Test folder only) besides the hit sound; the burst flashes white
  again 8 ticks on and the victim screams (3057's 4,1); Noob crouches over
  the remains for 30 ticks, then stands (3056, action 11 = the duck as
  `t_joy_duck_entry` takes it).
- FATALITY 2 (3150..3155): Noob holds his hand out 30 ticks before the cloud
  (3120's 1100-4), 20,34 at the gesture's 26; the victim shakes from the
  cloud's t 36 (3154's time 21), screams at 45, and is gone at T 50
  (3155's anim 888), before the column strikes at T 60; the bones and meat
  (6907..6909 thrown out of the cloud T 150..180) are the binary's burst
  (`create_fx` 0x18) made at the cloud's height at T 150, 160 and 170; Noob
  stands again at 3150's 320.
- Seen in the trainer's captures (UMK3_FT="23,0,0,0" and "23,0,0,1"), not
  played by hand. Still not as MUGEN: 3055's f5,15 and 3057's f5,35 (common
  fight.snd sounds), and Noob's 1100 arm-up gesture (the Disabler's 338, 339
  stand in for it).

### 2026-12-11 -- Noob Saibot: FATALITY 2, the Storm Cloud (port code, draft)

- MUGEN Finishers.st 3100/3150..3155: B,B,F,F + HK at 100..320.
  `sm_noob_hkc` on `ochar_hk_close[23]` (the binary's slot was empty),
  `t_noob_fatal_storm` on `ochar_fatalities2[23]`. Noob holds the
  Disabler's 338/339; the victim (`t_r_noob_fin`) shakes as 3154 does, and
  bursts at T 150 (create_fx 0x18). Flashes, shakes and sounds on 3153's ticks.
- Particles.c `port_noob_fx_storm`: the cloud is the curse's sprites
  (10009-6..12 / 19..25, actions 3116/3117) coming down 200 -> 75 over his
  feet; the lightning column 3118/3119 is 20015-0..11, padded to 320-square
  `lN.png` in the player's `aditional textures/noob_disabler/`. Sounds
  30,26/27/28/15 as `res/audio/noob_storm_*.wav` (8-bit 16 kHz). Neither is in
  the repo.
- Noob has two fatalities (Mary): the stage fatality is the stage's own,
  already in the game. A third (MUGEN's clone kills) was tried and taken out.
- Moves list: `PortNoobFinishers` row FATALITY 2 (B,B,F,F,HK).

### 2026-12-10 -- Noob Saibot: FATALITY 1, the Teleport Slams (port code, draft)

- MUGEN Finishers.st 3000/3050..3057: D,D,U + RUN at 60..320. `sm_noob_rc`
  on `ochar_run_close[23]`, `t_noob_fatal_slams` on `ochar_fatalities1[23]`;
  it runs the Teleport Slam with a `fatal` flag: six slams on the floor, each
  one higher, with the binary's white flash (`MKEvent_Add(3, 6, 0, 0)`, as
  `t_white_flash`) and `pounded_blood`; then the victim bursts (the
  `t_r_ermac_fatal_slam` idiom) and `t_victory_animation`.
- **Port change in other.c:** `is_finish_him_allowed` refused 0x17, so Noob
  never got a FINISH HIM. 0x18 and 0x19 stay refused.
- FATALITY TRAINER: `port_noob_ft_table` feeds `map_table`; seen with
  `UMK3_FT=23,0,0,0` and `UMK3_FT_FIRE`. Moves list: `PortNoobFinishers`.
- Not done: fatalities 2 (storm cloud) and 3 (clone kills).

### 2026-12-10 -- Noob Saibot: his own kombos, after MUGEN (port code, draft)

- logic/port_noob.c `noob_kombos` builds his own kombo trees in place of
  Scorpion's. They follow the MUGEN char's Kombos.st, its dial-a-combo sets 1
  and 2 (states 2003 / 2009 and 2101 / 2107):
  - HP, HP, LP, HK
  - HP, HP, HK, HK, B+HK
  - HK, LK, LK, LK
- Each entry uses the binary's own values for the same strike: Scorpion's
  elbow, high kick, knee and roundhouse, and Ermac's uppercut animation
  (0xb01). Only the buttons and their order are Noob's. The LP's uppercut
  strikes as a plain kombo hit (stk_combo1), so the HK after it still reaches
  him; MUGEN's 2210 does not launch either.
- Seen in training against Kano, with buttons=6 for the test (the Test
  folder's 5-button setting ignores the hp/lp/hk/lk script keys). The game's
  counter showed 4 hits for the first kombo, 5 hits and 28% for the second,
  4 hits and 23% for the third. Mary has not played them yet.

### 2026-12-10 -- Noob Saibot: the Teleport Slam posed after Trilogy HD (port code, draft)

- Nine new poses on his own skeleton, written at load into frames his list
  never names (Players.c `port_noob_tele_poses`, tables `noob_tele_root` /
  `noob_tele_q`, guarded like the Disabler's: NOOBSAIBOTFRAMES, 976-byte
  frames, more than 346 of them). 341..346 are Trilogy HD's rise, sprites
  24-4500..4505, facing the camera: elbows out with hands up, arms straight
  out, arms down, hands at the chest, hands by the head, arms straight up on
  his toes. They were fitted from his SCVICTORY frame 281: back and head
  straightened, each arm aimed at the sprite's upper-arm and forearm angles,
  feet apart. 187, 267 and 268 are the catch, 57-4501..4503 in profile: the
  lunge, the crouch and the squat with the near arm straight out. They were
  fitted from the Disabler's lunge (339), with his idle's fists. 315..317
  were tried first, but they also drew a glowing prop, so they are not used.
- The timing is HD's: the rise steps 341..346 at 1, 2, 2, 2, 2 ticks and then
  holds. On the emergence it holds 346 for 3 ticks (54121), then shows 338,
  the guard (57-4500). The catch runs 187, 267, 268 at 2 ticks each and
  holds the last through the drop. The trail copies his pose of the moment,
  as HD's after_image does, where it used to show 281 alone.
- Fixed: the lag in the Test build. A debug trace I had left in the draw was
  printing every frame. With it gone the game runs at 16.8 ms a frame.
- Seen: the poses were checked against the HD sprites in offline renders, and
  the whole sequence was captured in training against Kano (rise, catch
  crouched, drop). The rise is dark and partly off screen in the captures, so
  in game it has only been checked roughly. Mary has not played it yet.

### 2026-12-10 -- Noob Saibot: his own Teleport Slam, after MUGEN (port code, draft)

- D, U no longer runs Scorpion's teleport (the binary has none of Noob's):
  logic/port_noob.c `t_do_noob_tele` is MUGEN's Sp.st 1630..1643 (var(57)
  there is the floor), 1:1 in pixels and ticks. Up at -16 a tick, faster by 1,
  until 240 above the floor; back from under the floor 60 behind the opponent
  (in front of him at a wall), up at 16 with 0.9375 gravity; at tick 3 the
  catch: both 30 up, -4 then +2 a tick, down through the floor to 80 under it,
  put 240 higher, falling +4 a tick; on the floor 160 of 1000 (27 of 166),
  `damage_to_me`, the screen shaken 6 for 16 ticks, the victim knocked off
  -3, -10 (Trilogy HD 12546) onto `t_land_on_my_back`. The victim is taken
  over (take3) by `t_r_noob_tele` and held in Noob's hands, the grab's reach
  (40) ahead and 15 lower (HD 12545).
- The look, after MUGEN's sprites (182-0..5, 1,0, 1,3; read from 1.sff) and
  Trilogy HD's (poderes.cns 12540..12546, animations 54120..54122): rising
  stretched up with both arms over his head -- his own SCVICTORY frames 279..
  281, set at draw time (GameCode.c, `port_noob_tele_frame`), as no animation
  of his plays them alone (0xd, the victory, is a script) -- with a trail of
  black copies every 3 ticks for 12, each gone after 12 (MUGEN's explod 1703,
  HD's after_image helper; here projectiles with his body, `t_noob_ghost_proc`,
  drawn on frame 281, `port_noob_ghosts`); coming up and holding on his grab
  (0x23); the victim on the ninja throw's victim pose, frozen (HD 201).
  Facing set from the parts' flip bits (face_opponent did not turn him here).
- Seen in screenshots, training mode (UMK3_KEYS D,U every 100 ticks): the
  rise and its trail, the catch with Kano in his hands, the drop, the bounce.
  Mary, before the look was reworked: "funciona bien".
- Not done: a blocked catch (MUGEN 1102, Noob bounced off) -- it always
  catches; the trail is solid black, not fading; no teleport sound of
  MUGEN's (20,35), the binary's ninja teleport sound plays.
- Fixed on the way: the trail first crashed (adjust_xy_a5 on a null slave:
  the projectile is made first, then placed, as tl_do_robo_net does).

### 2026-12-10 -- Noob Saibot: Shadow Throw, Teleport Slam, the kneel again (port code, draft)

- **Disabler kneel:** the hips levelled (the pelvis rolled 24 degrees; the
  front hip sat 10 units above the back one), so the legs take the HD's
  angles (front thigh level, back thigh -112, back shin -164) with the front
  foot and the back knee on the floor, though this model's thigh is longer
  than its shin. The arms keep their pose. A second collarbone relax (up to
  35 degrees an axis, stretch 26 -> 21) broke the back arm's shoulder in the
  game (Mary: "los brazos se bugean") and was taken out: the arms are again
  exactly those in main before (checked bone by bone against the spine).
- **Shadow Throw (F, F, HP)**, logic/port_noob.c: Noob pushes forward (338,
  339) and his shadow runs out -- a projectile (create_proj_proc,
  tl_projectile_flight) playing his run (0x46) at MUGEN's 10 px a tick,
  drawn with his body, black (GameCode.c, brightness 0; the flat PortKD
  silhouette was tried and drew it white). Its strike is asked by an index
  no row has (NOOB_CLONE_STK, other.c `get_char_stk` ->
  `port_noob_strike_index`): the ninja zap strike, reach 0x30, reaction 0x32
  (held), no damage.
  **Reworked after watching MK Trilogy HD's** (the user's Ikemen GO copy,
  training mode): the shadow grabs, rolls back and kicks the victim over its
  head; the victim flies high over Noob and lands behind him. That is Noob's
  own throw, the ninja's (t_noob_slam = body_slam_init under Scorpion's
  number, then t_njsl3), so on the hit `t_noob_clone_proc` walks t_njsl3's
  states itself with the same calls and rates: the grab (0x23, through
  borrow_char_ani -- t_grab_animation reads the part's character, and the
  shadow's part is not Noob's), park 3, the double step, `xfer_to_thrown`,
  park 8, getting up, then it runs on at 12 px and is deleted. Three things
  the binary's routines get wrong on a shadow, found by tracing:
  - do_ani_offset_xy places the victim from HIS proc's `him`, which is
    Noob: Kano was pinned beside Noob. `noob_double_step` makes it the
    shadow's part for each step.
  - t_flipped_pause waits on Noob's action: the victim is held by
    `t_noob_held` instead (90 ticks at most, then let go).
  - Noob's move ending (t_local_reaction_exit, called from +0x147, named
    with launcher/app/lib/crashmap.js) restarts the shadow's thread on
    t_self_terminate: the throw stopped half way with Kano held in the air.
    It was back_to_normal's delete_slave: create_proj_proc leaves the
    projectile as his slave (proc 0x64 / 0x68). `tl_do_noob_shadow` now
    lets go of it as soon as it is made, so Noob is free at 24 ticks while
    his shadow throws (checked: three throws in a row, Noob jumping and
    punching between them; grab, throw and landing sounds in the log).
  The victim then flies on `t_noob_thrown` (4.5 toward Noob, 10 up, 0.375
  gravity: Trilogy HD 11547's arc) and takes the binary's slam damage
  (t_slam_damage, Noob's ochar_slam_damage). The draw tells the shadow from
  the Disabler's cloud by `port_noob_shadow_out` (both are Noob projectiles
  and the grab plays 338..340, the cloud's frames). Traced end to end
  (grab, 7 double steps, thrown, landed) and seen in screenshots, training
  mode. The game was laggy while the trace printfs were in; they are out.
- **Teleport Slam (D, U):** still Scorpion's teleport; for Noob its strike
  (ninja row 0x17) has reaction 0x1f, `t_r_noob_slam` -- lifted 8 up at 0.75
  and dropped, shaken on landing -- and MUGEN's damage, 30. Seen in game.
- Moves list and training window: LANZAMIENTO SOMBRA / SHADOW THROW (F F HP),
  TELETRANSPORTE / TELEPORT SLAM.
- Sounds: res/audio/noob_shadow.wav from the MUGEN character's 20,36
  (8-bit 16 kHz), in the test folder only, like the Disabler's.
- Not done: the shadow's run off after the throw is not checked; a blocked
  Shadow Throw has no spark; Noob does not rise with the slammed victim;
  finishers.

### 2026-12-10 -- Noob Saibot: Disabler polish, idle, hands, shoulders (port code, draft)

All port code, not in the binary, built and seen in game (shots only, no
differential test applies):

- **Throw poses from the HD sprites.** 338..340 are fitted to the HD
  character's 100-4700/4701/4702 (Mortal Kombat Trilogy HD, used only as a
  visual reference, nothing copied in). The kneel is fitted from the lunge with
  a stiff spine, so the back no longer bulges like a shell. The tabard is given
  the idle's world rotation, so it hangs instead of swinging out with the hip.
  The guard keeps his own fists. The lunge and the kneel have open hands: the
  fingers come from his own frame 34, the wrists are bent back up to 70
  degrees, and the back forearm is turned so that palm faces out (it was palm
  down).
- **Rise.** The rise uses `t_backwards_ani2`. The throw is an ani2 animation,
  and `t_backwards_ani` was playing a kick. The animation's tail frames ICEBS1
  and OBLOPUNCH1, which Noob does not have, map to the kneel. The move is 56
  ticks long, as in MUGEN.
- **Damage.** MUGEN's 10/1000 becomes 2 of 166 unblocked and 0 blocked. It used
  to keep Ermac's damage.
- **Idle.** The nine idle frames as the game builds them are low-passed (mean
  plus first harmonic), and both feet are planted. This removes the tremor:
  the front ankle used to travel 3.9 units. The old seam blend is gone. Both
  collarbones are set to the median of his own frames, which stops the
  shoulder pads lifting a corner.
- **Curse rules.** These were seen working in the log: after a second cloud,
  Noob's strikes miss.

Later the same day, after the user's review against the HD sprites:

- **Profile.** All three throw poses are turned to profile, as the HD draws
  them. Every arm and leg segment follows the HD's angle. The spine is leaned
  to the HD's pelvis-to-neck angle.
- **The kneel.** The front foot is on the floor, the back knee is down and the
  back foot rests on its toes. The thighs, shins and hip height give way only
  as much as the model's proportions require.
- **Palms.** These follow the HD. The raised hand faces forward with the
  fingers up. The low hand faces down with the fingers forward; this is the
  "315" forearm turn the user picked from offline renders. Each hand's turn
  about its own length is carried by the forearm, not the wrist.
- **Skin.** The collarbones and the upper-arm twist were relaxed to cut the
  shoulder and back stretch from 34 to about 22 units. Torso vertices no longer
  carry the small arm weights under 0.3: 14 vertices, dropped when Noob's skin
  loads.
- **Move lists.** The training window's specials list now shows INHABILITADOR
  and TELETRANSPORTE. It reads the binary's table, which has no row for Noob,
  so before this it showed nothing. The ASCII names were garbled, and so was
  the finishers dash on the moves page that stood in for "no finishers"; all
  of them now go through asciiToUnicode.

A tooling note: offline renders of the skinned mesh
(scratchpad/tools/render_pose.py) made it possible to pick the hand pose with
the user before building.

### 2026-12-10 -- Noob Saibot: first specials, kombos and moves page (port code, draft)

Noob Saibot (character 0x17) has no special moves in the binary: every
per-button input table has 0 at index 23, DoASpecial stops at 0x16, and his
frame list is Scorpion's clips (docs/research/NOOB-ARCADE-POSES.md). The
user chose to build him from the binary's own routines, with the arcade and
a MUGEN Noob (used with its author's permission) as references for behaviour
and poses only. Port code, marked "not in the binary":

- `logic/port_noob.c` (installed from `fight_runtime_init`): D,F,LP throws
  Ermac's projectile (`t_do_ermac_zap`, through a `secret_move_search` entry
  on `ochar_lp_close[23]`); D,U is Scorpion's teleport (`stick_look_lr2` with
  `scom_lao_teleport`, `t_do_scorp_tele`); his kombo trees are Scorpion's
  (`ct_scorp_elbow2`, `ct_scorp_knee2`) in place of the Kano trees the table
  held.
- `Players.c` `port_noob_frames`: frames his routines ask for and his list
  lacks (Ermac's SKPRO wind-up, Sub-Zero's SZICEPRO push) get his SCSPEAR
  frames, written into his frame list -- what the draw reads -- and the
  remap. Without it he was invisible for the whole throw.
  `UMK3_LOG_NOOB=1` prints each substitution and any frame still missing
  (GameCode.c).
- `GameCode.c` moves page: FIREBALL (D,F,LP) and TELEPORT (D,U) listed for
  him.

Checked in a scripted fight (`--fight 23 0 0`, Test folder): the fireball is
thrown with him visible and damages Kano, the teleport goes off, no frame is
reported missing. **Not checked:** the kombo (HP,HP,LP,HK) landing, the moves
page on screen. A first version that rebuilt the throw from the spear's
routine crashed (null `slave` in `adjust_xy_a5`) and was dropped.

Idle: his SCSTANCE (Scorpion's, fist raised) takes Reptile's RPSTANCE
rotations when his animation loads (`port_noob_stance`, Players.c) -- the
arcade ninja's low guard, as the MUGEN reference shows it. Same 48-bone
hierarchy; read from the player's own REPTILE_STANDARD.skinanim, in memory
only. Seen in game: hands low in front, the raised fist gone.
Then the arms fitted to the arcade sprites: joint points marked on the nine
MUGEN idle frames (the back arm corrected by the user: its forearm crosses
the body), each arm fitted from its own shoulder in the game's view with the
depth of Reptile's guard kept, the result a table in Players.c
(`noob_idle_q`). Fitting the whole body first, or at the sprite's 3/4 angle,
deformed him (twisted torso, arms behind) and was dropped. Seen in game: the
back forearm across the chest, the front fist down by the hip.
The MK4 Noob model the user supplied (OBJ, kept outside the repo) was tried
next, fitted to Noob's skeleton in 3D: in game his crossing arm went through
the torso (12 units deep, against Reptile's 1.5), so at the user's word the
sprite-fitted arms came back. Kept from that try: his own finger rotations
survive the copy from Reptile, so both fists are closed (seen in game).
Then, at the user's word, the fingers come from Kano's guard (KNSTANCE, his
own KANO_STANDARD.skinanim at load; Kano's skeleton is Noob's plus three
bones at the end of the walk, so the finger slots match), and the arm that
crosses the chest was turned by one shared rotation (under 0.35 rad) until
none of its vertices sat inside the torso's hull -- it had gone 3.3 units in.
Seen in game: both fists shut, the forearm in front of the chest -- but the
hands looked deformed. Close renders showed every finger set (his, Kano's)
makes a fist on its own; what bent them was Reptile's wrist rotation. Now
his whole hands are kept from his own SCSTANCE (wrist bones 12 and 26 and
the fingers), Kano's fingers dropped. Seen in game: straight wrists,
compact closed fists.
Then the whole body toward an HD render of the same pose the user supplied
(kept outside the repo): joints marked on it, Noob's spine, neck, arms and
legs turned so each bone points the same way in the game's view (directions,
not positions -- the HD model's legs are longer), feet kept on the floor,
root lowered 3.8 into the wider crouch; one correction on all nine frames.
Fit error 0-2 degrees on arms and legs. Seen in game beside the reference:
the wide bent-knee stance, crossing forearm, front fist low and forward.
The user then saw the front foot off the floor: the breathing in the nine
frames lifted that ankle up to 4.6 and tipped the toe 3.6 above the heel.
Per frame, the front hip and knee now bring the ankle back to its height and
the foot keeps its old world rotation. Seen in game: sole flat on the floor.

Not done: the Disabler's effect (blocking specials ~210 ticks), the
Teleport Slam proper, the Shadow Toss, fatalities, his voices, and a
two-handed push pose made by hand (no such frame of his exists).

### 2026-12-10 -- 0.7.10 beta: the patrons shown, THANKS in the credits, running checked

- Patrons missing in Mary's launcher: the server's `/v1/patreon` answered
  200 {ok:false, tiers:[]} without a token; account.js read the 200 as a live
  list, which hid SPONSORS.md. Server: 503 (services repo, branch
  claude/net-logs, deployed version 18a7b3d4). Launcher: fromServer() refuses
  a list with no names.
- PatronsCorner.svelte: height auto, max-height ends at backdrop y 150 (the
  menu starts at 197, its orb above it); checked in the harness at 1000x620,
  1280x720, 1600x900.
- FrontEnd.c: ABOUTABOUT_PAGES 8, page 7 `PortAboutThanks` (port).
- Running: run_setup (0x30fbc) -> group_sound kind 7 -> group_table[7] =
  0x1797dc, the "run" names (Pbrun Vprun Dfrun Eblrun Jhrun - Lkrun Amrun),
  read from the binary. Test: `UMK3_KEYS` right+r every 150 ticks, 21
  presses: 9 runs, 9 Vprun (Scorpion's voice group), Foot4 steps. Works.
  lime_menu.c: `UMK3_LOG_SOUND` logs each play.

### 2026-12-10 -- 0.7.9 beta: every crash report sent, with function names

- **Crash reports with names:** `launcher/app/lib/crashmap.js`. zig 0.13
  writes no map for Windows (`-Wl,--Map` is refused) and the exe has no
  symbols; but lld lays the objects' `.text` out in link.rsp's order, each on
  its alignment, from RVA 0x1000 (checked: the first 12 objects match the exe
  byte for byte except relocations; `main` comes out at its `.pdata` start,
  0x3080). The objects' COFF symbols then name an exe offset
  "object:function+0x..". Only when the exe is older than the report.
- **Every crash is sent** (Mary: crashes with the log option): lib/netlogs.js
  `crash()`, kind crash, summary {reason, where, state, named, online}, the
  session log's last 80 lines after the report. `test/netlogs.test.js`.
- **The two open crashes:** 2026-12-06 14:00 and 14:02 (a 0.7.8 build of that
  afternoon, in the menu right after DLSS 5's model was made, `main+0x394c`
  in the current layout's terms only by function start): not seen again in
  the 0.7.8 release's sessions with DLSS 5 (2026-12-06 22:06, 2026-12-09):
  taken as gone. 2026-12-05 07:57 (0.7.6, at exit with DLSS 5 loaded, the
  task word garbage): that build is gone; its offsets do not chain in the
  current layout. Not fixed; the next one arrives named.
- Patrons stay by hand (Mary, 2026-12-10: no Patreon token, only the users
  she registers): SPONSORS.md.

### 2026-12-10 -- Patrons on the start screen, MY PROFILE's fighter, online logs to the server

- **Launcher, main menu:** `ui/src/lib/components/PatronsCorner.svelte`, in
  App.svelte beside Logo / MainMenu / Desc. Backdrop box x 24..424, y 50..200
  (above the menu at y 197), kept under the title bar and inside the window.
  Data: `window.umk3.patrons.list()` (lib/patrons.js), every 2 min. The list
  rolls (two copies, translateY) only when it does not fit, paused under the
  pointer. i18n `patCorner`, `patFirst`. The UI harness answers `patrons.*`;
  `UMK3_HARNESS_PATRONS=1` gives a made-up full list. Checked: harness
  screenshots at 1600x900 and 800x450, and the real launcher in the test
  folder (`UMK3_LAUNCHER_SHOT`), empty state.
- **MY PROFILE's fighter (Kano instead of Scorpion):** FrontEnd.c
  PortOnlineView passes code "*" to OnBand -> OnArt; runtime/online_ui.c
  reads "*" as `PortOnlineDraftLook`, filled only by the editor
  (PortOnlineMe). Zeros -> icon 0 -> Kano. OnArt and the icon picture now
  turn "*" into "" (the saved profile) unless `PortDraftOn`. Built into the
  test folder; a `UMK3_ONLINE_TAB=1,0 --screen 51` shot shows Scorpion.
- **Online logs:** launcher `lib/netlogs.js` (digest, scrub, sendSince),
  called from main.js stepAside when the game exits; `account.netlog` ->
  `POST /v1/logs`; umk3.ini `net_logs=0` / PLAY's box turns it off; sent
  files remembered in logs/netlogs_sent.txt. Kinds: match, desync (a DESYNC
  or a failed sync test), crash. `test/netlogs.test.js`. Server (private
  repo, MaryNCRT/MaryNCRT-Universal-Game-Services PR 3): src/netlogs.js,
  table `net_logs`, purged on every insert and by a weekly cron
  (`0 4 * * 1`), admin `/v1/admin/netlogs` and `/v1/admin/netlog`; the worker
  and admin tests pass. **Not deployed:** the deploy was not allowed from the
  session; Mary runs `npm run deploy` in umk3-accounts.
- **Patrons empty everywhere:** the live server answers `not_found` to
  `/v1/patreon` (last deployed 2026-12-06 14:10, before the Patreon commit)
  and has no `PATREON_TOKEN` secret; SPONSORS.md has no names. Fix: the
  deploy above plus `npx wrangler secret put PATREON_TOKEN` (Mary). The
  member list is not public on Patreon (and patreon.com cannot be opened in
  the agent's built-in browser): Mary gave the names, CryoSting520 (Supporter)
  and Javlonbeck Rustamoff (Fighter; listed as Supporter until 2026-12-24), put in SPONSORS.md of MaryNCRT/.github
  (commit 92d4e27) and in the README.
- **The logs we have:** the test folder's online sessions (latest
  2026-11-19, 0.5.3) show 0 desyncs; December sessions only repeat EOS's
  "Lobby not found" on leaving ONLINE (harmless so far, not changed). Two
  offline crashes on 2026-12-05/06 (SONYA vs STRYKER, stage 13, exe offsets
  0x13a370 and 0x69cc) were not traced: that build has no symbols.

### 2026-12-06 -- 0.7.8 beta: Patreon live, patrons and posts in the launcher and the game

Mary: the Patreon has members now; the list should update by itself, and
the posts should show with their picture and a preview, "un mini navegador".

- **Server** (Mary's private repo, not this one): `GET /v1/patreon`
  (src/patreon.js, no login) reads Patreon's API v2 with the creator's token
  (secrets `PATREON_TOKEN`, and `PATREON_CLIENT_ID` / `_SECRET` /
  `_REFRESH_TOKEN` so it renews the token itself, the renewed pair sealed in
  D1 `patreon_auth`). Tiers from `/campaigns?include=tiers` (paid, published),
  members from `/campaigns/{id}/members` (all pages; active patrons, under
  their highest paid tier, the name they show on Patreon; `PATREON_HIDE`
  leaves names out), posts from `/campaigns/{id}/posts` (public, newest five:
  title, link, date, the first picture of the text or the embed's thumbnail,
  the start of the text as plain text). The answer is kept 3 minutes in D1
  `patreon_cache`; when Patreon fails the last answer is given and Patreon
  is asked again a minute later. Tests: `node test/patreon.test.mjs` (a
  stand-in for Patreon: pagination, tiers, hiding, posts, the cache, a 401
  renewed with the refresh token, kept sealed), added to deploy.cmd.
  Committed there, **not deployed**, no token set yet.
- **Launcher.** lib/patrons.js asks the server first (account.js `patreon`)
  and falls back to SPONSORS.md; the list is kept 2 minutes. PLAY reads it
  again every 2 minutes; the posts are cards (picture, date, title, two
  lines of text). Pictures come through main.js `patrons:image` (https,
  image types, 4 MB, as data: addresses: the page's CSP allows no other
  site). A click opens `openPost`: a BrowserWindow of its own, no preload,
  sandboxed, session `persist:patreon`, kept on patreon.com (will-navigate,
  will-redirect and window.open elsewhere go to the system's browser).
  patrons.txt gains `post|date|title|link` lines.
- **Game.** gamecode_stubs.c reads the post lines (`port_patreon_post`);
  FrontEnd.c `PortAboutPort` draws the patrons on the left and LATEST POSTS on
  the right when there are posts, each tier on its line and its names
  broken into lines under it (`PortAboutWrap`, the old single line ran off
  the screen); a click on a post calls game_main.c `port_open_patreon_post`,
  which only opens `https://www.patreon.com/posts/<letters, digits, - _>`.
- **Checked:** server tests pass (patreon, worker, admin). Test built; the
  PC PORT page captured with a test patrons.txt (4 tiers, 18 names, 3
  posts). The launcher's PLAY captured against a local stand-in server: the
  tiers and the three cards with their pictures. **Not checked:** the small
  browser window by a click (no click in the capture aid), and the real
  Patreon API (no token yet).

### 2026-12-05 -- 0.7.7 beta: neural rendering back, PROFILE pages, the online count

- **DLSS 5.** Mary: NEURAL RENDERING no longer showed. With `dlss5_layers=0`
  she saw it again, so the interface layer (0.7.0's "the interface kept
  out") is off by default under a new key, `dlss5_hud_layer`, read by
  game_main.c into `neural_layers` (neural_mod.c, default 0); the old key is
  ignored because every umk3.ini had it at 1. Tried and dropped: NVIDIA's UI
  correction off (patch_aio.py #1-#3, now opt-in `Umk3NvUiCorrection`): no
  change; the mask inverted (scene at alpha 1): the window came out about
  twice as bright, HUD included, and NR still did not show. Not known: why
  the layer hides NR. Patch #7's hold is now timed with GetTickCount64
  (2.5 s at the start, 1 s after a cut, 0.5 s fade). Checked in Test: the
  log says "dlss5_hud_layer=0", ReShade.ini Umk3UiProtect=0, NVIDIA's log
  NR=Success on every frame.
- **PROFILE.** `PortOnlineView` (FrontEnd.c) draws a player's page: the
  banner, the message, the record's plaques, the players online. MY PROFILE
  opens on it (`PortMeEdit` 0); EDIT PROFILE opens `PortOnlineMe`, whose
  VIEW PROFILE goes back and drops what was not saved. `PortOnlinePeer`
  shows ONLINE / OFFLINE and a one-line record, and VIEW opens
  `PortOnlineView` for that player (`PortViewCode`, cleared by any tab).
  Friends' cards say ONLINE. Data: gamecode_stubs.c reads friends.txt's
  `online|N` and `stats|CODE|9 numbers|message` lines before the friend
  lines (a stats line would otherwise have parsed as a friend: its second
  field is 14 characters), and asks `player CODE` through
  online_invite.txt, answered in online_player.txt.
- **Launcher.** main.js `pushStats` reads profiles_record.ini (counts=,
  koth=, msg=) and PUTs /v1/stats when it changed; `writeGameFriends` adds
  the stats and online lines; `gamePlayer` answers the game's `player`.
- **Server** (Mary's private repo, not this one): PUT /v1/stats, GET
  /v1/player, accounts.seen set by GET /v1/friends, `online` counted over
  the last minute, the stats table removed with the account. Its tests
  pass (`node test/worker.test.mjs`); committed and pushed there, **not
  deployed** -- Mary runs deploy.cmd.
- **ONLINE screen seams** (Mary's pictures): the torches' glow was one
  rectangle from y 200 to 300 (`PortOnlineScenery`): now thin strips fading
  up and down; the banner's reading shade started at full strength at
  tx - 10 (`PortOnlineMe`, `PortOnlineView`): now faded in over 50 units.
- **Checked:** Test built; screenshots with a test friends.txt and
  online_player.txt: MY PROFILE (7 online, the record), FRIENDS (ONLINE,
  the record line, VIEW), a friend's profile. Not checked: two real
  accounts against the deployed server.
- **Mary's three reports before release.** (1) ABOUT > PC PORT showed no
  patrons: lib/patrons.js wrote only tiers with names, and SPONSORS.md has
  none yet; it now writes every tier ("$" becomes "USD": the game's font
  has no "$"), and port_patrons accepts empty names (shown as NO NAMES
  YET). (2) The repository row is the whole address. (3) The settings menu
  let the frozen screen show through its panel, and the banner in its left
  column came out in two pieces: debug_menu.c draws an opaque rounded base
  under the panel texture and dims the frozen frame; FrontEnd.c's
  `PortSkinOn` (set by PortSkinBegin/End) keeps OnBand from drawing the
  stage picture there, whose limeSet2DDrawing put the game's projection
  back. Checked in Test with screenshots of both screens.


### 2026-12-04 -- The repository made fully open source; the docs brought up to date

No game code, build script or release script changed.

- **Undone, at Mary's order:** this work first took `tools/eos/` (the Epic
  Online Services SDK), the four `umk3-pipelines-*` files at the root,
  `launcher/LEEME.txt` and `docs/research/ONLINE-MENU-AUDIT.md` out of the
  tree and changed the release scripts. That was not asked for: the SDK is in
  the repository at Mary's request (see 0.1.10b below) and online needs it.
  All of them are back byte for byte as on main, with `.gitignore`,
  `make_release.py`, `make_release_linux.py` and FrontEnd.c. **Do not remove
  files from the tree without asking Mary first.**
- **New:** `THIRD-PARTY-NOTICES.md` (every third-party component and its
  licence, the EOS SDK included), `docs/HOW-IT-WAS-MADE.md` (the whole path
  from the binary to 0.7.6), `docs/ONLINE.md` (how online play works),
  `launcher/README.txt` (an English player readme; the packagers still ship
  `LEEME.txt`).
- **Replaced:** `docs/GOALS.md` (was 0.1.9's) is the roadmap, with the
  planned features and Android, macOS and Nintendo Switch;
  `launcher/app/README.md` described the old Win32 launcher.
- **Corrected:** ARCHITECTURE.md (what replaced the iOS layer, the port's
  layout, broken links), PROGRESS's current state (was 0.7.1's), HANDOFF's
  open work, the status lines of the AO and contact-shadow studies.

### 2026-12-04 -- Patreon: MaryNCRT Projects linked to GitHub

No game code touched. The Patreon page (https://www.patreon.com/cw/MaryNCRTProjects)
covers all of Mary's PC ports, not only UMK3.

- `.github/FUNDING.yml` (`patreon: MaryNCRTProjects`) gives the repo its
  Sponsor button. The same file sits in the account-wide `MaryNCRT/.github`
  repo, which also holds the central `SPONSORS.md`.
- README.md: a "Support on Patreon" link in the header and a "Support MaryNCRT
  Projects" section before Legal & credits. README.es.md was left as it was
  (public support text is English only).
- `docs/funding/PATREON.md`: the page text (About, the free membership, the
  four tiers, the planned UMK3 features, the welcome message, the first post).
  The Patreon page itself is edited by hand; whether it matches this file is
  only known by looking at the page.
- Planned UMK3 features, from Mary: fully restored Noob Saibot, Rain, Shao Kahn
  and Motaro plus Raiden (his model is in the game), more game modes, MK
  Trilogy characters with their own models, new stages, and ports to Android,
  macOS and Nintendo Switch. Patrons vote on the
  order. The polls and the patron credits are not live yet.

### 2026-12-04 -- 0.7.6: the ONLINE screen redesigned; KING OF THE HILL; the online hiatus

Port code only, nothing from the binary (the ONLINE screen is the port's).

- **The shell** (FrontEnd.c): `PortOnlineHeader` (stone plate, EN LINEA in
  gold, `OnMedal` each side), `PortOnlineScenery` (moon, banners, torches:
  procedural textures `TX_MOON`, `TX_CLOTH`, `TX_FLAME`), `OnTabPlate` for the
  sections and the profile's sub-sections, `OnHeading` with its medallion
  on every page, `PortOnlineFooter`: the hints with the layout's glyphs --
  BACK registers the nav's back target (kind 1), so PortNavDraw draws the
  layout's own key in it and Esc / the pad's B press it; the game's BACK
  button is no longer drawn here. `PortNavGlyphOk` gives the ACCEPT glyph.
- **The dragon**: `OnDragonMake` decodes res/Textures/FELOGO.pvr with
  `lime_pvr_load`, cuts the medallion (centre 344,473 of 1024, radius 93)
  round, and makes two 128 textures: the dragon in gold on dark bronze (the
  chrome found by luminance and low saturation) and its shape alone (the
  watermarks). Its rows run top down (a first try flipped them: wrong).
- **Icons** (`TX_ICONS`, drawn from segments): search, copy, swords, trash,
  pencil, add-user, clear, mouse. `OnButtonIcon`, `OnIconButton`.
- **Search** (`OnSearchBox`, `TB_FIND`): upper case, the pad's on-screen
  keys type plainly (`PortOskKind`); `OnFinds` matches ignoring case and
  dashes. FRIENDS and the requests filter by name or ID; LOBBIES by the
  lobby's name, the host or the key.
- **FRIENDS / requests**: `PortOnlinePeople` (search, cards, scroll) and
  `PortOnlinePeer` (the profile at the right: banner, ID with COPY, the
  actions; REMOVE and CANCEL ask twice).
- **MY PROFILE**: the banner across with PREVIEW; IDENTITY and APPEARANCE;
  the banner's stage -- `prof_rec()->bg` (profiles.c `<stem>_record.ini`,
  `bg=`), the draft's `PortDraftBg`, sent as the 7th field of the member's
  look (gamecode_stubs.c's parser reads six and ignores it), drawn by
  `OnBand` under the gradient with debug_menu.c `stage_room_thumb_cover`
  (the picture cut to the box's shape; this GL backend gives no texture
  size, so the stage pictures' 3:2 is assumed).
- **MY RECORD**: `OnPlaque`s, the won/lost bar, the most used fighter of
  `recent[]`, the message in its own window.
- **LOBBIES**: `PortLobbyBrowser` rewritten -- the kinds (normal / hills;
  QUICK MATCH's and PARTY's lobbies are never listed), filters, MODE and
  ORDER resolved on the search's results (no extra queries), the cards with
  the host's fighter (mp_eos.c lobby attribute `hl`, the host's look),
  the chosen lobby's facts, `PortLobbyCreateWin` (FIGHT or KING OF THE
  HILL -- the hill made by `PortKothCreate` --, the key typed / NEW / copied).
- A fix: "LA PELEA QUEDÓ EN EMPATE" was stored double-encoded in the source.

Checked: built, and every section captured at 1920 x 1080 with the test
aids `UMK3_ONLINE_TAB` / `UMK3_ONLINE_WIN` (DLSS off, muted, umk3.ini
restored), the banner's stage with a record set to a stage and put back.
Not checked: input on every new control by hand, between two machines.
Not done (the hiatus): KING OF THE HILL on one PC; a friend's state, their
statistics and their banner's stage need the account's server.


### 2026-12-04 -- TAG TEAM and SIMUL online; series, TAG time-out fixes

- online_rules: `mode` (1 VS 1, TAG TEAM, SIMUL); the lobby rules window's
  MODE. FrontEnd.c: the partner pick on the online select screen,
  `PortNetPartner`, packet 27, `PortOnlineTeams`, the online VERSUS
  screen's partners. GameCode.c: TAG TEAM's fight gates open to GameMode 1;
  the online CPU difficulty fixed. rollback.c: spectators' partners.
  port_tag.c: umk3.ini's TAG settings their defaults online;
  `tag_timeout_bars` (other.c t_results_of_round keeps the time-out).
- Series: rules_series_won once a fight (rules_fight_begin clears it); the
  fade test missed fights whose end the other game's quit came before.
- Test aids: `UMK3_PARTY_TEST` readies both, the leader calls each fight;
  rollback.c logs FINISH HIM; `UMK3_RB_MASH` presses TAG's CHANGE and
  ASSIST now and then.
- Checked, two copies on one PC: TAG TEAM 5 fights, SIMUL 4, 0 desyncs; a
  series of 3 with ROUNDS 1, FINISH HIM on both, the rematch by itself.
  Mary saw the old TAG time-out freeze and garbled textures (fixed, not
  yet seen again by her). Not between two machines.

### 2026-12-04 -- the second fight's desyncs: checked closed

- The known problem of 2026-11-13 (a room's second fight counting 23
  desyncs) matches `FrameCompensation`, reset at each online fight's start
  since 2026-11-19; that fix had been checked with time-outs only.
- Test aids: rollback.c `UMK3_RB_MASH=<seed>` (this side's input played by
  itself, a new stick and button every 6 frames); FrontEnd.c, with
  `UMK3_LOBBY_TEST`, the online select screen (FE_Task_Multiplayer_Character_Select)
  picks a fighter after 3 s -- another each time -- and presses PLAY after
  5 s (FE_Task_Character_Select's aid never ran there: the 2026-11-19 note).
- Checked with copies on one PC: two in 1 VS 1, 7 fights in a row, 0
  desyncs; three in ROTATION, B and C taking turns against the host (the
  first case), 11 fights, 0 desyncs on all three. Not between two machines.

### 2026-12-04 -- PARTY (ONLINE stage 6)

- FrontEnd.c `PortParty*`: CREATE PARTY (a private lobby, 8 players, the
  leader's room), the PARTY page (invites received, rules, the friends with
  INVITE, invites queued until the party exists), `UMK3_PARTY_TEST`.
- Checked with two copies on one PC: made, invited, joined, the room as
  meant. Not checked: a fight called in a party, a party of three or more,
  two machines. Details: [research/ONLINE-PHASE-PLAN.md](research/ONLINE-PHASE-PLAN.md).

### 2026-12-04 -- QUICK MATCH (ONLINE stage 5)

- mp_eos.c: lobby attribute `qm` (the netcode version, `rb_version()` in
  rollback.c), `mplobby_set_quick`, `mplobby_search_quick`; a promoted
  owner writes the tag back. FrontEnd.c: `PortQuick*` (search, join or
  create, the waiting game's switch to an older lobby, READY off after a
  quick fight, the opponent gone), QUICK MATCH's page, `UMK3_QUICK_TEST`.
  CREATE LOBBY now sets the default room first (a quick lobby's options
  stayed in `L_w_room`).
- Checked with two copies on one PC: matched, the fight called by itself,
  connected; the opponent closed -> back to QUICK MATCH. Not checked: a
  fight played to its end and the rematch, two machines. Details:
  [research/ONLINE-PHASE-PLAN.md](research/ONLINE-PHASE-PLAN.md).

### 2026-12-04 -- 0.7.3 beta

- Issue #282 (Steam Deck): the link error was 0.7.2's fix; checked by
  linking the whole Linux game as a shared object from Windows (zig): no
  OpenGL function unresolved, only libc, libm and SDL2.
- Issue #252: with KOMBO SLIDE off `t_ccp3` skipped `t_separate_us`
  everywhere; now only on the ground (away_x_vel's air test). Not checked
  in a fight.
- The launcher's REPLAYS reads setup word 17: 1 VS 1 / TAG TEAM / SIMUL
  pages, team names; the UI harness lists the real replays.
- TAG TEAM / SIMUL: PortTagFought (Players.c PortTagLoad) clears the teams
  when the select screen comes back after a fight.
- `human_smoke_cell=0` (settings, launcher): Human Smoke the secret again.
- MOD HUB: HD CHARACTERS 1.2, Sindel's SINDEL_DIFFUSE5 made from her purple
  sheet (hue 270 -> 55, sat x0.80, value x0.92, highlights over 0.62
  compressed) instead of the cyan one, whose mottled shading left
  skin-toned patches on the suit's front (Mary). The game's own colour 5
  (palettes.ini, no pack) is unchanged.

### 2026-12-03 (evening) -- 0.7.2 beta: TAG TEAM and SIMUL, experimental

- SIMUL phase 2 and Mary's first fights: hits on either enemy
  (`simul_strike`, around `strike_check_regs`), the fighter hit turns to his
  attacker, targets kept 30 frames, a fighter at 0 falls and stays down
  (Pp 0x10 bit 6) while his partner fights on -- `bar_reducer` refuses every
  hit while a bar is 0, so a downed point's side holds the partner's health
  -- smooth animations for the partners, bars in the main colours.
- TAG TEAM from Mary's replays (two Sindels, one hanging in the air): every
  clone gets gravity by pid, no tag or assist with a clone still on, an
  assist still on after 150 frames leaves with the backflip, a clone after
  300 is hidden. The moves list has four pages and the switch and assist
  drawn with the list's icons (`PortTagGlyph`).
- Replays: setup word 17 bits 2/3 and 16../22.. carry the mode and the
  partners; EXTRAS > REPLAYS has 1 VS 1 / TAG TEAM / SIMUL pages.
- A crash at FINISH HIM (`LIME_PlayFBXAtPos` with a scene never loaded)
  and the Linux link (`glCopyTexSubImage2D` in rgl_front.c's list).
- DLSS 5's start counts as a cut in `tools/neural/patch_aio.py` (120 frames
  of the game's picture, then the fade).
- Checked in scripted fights and by replaying Mary's two replays with the
  mode passed in; Mary has not played this build's SIMUL. Lag in her log is
  the card's ("presenting"), with DLSS 5 + 8x AA + RTX shadows.

### 2026-12-03 -- TAG TEAM; Human Smoke and Noob Saibot on the grid

- **TAG TEAM**, a new mode, is under 2 PLAYER. The design follows the arcade
  mod UMK3 TAG, played in MAME from Mary's own ROM; none of its code is used
  (TMS34010 patches of the arcade program). It is built on the binary's
  endurance routines:
  - `t_spawn_wingman`, `t_is_endurance_possible` and
    `t_spawn_endurance_guy`;
  - event 3/0xa;
  - `mk3_clone` / `NewThread`, which make the assist and the fighter going
    out;
  - `DoASpecial`, the assist's special;
  - `t_do_flip`, the entry and exit flips.

  The state is in a logic state file (`port_tag.c`), so the rollback and
  save states keep it. Full description:
  [research/TAG-TEAM.md](research/TAG-TEAM.md).
- **Found on the way:** the engine gives gravity
  (`gravity_n_bounds` on Plyr 0 and 1) and an x velocity (G's fighter
  blocks) only to its two fighters, so a clone's jump rose forever.
  `tag_clone_gravity` and `tag_clone_vx` give them to TAG TEAM's clones.
- **Two renderer fixes, for TAG TEAM only.** An extra object (slot > 1) in
  the binary:
  - builds its pose from the owner's model before it takes a preloaded
    character's. Another fighter's clone was therefore never drawn.
  - hangs its attachments on the owner's scene. Kung Lao's hat drew as
    Sub-Zero's ice.
- **The select grid:**
  - Human Smoke has his own cell under Kitana.
  - Noob Saibot moves under Scorpion. The binary loads his select slot with
    character 0's model and no idle list, so it never showed; it now loads
    his own model and Human Smoke's idle list, which is the same as his.
  - Human Smoke's portrait comes from an HD pack, the ESSENTIALS mod 1.1, or
    `aditional textures/smoke.png`. The ESSENTIALS mod 1.1 is published on
    the Mod Hub; the picture is not in this repository.
- **Checked in scripted fights (`UMK3_TAG`, `UMK3_TAG_SELECT`):**
  - tags both ways, and a knock-out's partner coming in;
  - the round ending only when both are down, and the clock going on;
  - assists by eight partners, each with his own projectile art;
  - the Kombo Breaker, and the Team Fatal Blow;
  - the CPU's assists;
  - the select screen and the VS screen, and the HUD with HD portraits.
- **Not checked:**
  - the CPU's tag (its bar never fell under 35%);
  - online tag;
  - Mary's play.

### 2026-11-26 (6) -- stage review with RTX; bloom outline; light at a fight's start

- **Stage review** (all 16 levels shot in Mary's Test, RTX on): fine overall. The Temple's torches and window made balls of orange glow, the lava a haze: the aura is lower (RT_AURA 0.014) and soft-capped. The Graveyard's ghostly fighter is the game's own fog. The lava stage looks the same with RTX off.
- **Bloom outline round the fighters** (Mary, the lava stage): 16 bare taps at a hard 0.6 threshold drew a stepped edge round a dark fighter on a bright stage. Now 32 taps in a Vogel disc, Gaussian weights, a soft knee, turned per pixel -- in ff.hlsl, ff.frag and rgl_post.c's OpenGL shader alike.
- **Light changing as a fight starts** (Mary): (1) the sky's tint and the stage's brightness (ENHANCED LIGHTING) followed what the camera saw, frame by frame, so the intro's camera cut to the fight's drifted them for a second; now a mean over a stage's first 60 frames, then kept. (2) The rest is DLSS 5 restarting its history at the cut (ghosted fighters and the light easing for ~2 s, seen in Mary's capture): our AIO build's patch #7 shows the original picture for 60 frames after a cut and fades the neural result in over 30 (the compositor's spare NoticePadding.y). Built and deployed to Test; **Mary confirmed it fixed** (2026-11-26).
- The "black for a second" in one real-screen capture was Windows' snipping overlay, not the game; Mary's report of it stays open until she says whether it remains.
- A transient 4 fps on every configuration (RTX on or off, DLSS 5 on or off, both folders) for a few minutes, then 60 again without any change: something else on the GPU, not the build.

### 2026-11-26 (5) -- real displacement, step 2: the domain shader moves the vertices

- ff.hlsl `ds`: P' = P + N (h - mid) scale, h the texture's brightness (SampleLevel, mip 1), mid 0.5, scale TESS_SCALE 0.06 world units, faded with the distance (rt_near); the clip position moved by the same vector through `lb_vp` (clip from world, column-major, filled in rgl_ff.c refl_block from the scene's projection and view). N: the vertices' own (shared: no cracks between patches); a mesh without normals takes its face's. Fixed factor 12 (the floor's quads are 16 x 96 units). The parallax is off where the geometry carries the relief. The root's SRV table, samplers and light block are visible to every stage on the RTX root signature.
- Checked (dlss5-test, the Pit): the floor's front edge follows the stone's heights (a real silhouette); wireframe shows the moved vertices. The relief is broad -- too few vertices on the huge quads until the adaptive LOD (step 3) -- and the lighting still uses the old normal (step 4). Shadows: the shadow map and RTX still use the undisplaced geometry.

### 2026-11-26 (4) -- real displacement, step 1: the tessellation pipeline, fixed factor

- Mary's spec: real displacement as Unreal's (tessellation, adaptive LOD, normals, shadows), step by step. Stack: Direct3D 12, C, forward, HLSL -- D3D12 has hull/domain shaders, no compute/mesh-shader alternative needed. Limits: D3D12 with RTX only; RTX shadows trace the undisplaced geometry until the BLAS is displaced too.
- Step 1 (this): ff.hlsl `hs` / `ds` (UMK3_RT, dxc hs_6_5 / ds_6_5, `k_dx_hs_rt` / `k_dx_ds_rt`), a fixed factor 4 (RT_TESS), every attribute interpolated by the barycentrics (the clip position is linear in the world's, so exact). Draws marked by `rgl_pipe.mask` 0x20 (the stage's solid lit draws, not fighters, far backdrop, blended or lines; the mirror pass clears it); rgl_d3d12.c PATCH topology and the stages in the PSO; `UMK3_TESS_WIRE=1` draws them as wireframe. `tess=1` in umk3.ini (with `rt=1`).
- First try drew every tessellated surface away (Mary saw a test window: "todo invisible"): the domain's `triangle_ccw` was the wrong winding for the game's faces; `triangle_cw`.
- Checked (dlss5-test, the Pit, level 3): picture as without tessellation, the floor and rocks subdivided in wireframe; GPU 5.3 ms vs 4.2, 59 fps both.
- Next: step 2, displacement in the domain shader (height from the texture, along the normal, midlevel, scale, fade with distance).

### 2026-11-26 (3) -- Mary's list: training arrows, photo presets/height/depth, DLSS 5 start, water seam, DLSS 5 scaling

- **Training input column (left/right never shown)**: with 4/5 buttons the engine word goes through GetArcadeJoyBits, which turns toward/away (0x800/0x1000) into left/right and clears them; and down-forward became plain down. The column (GameCode.c PortTrainInput) now takes the directions from the stick as pressed (JoystickState, GetReal6ButtonJoyBits' ranges) made toward/away with the fighter's facing, the buttons from the engine. Verified by script (UMK3_PADS, UMK3_BUTTONS=5, UMK3_PRACTICE): right, left, down-right (one diagonal arrow), button, up-left all shown. Diagnostic: UMK3_LOG_TRAIN.
- **Photo mode presets**: four own slots (MINE 1-4) after the eight in EFFECTS > PRESET; EFFECTS > SAVE PRESET (left/right the slot, Enter saves IMAGE+EFFECTS); kept in photo_mode.ini (user1..4=). Not tried in game.
- **Photo mode camera height**: CAMERA > HEIGHT (the pad had none; keys E/Q existed). Not tried in game.
- **Photo mode, fighter behind drawn over the other**: RenderLevelPlayers clears depth after the "back" fighter (the fight's order, not the turned camera's); not in photo mode now. Not tried in game.
- **DLSS 5 start**: our AIO's start guard 15 s -> 1.5 s (patch_aio.py #6; the 30 stable frames kept): measured in Test, the model made 7-12 s after start (during start/menus) instead of 15 s + 5 s later. The 4-6 s NGX creation itself unchanged. Notice shown from 0.5 s. Loads: menus 1.6 s, fight 1.6 s.
- **Waterfront water seam**: the water quads each map the same atlas cell u 0.01..0.24; joins showed a jump. Every other quad mirrored (rgl_ff.c water_mirror) -- gone in the capture. Also fixed on the way: relief's mip level was floored (a step where triangles stretch differently), and forced mips no longer on atlas-cell draws.
- **Sky / backdrop**: draws more than 70 units from the eye drawn as the game did (no relief, lights, shadows, RTX); POM and RTX relief fade out 25-45 units. Parallax stripes fix actually applied this time (8-32 layers, faded edge-on) -- an earlier edit had not landed.
- **Street seam (Mary: "la costura es de la calle")**: not visible in the current capture; may have been the parallax stripes. Open until Mary confirms.
- **DLSS 5 scaling**: GRAPHICS > DLSS 5 > SCALING (dlss5_scale=0 DLAA, 1 quality, 2 balanced, 3 performance) via the AIO's SourceResolutionOverride (nearest size of the screen's shape to 0.667/0.58/0.5). Verified: quality -> 1280x720 -> 1920x1080, `DLSS SR quality=2`, GPU 4.0 ms vs ~6. The game still draws at full size; the neural pass is what is cheaper.

### 2026-11-26 (2) -- reflections on at full speed; dry polished floor; lamp spots; aura; parallax heights

- **Reflections back on by default** (UMK3_NO_REFL=1 turns off). The HD install's 2 fps were (a) the mirror pass re-run at every `scene_flush` (~25 a frame with the HD stage) -- now once a frame, bound until the frame's end -- and (b) a `getenv()` per vertex in it. Measured in Mary's Test (HD, AA x8, DLSS 5, RTX): 56-58 fps, the pass < 1 ms.
- **Floor height**: the upward stage face nearest the fighters' feet, not the commonest (the street's kerb was taken for the floor). Mirror's alpha isn't written: colour only.
- **Look per Mary**: "too wet / too shiny" -> no puddles, no ripple/streaks, no water darkening, floor has no highlights (GGX and relief); a faint polished reflection (5-16% by Fresnel), clamped so lamps make no blobs. Debug view: UMK3_REFL_VIEW=1 (the raw mirror on the floor).
- **Street lamps as spots ("tipo faro")**: an emissive glow taller than wide becomes a spot at its top pointing down, cone = the shaft's width (rgl_ff.c lights_build, g_spot).
- **Aura**: closed-form single scattering of each light in thin haze (Sun et al. 2005, no extinction), spots only in their beam; only on opaque pixels (additive sprites showed as squares). The Pit's pool glows green.
- **Heights (Mary: "mapas height de desplazamiento", per-pixel)**: parallax occlusion mapping on stage textures, brightness as height, 8-32 layers by view angle, faded out edge-on (the road showed stripes otherwise). Real tessellated displacement (Mary's spec) not started: D3D12 hull/domain shaders are available; RTX shadows would still use undisplaced geometry until the BLAS is displaced too.

### 2026-11-26 -- RTX materials, cheaper RTX, CPU/GPU overlap; reflections parked

- **FPS (Mary: "fps bajísimos")**: measured in Mary's own Test folder (HD pack, AA x8, DLSS 5): RTX now 17.1-17.2 ms a frame (~58 fps, ~2 late/s), the same as RTX off. Cuts: sun 1 ray, each light 1 jittered ray and only where it reaches (att > 0.06), ambient/bounce 2 rays. D3D12 present no longer waits for the GPU: the frame runs while the CPU makes the next (`settle()` before anything reuses the frame's memory: next list, upload, release, read); `UMK3_D3D12_SERIAL=1` = old way. Not separately benchmarked against serial yet.
- **Lamp globes showing polygons (Mary)**: a light's own lamp (within 2.5x the light's sphere) never shadows it; ray offsets 0.05-0.06.
- **Materials (Mary: specular and roughness maps)**: derived per pixel from each texture (no maps in the game): specular from brightness/greyness, roughness from grain (fwidth); GGX highlights for the ENHANCED LIGHTING lights (UE4-style); stage floor wet in a slow world-space noise + dark cracks; toned down after "brilla demasiado". Only active where the floor is known, i.e. with reflections on -- **so currently mostly inactive**; to be decoupled.
- **Reflections (planar, rgl_ff.c refl_pass)**: mirrored scene into a quarter-res target, triangle-level floor clip (the stage draws floor and walls together: the mirrored floor hid everything), floor height = commonest height of upward stage faces near the fighters' feet. Works (target dumped with UMK3_REFL_DUMP), but costs ~25 ms a frame in Mary's HD install for only ~36 draws/15k vertices -- a wait somewhere, not found yet. **Off unless UMK3_REFL=1.** Diagnostics: UMK3_LOG_REFL, UMK3_REFL_DUMP=<frame>, UMK3_REFL_NOCULL, UMK3_REFL_FLAT.
- Queued from Mary: floor with more relief/normal maps and a wet look; training mode left/right arrows not shown; photo mode: save created presets; photo mode camera up/down; fighter drawn over the other in photo mode.

### 2026-11-22 -- the lag: frame pacing; DLSS 5 cuts fixed; RTX soft light shadows

- **Lag (Mary: "bajos fps", "lag")**: steady state was already 60 fps; the stutter was the low-latency pacer (game_main.c pace_frame). It measured the frame's work from the CPU part only, so with RTX/DLSS 5 (5-13 ms GPU + Present inside the swap) it slept too long, missed the refresh, grew its margin 1 ms and decayed back: a 33 ms frame every second or so. Now the backend reports `rgl_present_work_ms` (D3D12: commands run + Present + GPU wait, not the refresh wait) and the pacer counts it; cap 14 ms. Measured DLSS 5 + RTX, 180 Hz screen: between swaps 16.7-17.0 ms steady (UMK3_LOG_PACE). Found with the sampling profiler: slow frames were the main thread parked in a wait (ntdll), not working. Profiler now names other modules and takes `UMK3_PROFILE_MS=<threshold>`.
- **DLSS 5 off/glitching a second into a round (Mary)**: the claude/dlss5-cuts history reset (now merged here) also fired on any camera turn > 20 degrees a frame, and the round intro's sweep did that every frame. Cuts now only on a fight entered/left or the 3D scene back after >= 10 frames away, at most one per 120 frames. Not yet confirmed by Mary.
- **RTX torch cut (Mary: the flame's shadow edge on the wall)**: light shadows traced to a sphere of a tenth of the light's reach (3 rays), stopped short of it -- soft edges, and a light is no longer cut by its own torch bowl/pool. Not yet seen by Mary.
- Still open: DLSS 5's first model creation stalls Present ~5 s (NGX feature creation, once a run, in menus after the AIO's 15 s settle); fight load 1.4-1.5 s, menus 0.9 s. Wet-floor reflections for Mary's reference look not started.

### 2026-11-22 -- RTX phase 3: ray-traced lighting (D3D12, DXR 1.1 inline ray queries)

- `rt=1` (GRAPHICS > RTX: RAY-TRACED SHADOWS, next start; needs ENHANCED LIGHTING, Direct3D 12, DXR 1.1). The casters the shadow map already gathers (rgl_ff.c, stage group 0, fighters 1..15) are committed each frame to `rt_scene` (rgl_d3d12.c): one BLAS per group + a TLAS, two sets alternating, built at the end of the frame's list; bound as root SRV t4.
- Shaders: ff.hlsl `UMK3_RT` variant compiled with dxc (vs/ps 6.5, DXIL, both stages since a PSO cannot mix DXBC/DXIL); `shaders/build.py` takes dxc as a third argument. Sun direction rides in the light block's spare words (`lb_count.yzw`), 0 = RTX off -> falls back to the shadow map.
- What it traces: the sun's shadows (2 rays, soft cone), every ENHANCED LIGHTING light's shadows, ambient occlusion (3 hemisphere rays, replaces HBAO when on) and one bounce of the lights' colour off what the rays hit (constant albedo; no material lookup yet). A fighter's own body is skipped (coarse proxy mesh, a frame old).
- Measured RTX 5070, 1080p, Kano vs Sonya: GPU 5.3 ms vs 3.7 ms without; frame time 23.4 vs 22.5 ms. Note: ~23 ms a frame (~43 fps) **without RTX too** -- the general lag Mary reports predates RTX; still to investigate, with long loading screens.
- Mary (2026-11-22): first version "no se ve un cambio" -- with a near-overhead sun only small contact shadows change. Lights/occlusion/bounce added; her reference captures (Pit stage, street stage) need **wet reflective floors** (reflections of lamps/glow/fighters), stronger coloured light and bloom -- next step: reflections. Not yet seen by Mary in game.
- Deployed to WORK\release-0.1.12\Test with rt=1.

### 2026-11-22 (afternoon) -- DLSS 5: the interface a layer over everything

Mary saw no neural effect with the ControlMask layers. AIO's lab notes say
a supplied ControlMask overrides NVIDIA's automatic mask, and that the right
way to keep the interface out is NVIDIA's UI correction (DLSSNR.UI, whose
alpha marks protected pixels, and DLSSNR.Backbuffer, the pixels put back).
AIO leaves it off, so we build AIO ourselves.
- `tools/neural/build_aio.py`: AIO v2.2.4 with its DLSS5-Feeder submodule,
  NVIDIA's public DLSS SDK headers and `nvsdk_ngx_d.lib` at a fixed commit
  (never in this repository), the Vulkan headers from ours, then
  `tools/neural/patch_aio.py`, built through a junction (cmd.exe will not
  run a batch file through "MK3 PROJECT"). `stage_dlss5.py` ships this
  add-on instead of the official one.
- patch_aio.py, with `[Standalone.DLSSNR] Umk3UiProtect=1`: UICorrection=1,
  with the input as DLSSNR.UI and DLSSNR.Backbuffer. The proxy compositor
  reads the original in RGBA and, in neural mode, draws the original pixel
  where its alpha is over 0.5, after NR and DLAA. The UI correction alone
  still left the HUD's letters damaged, by DLAA's history.
- The game: the interface mask is inverted (rgl_ff.c: interface 1, the
  fight's scene 0; a cleared picture 1). `rgl_ff_layer_fix` runs before each
  present: a full-screen draw writing alpha alone, 1 wherever the interface
  touched the 3x3 about a pixel (shader mode RGL_LAYER_FIX), so the soft
  edges of letters are covered. Measured: interface 5-9 %, scene 91-95 %,
  "between" 0 %. AIO's settings: no VORT guides, no ControlMask, NVIDIA
  optical flow (the setup Mary saw working).
- Mary, in her test folder: the neural effect on the stage and fighters,
  the HUD, texts, photo mode panel and menus intact.

### 2026-11-22 (midday) -- DLSS 5: menus left out, the 17 s exit, the preparation said

- Mary: "everything that is a menu must stay out of DLSS 5". The layers are
  on by default again (`dlss5_layers=1`). Outside a fight (`InGame` 0,
  passed to the renderer as `rgl_in_fight` from the frame loop) every draw
  is layer 0, the select screen's 3D fighters included. Measured with
  `UMK3_LAYER_PROBE`: menus 100 % layer 0; a fight 91 % stage, 4 % fighters,
  5 % HUD.
- Mary saw no neural effect with the layers. Two leads were followed. AIO's
  lab notes say a supplied ControlMask overrides NVIDIA's automatic mask.
  More concretely: in the guide path the neural pass got ReShade's depth,
  which with the game's MSAA is a wrong, nearly empty buffer, while without
  guides it gets AIO's fallback (flat, 1.0). Our DLSS5_AIO_Feed.fx now
  gives the same flat depth and no depth edges, so the mask is the only
  difference left. Not yet confirmed by Mary.
- The game froze about 17 s when closed with DLSS 5. Timed: `plat_close` took
  17,179 ms (the D3D12 device released with the AIO add-on hooked), against
  139 ms without DLSS 5, and the add-on's own unloading 5 s more. With DLSS 5
  loaded, main now ends after its own shutdown work, with `_cexit` (atexit:
  the replay being written) and then `TerminateProcess`, without
  `plat_close`. Closing now takes 0.33 s, and the replay is still saved.
- The other freeze: about 15 s after start, AIO makes NVIDIA's model inside
  a Present, 3.6-4.3 s with no new frame (`d3d12 slow present`). It cannot
  be shortened from the game. `dlss5_notice` (game_main.c) shows "DLSS 5:
  PREPARING NVIDIA'S NEURAL MODEL" from 11 s, so the held frame says so, and
  takes it down once a frame has taken over a second (logged: "the neural
  model was prepared (3.8 s without a frame, 19 s after start)").
- Seen, not understood: a run with no arguments, nobody at the keys, opened
  and closed the settings menu by itself and the game then closed.

### 2026-11-22 (late morning) -- DLSS 5 on AIO: the neural pass in the game, layers, presets

Mary chose AIO (DLSS5 ReShade AIO 2.2.4, Apache-2.0) as the shipped chain.
- Staging: AIO's official 64-bit zip (SHA-256 as published), our
  `launcher/neural/DLSS5_AIO_Feed.fx`, VORT (vort_Shaders b410b9f, MIT, with
  its Textures/), ReShade.fxh. The script stages aside and swaps the folder
  in only at the end; a network timeout had emptied launcher/dlss5 halfway.
- `neural_mod.c`: AIO's files are checked, the feeder era's are set aside
  (migrate), and the AIO settings the game owns are set at every start
  (set_key). There are presets (`dlss5_preset=`: Model 1..3 = DLSSNR.Style
  0..2, intensity, local tone and structure) and layers (`dlss5_layers=`,
  experimental, off; `dlss5_stage=` / `dlss5_fighters=`).
- Borderless no longer adds its extra row with DLSS 5 on D3D12
  (win32_gl.c borderless_row): 1920x1081 on a 1080 monitor made AIO refuse
  ("render resolution exceeds native output"). After the change: "contract
  ready", NR and DLAA at 1920x1080.
- Layers: rgl.h `rgl_frag.layer` / `rgl_layers`; rgl_ff.c submit; rgl_d3d12.c
  writes the alpha through the blend factor; ff.hlsl gives opaque draws
  alpha 1. Measured with `UMK3_LAYER_PROBE=1` in a fight: HUD 5 %, fighters
  5 %, stage 90 %.
- Our ReShade sends `reshade_reloaded_effects` again once the effects have
  loaded, after `is_loading()` is false. Before that, AIO resolved its
  handles too early and they stayed MISSING. After: "VORT=found ...
  nr_mask=found", `NR-control-mask=BOUND`.
- `lib/build.js`: DLSS 5's copy also takes newer files of the same size,
  since the patched ReShade64.dll is byte-for-byte the same size as before.
- Mary saw no neural effect with the layers on, and asked to return to the
  whole-picture setup, which is now the default. Screen captures taken here
  (DLSS 5 off / whole picture / layers) showed the pass on the stage with
  the HUD clean in the layers capture. That is to settle with her.
- Seen and not yet understood: two runs with no arguments closed by
  themselves after the settings menu opened and closed (once in each of the
  two folders); not a crash ("clean process shutdown").

### 2026-11-22 (later) -- DLSS 5 built in, not a mod

Mary: "it no longer needs to be a mod; put DLSS 5 in an update".
- `neural_mod.c`: `dlss5=` (GRAPHICS > DLSS 5) loads the chain from
  `<game>\graphics\dlss5`. A type=dlss5 mod still works when it is off.
  `check()` returns NEURAL_* (neural_mod.h); `neural_dlss5_status()` asks
  quietly for the menu, and `umk3-game --dlss5-status` asks for the launcher.
- `settings_menu.c`: a DLSS 5 row at the end of GRAPHICS, with the reason
  under it. The check runs about once a second, not on every layout.
- Launcher: `lib/dlss5.js` (status, ADD NVIDIA FILES: Authenticode through
  PowerShell's Get-AuthenticodeSignature, one consumer, `.old` for anything
  replaced), IPC `dlss5:*`, a DLSS 5 block in VIDEO > GRAPHICS, `dlss5=` in
  `lib/ini.js`, `test/dlss5.test.js`. `node --test test/*.js`: 41 pass,
  0 fail.
- Shipping: `tools/neural/stage_dlss5.py` builds ReShade, takes the feeder's
  official zip (SHA-256 matches the published fa41fe2c...62584) and
  ReShade.fxh (pinned commit, SHA-256), and stages them into `launcher/dlss5`
  (git-ignored). `make_release.py copy_dlss5` packs them, refuses without
  them (UMK3_NO_DLSS5=1) and refuses NVIDIA's files. `lib/build.js` copies
  `launcher/dlss5` to `graphics/dlss5` at every compile, copy-only, so the
  player's files survive updates.
- Antialiasing: Mary asked that DLSS 5 work with her antialiasing, so the
  MSAA-off from the morning is gone. With MSAA the feeder warns that it
  cannot read the multisampled depth and works without it.

Checked in `WORK\dlss5-test` (muted, D3D12, RTX 5070): the compile put the
7 files in graphics\dlss5; `--dlss5-status` printed "6 needs NVIDIA's
files 0"; with dlss5=1 and UMK3_DLSS5_PROBE=1 ReShade loaded from
graphics\dlss5, the feeder found its technique and opened the same-device
session, and MSAA x8 was kept. The NVIDIA driver (621.24) has no
nvngx_dlss.dll or nvngx_dlssnr.dll (DriverStore has only nvngx_dlssg and
ngx-builtins
vngx_dlssd). **Not checked:** the neural pass, the GRAPHICS row
seen on screen, and the launcher's panel seen in the app.

### 2026-11-22 (morning) -- the DLSS 5 mod in the game: our ReShade, the feed

Route A, as Mary chose: ReShade 6.8.0 built here from its source
(`tools/neural/build_reshade.py`: the v6.8.0 tag with its submodules, MSBuild
Release|64-bit = RESHADE_ADDON=2, the banner never drawn), and the
DLSS5-Feeder 2.0.0 that Mary put in `D:\MK3 PROJECT\DLSS5`. ReShade.fxh comes
from crosire/reshade-shaders' slim branch (CC0). Mary's source zip of ReShade
6.8.0 matched the tag's `source/` exactly (diff -rq).

Run in `WORK\dlss5-test` (muted, D3D12, RTX 5070, driver 621.24,
`UMK3_DLSS5_PROBE=1`). ReShade registered its hooks, installed the delayed
d3d12 hooks when rgl_d3d12.c loaded d3d12.dll, redirected D3D12CreateDevice,
loaded the add-on from the mod's folder ("Registered add-on DLSS 5 Feed
2.0.0 ... API version 20") and made its runtime from the mod's ReShade.ini.
DLSS5_Feed.fx compiled in 9.7 s the first time, 24.7 s after a definition
changed, and 0.07 s from the cache. The feeder found its technique and
textures, opened a same-device D3D12 session on the game's device and
initialised NGX (NVSDK_NGX_D3D12_Init Success). It looked for
nvngx_dlss.dll / nvngx_dlssnr.dll **in the mod's folder** (so
SetDllDirectory is not even needed for it), and stopped there because they
are absent. The picture is unchanged, which is what Mary saw.

Fixed from what the run showed:
- The game's 8x MSAA depth could not be read ("Generic Depth ... cannot read
  multisampled depth"). game_main.c render_init / render_reconfig now draw
  single-sample while the mod is loaded, and umk3.ini keeps the player's
  value. Then: "1 sample(s) ... the right size".
- The feeder took the depth as reversed (ReShade.fxh's default). The mod's
  ReShade.ini now sets RESHADE_DEPTH_INPUT_IS_REVERSED=0, and the log says
  "depth reversed=0".
- ReShade's keys are unbound in the written ReShade.ini, with no clock or FPS.
- `dlss5-feed-helper.addon64` (32-bit mode) in the folder is refused, because
  ReShade loads every .addon64 it finds.

**Not done:** the DLSS and neural pass, which needs NVIDIA's two DLLs and a
consumer add-on. The HUD is still processed with the scene.

### 2026-11-22 (later) -- graphics overhaul, phase 2: GRAPHICS QUALITY

What was built (all port code):

- `src/runtime/gfx_preset.c/.h`: `graphics_preset=original|enhanced|custom`.
  A preset sets the existing switches (`rgl_shadows`, `rgl_ao`, the new
  `rgl_contact_shadows`, `gfx_bloom`, `gfx_tonemap`); the preset shown is
  the one they match, CUSTOM otherwise. `read_config` applies the key only
  when the file gives none of the switches. RTX / RTX_DLSS5 are reserved
  values, not selectable.
- Play-time BLOOM and TONEMAPPING: `gfx_scene_post`, called from
  GameCode.c Task_GameMain_frame (a port line) after the 3D scene and
  before `DrawHUD`, runs PHOTO MODE's pass (`rgl_post_apply`). So the HUD
  is never processed. It does not run while PHOTO MODE is up (photo_post
  does then) or outside fights.
- The tonemap: a slot of the pass's settings (l1.pos w), the same in
  `ff.frag`, `ff.hlsl` and `rgl_post.c`. A first ACES curve with a
  mid-grey anchor crushed the dark stages to black (seen in the first
  D3D12 shot of THE PIT 3). It is now a shoulder: below 0.6 linear nothing
  changes; 0.6..1.4 eases into 1; the hue kept.
- CONTACT SHADOWS: `contact_at` in both shaders. 12 steps towards the
  shadow map's light, through the blurred occlusion map's distances (G, B).
  The light's direction in camera space comes from `ao_block` (rgl_ff.c,
  `SH.sun` from `shadow_build`) in `aodbg.yzw`. Needs ENHANCED LIGHTING and
  AMBIENT OCCLUSION. Mary saw a stipple on Scorpion's arms and chest with
  the first version: the march hit the fighter's own curved surface in the
  half-size map, and the per-pixel jitter made it dots. Now the fighters do
  not receive contact shadows, there is no jitter, the map's own texels
  about the start are skipped, and the bias is larger. The shot after the
  fix is clean.
- Settings menu: GRAPHICS QUALITY, CONTACT SHADOWS, BLOOM, TONEMAPPING;
  saved to umk3.ini. Launcher: `lib/ini.js` keys plus
  `graphicsPreset`/`setGraphicsPreset` (the first-start presets set them
  too), the GRAPHICS page's selectors, and a test in `test/ini.test.js`.
- `tests/rgl_test.c` did not link since PHOTO MODE (no `plat_gl_proc`); it
  now does. It was compiled, not run.

Checked: built with the launcher's CLI into a private folder
(`WORK\phase2-test`, because the shared test folder was in use by the
DLSS 5 session at the same time). Scripted D3D12 fights (muted) on stages
0, 3 and 7, ORIGINAL / lighting only / ENHANCED. The launcher's tests pass
(36, 2 skipped), and the word check passes.

Not checked: the Vulkan and OpenGL shots and the frame-time runs (Mary
stopped the tests), `rgl_test` on the three renderers, and the menus by hand.
Mary noted that the ENHANCED shots look close to the lighting-only ones:
bloom at 30% and a shoulder-only tonemap are subtle on these dark stages.
### 2026-11-22 (night) -- the DLSS 5 mod (game side)

Asked by Mary: DLSS 5 usable as a mod. `src/runtime/neural_mod.c` (new)
and `mods.c`: a mod with `type=dlss5` is not indexed as game files.
`mods_find_typed` finds the first such mod that is on, before mods_init.
Before the Direct3D 12 device is made (`platform/win32_gl.c`, just before
`rgl_open`), the game checks Direct3D 12, an NVIDIA adapter (DXGI vendor
0x10DE), that no ReShade of the player's own is beside the exe, and that
these files exist in the mod's folder: ReShade64.dll, dlss5-feed.addon64,
DLSS5_Feed.fx, ReShade.fxh, a consumer add-on, nvngx_dlss.dll and
nvngx_dlssnr.dll. The two NVIDIA DLLs must say NVIDIA as their company and
pass WinVerifyTrust (wintrust.dll and version.dll are loaded at run time, so
nothing new is linked). Only then does it set RESHADE_BASE_PATH_OVERRIDE and
SetDllDirectory to the mod's folder and LoadLibrary ReShade64.dll from it.
ReShade.ini and DLSS5-preset.ini are written only when missing. umk3.ini
`dlss5_mod=0` turns it off. These choices come from reading ReShade's
dll_main.cpp / hook_manager.cpp / addon_manager.cpp: a ReShade loaded under
its own name hooks the system d3d12/dxgi exports, and its base path comes
from that environment variable.

Checked with scripted runs in a separate folder (`WORK\dlss5-test`, muted,
D3D12, RTX 5070, driver 621.24): no mod (nothing logged); an empty mod (each
missing file named, the game runs); a Microsoft DLL named nvngx_dlssnr.dll
(refused: "not NVIDIA's") and nvapi64.dll as nvngx_dlss.dll (accepted as
signed NVIDIA, which tests only the check itself); `off=` in mods.ini
(nothing); renderer=opengl ("needs Direct3D 12"); dlss5_mod=0 (nothing).
**Not done:** a run with the real ReShade, feeder, consumer and NVIDIA DLLs.
None are on this machine. Whether the feeder and consumer find NVIDIA's DLLs
through SetDllDirectory, rather than looking only beside the exe, is
unverified. The HUD is processed with the scene.

### 2026-11-22 (later) -- graphics overhaul, phase 1: audit and architecture

Research only, nothing in `src/` changed. Audited the three renderers,
ENHANCED LIGHTING, AO, the photo-mode post pass, the config, the launcher's
GPU listing and VERIFY / REPAIR, photo mode and replay seeking; read
Melee Unlocked, DLSS5-Feeder (+ fork, AutoBuilder), LumeniteFX, vort,
ReShade and NVIDIA's Streamline / DLSS / RTXGI / RTXDI / NRD / RTXPT /
RTX-Kit. Findings and the plan: `docs/research/GRAPHICS-OVERHAUL.md`.
The main points: the renderer already tags the scene camera, the HUD's
start, each fighter (caster id) and each stage mesh by name, so the
character / environment / HUD split can use real data; the D3D12 backend
(not GL interop) is the route for the neural layer; LumeniteFX's licence
forbids bundling it, and real motion vectors from `rgl_ff` make it
unnecessary; the NVIDIA RTX SDKs licence (§4(e)) conflicts with linking
into this GPL-2.0-or-later tree, so RT is planned in-house with inline ray
queries; `nvngx_dlssnr.dll` must be supplied by the player, never shipped
or fetched.

### 2026-11-22 -- 0.6.0 beta: PHOTO MODE phases 3 and 4

Port. CHARACTER: the fighter's adjustment applied where his matrices are
made -- the body's (+0x548, built from the lime matrix in RenderLevelPlayers:
rows times Rz after the scale, then the offset) and the pose's (+0x588,
RenderLevelPlayers_Pose: glTranslatef / glRotatef after his place); the
first try turned only the pose's, which draws the events, not the body.
Hidden: PortSkipFighter for his side. SCENE: RenderLevelBG and the events and
particles left out; AVANZAR UN CUADRO lets one tick of the fight run
(GamePaused 0 for it, `photo_on` still true), the first step keeping the
frozen frame in a save slot of its own (savestate.c `st_photo_save`), put
back on the way out. Phase 4: `photo_capture_size` asks clear_frame for a
buffer of 1440p, 4K or twice the size for the photo's frame alone (at most
4 samples), the photo read from it, supersampling brought down 2x2 in the
writer's thread; presets; `photo_mode.ini`. The hints with the keys' and
the pad's pictures (FrontEnd.c PortNavDrawLineC; the glyph rings made 16
deep after a line of ten keys showed the wrong ones).

Checked by scripted runs in the test folder (muted, Direct3D 12): a fighter
turned 105 degrees, the other hidden, the stage hidden, three frames stepped
and the frame put back ("the fight put back on the frame it was frozen
on"); a 4K photo (3844x2160) and a supersampled one (3840x2158 to
1920x1079); the settings written and read back. Mary reported the camera
after the intros as fixed before it was looked into; nothing changed there.

### 2026-11-21 (night) -- PHOTO MODE phase 2: IMAGE and EFFECTS in the three renderers

Port. The effects are one pass over the picture (docs/PHOTO-MODE.md, "The
effects"): `RGL_POST` in ff.frag / ff.hlsl (`post_fx`, shaders rebuilt with
build.py), `rgl_ff_post` for Vulkan and Direct3D 12, `render/rgl_post.c`
(GLSL 1.20, its own framebuffer) for OpenGL, `photo_post` calling it before
the panel. The depth of field: AMBIENT OCCLUSION's depth pass made to run
for it too (`rgl_post_want_depth`, ao_note / ao_passes) and its target
copied, bound as the shadow map -- the backends bound the shadow map only
for a receiver, so the first try blurred nothing (the depth read white);
rgl_vk.c and rgl_d3d12.c bind it for `RGL_POST` as well. OpenGL blits the
depth beside the colour.

Checked by scripted runs in the test folder (muted): EXPOSURE, vignette,
chromatic aberration and SEPIA in Direct3D 12 with a photo written (the
PNG has the effects); the depth of field focused on player one, an A/B
against no effects (the wall behind him blurred, he sharp); the same keys in
Vulkan and OpenGL, the two pictures side by side alike. The test folder's
renderer put back to d3d12 after. Not checked: a machine whose OpenGL has no
GLSL (the panel says NOT AVAILABLE there), Linux.

### 2026-11-21 (later) -- 0.5.9 beta: PHOTO MODE, EXTRAS > REPLAYS and MODS, the replay player redone

All port, nothing of the binary changed in what it does. Checked by scripted
runs in the test folder (muted; screenshots of every page and state), and by
Mary trying each piece while it was built.

- **PHOTO MODE** (`src/runtime/photo_mode.c`, docs/PHOTO-MODE.md). The
  freeze is the game's own pause: Task_GameMain_frame skips
  UpdateArcadeCode while GamePaused is not 0 and still draws the scene;
  AnimateBG and LIME_UpdateEvents are inside UpdateArcadeCode and the
  particles read GamePaused (Particles.c). PHOTO MODE is GamePaused 3; the
  frame's FrameCount / GameCounter and the stage fatality's camera pull are
  held while it is up, so the fight goes on from the same frame. The camera:
  SetToUseCamera computes the fight's as before (LastEye/LastAt kept) and
  hands LIMEDS_SetCameraOrientation PHOTO MODE's instead; the zoom scales the
  projection's x and y (LIMEDS_Set3dMode, `PortProjScale`, set only around
  RenderGameView). The HUD and the port's windows are left out
  (`photo_hide_hud`); the panel is drawn last in the fight frame. A photo is
  the next frame drawn clean, read once presented (the render buffer when
  there is one, else the window; glReadPixels, Vulkan / D3D12 through
  rgl_ff.c) and written as PNG by a thread (RGB, per-row filters, deflate
  with fixed codes and a hash-chain LZ77 -- the repository only read PNGs).
  Inputs: PK_PHOTO and PK_PH_* (platform.h; F3 by default), pad_photo=
  (L3+R3), the sticks as they are (PLAT_PAD.ax, XInput / WinMM / SDL), the
  right and middle mouse buttons (plat_mouse_buttons). In a fight with debug
  keys PHOTO MODE comes first where the shortcut is the same.
- **The pause menu** (GameCode.c): PAUSE_SCALE 0.8 / 0.9, width 226, rows
  laid out by `PortPauseRowY` in reading order (RESUME, moves list,
  training's rows, PHOTO MODE, settings, EXIT apart); `PortOptionHitBelow`
  (FrontEnd.c DrawOptionAsButton) makes a press take one row where rows are
  closer than 40.
- **EXTRAS > REPLAYS** (FE task 55): rollback_probe.c `rp_menu_list`,
  `rp_menu_play` (REPLAYS' recording off while it plays, back on after),
  `rp_menu_stop`; game_main.c `PortReplayGo` starts it as --replay does,
  `replay_leave` goes back with the main menu and EXTRAS under it.
- **EXTRAS > MODS** (FE tasks 53, 54 the second page): mods.c `mods_list`
  (mods.ini's order, then the folders it does not name; each mod.ini's name,
  author, version, category, description, essential, type) and `mods_set`
  (mods.ini written as the launcher writes it; an essential=1 mod refused);
  mods_init turns an essential mod on whatever mods.ini says. The cards'
  pictures: draw_gl.c `lime_load_mod_picture` (cover.png / preview.png).
- **The launcher** (lib/mods.js, ModManager.svelte, store.svelte.js): MODS
  and TEXTURE PACKS pages (category textures), essential mods locked (on,
  not moved, not trashed, its category fixed); save() writes an essential
  mod on.
- **The replay player** (debug_menu.c `dbg_replay_draw`, `rp_layout`): the
  same player, redrawn -- the line of the fighters, the clock and the state,
  a finer timeline, the speed's pips, three groups, RPB_CAMERA / RPB_MOVES /
  RPB_CINEMA (rollback.h), bilingual tips, the keys' hints, all faded by
  `dbg_replay_alpha` (CINEMA, game_main.c: three seconds of nothing while it
  plays). The moves panel hidden: GameCode.c `PortReplayHideMoves` around
  PortTrainDraw. FREE CAMERA: photo_mode.c `photo_free_toggle` /
  `photo_free_tick`, the camera overridden while the replay plays on; the
  replay's keys, the pad's too, go on as they were.
- **VS Sounds**: byte for byte the Skversus.mp3 Essentials has; moved out of
  the test folder's mods (to mods_removed/), Essentials keeps the sound.

Not done: PHOTO MODE's effects (phase 2), its pose and character tools
(phase 3), 1440p/4K capture and saved settings (phase 4). The launcher's
REPLAYS page itself is as it was (its viewer is the game's player above).

### 2026-11-20 (later) -- 0.5.6 beta: the icon's FileNotFound, VERIFY, REPAIR only what is damaged

A player's REPAIR on 0.5.5 stopped with `icon: error: FileNotFound`. 0.5.5's
`cleanOtherVersion` removes `build/obj64` when another version compiled
there, so `umk3_game.res` -- until then never made again on an old folder --
was compiled again, and `zig rc` failed on that PC. Reproduced here only as
its missing-folder case (`zig rc` answers FileNotFound for an output folder
that does not exist); on that PC the folder existed (compile.js makes it), so
the likeliest cause is zig's first build of its resource compiler into its own
cache. Fix (`launcher/app/lib/compile.js`): the folder made first, rc run from
the .rc's folder, and a failure no longer fatal -- the .res left out of the
link, a warning in the log.

VERIFY and the new REPAIR (`launcher/app/lib/verify.js`, `build.js`
`verifyFolder` / `scanBroken`): GitHub's tree at `v<version>` lists each file's
git hash; a local file is hashed the same way (and again with LF line ends);
missing or differing files are listed, and REPAIR downloads them from
raw.githubusercontent.com and checks the hash before writing. Checked: the
test folder (592 files: the one damaged was `game_main.c`, which carries the
hint line not in 0.5.5 -- correct), a restore of two files into an empty
folder (one with a space in its path), the launcher's tests (35 pass, 2
skipped), the COMPILE YOUR .IPA screen captured with VERIFY beside REPAIR.
Not tested: a REPAIR that downloads on another PC, VERIFY offline.

The FATALITY TRAINER (Mary's next request) is begun on its own branch,
`claude/fatality-trainer`, not in this release.

### 2026-11-21 -- ONLINE stage 4c: spectators; no STAGE SELECT in a room

- **Spectators.** In a lobby's room, a member who is not in the fight on
  has WATCH THE FIGHT (FrontEnd.c, where WAIT YOUR TURN was). It asks the
  fight's host (the call's A) over EOS -- mp_net.c `K_SPEC` packets, taken
  with no session too (`mpnet_poll` reads EOS then and keeps only these
  and invites). rollback.c's "spectators" section: each fighter keeps every
  confirmed frame (both players' real inputs, `p1 | p2 << 16`, up to 2^17
  frames) and streams them to its watchers from what each acknowledged
  (`SP_IN` / `SP_ACK`, resent after 120 ms); the setup (`SP_SETUP`) carries
  the fighters, the level, both button settings and the rules text, from
  which the seed follows as on the fighters. The spectator starts the fight
  through game_main.c's --fight path as an online one (GameMode 1),
  `rb_online_gate` takes the setup, and `rb_frame` runs `watch_frame`:
  the next frame from the stream, a hold when it has not come, 8 or 32
  frames a frame unseen and unheard when far behind (joined late). It asks
  for up to a minute while the fight is at its select screen. Out: the
  bar's LEAVE button (GameCode.c `PortWatchBar`, at the bottom), B or Esc,
  the host gone 15 s, or the fight's end (`QuitAsWin` / `QuitAsLose` return
  at once for a spectator) -- back to the ONLINE screen and its room
  (`watch_leave`). A spectator has no heartbeat and `disconnected()` does
  nothing for it (the first test went to CONNECTION LOST at the round's end).
- **No STAGE SELECT in a room** (Mary: the stage is chosen in the lobby):
  debug_menu.c `eligible` is 0 for an online fight while in a lobby, and the
  room's IN THE FIGHT option is drawn when the fight is called
  (`PortRoomCallNext`), its line saying so.
- Tested with three copies on one PC (`UMK3_LOBBY_TEST`, the new
  `UMK3_LOBBY_WATCH=1` presses WATCH): the spectator's fight was the
  fighters' -- the same 56 sounds in order, Sub-Zero winning flawless on
  both -- and the stage came from the room with no STAGE SELECT. Not seen
  in a test yet with the last fixes (the copies were disturbed): LEAVE, the
  way back at the fight's end. Mary: "it seems to work". Palettes and
  skins are the defaults on the spectator (not sent yet); one spectator
  watches one fight, then WATCH again for the next.

### 2026-11-21 -- the special button lost one press in fifteen (finishers that did not happen)

- Mary: a fatality typed right sometimes does not happen, at random, in a
  fight. The special button (S, 0x400) is the one bit
  `GetReal6ButtonJoyBits` sets on the frame it goes down only, and the
  engine steps 0.9322 times a frame (UpdateArcadeCode's FrameCompensation):
  about one frame in fifteen takes no step, and an S pressed then never
  reached the engine. The iOS layouts' finishers go through S (DoSpecial).
  Now `PortSpecialCarry` (GameCode.c, a global so rollback's snapshots keep
  it) holds the press for the next step when a frame takes none, and a
  frame with two steps gives it to the first only.
- Measured with `UMK3_KEYS`, forty one-frame presses of S in a training
  fight, counted in `UMK3_LOG_P1`'s engine word: 38 of 40 before, 40 of 40
  after.

### 2026-11-20 -- 0.5.8 beta: KOMBO SLIDE gentler, the lighting through finishers, the trainer's sign

- **KOMBO SLIDE off** (players, through Mary: "a bit too aggressive ... the
  opponents don't move back at all when getting Kombo'd ... you can literally
  infinite juggle punch someone in mid air"). other.c `away_x_vel` zeroed the
  push of every hit from a kombo's second on (issues #114, #252), in the air
  too. Now, with the option off, a hit on someone in the air (aborn4's test:
  the GrObj's 0x12 against the proc's 0x40) keeps the original's push, and
  one on the ground is halved. `t_ccp3`'s slide apart at the threshold is
  still skipped. Not tested in a fight yet (no scripted kombo here).
- **ENHANCED LIGHTING off in some finishers** (Mary). `UMK3_LOG_SHADOW=1`
  (rgl_ff.c, new) logs when the shadow map comes and goes and why: during
  Scorpion's FATALITY 2 the scene held no fighter caster ("none: no
  fighter") -- the burning fighter is drawn another way -- and shadow_build
  dropped the map. It now keeps the last map's centre and size for up to
  600 frames. Checked: the log shows no drop through that fatality, and the
  captures keep the lighting.
- **The trainer's finisher sign** (Mary's replay of an Arcade fight, a
  fatality "not done as it should"). The replay could not show it: Arcade
  replays part from the recording (tick 410 there; tick 872 in a fresh
  --fight with UMK3_ARCADE) -- the ladder's state is not in the setup words,
  open. In the trainer, both of Scorpion's fatalities ended with no
  FATALITY sign: the sign is `t_bonus_count`'s (mkbonus.c, after "X WINS",
  `fatality_animations[G+0x458 - 1]` through create_fx -> event 4/22), some
  150 frames after the finisher, and the trainer left after 120. It now
  waits for the sign (two seconds of it, nine seconds at most). Scorpion's
  FATALITY 1 (the Scorpions) fades to black on purpose (event 3/9,
  ScorpionFade, `t_scorpion_hell`), as the binary does. What Mary saw in her
  fight is still not known.
- `UMK3_LOG_EVENTS=1` (Blood.c, new): every game event as AddNewGameEvents
  takes it. `UMK3_FT_FIRE` now counts its success as C does (a scripted
  finisher is no longer taken for a failed try).
- **Spectators (stage 4c), the design** (not started in code): the
  fighter who hosts keeps every confirmed input pair (both players' inputs
  for a frame, `rb_frame` once `g_remote_upto` passes it) and sends them to
  the room members who ask, over EOS P2P (`mpeos_send`, a new mp_net kind
  outside the session); the spectator starts the fight as an online one
  (GameMode 1) from the setup (fighters, level, buttons, rules, the seed is
  derived from them) and runs rollback.c in a watch mode -- both inputs from
  the stream, a frame held when the next has not arrived, no sending, no
  hashes -- leaving to the room at the fight's last frame or on B.

### 2026-11-20 (after 0.5.7) -- the trainer says no rounds and ends on its own screen

- Mary: the trainer's fight said the rounds, and its end showed the main
  menu for a moment before the trainer's screen. The way to FINISH HIM (ten
  times as fast under the black screen, `PortFTSkipping`) played the game's
  sound events, the announcer's "round one, fight" among them: Blood.c's
  sound events (type 2) are skipped while it lasts. The end left the fight
  for screen 0 and jumped to 52 thirty menu frames later (`g_screen_jump`);
  now `ft_leave` (game_main.c) leaves the fight for 52 itself, with MAIN
  MENU and EXTRAS under it on the task stack, so its BACK goes where it did.
  The pause menu's way out still goes by the main menu (the game's own).
- Checked in the Test folder (muted): a babality played (by Mary, on the pad,
  while the script ran) went from the fight to front-end task 52 with no
  task 0 between; no voice before the finishing window.

### 2026-11-20 -- 0.5.7 beta: the trainer merged; FIND BY CODE asked again; the pad's keyboard

- **FIND BY CODE** (Mary: the code search did not work). mp_net.c asked EOS
  for the code's lobby once (`mpeos_lookup`); EOS's lobby search lists a new
  lobby seconds after it is made, so a search made as the other player opened
  ONLINE found nothing, and nothing asked again -- NOT FOUND after ten
  seconds. Now `mpnet_poll` asks again every 2.5 s while the answer is "none",
  for 20 s with the internet (10 on the LAN alone). The code is kept as
  letters and digits only (`mpnet_find`; spaces, dashes, a leading "umk3:"
  dropped -- comparisons were already dash-blind, `same_code`), and a paste
  into a player-ID box drops "umk3:" too. Not tested between two machines
  here (one PC is one EOS user, and a lobby of one's own is skipped).
- **The pad's keyboard** (FrontEnd.c `OnOskKeys`): a player-ID box chosen
  with the pad (the highlight showing when it was pressed; a click hides it,
  `pad_nav_hide`) opens keys of its own; while they show, every other button
  is out of the input (`PortOskOn`, from the frame before) and B closes them
  before BACK leaves ONLINE. They are drawn twice: as buttons in the screen's
  pass, and again after `online_after_frame` (`PortOskLate`), over the
  portraits online_ui.c draws on top (Mary: over every layer).
- **The trainer with a pad:** `PortNavPut` (pad_nav.c) puts the highlight on
  a box: a window opens on its current tile, and the frame after it shuts the
  highlight goes back to the row that opened it. `UMK3_SCREENS` takes 52
  ("trainer"). `UMK3_LOG_NAV=2` lists every target.
- Checked by scripted pad runs and captures (Test folder, muted): the trainer's
  rows and stage window, B in a window, ONLINE's HOME down to the code box,
  typing on the keys, B closing them, the keys over the portrait.

### 2026-11-20 (trainer) -- MERCY as the ANIMALITY's first step; the checklist ticks

Branch `claude/fatality-trainer`. Mary: the MERCY did not work and a
FRIENDSHIP played instead; take MERCY off the list and make it the
animality's first step; the checklist was never saved.

- **Why the MERCY failed:** q_mercy_req (moves.c) wants both round tallies
  `H[0]` and `H[1]` set -- the deciding round -- and d > 0x9f. The trainer's
  F11 only set player one's. game_main.c now sets player two one round short
  as well.
- **Why a FRIENDSHIP played and nothing was ticked:** in the iOS 4/5-button
  layouts the finishing inputs reach DoASpecial (DoSpecial, the G+8 table),
  not secret_move_search, so `PortFTMatched` / `PortFTAllow` never saw them. A
  port hook in DoASpecial's window-open path (after its predicate) reports the
  window-shut handler of the same request. Scripted: `run+s` / `bl+s` (a
  friendship) is now refused and the window restored; `r+s` gives the mercy.
- **The two steps:** `ft_scan` keeps MERCY off the list (`ft_mercy_of`). With
  ANIMALITY chosen and no mercy yet (G+0x45a 0), ft_tick measures the mercy
  entry (`after_mercy`), the band says PASO 1/2 with the mercy's command, and
  there is no floor frame or scale (Mary: the mercy has no place, only a
  minimum). Once it is given, the fight goes on, the second FINISH HIM is
  forced, that window replaces the saved one (RESTART goes back to the
  animality), PASO 2/2.
- Checked by script (Scorpion vs Kano, Subway): the typed mercy, then the
  second window, then the typed animality at d 32..80, which played, ticked
  (`save/fatality_trainer.txt` "18 8", written with `UMK3_FT_SAVE=1`) and returned to
  the trainer's menu. Not seen by Mary yet; other fighters' mercy and
  animality not run one by one.

### 2026-11-20 (later) -- The pages' hint line: PAGE alone

Mary, from 0.5.5 with the Dreamcast icons ("C Z PAGINA SELECT B SALIR"): only
the page part stays. `game_main.c` PortPagesLine builds `<L1><R1> PAGE`; its
`with_sel` argument is kept for the callers (FrontEnd.c, GameCode.c). Built
into the test folder; not yet seen by her.

### 2026-11-20 -- 0.5.5 beta: fatality lag, loads, Dreamcast icons, the launcher's compile

**Scorpion's fatality lag (Mary: "el fatality de scorpion aun provoca lag").**
Scripted (`--fight scorpion kano 5`, `UMK3_TWOUP=1`, `UMK3_DBG_KEY=400:0;1100:0`,
`UMK3_DBG_FIN=400:2`, Direct3D 12): ~150 frames of 70-90 ms, ~50 ms of them in
`scene_flush`. Split by temporary timers: the point lights' twelve faces
19-25 ms, occlusion 10, the receivers' light coordinates 5, the backend's copies
9, and before the flush `tris_indexed` 8 and `submit` 7 -- 1.1 million vertices
a frame, each fighter expanded to three vertices a triangle (68 bytes each) and
copied, transformed and sent by the CPU for every pass. Changes (`rgl_ff.c`,
`rgl_d3d12.c`, `rgl_vk.c`, `rgl.h`):
- `rgl_backend.draw_indexed` (DrawIndexedInstanced / vkCmdDrawIndexed, the
  indices after the vertices in the frame's upload buffer). `tris_indexed`
  sends a fighter's mesh (cast or receiving, not a glow, the scene held) as its
  vertices once and the indices; `hold_draw` keeps the indices
  (`g_hi`), `scene_flush` and the occlusion depth draw them indexed,
  `shadow_cast_idx` copies the shadow triangles by index. The smoothed bodies
  come with `rgl_shadow_proxy(2)` (receive only): the first version left them
  out and changed nothing. Held vertices 1.1 M -> 120 k a frame.
  `UMK3_NO_INDEXED=1` turns it off.
- On omp_lite's threads: the point faces (16 runs a face, each its own draw),
  the key light's map, the receivers, the occlusion depth's fighters, a
  fighter's shadow triangles. A triangle wholly past a point light's far plane
  is dropped (the GPU clips it anyway).
Result: one 69 ms frame as the copies appear, the rest under the slow-frame
threshold. Pictures: two runs of the new path identical (`UMK3_SHOT=330`); the
old path differs from itself run to run (223,499 pixels: SMOOTH ANIMATIONS'
timing), and from the new by less (62,661), the same scene. Vulkan renders the
same; its fatality's CPU flush 45 -> 14 ms but `presenting` ~22 ms (the GPU):
still ~50 ms frames, open. `rgl_test`: OpenGL 0 failed; Vulkan and Direct3D 12
5 shadow checks fail, the same 5 as the code before (stale expected values).
Linux compile 86/86. Mary, after trying it: "ya parece haberse ido el lag".

**Loads (Mary: "acaba con los tiempos de carga").** `UMK3_LOG_LOADS=3`: the
menus' 3.6 s were 2.1 s in the backend's texture upload (a committed upload
resource made, zeroed and released per texture, up to 90 MB with its levels)
and 1.0 s making the levels on one core; decoding was already read ahead
(`draw_gl.c` pf_*, umk3-preload.txt). A second read-ahead per load was tried
and dropped (it duplicated that one). Now one mapped 256 MB staging buffer per
session (D3D12 and Vulkan, reset when the upload list's wait is done, freed at
close), levels and pixel conversion on omp_lite's threads, and
`lime_pvr_load` reads the 52-byte header before the file. Menus 3.6 -> 1.55 s,
fight 1.07 -> 0.82 s; what is left of a fight is decoding its HD PNGs (Kano's
132 ms).

**SEGA DREAMCAST icons.** The 29 SVGs of StrategyWiki's "Category:Sega
Dreamcast controller buttons" (its MediaWiki API; the page itself refuses
scripts), CC BY-SA (source given there: Kenney's input prompts), rendered by
headless Edge at 256 px tall into `launcher/aditional textures/glyphs/dc`.
Style 5 in `ui_alert.c` (`plat_pad_glyph`, by position: A B X Y, C Z on
L1 R1, L R on L2 R2, Start), umk3.ini `pad_icons=dreamcast`, the settings
menu's row and list, the launcher's CONTROLS (`glyphs.js`, `ini.js`,
`i18n.js`). Not yet seen in the game with a pad connected.

**The launcher's compile (a player on another PC: "EXIT CODE: -1" after
omp_lite.c, an old version compiled there before).** The first failed file
rejected `runWithPool` while the other compiles went on reporting, so the
failure's text was not where the player looked; which file failed is not
known. Now `runWithPool` returns every failure, each is compiled again alone,
and one that stays is named after EXIT CODE with its `error:` lines
(`build.lastError`); every line goes to `build\last-build.log`.
`build\built-by.txt`: another version's objects are removed before compiling
(1,113 in the test folder; the full compile after it 15 s). Compiles at once:
cores, and total memory / 1.5 GB. REPAIR (`build(..., { repair: true })`):
objects without their .rsp/.stamp/.d or of zero bytes and orphaned files
removed, the .ipa not extracted when its files are there, `aditional textures`
and `lighting` copied again, the incremental compile (3.8 s with two broken
objects). COMPILE YOUR .IPA in two columns.

**The launcher's window and start.** `window.json` beside `root.json`: size,
place (only if a screen still shows it), maximized, fullscreen; saved on close
and before `app.exit` (relaunch, update). The start measured with the shot aid:
the window at ~0.43 s, the page's start 115 -> 58 ms (the settings 80 -> 18 ms)
with `glyphs:all`, `logo:get` and `hero:get` reading in parallel without
blocking; a cold first start had waited 3.1 s for the settings behind the
synchronous picture reads.

### 2026-11-19 (later) -- Dynamic stage music; the music follows a stage change

Mary asked for the researched dynamic music ([research/DYNAMIC-STAGE-MUSIC.md](research/DYNAMIC-STAGE-MUSIC.md),
design A + D), on the iOS tunes, and for the music to change when a fight
moves to another stage.

- `plat_music_section(start, end, loop)` (platform.h): plays the tune in
  memory from `start` seconds, back to `start` at `end` when looping, else
  silent and `plat_music_playing()` 0 once played out. Negative times count
  back from the file's end. Win32 throws the queued buffers away
  (`waveOutReset`) so the jump is heard at once, and applies a section asked
  while the tune is still being decoded once it starts; the libmpg123 SDL
  build moves `g_mus_pos` between bounds (and `plat_music_playing` there now
  ends a tune that does not repeat, as on Windows); the SDL2_mixer build
  only seeks (no end bound).
- `src/runtime/adaptive_music.c`: called once a frame from the top of
  `AddNewGameEvents` (Blood.c, a port block before the early return). It
  reads FinishHimHer, IsInFinishing, WinnerMessage, MercyMessage,
  CurrentScene and the last tune asked for (`limeTuneName` /
  `limeTuneSerial`, lime_menu.c), writes no game state, and does nothing
  while rollback runs a frame again (`rb_quiet`) or with the game's music
  off (Settings[2] 0). States: normal -> critical (FINISH HIM/HER) ->
  ending (winner named, or after a finisher's tune) -> done; any of them
  back to normal, the tune from its start, once ResetFightData clears
  FinishHimHer and WinnerMessage. Mercy keeps iOS's restart of the stage
  tune. One `music:` line per change in the log.
- Stretches: `[default]` critical -13..-6 s, ending -6..end, from each
  tune's end -- Mary's Soul Chamber proposal (2:03-2:10, 2:10-2:16 of a
  ~2:16 tune) moved onto the iOS files, which differ in length; `music.ini`
  beside the game changes them per tune (`docs/music.ini.example`).
- Stage change: a two-scene level starts in its lower scene
  (CurrentScene 1); any uppercut there blasts to the upper one
  (`t_rup3`: RoundParam+8 != 0 -> `t_blast_through_anything`;
  `MaintainLevelScenes` sets CurrentScene 0). The tune becomes that of the
  level whose first scene is the same file and has no second one, found in
  LEVEL_INFO: level 4 Subway -> Street (level 5, Old.mp3), 10 Soul Chamber
  -> Balcony (0, Pit.mp3), 11 Lair -> Kave (Slow.mp3). The log names it at
  each fight's start.
- Checked with the sound off (`--fight`, `UMK3_DBG_KEY`, `UMK3_DBG_FIN`,
  `UMK3_KEYS`): Soul Chamber, F11 then no finisher -> critical, ending,
  done; Subway, F11 and a fatality -> critical, finisher (Fatal1.mp3),
  ending, done; Subway, a scripted run of uppercuts against the CPU ->
  `the fight moved to another scene, Train.mp3 -> Old.mp3`, later FINISH HIM
  and a fatality on Old.mp3. Not checked: how the stretches sound (Mary),
  Linux, online, Mercy, a draw.

### 2026-11-19 (later) -- Pads: SDL_GameControllerDB, two pads on Linux, the Steam Deck

Asked by Mary with three links: SDL_GameControllerDB, the SDL2 Gamepad Tool
and Steam's ISteamInput.

- **gamecontrollerdb.txt** (SDL_GameControllerDB, zlib licence, in
  `src/runtime/platform/` with `gamecontrollerdb-LICENSE.txt`; every package
  carries src/): about 870 pads' layouts for Windows, 750 for Linux, the
  Steam Deck's own controls (28de:1205) among them.
- **Windows** (win32_gl.c, `pad_db.h`): a WinMM pad -- anything XInput does
  not cover: PlayStation, Switch, 8BitDo in D-input, arcade sticks, generic
  USB pads -- is read through its vendor:product's line when there is one
  (buttons, the hat, triggers that are axes, the right stick; SDL's
  DirectInput axes a0..a5 = X Y Z Rx Ry Rz taken as WinMM's X Y Z U V R),
  else through the vendor tables as before. The log says which
  (`pad: 054c:05c4 laid out as "PS4 Controller" (gamecontrollerdb.txt)`).
  XInput pads are as before. Not tried with a WinMM pad here (none on this
  machine); `tests/pad_db_test.c` checks the reader against the file
  (DualShock 4 on Windows, the Steam Deck on Linux, an 8BitDo, no line, the
  wrong platform: all pass).
- **Linux** (sdl_gl.c): SDL is given the package's file, then a
  `gamecontrollerdb.txt` beside the game (the player's, the SDL2 Gamepad
  Tool's output; the last wins); SDL_GAMECONTROLLERCONFIG, which Steam sets
  for the pads it shows a game, SDL reads itself. Up to eight pads open at
  once; **player two's pad now works on Linux** (`p2pad=`, it read nothing
  before); `pad=` / `p2pad=` with a vendor:product find that pad among all
  (before, only the first pad was looked at). "auto" takes Steam's virtual
  pad (28de:11ff) first -- on a Deck in Game Mode the built-in controls
  arrive through it -- and while player one's pad is idle a press on another
  free pad makes that one player one's, so the Deck's two devices for one
  set of controls no longer matter. Each pad opened is logged with its name,
  vendor:product and GUID. Compiled for Linux here; not run on Linux.
- **ISteamInput** is not used: it needs the Steamworks SDK and the game's
  own AppID on Steam; this game is added as a non-Steam game, for which
  Steam Input gives a virtual pad and SDL_GAMECONTROLLERCONFIG, both read now.
- CI's Linux check (`tools/ci_compile_linux.py`) compiles as the launcher
  does: `UMK3_STATE_FILE` on the game's files, `UMK3_NO_LONG_REMAP` on
  text.c. Without them it read `long` as 8 bytes where the build reads 4, and
  failed on a declaration the real build accepts.

### 2026-11-19 (later) -- Online: two stages, the round's end, Linux buttons; test aids

All port changes, each marked in the source. Checked with two games on one
PC over an EOS lobby and a bad line made on purpose (`UMK3_NET_LOSS=10`,
`UMK3_NET_LAG=40`, `UMK3_NET_JITTER=20` on both: ~120 ms ping, 10% lost),
scripted inputs on both sides (`UMK3_KEYS`, a random walk with punches,
kicks, blocks and runs), best of 3 rounds of 30 s.

- **The two players on two stages** (Mary saw it in the windows; the log
  said level 5 on both). `GameInit_LoadABit` step 0 runs
  `preprocessPreloadKode` (achievements.c), where the host puts
  `*requestedLevel` -- a random stage from `getRandomLevel`, picked in the
  front end -- over `LevelSelect` and sends it in packet 9. With rollback
  the hellos' gate had already settled the stage (the room's, the host's
  STAGE SELECT, or the draw); the host loaded the random one, and the guest
  took the packet only when it came before its own loading. Now, in a
  rollback fight, the host keeps the gate's stage and packet 9 is ignored
  (limeMPGameSpecific.c); a kode that picks a stage still does, the same on
  both. So the room's stage and the host's STAGE SELECT now hold online,
  which the random level used to replace.
- **The softlock after a round.** Every test desynced at frame 2760, the end
  of round 1 (a draw on time): the guest's hash the same in every run, the
  host's not. The round summary (RoundSummaryUpdate, GameCode.c) ends its
  wait early on a tap above the bottom band -- a touch of this machine, which
  the mouse and the pad's highlight make too, not one of the inputs both run
  the fight from. The side that tapped began round 2 sooner and the fights
  parted for good. Not in a rollback fight now. For the same reason the fade
  no longer runs ten times slower while this machine's achievements overlay
  is up (two places), in a rollback fight.
- **Steam Deck / Linux: the fight always took the 5-button layout (issues
  #171, #253).** The game's files are compiled with `long` as `int` on 64-bit
  Linux (savestate.h, UMK3_STATE_FILE); the port's own files are not, and
  `game_main.c` said `extern long Player1NumButtons`: an 8-byte read of a
  4-byte variable, so `Player1NumButtons == 6` was never true and the keys
  and pad always went through the 5-button table (X and Y high punch, A and
  B high kick, word for word the report); writes clobbered the next
  variable. Shown in the assembly from `zig cc -target x86_64-linux-gnu`:
  `movq (%rax),%rax` before, `movl (%rax),%eax` after. `umk3_long`
  (savestate.h: `int` there, `long` elsewhere) is now the type of every game
  global the port's files name (game_main.c, debug_menu.c, online_ui.c,
  presence_game.c, rollback.c, settings_menu.c, smooth_models.c,
  fight_headless.c) and of the port functions the game calls with a `long`
  (mpnet_send, rb_net, rb_sound_ok, port_skin_mats_draw, port_smooth_draw,
  PortMoveGlyph, the strike hook). GameMode and GamePaused were read the same
  wrong way on Linux (START and SELECT did nothing in a fight, #171). The
  Windows build is unchanged (`long` is 4 bytes there). Not yet tried on a
  Deck.
- `mk3_init_game` (loading step 1) runs on both machines in a rollback fight
  (it already did: isParentBasedOnSpeed is 1 on both; now said there too).
- Results: best of 3 with 120 ms and 10% lost, 0 desyncs, both ending on
  frame 4305 (it desynced at 2760 before); two fights in one session with
  inputs and the bad line, 0 desyncs, both ending on the same frame; the
  guest closed mid-fight: the host back on the ONLINE screen ("the link was
  lost") in about 40 s. KOMBO SLIDE in training (`UMK3_PRACTICE=1`, the
  5-button keys): OFF drops a kick's push at the kombo's second hit
  (`punches 0, hits 2, dropped`); ORIGINAL keeps them and `separate us`.
- **Test aids** (rollback.c, mp_net.c, savestate.c): `UMK3_NET_LOSS`,
  `UMK3_NET_LAG`, `UMK3_NET_JITTER` (a bad line, on the sending side);
  `UMK3_RB_SYNCTEST=1` (each online frame run twice from one snapshot, as a
  rollback and for real, every differing word named by dbghelp from the
  .pdb; slow); `UMK3_RB_DUMP=<frame>` (both games stop at that frame, write
  their sections and arena to `logs/rbdump-<player>.bin`, the second names
  every differing variable and prints the words the desync hash reads).
  Also found by them: the drawing writes about 1.2 MB a frame inside
  `PreloadedCharacters` (skinning scratch, outside the snapshot, harmless)
  and SMOOTH ANIMATIONS writes `Players+0x520` (the pose shown, each
  machine its own).

### 2026-11-19 -- Online softlocks and stutter; issues #252 and #253

Port changes; nothing in the decompiled engine's logic changes outside the
marked port lines.

- **Second fight desync (the "known problem" of 2026-11-13) and the
  softlocks after a fight or a round.** `FrameCompensation` (GameCode.c,
  0x0014e1f0) carries the 0.9322 of an engine step each 60 Hz tick
  (Task_GameMain). The binary never resets it, so a run's second fight
  began with what the first left -- different on each machine (the other
  player may not have fought, or fought a different length). The engine
  stepped on other ticks on each side, the hashes differed from frame 60
  on, and the fights parted: one ended, the other held for inputs for good.
  Now `rb_setup` (Task_GameInit, every fight) and `start()` (rollback.c,
  the first online frame) set it to 0, and `start()` seeds both
  generators again (the loading in between runs a different number of
  frames on each side) and sets `SpeedNormal` 1.
- **send_inputs** sent the newest 32 inputs when more than 32 were
  unacknowledged; `got_inputs` takes them only in order, so the gap was
  never filled and both sides held for good. It sends the oldest now.
- **A fight with nothing from the other side for 15 s** (`RB_STALL_MS`,
  while holding) ends as a lost link (`disconnected()`, `endMP()`): the
  log says `rollback: nothing from the other side ...`.
- **Holds for being ahead** (the stutter): the rule held a frame whenever
  the raw `adv - g_remote_adv` reached 3, every 10 frames, and the two
  sides took turns (75 holds in 600 frames in an old one-PC test). Now
  half that difference averaged over ~32 frames (`g_ahead`), a hold only
  past 1.25 frames and at most every `RB_SYNC_GAP` (30) frames. The
  window-full hold is unchanged. `fight_speed()` is 1 in a rollback fight.
- **Tested** with two games on one PC (host `UMK3_LOBBY_TEST=host`,
  `UMK3_LOBBY_RULES=r2;b1;m1;t30;k0;s1;h1`, `UMK3_LOBBY_ROOM=o0;n1;e1;p4`;
  guest `join` with `UMK3_EOS_NEW_DEVICE=1`, its own save folder and
  `profiles_j.ini`; the select screen's fighter and PLAY tapped by
  `UMK3_TAPS`), two fights in one run: fight 1 ended on frame 1350 on
  both, fight 2 on 1435 on both, 0 desyncs, 0 rollbacks, holds 4 / 13 on
  the host and 0 on the guest, ping ~17 ms. No inputs were played (the
  taps only picked the fighter), so the fights were time-outs. Not yet
  between two machines. The old build was not run on the same script, so
  the desync is not shown gone by a before/after on this test.
  Seen on the way: `UMK3_LOBBY_TEST`'s fighter auto-pick (FrontEnd.c,
  15 s) did not fire on the online select screen (front-end task 42);
  taps were used instead. Not looked into.
- **Issue #252, KOMBO SLIDE OFF "does nothing"** (VanDammage87): OFF
  dropped a hit's push (`away_x_vel`, other.c) only once the punch count
  (`field4c`, punches only) reached 2, so a kombo's kicks still pushed the
  opponent away. It now also uses `p_hit` (every hit taken without getting
  back to normal, `reaction_start_chores` -> `inc_p_hit`): from the second
  hit of any kind. In GameMode 6 the VS RULES' KOMBO SLIDE (ON by default)
  overrode the settings menu's OFF; now either one's OFF turns it off.
  Online the rules alone decide, as before. Not played yet; the
  `kombo push:` log line now shows `hits`.
- **Issue #253, Steam Deck, buttons=6 played with five** (also #171): the
  game adopted any change of `Settings[4]` after boot as the player's and
  wrote it into umk3.ini (`port_ini_put_buttons`), so whatever else set it
  -- a replay's recorded settings (`rb_setup`) is one -- became the layout
  for good. Now only `PortButtonsChosen` (set by OPTIONS' NUMBER OF
  BUTTONS, FrontEnd.c, and the pause menu's, GameCode.c) or the settings
  menu (`port_buttons_set`) change it; anything else is put back to the
  chosen layout and logged (`buttons: N set outside the menus (task T)`).
  Checked here: buttons=6 in umk3.ini, a scripted fight, `keys 6`
  (`UMK3_LOG_P1`). The Deck's own cause is not known; a log from the
  reporter with the new build will name it if it was another writer.
- Lag seen in Mary's 2026-11-14 log on the select screen (100-130 ms each
  time the fighter changed) did not show in a scripted run here (four
  fighters, no slow frame after the first); not changed.

### 2026-11-14 -- 0.5.3 beta: the MOD HUB on networks that block GitHub's raw files

Mary: on other players' PCs the HUB "simply does not connect", no error.
From here the index, pictures and zips all answer, so the HUB was waiting:
`fetchIndex` and `check` (lib/hub.js) and `download` (lib/update.js) had no
time limit, and `raw.githubusercontent.com` is blocked or silent on some
networks. Now: `timed()` gives every read 8 s (ranges 30 s);
`fetchRepoFile()` takes the index and pictures from GitHub raw, jsDelivr
(`cdn.jsdelivr.net/gh/<repo>@main/`, cached up to 12 h) or the GitHub API
(`contents/<path>?ref=main`, `Accept: application/vnd.github.raw`), the
one that answered first next time; `download` stops after 30 s without an
answer or 45 s stalled. ModHub.svelte shows a failure instead of nothing.
Tested with node and a fetch that never answers for the blocked hosts: no
block 0.1 s; raw blocked 8.1 s; raw and jsDelivr blocked 17.5 s; all
three blocked, the error naming each in 36 s. The release downloads
themselves (github.com, objects.githubusercontent.com) have no mirror.


### 2026-11-14 -- One voice a sound (Reptile's orb)

Mary: Reptile's force ball "does not play the right sound" (a forum line:
it is the spit's). Checked one by one in TRAINING (`UMK3_PRACTICE=1`,
`UMK3_DBG_SPECIAL`, Reptile = character 0x13: special 0 t_do_spit, 1
t_do_reptile_orb, 2 t_do_reptile_orb_fast) and in the binary:

- `t_orb_calla` (0x76534): `a10` down by one each frame; at 0, `a10 = 3`
  and `field1c = 3 + 0xf = 0x12`, `bl 0x57be4` (ochar_sound:
  `MKEvent_Add(2, 3, (char << 8) + 0x12)`). The landing (t_orb_proc
  0x7ba10, token 0x4df) asks for 5. For Reptile, `st_nj[0x12]` is
  `Reptproj` (st_nj[5] empty); the spit asks for 8 (`Repthock`) and its
  projectile `Reptspit`. The port plays the same names: the orb is
  `Reptproj` in the binary as here, a different file from `Reptspit.wav`.
- The difference was the playing: `limePlaySound` (0x65344) sends `play`
  then `setGain:` to the sound's `Sound` object (limeLoadSound 0x65ad0:
  `[[Sound alloc] initWithFile:]`), and `-[Sound play]` (0xada08) sends
  `playing` and, when it is, `stop` before the source plays again: one
  voice a sound, restarted. The port's `play_sound` (lime_menu.c) mixed a
  new voice each time, so the orb's sound, asked for every 3 frames, piled
  up six copies. Now `plat_audio_stop_pcm` first. Every sound asked for
  again while playing is affected (as on the device).


### 2026-11-14 -- 0.5.2 beta: black after VS, loading, Jade's tower, glyphs, ENHANCED preset

Checked first on a clean copy of the 0.5.1 release (`v0.5.1-beta` zip
unpacked into a new folder, compiled with its own launcher from the .ipa):
it compiles, and `aditional textures/` (glyphs included) and `lighting/`
arrive beside the game, so ENHANCED LIGHTING's files reach a new install.

- **The black after the VS screen** (`runtime/game_main.c`): the host's
  catch-up loop ran up to 15 ticks a frame; the fight's init steps
  (TASK_GAME_INIT 1-10, each a tick) ran back to back, one frame of
  1.6-2.1 s with nothing presented. A tick longer than 150 ms now ends the
  frame; LOADING and its percentage show (captured: 0%, 44%, 80%, 100%).
- **The tune** (`platform/win32_audio.c`): the ACM decode of a stage's MP3
  (1.1-1.4 s, measured as "sounds" in the slow-frame line) runs on a thread;
  `music_update` starts it when ready; a request replaced by a later play or
  a stop is dropped (state 0/1/2 by InterlockedCompareExchange).
  `plat_music_playing` counts a tune being decoded as playing (PortKD waits
  for the end of Shao Kahn's music). Linux's `sdl_audio.c` still decodes on
  the game's thread.
- **Loading** (`draw_gl.c`, `render/rgl_ff.c`): the boot's read-ahead list
  was capped at 160 and was full with the HD mods; now 1024, with at most
  128 pictures / 768 MB read and not taken (a 4096x4096 sheet is 64 MB), and
  the game's thread may take a held-back picture to read itself. Even-sized
  textures' mip levels by a loop without edge clamps (the same bytes).
  Measured: a fight's load 2.9 s -> 1.08 s on the clean install; the boot in
  the test folder with the HD mods ~3.9 s, most of it now the uploads of
  4096x4096 sheets (levels ~1.1 s, the Direct3D 12 upload ~1.6 s in all).
- **Jade over and over in the tower** (`gamecode/GameCode.c` Load_Tower):
  `_OpponentTowerList`'s image default is character 16 on every rung of the
  first ladder; with no `towerdata` saved the tower showed it until an
  Arcade game ran PopulateTower. Port: Load_Tower with no file calls
  PopulateTower (which saves it).
- **Glyphs** (`platform/ui_alert.c`): `g_glyphs[128]` held misses too and
  filled after the CONTROLS page showed several pads' sets; every later
  glyph (the select screen's OUTFIT / COLOR keys) came back as none, so
  nothing was drawn. 1024 slots, more than the folder's pictures.
- **ENHANCED preset** (`launcher/app/lib/ini.js`): widescreen=1, aspect 16:9
  (21:9 kept on a 21:9 monitor), pad_icons / p2pad_icons auto.
- `UMK3_LOG_LOADS=<ms>`: every texture or file load slower than that, and
  each texture upload's split.


### 2026-11-14 -- Online: a MERCY no longer parts the two machines

Mary's report (a match on another PC): online, a MERCY in the final round
(round 3 of a best of three) left the fight stuck. The MERCY itself is the
engine's and was right: a local versus with the debug keys (F9, F10, F9,
then the menu's FINISHER 1 three seconds after FINISH HIM) granted it --
`t_do_mercy` (0x525cc) checked against the disassembly, it only grants it
while `mytc[2]` sits in `t_fatality_wait`, which a forced finisher at the
first frame of FINISH HIM misses -- and the round played on to its end.

The cause was online only. A rollback fight steps the engine on both
machines from both inputs; `rb_game_buttons` sets player one's button
count to the host's on both. `DrawControls` (GameCode.c, the binary's,
0x1ca44) writes `Player1NumButtons = Settings[4]` every frame -- this
machine's own count -- and `GetReal6ButtonJoyBits` decodes player one's
input with it. With two players on different counts (4/5 against 6), the
machine that is not player one read player one's presses through
`FourButtonMoves` (or not), which leaves plain hits alone but changes RUN
and the finishing inputs (the 0x2000 entries). A MERCY (RUN, final round)
happened on one machine and not on the other; the fights parted, one ended
and the other held for inputs that never came. Fix: that store is skipped
while `rb_active()` (port line, marked); the touch layout still follows
this machine's setting. Nothing changes outside an online fight.

Tested: the build in the test folder; a local versus MERCY as above,
unchanged. Mary confirmed the MERCY works online (2026-11-14).

### 2026-11-14 -- Release 0.5.1 beta

`v0.5.1-beta` (pre-release): the WinMM pad fix for issue #222 (entry
below). Packages in `WORK/release-0.5.1`. Not confirmed on an 8BitDo yet:
the notes ask reporters for the log's `pad:` lines.

### 2026-11-14 -- Issue #222 again: pads walking and jumping by themselves

Reports after 0.4.10: the 8BitDo Ultimate 2 still walks the fighter back
and jumps, in the menus too, untouched (Windows 11). The Windows build reads
pads through XInput, else WinMM (`joyGetPosEx`) -- not SDL (SDL is the
Linux build's, which already uses the GameController API with a dead
zone). 0.4.10's fix took the axes' ranges from JOYCAPS on the guess that
the pad reports 0..255; that was never seen on the device, and the
reports say nothing changed.

The symptom (up + back, held) is what any axis or hat resting at an end
gives on the WinMM path. Fix (`win32_gl.c` pad_winmm): an axis counts only
once it has been seen within 10,000 of its middle since the pad was opened,
the hat once it has read centred; a working stick and cross start there,
so nothing changes for them, and an axis resting at an end is left out.
Seen here on a DualSense (054c:0ce6, WinMM): X Y Z R and the hat counted,
U and V (its triggers) rest at 0 and are now ignored -- U was the right
stick for pads of unknown make. The log now has, once per pad, its WinMM
name, VID:PID, axes, buttons, hat, each axis' range and its resting values
(and with UMK3_LOG_PAD=1 every raw change). Not tested on an 8BitDo, an
Xbox pad, the 2.4 GHz receiver or a hot plug here: a reporter's log will
tell the device's layout. No SDL change (the upstream SDL 8BitDo HIDAPI
work does not reach this path).

### 2026-11-14 -- Release 0.5.0 beta and ESSENTIALS 1.0

`v0.5.0-beta` (pre-release): Shao Kahn's death (entry below), the select
screen's tune now stopped as the stage is picked (`debug_menu.c` st_close,
`FrontEnd.c` PortVsGate; it used to play on under the VS screen and fade,
Mary), the ESSENTIAL MODS box. Packages in `WORK
elease-0.5.0`; built
without a steamgriddb key (as before).

MOD HUB: `essentials` 1.0, `"essential": true` -- `Nomore.wav` (Mary's "No
More" track) and `Skversus.mp3` (her VS "versus"); published with
`publish.js --essential` (release `essentials-v1.0`, index.json pushed).
Mary chose to publish both tracks knowing they are arcade audio. Checked in
the test folder installed as the launcher would (mods/Essentials, on in
mods.ini, no Nomore.wav in res/audio): the fight held until the tune ended
(tick 2026), so it plays from the mod. COMPILE's install of it from the hub
was not run end to end.

### 2026-11-13 -- Shao Kahn's death as the arcade plays it (port addition)

Worked from docs/research/ARCADE-KAHN-DEATH.md, two MAME runs (the second
one frame per arcade frame through the strobe, every 0.1 s to the
treasures, with sound) and the iOS decomp only; no leaked source or
anything derived from it was read. Mary watched each build beside the
arcade and corrected it; where her account and MAME differ, hers was taken
(the stage's music stops at the hit; the scream twice, back to back;
three blasts; the beams start at once after the strobe).

`GameCode.c` PortKD (header comment there has the whole timeline): a clock
from the hit that empties Kahn's energy in the match's last round
(Health[1] -> 0, GameMode 0, Character2 0x19). The strobe draws the
fighters flat through the shadow's untextured path (`Players.c`
PortFlatGrey, `RenderMesh.c` LimePortFlatGrey, REAL-TIME SHADOWS off for
those frames, the hammer and other attachments skipped); the shake is a
screen-space shift in `LIMEDS_Set3dMode` (PortScreenShiftY); the other
stages are their pictures (`debug_menu.c` stage_picture_full) -- the
empty city first, drawn over him, then every stage of the game in turn; the burn and
sky are additive fills; the end's flashes fill the screen after the HUD;
the HUD is drawn with colour writes off; the end's lines are drawn by
PortKD_Lines. `Blood.c`: PortKD_StartBeams starts SK_ENDING at the strobe's
end, event 3/65 then leaves the scene and scream alone; event 2/0 sounds
(the announcer) are skipped during it. `RoundSummaryUpdate` waits for
PortKD_HoldRound. `lime_menu.c`: lime_port_sound (a sound by file name),
lime_port_stop_sound, lime_port_tune_exists. `win32_audio.c`: 16-bit PCM
`.wav` tunes; a non-repeating tune counts as over once played out.

Verified by captures in the test folder (`UMK3_LOG_KD=1` logs every change
of what is drawn, with its times): strobe pictures every 0.0366 s from
0.11 s, beams at 1.23 s, whites at te 0.45 / 0.75 / 1.0, three Strtbooms,
two Skdiemix, no Kitanawins, lines at te 2.3 / 5.7 / 8.9, the treasures
at ~25 s after the music. Not done / open: the stage pictures are flat
(no depth behind him); the arcade's own rumble under the beams is not
identified among the game's sounds; the Linux (SDL/mpg123) music path does
not read `.wav` tunes; Mary has not yet played the final build.

### 2026-11-13 -- ESSENTIAL MODS at compile

Mary: the essential mods are the modpack of the project's improvements,
installed when compiling, the box ticked by default. `lib/hub.js`
`essentials()` installs or updates every hub entry with `"essential": true`
after a good build (`main.js` build:start; a failure is logged, the build
stands); `essentials=1` in umk3.ini; publish.js `--essential`. Verified:
launcher tests pass (35), the box shows ticked on the compile page; not
run against a real essential mod (none published). A test mod in the
test folder holding `Skversus.wav` (a copy of one of the game's own
voices, removed after) loaded and played between the names: mods add
sounds the game lacks. The pack's "versus" voice is Mary's to supply.

### 2026-11-13 -- Release 0.4.10 beta: the local VS screen, random looks, one gallery, pads

Mary's requests in one session; details in CHANGELOG 0.4.10.

- **VS screen** (issue #224): the select screen sets `PortVsPending` (local
  versus and training, GameMode 6) and `Task_GameInit` shows
  `PortVsGate` after `stage_menu_gate` -- first tried before STAGE SELECT,
  as a pushed `FE_Task_VS_Screen`; Mary saw it vanish under STAGE SELECT,
  and that task's init also overwrites Character2 from the tower list, so
  the gate draws its own frame with the front end's pictures, which
  draw_gl.c never frees. Sound: the binary's two VS screens call no sound
  function (their BL targets listed from UMK3.armv7 0x5b74..0x6488 and
  0x16410..0x172f0); the announcer's names are the select screen's voices,
  loaded and freed by the gate. Verified: captures of SCORPION colour 4 vs
  REPTILE colour 5, log of the two voices.
- **The VS line**: the mirrored portrait (u 0..-1, GL_REPEAT, linear) took
  the far column round at its edge; `VS_EDGE` insets both portraits on all
  three VS screens. Verified by an enlarged capture.
- **CPU looks**: `cpu_look` draws colour and outfit together, every colour
  of the original and of each added outfit alike. Not measured over many
  fights.
- **One gallery**: launcher PROFILE lost the colour row (it ran under the
  gradient picker); online MY PROFILE lost FIGHTER / COLOR steppers, the
  gallery got COLOR 1..6 (`OB_GALCOL0`) and "#n:alt" art codes. Captured.
- **Fade**: `PortFadeOnTop` -- FEMain's quad is drawn by game_main.c
  (`ui_fade_layer`) after online_after_frame. Not captured mid-fade.
- **Pads** (issue #222): `axis_norm` / `pad_ranges` read WinMM axes in
  JOYCAPS' range; `g_map_8bitdo`. Not tried on an 8BitDo pad.

### 2026-11-13 -- An added outfit's colours, 1 to 6

Mary: outfits start with one colour and the player adds up to six; they do
not need six (Sonya MKX has 2). `mods.c`: `Skin.color[7]` (1..6, ice),
`color3..6=` and names ending 2..6 guessed, `skin_tex` answers
`_diffuse3.._diffuse6` (and `_LOW` / `_LITE` spellings), a missing one is
colour 1; `mods_skin_colors` counts 1 + each next colour present.
`Players.c` loads `@S<n>@<NAME>_DIFFUSE<k>.PNG` for an outfit's colour 3..6
(no recolouring) and clamps a colour past the outfit's to 1; `FrontEnd.c`
`pal_sheet_of` does the same for the select screen's model; the COLOR list
shows the outfit's count. Launcher `lib/mods.js`: the same rules, `colors`
on the mod list, `skinCreate` copies colour 1 and the frozen sheet only;
the viewer shows an outfit's own colours and "+ COLOR" for the next.

Checked: Sonya in MKX on the select screen lists COLOR 1 and 2. The test
folder's launcher was repacked (app.asar, old one `app.asar.before-
palettes.bak`) so it compiles palettes.c and writes the colours after a
build; `launcher/bin/resources/src` and its palettes.ini synced too. Not
checked: adding a colour to an outfit in the viewer.

### 2026-11-13 -- Release 0.4.9 beta; HD CHARACTERS 1.1

Released as the pre-release `v0.4.9-beta` (zip 148 MB, Linux tar.gz 129
MB) with the colours 3..6, the select screen's lists, the profile's six
colours and outfits with 1..6 colours. The MOD HUB's HD CHARACTERS
(`hd-ninjas`) is 1.1: the test folder's pack with its colours 3..6, 92
full-size pictures; its 240 `_LITE` / `_LOW` colour copies (byte-equal to
the full ones) were left out so the zip stays under GitHub's 2 GB (the
folder is 3.3 GB with them); draw_gl.c load_rgba falls back to the pack's
full one (PR 230). The hub's UPDATE replaces the folder; the next build
writes the copies again.

### 2026-11-13 -- Profile pictures in colours 1 to 6

Port work, not in the binary. Mary: the player profile's pictures with the
new colours up to 6. `struct profile.alt` was 0/1 (the second outfit); it
is now the colour less one, 0..5, in profiles.ini (an older file's 0/1
reads the same), the lobby look (FrontEnd PortLobbyMe, gamecode_stubs
port_online_friend_look) and the online info word (mp_net.c: bits 20..22;
an older game reads bit 20). profiles.c: `k_pal` names each icon's
palettes.ini fighter (the art names differ: JAXX, LUIKANG, SUBZERO_HUMAN
is Sub-Zero, SUBZERO Classic Sub-Zero, SMOKE_SECRET Human Smoke);
colour_art takes `<ART>_PROFILE<n>.png` or makes it: the base colour's
VERSUS .pvr framed as alt_art does, then pal_apply. `prof_make_files`
(after port_pal_make_files in --make-colors) writes them: 92 in the test
folder (23 fighters x 4; Noob Saibot has 2 colours). Sonya's second art is
not her second sheet's magenta, so nothing changed: `pal_known` + a
`[SONYA_ART]` section turn her first art's clothes (hue 65) instead.
Menus: the game's settings row COLOR < n >, ONLINE MY PROFILE a COLOR
stepper; the launcher's PROFILE and fighter gallery COLOR 1..6 tabs,
`artOf(icon, alt)` (app.svelte.js) for every icon, IPC profile:iconCol.
draw_gl.c load_rgba: a mod with the full-size colour n but not its
_LITE/_LOW copy gives its full one (before, res/Textures' small one won),
so the HD pack can ship one copy of each colour (its _LITE/_LOW sheets are
the same pictures). Checked: a contact sheet of all 24 x 5 pictures; the
build. Not checked: the launcher's tabs in the window, online.

### 2026-11-13 -- Scorpion's colour 5 yellow

Mary: Scorpion 5 was red (orange, hue 20). palettes.ini SCORPION 5 =
50 1.60 1.10 (golden yellow, clothes' mean 49/.87/.75); the nearest of his
other colours is 1 at delta-E 22. Test folder: his 9 colour-5 files
rewritten (vanilla and HD). Not played in a fight.

### 2026-11-13 -- Colours 3-6 told apart (Sektor and Cyrax swapped)

Mary: Sektor's extra colours were Cyrax's (yellows) and the other way
round; then colours of one fighter must not look alike, nor like another
fighter's. Measured: the mean colour of each fighter's picked pixels in
colours 1..6 (colours 3-6 by applying the ini to the base sheet), turned
into CIE Lab; pairs under delta-E 25 flagged. 15 fighters had close pairs
(Smoke, Cyrax, Jade, Kitana, Scorpion and Classic Sub-Zero many). New
values in palettes.ini for SONYA 5, JAX 5, SHANGTSUNG 5, SHEEVA 4, SMOKE,
SEKTOR, CYRAX, JADE, MILEENA, KITANA, SCORPION, REPTILE, ERMAC, OLDSUBZERO,
OLDSMOKE. Mary looked at them in the test folder and corrected: Kitana 3
was purple (Mileena's) -- back to her reference's dark teal; Mileena 5
blue (Kitana's) -- pale pink; Ermac 5/6 brown and orange -- brick and
blood red; Classic Sub-Zero 4 near-white (Smoke) -- darker ice blue;
Sektor no yellowish tones -- wine, bright red, pale pink, crimson magenta.
The rest she approved as seen. Left close (under 25): only colour 1 vs 2
pairs (EA's), Kitana 2-3 22, Ermac 3-5 22, Classic Sub-Zero 3-4 20 and
1-4 24, Sektor 3-6 19 / 2-3 21. Test folder: those fighters' colour files
deleted and rewritten by --make-colors (708 in all), in res/Textures and
mods/HD NINJAS (22 fighters there, 12 files each; Sonya has no HD sheet).
Not played in a fight.

### 2026-11-13 -- Reptile's colours greener

Mary: Reptile's colours 3-6 were too yellow and looked like Scorpion's.
palettes.ini [REPTILE] 3..6 = hue 118 / 105 / 150 / 135 (were 80 / 110 /
150 / 70). In the test folder his 36 colour files (vanilla and HD NINJAS)
were deleted and rewritten by `--make-colors` (it keeps existing files, so
an ini change needs them removed). Checked on a contact sheet beside
Scorpion's: all four green, none yellow. Not played in a fight yet.

### 2026-11-13 -- Colours 3 to 6 from a fighter's own sheets

Port work, not in the binary. Mary: colours up to 6 without new textures,
by hue / saturation / value as in Substance Painter; Kung Lao first, his
trousers green, red, purple, grey (her arcade reference).

Measured: Kung Lao's `_DIFFUSE` trousers are hue 49, S .93, V .47 and
`_DIFFUSE2`'s hue 196 at the same S and V -- EA's colour 2 is a hue turn.
His skin is hue 29, S .51, so the pick (196 +-26, S >= .30) leaves it.
The reference's trousers: green 118, red 358, purple 286 (S .86-.95,
V ~.62), grey unsaturated.

- `src/runtime/palettes.c` reads `aditional textures/palettes.ini` (and a
  `palettes.ini` beside umk3.ini over it): per fighter `base`, `hue`,
  `pick`, `sat_min`, and `3`..`6` = hue (-1 keep), saturation x, value x.
  `pal_apply` turns the picked hues by (new - hue), scales S and V, and
  feathers the edges (10 degrees, 0.6..1 x sat_min).
- `draw_gl.c`: a texture named `@P<n>@NAME` is NAME recoloured
  (`load_rgba`); `port_pal_texture(t, n)` gives a loaded texture's colour-n
  twin, cached under that name.
- `Players.c` `LoadLevelCharacters` / LAC: `PortPalLoad` recolours the
  fight's diffuse and babality. `FrontEnd.c` `pal_sheet`: the select
  screen's model (+0x528) and both VERSUS screens' art. `pal_count` sizes
  the COLOR list (2 for an added outfit); `cpu_palette` draws among all;
  the online mirror rule no longer computes 3 - host; packet 23 and
  save/palette.txt take 1..6.
- Test aid: `UMK3_PALETTE="p1,p2"` (also sets the debug fight's palettes).
- Then 20 more fighters (palettes.ini now has 23): each base sheet and
  hue measured by comparing sheet 1 with sheet 2 (the pixels whose hue
  differs are the clothes); the sheet whose clothes are furthest from the
  skin's hue is the base (Stryker and Shang Tsung from sheet 1, their red
  sheet 2 too near the skin; Liu Kang's red from sheet 1 with a narrow pick
  and sat_min .66, his skin at .51). Sektor, Cyrax, Scorpion, Reptile,
  Ermac, Classic Sub-Zero and Human Smoke have two equal sheets; Human
  Smoke's clothes are grey, so `grey = 0.15` tints the unsaturated pixels.
  The reference colours were read by eye from Mary's arcade pictures and
  turned into S and V factors of the base sheet's.
- `--make-colors` (game_main.c, before the window): draw_gl.c
  `port_pal_make_files` writes each colour of each palettes.ini fighter as
  PNG (palettes.c `pal_png_write`: Sub filter, LZ77 + fixed Huffman) beside
  its source: res/Textures and the winning mod's folder; existing files are
  kept. Names: the sheet's "2" becomes the colour (`pal_file_name`). The
  loader takes `<name><n>.png` before recolouring, and a missing _LITE /
  _LOW copy falls back to the full-size colour file. `pal_count` also
  counts `<NAME>_DIFFUSE3..6` files. launcher/app/lib/compile.js runs it
  after linking. In the test folder: 752 pictures, KUNGLAO's HD ones at
  2508 square.
- Viewer (assets.js, ModViewer.svelte): six COLOR slots for every fighter;
  an empty one shows colour 2; COLOR 3..6 named. Built (npm run ui), not
  checked in the UI harness.
- Player two's select-screen buttons: the pad's pictures with no pad two.

Checked by script: a contact sheet of every fighter's VERSUS 3..6 and the
model sheets of Liu Kang, Ermac, Shang Tsung and Human Smoke (skin kept);
Kung Lao's fight with the colour files (HD 2508 loaded). Sonya, Jax and Liu
Kang have no VERSUS sheet of their base colour, so their VS art keeps it.

Checked: `--fight kunglao kunglao` with 3,4 and 5,6 (green, red, purple,
grey); select screen COLOR 4 (red model); VERSUS2 recoloured offline in
Python with the same sums (green, grey). Not tried: by Mary in play,
online, the endings. Grey was darkened to V x0.80 after the first shot.

### 2026-11-13 -- The select screen's OUTFIT and COLOR lists

Port work, not in the binary. Mary asked for the newer games' lists in place
of the SKIN and COLOR boxes: in each top corner a gi and a palette, one above
the other, each with its button beside it; the button drops a list beside it.

- `FrontEnd.c` (the block after `PortSendMySkin`): `drop_catch` runs before
  the portraits and takes a fresh press that lands on the buttons or comes
  while a list is open (it marks `limeLastTouchScreenX`, so no portrait sees
  a fresh press); `drop_one(side)` draws the two buttons
  (`aditional textures/ui/outfit.png`, `color.png`, made by
  `tools/make_select_icons.py`) and the open list (`limeFillQuadGrad`
  slanted bars, new in `draw_gl.c`), and acts on the clicks and on
  `PortDropIn`. Player one's buttons sit at y 46 under RULES (VS) or the
  online banner, else at y 6. `palette_box` and `skin_box` are gone;
  `set_palette` keeps the colour's three paths (online packet, VS, solo).
- `game_main.c` `drop_input`: per side the pad's north / west (open), up,
  down, south, east and the keys `PK_OUTFIT` (T) / `PK_COLOR` (C), Enter,
  Backspace (player two's: the arrows, its punches, block), edge-triggered
  into `PortDropIn`; `g_drop_hold` blanks that side's pad and keys before
  `pad_nav_end` while its list is open and until ACCEPT / BACK are let go,
  so the highlight does not move nor pick a fighter. The buttons' pictures
  (`PortDropGlyph`) are that side's pad's, else the keys'.
- `PK_OUTFIT` / `PK_COLOR`: new codes (platform.h, win32 and SDL tables),
  umk3.ini `key_outfit=` / `key_color=`, Esc > CONTROLS rows.

Checked by script in the test folder: Arcade (UMK3_PADS right, right,
south, north, down, south, west: the outfit list opened, MKX put on, the
colour list opened with the outfit button still shown) and VS
(UMK3_VSRULES_PREVIEW, taps: player one under RULES, player two's list
opening to the left). Not tried: by Mary; online (only player one's side is
drawn, as before).

### 2026-11-13 -- Outfits that add (skins beside the original)

Released in **0.4.8 beta** (with the CPU wearing an outfit one fight in
two, drawn once per opponent like colour 2, and the viewer's BACK and
PANEL). MOD HUB: Sonya Blade MKX 2.0 is the outfit; 1.0 deleted.

Port work, not in the binary. Mary's ask: skins apart from colours -- a
fighter can have more outfits than the game's, each with its own model and
its own two colours, beside the original, without replacing it; the MKX
Sonya mod the test.

- **Game.** A mod with `type=skin` in its mod.ini is indexed apart
  (`mods.c` `skin_take`); its files are asked for only through a fighter
  loaded with it, under the game's names with `@S<n>@` in front
  (`Players.c` `PortSkinLoad` around `LoadAnimatedCharacter`), so the
  texture cache, the lighting bakes and `skin_mats` keep the two apart and
  the original and the outfit fight each other. A name the outfit lacks is
  the game's file (`mods_real_name` in `resolve` and `load_rgba`). Its
  files can have any names: `model=`, `color1=`, `color2=`, `ice=`, or by
  their own names (ice, ...2, the rest); a game-named file in it wins (the
  launcher writes those). `skin=` is its own name. A `.mats` part can name
  COLOR 2's sheet (sixth column, else `<sheet>2`): each colour has its own
  set of part sheets. The select screen's SKIN box above COLOR (FrontEnd.c
  `skin_box`), the preview loaded for it (`PortFESkinAnim`, freed with the
  front end's fighters). Online: packet 26 names a side's outfit by fighter
  + model size + colour 1 size; the other machine shows it only when it has
  the same, else the original.
- **Checked:** `--fight sonya sonya` with `UMK3_SKIN`: MKX against the
  original, MKX against MKX in colour 2, a two-part test outfit whose part
  turned to its own COLOR 2 sheet (red, on purpose); the select screen's
  SKIN box and preview by scripted taps (`UMK3_TAPS`). Mary played it and
  saw the MKX model drawn with the original's sheet: the launcher had
  rewritten mod.ini without `color1=` / `color2=` (its ini reader took no
  digits in key names). Fixed on both sides. Not checked: online between
  two machines.
- **Launcher.** `lib/mods.js` reads an outfit for the viewer by the game's
  rules (`skinRead`), lists mods with their `skin`, leaves outfits out of
  the mods that replace (`'*'`), and makes a NEW OUTFIT as a copy of what
  the fighter wears now (`skinCreate`). The CHARACTER VIEWER (built on the
  roster branch `claude/viewer-roster-special`, merged here): OUTFIT slots
  and COLOR 1 / 2 / FROZEN with the chosen sheet and REPLACE TEXTURE under
  it; changes go to the outfit shown. Inside a fighter (Mary's layout): the
  section header and the MODS pages bar give their room to MODELS /
  TEXTURES; his models (or the open model's textures, as pictures) beside
  the viewer, then the model chosen with the viewer and its options alone.
  Checked in the UI harness on a copy of the test folder's mods.

### 2026-11-12 -- Discord Rich Presence, and joining a lobby from Discord

The game talks to the running Discord client over its local IPC
(`src/runtime/discord_presence.c`, no SDK, no OAuth) with Mary's
application id; `src/runtime/presence_game.c` maps `CurrentTask`,
`FE_CurrentTask`, `GameMode`, `PortPractice`, `Character1/2` and the EOS
lobby to the profile's texts, with a party and a join secret in a lobby.
A Discord join opens ONLINE > LOBBIES (`FrontEnd.c PortOnlineOpenLobbies`)
and joins it from `PortLobbyTick`. `umk3.ini discord=0/1` from the
launcher's PLAY page. Checked: `tests/discord_presence_test.c` (JSON, join
parsing, `--live` against the project machine's Discord); the game built
into the test folder; **Mary saw the presence on her profile** and the
log says `discord: connected`. Not tried: Join between two accounts,
Linux. Details: [DISCORD-PRESENCE.md](DISCORD-PRESENCE.md).

### 2026-11-12 -- STEAM: the launcher as a non-Steam game, SteamGridDB artwork

A new launcher section, STEAM ([STEAM-INTEGRATION.md](STEAM-INTEGRATION.md)):
it adds or removes the launcher from the Steam library as "Ultimate Mortal
Kombat 3 IOS Decomp" by editing `shortcuts.vdf` (only while Steam is closed,
with a backup, an atomic write and no duplicates), browses SteamGridDB game
38752 with the player's own API key, downloads the originals into
`data/steam-artwork/`, and copies the chosen ones into
`Steam/userdata/<id>/config/grid/` under the shortcut's app id. Steam's
naming and the app id were checked against a shortcut on the project
machine that Steam already shows with its artwork. **Tested:** 10 unit tests
(fake Steam folder, fake SteamGridDB, the real `shortcuts.vdf` round-tripped
read only), and the page in the harness against a copy of that file
(ADD TO STEAM wrote our entry and left the other game byte-identical).
**Not tested yet:** the live SteamGridDB API (it needs Mary's key), the real
Steam client, Linux. Mary asked for it to be automatic: ADD TO STEAM now
picks SteamGridDB's best-scored image of each kind by itself, with the
project's key shipped in the release (`TOOLS/steamgriddb.key`, never
committed). The account list shows the Steam name only, never the id.
With no key at all, ADD TO STEAM uses the game page's own set (the first of
each kind in its Top order, downloaded from SteamGridDB's CDN). Mary's first
try in the test folder: the images downloaded, but the game was not added,
because Steam was still running in the tray and the button stayed disabled.
ADD / REMOVE now close Steam themselves (`-shutdown`), write, and reopen
it, and the page no longer shows the app id. Her second try still did not
add it: her launcher had been opened before the new one was put in
(probably; the code saw her Steam, account and launcher correctly). The
same `steamsync.add` the button calls was then run against her test
folder and her Steam: it closed Steam, wrote the entry (app id
3831288398, backup beside it) and the five pictures, and reopened Steam
in 4.9 s. After Steam's restart, `shortcuts.vdf` still had both entries:
the other game byte-identical, ours with its icon field. **Mary confirmed
it in her library.** The name became "Ultimate Mortal Kombat 3 IOS Decomp"
at her request. An entry under the old spelling is still recognised as
ours, because the name match is case-insensitive. Not yet seen: the
button itself doing it in a freshly opened launcher; Linux. Discord Rich Presence, the third part of the request,
is not started.

### 2026-11-13 -- ONLINE stage 4b: the room

Port, not in the binary ([research/ONLINE-PHASE-PLAN.md](research/ONLINE-PHASE-PLAN.md),
"The room", has the whole design and the phases' checklist). FrontEnd.c
`PortRoomPage` (the room's own page, three columns, the OPTIONS and stage
windows), `PortRoomOwner` (the leader's game: the line, requests, fights'
ends, the next call, the READY clock); `src/runtime/lobby_queue.c` (the
line and the options, pure logic, built inside online_rules.c because the
launchers out there compile a fixed list of files; `tests/lobby_queue_test.c`);
mp_eos.c lobby protocol 2 (`room`, `q`, `go` with two players and a
stage; members' `want`, `res`, `wins`, `vote`; `mplobby_dissolve`,
`mplobby_leave_now` on closing); rollback.c RB_VERSION 3 (the room's stage
in the hello); GameCode.c a tie on time and ROUNDS 1 as kode 0x13;
other.c `port_match_wins` (ROUNDS 5); debug_menu.c `stage_room_thumb`.

Tested with three copies of the game on one PC (ANA the leader, BETO and
CARLA by the key; `UMK3_LOBBY_TEST`, no keys or taps sent), 2026-11-12/13,
Mary watching and playing in the windows:

- the page: the three columns, the top, the stage's picture, the windows
  (screenshots);
- 1 VS 1 / ROTATION, NEXT FIGHT BY ITSELF: ANA vs BETO called by itself,
  CARLA waiting; a draw on time sent both to the back; a fight won (Mary
  played it) turned the line -- the winner stayed, the loser to the back,
  the next call ANA vs CARLA;
- the stage: A VOTE (BETO and CARLA voted the same) -- THE GRAVEYARD,
  level 2, on both; THE LEADER -- THE STREET, level 5, on both, the host
  told it by the guest's hello and no STAGE SELECT;
- the leader's game closed: it left the lobby at once ("left on closing"),
  EOS made BETO the leader, the room went on.

Seen wrong and fixed on the way: READY never reached the others (the
member attributes' read reused one buffer); the select screen locked
after the first fight (pressedPlay left at 1, the summary skipped); the
winner of a one-round fight stood still (fixed as kode 0x13, above); a tie
on time stood still; the host opened STAGE SELECT for the room's stage;
the loser saw CONNECTION LOST after a fight that ended; a call whose
fighter left showed FIGHTING for good (the call is over at once now; CALL
IT OFF is gone); the test aid picked the fighter for a player.

**Known problem, first to look at:** in one test the second fight of a
session -- BETO, who had fought the first, against CARLA -- counted
desyncs (23 by its end). Every first fight of a session had none. Two
fights in one game's run had not been tried before this stage (each
earlier test started the games anew). Something of the first fight is
left in the state rollback hashes; not found yet.

Not seen: ROUNDS 1's FINISH HIM since it is played as kode 0x13, a
series' rematch, the READY clock running out, ASK TO PASS answered,
JOINING ON REQUEST's window in play, MAX STREAK, more than three players.

### 2026-11-12 -- ONLINE stage 4: the rules checked in HELLO

Port, not in the binary ([research/ONLINE-PHASE-PLAN.md](research/ONLINE-PHASE-PLAN.md),
stage 4, has the whole design). `rollback.c` `rb_online_gate`, from
Task_GameInit's state 0 of an online fight, before STAGE SELECT: each side
sends a hello (RB_VERSION 2: version, buttons, netcode, a random number,
the lobby's rules text) and waits for the other's. Other rules, another
version, no answer in a minute or the link gone: no fight -- both go back
to the ONLINE screen with the reason (FrontEnd.c `PortOnlineRefused`).
HOST ADVANTAGE OFF: the side and the level (one of `mpLevelList`'s
fourteen) are drawn from both numbers, the same on both machines;
Character1 / Character2 swapped, `rb_local_p1()` where the game asked
`isParent()` for "this machine is player one" in a fight, the host's STAGE
SELECT not opened, a series counted by player (`rules_series_swap`). The
fighters and level now travel in `RB_PKT_SETUP` (25), which
limeMPGameSpecific.c's processPacket hands to rb_net -- the first test
stalled at the sync without it. `tests/online_rules_test.c` covers the
series by player.

Tested with two copies of the game on one PC (the second
`UMK3_EOS_NEW_DEVICE=1`, its own `UMK3_SAVE_DIR` and `UMK3_PROFILES`; the
select screen's OK tapped by `UMK3_TAPS`), 2026-11-12:

- equal rules, HOST ADVANTAGE ON: the fight started, the host player 1, the
  guest on the host's STAGE SELECT level, `desyncs 0`;
- different rules (`UMK3_HELLO_RULES` on the guest): both logged `NO FIGHT
  -- the rules differ` with both texts, both went back to LOBBIES in the
  lobby with LAS REGLAS NO COINCIDEN: NO HAY PELEA (screenshots);
- HOST ADVANTAGE OFF, four fights: both sides drew the same side and level
  every time (host P1 on 2; guest P1 on 1; guest P1 on 11; host P1 on 0),
  the swapped fights with Character1 / Character2 swapped on both,
  `desyncs 0` on all;
- the other game closed mid-fight: the one left went back to the ONLINE
  screen with CONEXION PERDIDA.

Not seen: an online fight ending by a win and coming back to the lobby
(scripted keys did not land hits; the code is the summary's same way out),
a series with drawn sides between real fights, the classic netcode, an old
game's hello, the gate's minute running out, kick / promote.

**Also in this stage (Mary, watching the test):**

- **One player's touch controls online.** `rb_apply_inputs` sets
  `P2Controls` so the engine reads both players, and DrawControls drew the
  two-players-on-one-device controls (two sticks and rows, this player's in
  the left half -- and hit-tested there). GameCode.c `DrawControls` now lays
  out and draws one player's in GameMode 1; the engine keeps P2Controls.
  Seen: one stick and one row in an online fight. It was so before stage 4.
- **Back to the lobby, not the binary's screens.** An online fight from the
  ONLINE screen ends back in it (FrontEnd.c `PortOnlineBackToLobby`, from
  the summary, FE task 0x28) instead of the summary whose QUIT led to the
  main menu; a lost link goes back to it with the notice CONEXION PERDIDA
  instead of the "connection lost" screen whose button led to the binary's
  searching lobby (FE task 3). The session ends; the host calls the next
  fight from the room.
- The fight's player names (gold plates) are PR #209's, not merged yet.

### 2026-11-12 — CHARACTER VIEWER: roster page, SPECIAL MODELS, mod filter, layers export

Mary asked (in Spanish) for: a SPECIAL MODELS category with the Raiden of
Nightwolf's Friendship; the fighters as a grid of their portraits, each
opening with everything of theirs beside it; a checkbox to see only what a
mod replaces. Then, while it was built: the roster as a page of its own
with a way back, the filter on textures and models, exporting only the
layers shown, and the editor's pages over the whole window.

- **Where the viewer is**: the launcher (`launcher/app/ui/src/lib/sections/mods/ModViewer.svelte`),
  not the game's debug menu.
- **Raiden** is not a file of its own: it is eleven meshes `Raiden001..011`
  (1708 triangles each, texture `RAYDEN_DIFFUSE`) inside
  `NIGHTWOLF_STANDARD.meshset`. `derived.js specialModels` reads every
  fighter's meshset and groups the meshes of 300+ triangles whose texture is
  not the fighter's by texture, leaving out what every file has (`WHITE`
  shells, `HIRESSKELETON`, `ROBOT_SKELETON`, `FROZEN_MANB`) and roster
  skins (`<F>_DIFFUSE`, Sonya's `SONIA DIFF`). Only Raiden's label
  (Friendship) is stated, because Mary said so; the rest are labelled "in
  the fighter's file", named from their meshes. 36 found, plus the
  `ANIMALITY_*` / `FRIENDSHIP_*` meshsets. A group whose meshes are all the
  same size is shown one mesh at a time (FRAME).
- **Mod filter**: `store.svelte.js modNames(layer)` from the mod list's files
  and what each replaces; a texture counts for its `_LOW` / `_LITE`.
- **Layers export**: `fighterDesc(..., { parts: true })` emits one mesh per
  block or per part, the order LAYERS' `b*` / `p*` keys follow; bone
  attachments (`e*`) are not exported, as in EXPORT.
- **Capture aid**: `UMK3_LAUNCHER_PICK` takes `characters/` (the roster page),
  `special/<id>[@frame]` and a leading `~<mod>~` (filter on); the shot
  window opens with `showInactive`. The shot run from the test folder's
  `launcher\bin` found the wrong root (`launcher\bin`) and captured
  nothing; Mary asked to stop the windows and look at it herself.
- Checked in `scripts/ui-harness.js` with the test folder: all of the above.
  Packed into the test folder's `app.asar` (the old one was the 0.4.4 asar;
  no open PR changes the launcher). **Not seen by Mary yet.**


### 2026-11-12 -- ONLINE stage 3: LOBBIES; a second monitor's refresh

**A second monitor.** Mary: the game ran slow on a monitor that is not the
main one. Her main runs at 180 Hz, the others at 60. `plat_refresh_hz`
(win32_gl.c) read `GetDeviceCaps(VREFRESH)` on the window's DC, the main
monitor's, once; Direct3D 12 / Vulkan then kept every frame up three
refreshes (`rgl_swap_interval` 3), 20 frames a second on a 60 Hz monitor.
Now it asks the window's monitor (`MonitorFromWindow` +
`EnumDisplaySettings`; SDL: `SDL_GetWindowDisplayIndex`), and `pace_frame`
(game_main.c) looks twice a second and resets the interval when it changes.
Checked with `UMK3_LOG_PACE=1`, the window moved 60 -> 180 -> 60 Hz: 16.7 ms
between swaps on each.

**LOBBIES** (FrontEnd.c `PortOnlineLobbies`; plan:
[research/ONLINE-PHASE-PLAN.md](research/ONLINE-PHASE-PLAN.md), stage 3).
The list (5 s, REFRESH, ALL / MY RULES), a box for a lobby's name or key,
CREATE LOBBY (name, public / private, 2..8, the rules window in a lobby
mode with HOST ADVANTAGE, debug_menu.c `lobby_rules_open`), the room
(members' banners, key and COPY, READY, LEAVE; the host: EDIT RULES, MAKE
PUBLIC / PRIVATE, FIGHT / KICK / MAKE HOST), invites by a player's code or a
friend's. In mp_eos.c: `mplobby_set_priv`; invites sent as a P2P packet
(`MPLOBBY_INV_KIND`, handed over by mp_net.c) because
`EOS_Lobby_SendInvite` answered `EOS_AccessDenied` under this product's
client policy; a promoted host no longer writes the lobby's name, rules and
key empty; an old call in a lobby is not taken on joining. The members'
looks travel in their `look` attribute (gamecode_stubs.c
`port_online_friend_look` reads them for the portraits).

Checked with two copies of the game on one PC (`UMK3_LOBBY_TEST`, the
second with `UMK3_EOS_NEW_DEVICE=1`, its own save folder and profiles
file): create, join from the list, ready, the call, the select screen and
an online fight (player 1 and 2); invite by code, accepted, the call, the
select screen. Frames from `UMK3_SHOTS`. Not tried: kick, promote, a rules
change in a room. Mary has not played it.

**The online select screen's banners** (Mary): online_ui.c draws both
players with the ONLINE screen's banner (FrontEnd.c `PortSkinBandOf`,
debug_menu.c `ui_player_banner`) on the select and versus screens; seen on
the select screen. The fight's names are PR #209's.

## ONLINE stage 2: the EOS lobby core (2026-11-12)

Port, not in the binary. `mp_eos.c` / `mp_eos.h`, the `mplobby_*` calls
([research/ONLINE-PHASE-PLAN.md](research/ONLINE-PHASE-PLAN.md) stage 2).
One lobby at a time, in the bucket `umk3-lobby`:

- **Create** (2..8 players, public or private), **search** (this
  version's open public lobbies, or the one private lobby with a key; an
  optional exact rules filter), **join by id**, **leave** (the owner alone
  destroys it; an owner with others leaves and EOS promotes one of them),
  **kick**, **promote**.
- The lobby's attributes: `ver` (MPLOBBY_PROTO "1"), `name`, `host`,
  `rules` (online_rules text), `priv`, `key` (six letters and digits, no
  0/O/1/I), `go`. Each member's: `code`, `name`, `look`, `ready`. A private
  lobby is still PUBLICADVERTISED (joining by id needs it searchable) but
  `priv=1` keeps it out of the browser's search; its key finds it.
- What the screen asks for is kept and sent from `mpeos_tick`, one
  UpdateLobby at a time (a failed one tried again after 2 s); the three
  lobby notifications re-read the lobby, its members and their attributes,
  and bump `mplobby_serial` for the screen.
- **The owner hosts**: `mplobby_call(who)` writes `go = "<n>:<EOS user>"`;
  that member's game takes the call (`mplobby_take_call`) and `mpnet_poll`
  connects to the owner with `mpnet_find_eos` -- the JOIN goes straight to
  the owner's EOS user, no code lookup; the owner answers as the code's
  owner and hosts, as in FIND MATCH.

**Tested against the real service**: `tests/eos_lobby_probe.c` (built with
mp_eos.c alone and the SDK; not a ctest) run twice on this PC, the second
as another EOS user (`UMK3_EOS_NEW_DEVICE=1`). Public lobby and private
lobby found by its key, both `PROBE OK` on both sides: create, the
lobby's and the members' attributes seen by the other, ready, the rules
changed by the owner and seen by the member, the call taken, a P2P ping
and pong between them, the member leaving, the owner destroying it. Not
tried yet: kick, promote, the owner leaving with others in (host
migration), a private lobby kept out of a public search, a search with a
rules filter. The game builds and links with it (Windows, Linux compile
of mp_eos.c with and without the SDK); nothing on screen uses it yet --
LOBBIES in the ONLINE screen is stage 3.

## 0.4.5 beta: TRAINING's screen (2026-11-12)

- **Training apart from 2 PLAYER** (Mary). Still GameMode 6 with
  `PortPractice`, but nothing two-player reaches it: `P2Controls` 0 at
  step 43 and in ReadControls (one player's touch layout; the engine gets
  `joy[1]` 0, so player two stands still as before), the pause menu's
  layout rows are player one's, `rules_use_mode` gets 0, and the RULES
  button / key and the DUELO box are not on its select screen.
- **The moves window** (GameCode.c `PortTrainDraw`, after DrawHUD, not
  while paused): left corner under the health bars (y 56), 92 units wide,
  as tall as its rows; the portrait and name as MovesList draws them and
  one section of MovesListTab (or PortKombosRead), icons through
  DrawMoveListEntry -- so with the controls hidden they are the pad's or
  the keys' pictures (PortMovePlayers gives player one alone in
  training).
- **The input column**: right corner, the word GetReal6ButtonJoyBits
  builds for player one each tick (Task_GameMain, not paused, not in the
  round summary): a new line when something is pressed that was not down
  the tick before, else the top line counts on; arrows facing-relative
  (0x800 toward, 0x1000 away), as the moves list writes them.
- **Pause menu**: in training eight rows 40 apart (PAUSE_ROW_PITCH); rows
  7 and 8 cycle MOVES (off / specials / finishers / kombos) and INPUTS ON
  SCREEN; umk3.ini `train_moves=` / `train_inputs=`.
- Checked: built; `--fight 18 3 0` with UMK3_PRACTICE and a scripted pad,
  run from a scratch folder (not Mary's test folder), the window, the
  column and the pad's pictures in a screenshot. Mary asked for it smaller,
  the moves on the other side and clear of the health bar; done, and she
  played it: "ya está perfecto". The list is the iOS game's own (the
  special button S, its 6-button notation), not the arcade's inputs.

## ONLINE phase: the rules block; VS RULES in the local versus (2026-11-12)

The plan and Mary's decisions: [research/ONLINE-PHASE-PLAN.md](research/ONLINE-PHASE-PLAN.md).

- **Rules** (`online_rules.c`, port): ROUNDS a fight 1/3/5 (`WinsNeeded`),
  a SERIES of separate fights (one, best of 3, best of 5), TIME 30/60/99/
  infinite, a VS kode, KOMBO SLIDE, HOST ADVANTAGE (stored; applied with
  the lobbies). Hooks marked in GameCode.c (WinsNeeded, ROUND 5+, coins
  past two, the kode before `preprocessPostloadKode`, the series counted in
  QuitAsWin / QuitAsLose and shown under the clock), logic/other.c
  (`t_clock3` moves a fresh 99 down to the rule's time, from the clock's
  own digits so a rollback does the same; `t_clock4` frozen for infinite)
  and game_main.c (KOMBO SLIDE).
- **VS RULES** (Mary): on the local versus's select screen SELECT (the
  pad's, or the moves key M) opens the rules in the ONLINE look
  (`debug_menu.c` `vs_rules_*`, PortSkin pieces): five rows and ORIGINAL /
  ACCEPT; kept in umk3.ini `vs_rules=`. A line at the bottom left of that
  screen says SELECT: RULES and what they are.
- Checked: `tests/online_rules_test.c` passes (ctest `online_rules`); the
  game builds into the test folder; a scripted versus (`UMK3_TWOUP=1
  UMK3_RULES=r1;b5;m1;t30;k-1;s1;h1 --fight 15 3 0`) showed the clock from
  30 and the fight going on at 2-1 and 2-2. **Not seen**: ROUND 5, the third
  coin, the series line, and the VS RULES window and its hint. A scripted
  capture of the window jumped to screen 27 outside versus and went into
  Arcade's tower in Mary's test folder (she saw it); her saves were not
  written (their times are older). Scripted runs of the menus are not used
  there again; Mary tries the window.
- **Kodes as a checklist** (Mary): the KODES row opens a second window
  where any number are ticked (P1 HALF / QUARTER and P2 HALF / QUARTER
  exclude each other); the text is `r2`, a bit a kode (`k-1` of version 1
  still read). The lowest goes to `*theKode`, the others act where the
  binary reads the kode (`rules_kode_on`): preprocessPostloadKode's three
  flags, the blackout, the plates, both players' handicaps at once.
- **Mary's first try** found the select screen's frame rate falling
  (`begin_2d` without `end_2d` in the window and its hint: the GL matrices
  were never popped) and the hint over player one's COLOR box (moved up).
  Both fixed; **Mary played it again and it works** (2026-11-12): the frame
  rate, the hint, the kodes window.
- **The RULES button** (Mary): the hint is now a button in the select
  screen's top left corner (`vs_rules_button_mouse`, a press that begins on
  it is kept from the game's touch) with the rules under it. A key of its
  own, `PK_RULES` (CONTROLS > KEYBOARD - MENU, VERSUS RULES, `key_rules=`,
  R), and a pad action of its own (17, `pad_rules=` / `p2pad_rules=`,
  SELECT); PK_MOVES no longer opens the window. **Mary played it, it
  works** (2026-11-12).
- **DUELO against the CPU** (Mary): the binary already has it --
  Task_GameInit step 43 sets `AIOn`, and `mk3_init` starts a side whose
  model has bit 7 (`AIOn == 1`: player two) at `t_drone_begin`; the drone
  reads its difficulty from RoundParam+0x0c (0..9), which the debug menu's
  CPU DIFFICULTY already overrides. Port: `PortVsCpu` /
  `PortVsCpuLevel` (GameCode.c, umk3.ini `vs_p2=` / `vs_cpu_level=`); in
  GameMode 6 step 43 sets `AIOn = 1`, `P2Controls = 0` (ReadControls too),
  step 51 the level minus one. FrontEnd.c `p2_slot`: the box left of OK
  (PLAYER 2 / CPU n, arrows for the level, a pad's tap steps the levels
  then back to a person); player two's START (`PortP2Join`: the second
  pad's, the keypad's pause key) joins and is kept from pressing OK that
  frame. With the CPU player one picks both, as in training. A replay
  keeps it in setup word 17's bits 8.. (training stays bit 0, so the
  format and older replays are unchanged). **Mary played it, it works**
  (2026-11-12).

## 0.4.4 beta (2026-11-12)

- **Released** on Mary's word ("todo listo"): she confirmed the Lost
  Treasures each fight their own opponents (with UNLOCK EVERYTHING), chose
  ENHANCED, saw WHAT'S NEW; the game's FRIENDS works for her.

- **Mary in the test folder**: she chose ENHANCED at the first start
  (`preset=enhanced`) and saw WHAT'S NEW (`seen_version=0.4.4`); the game's
  ONLINE > FRIENDS works for her (a friend's banner and RETAR).
- **First start: YOUR ACCOUNT** (Mary): after the preset, a player with no
  account, while the server answers, is offered one -- ACCOUNT's own form
  (`ProfAccount.svelte`, `compact`: make one first, log in, recover; the
  recovery code shown; no e-mail, recovery or delete boxes) in a window,
  with PLAY WITHOUT AN ACCOUNT. Once only (`account_asked=1`).
- **The launcher's FRIENDS as the game's** (Mary's screenshot of ONLINE >
  FRIENDS): the heading bar FRIENDS (n) with + ADD FRIEND (which opens the
  code and the search), and every friend, request and invite as a banner
  (`FriendBanner.svelte`): their gradient from the server's `look`
  (icon|colour|L/D/C|colour2|angle|outfit, the fields friends.txt hands the
  game), their fighter out of its left end, the name in the heading face,
  CHALLENGE / RETAR and the rest on dark steel plates. Nothing changed in
  what the buttons do.
- Checked: `npm run ui`, `node --test` (23 pass); both seen in the UI
  harness (`UMK3_HARNESS_FIRST=1` for the first start's windows,
  `UMK3_HARNESS_ACCOUNT=1` for sample friends; the harness has no
  fighters' pictures). Packed into the test folder; not seen in Electron.

- **Shao Kahn's Lost Treasures** (a GitHub report: every treasure was a
  fight against Shao Kahn; on the device each has its own line-up).
  `GameInit_LoadABit` (armv7 `0x2b940`), step 43, has a `GameMode == 5`
  block at `0x2db2a..0x2e038` that the transcription did not have, so mode
  5 kept the `Character2 = 0x19` FE_Task_Select_Character gives it. Read
  instruction by instruction, slots resolved in `symbols.txt`
  (`0xf3814` TreasurePlayed, `0xf3544` Character2, `0xf37fc` Character1,
  `0xf3584` TowerRand, `0x10ded0` theKode):
  - 2: `Character2 = PLAYER2MODEL = 0x18` (Motaro);
  - 5: `i = (limeRand() & 3) * 22 + (limeRand() & 7)`; both fighters from
    `TowerRand[i]`, `[i + 1]`, `AIOn = 2` (both CPU);
  - 6: the opponent `TowerRand[(r1 & 3) * 22 + (r2 & 7) + 1]`, `theKode = 1`;
  - 7, 8, 9: `IsEndurance = 1`, so the four draws and InitEnduranceMatch's
    queues (`0x2d9a4`);
  - 10: `Character2 = PLAYER2MODEL = 0x17` (Noob Saibot).
  Also: the endurance path goes on at `0x2ba44`, not straight to `return
  0` as transcribed -- RoundParam+0x3c is cleared and the tower's last
  stage sets it. Checked: the oracle (`recomp.py --func
  __Z17GameInit_LoadABitl`) built, but factdiff did not finish on this
  function in 25 minutes, so the check is the reading above; built into
  the test folder; **not played** -- needs Mary's treasures (or a save
  with them) to see each line-up.
- **A click moved the fighter with the on-screen controls hidden** (README's
  known problem). `DrawControls` returns early with `hide_controls=1` but
  ReadControls still hit-tested every touch (the mouse is a finger)
  against the invisible layout. ReadControls (port lines, marked) now
  skips the dial and the touch scan for both players when they are
  hidden; keys and pads go on as before. The pause corners are a
  different path and are untouched. Built; not played.
- **Debug menu: UNLOCK EVERYTHING** (MENUS page, UNLOCKS; Mary, to test the
  treasures): the four hidden fighters' flags, `TreasureGained[0..9]` and
  `EndingsGained[0..22]` set to 1 (the value the game writes for "won"),
  then `Write_SaveData` with GameMode lent as 0 (it writes nothing in
  other modes). The log says `debug menu: everything unlocked`. Port only
  (debug_menu.c). Built into the test folder (its strings in the exe);
  not tried yet.
- **Launcher** (Mary's request): a new umk3.ini gets the primary screen's
  largest listed resolution, its aspect, borderless, `hide_controls=1`
  (`ini.fitScreen`; the default `hideControls` is now true). The first
  start asks ORIGINAL (960x640 3:2, touch controls, iPhone textures, no
  ENHANCED LIGHTING) or ENHANCED (largest resolution borderless, no touch
  controls, ENHANCED LIGHTING with Direct3D 12 / Vulkan, `max` textures),
  or KEEP MY SETTINGS when the folder had a umk3.ini (`preset=`,
  `ini.applyPreset`, `FirstRun.svelte`). WHAT'S NEW
  (`lib/whatsnew.json`) shows once per version (`seen_version=`) and from
  UPDATES. Checked: `node --test` (25, two new), both windows seen in the
  UI harness; packed into the test folder's app.asar as 0.4.4-beta. Not
  seen in Electron by Claude, not tried by Mary.

## 0.4.3 beta (2026-11-07)

- The replay player drawn with the ONLINE skin (`dbg_replay_draw`,
  loading, hint), STAGE SELECT's list up to five rows with no scrolling,
  and the Esc settings menu's black box (0.4.2's icon frame drawn in
  engine pixels) replaced by the player banner (`ui_profile_banner`).
  Claude checked all three by screenshot; Mary tried them in the test
  folder and asked for the release.

## 0.4.2 beta (2026-11-07)

- Released: the launcher renewal and PROFILE rebuild (below), the shared
  Player Banner, the icon as the favourite, Esc's PROFILE page gone, and
  STAGE SELECT drawn in the ONLINE skin (`debug_menu.c` stage_menu_draw +
  FrontEnd.c `PortSkin*`), with animations. Claude captured both STAGE
  SELECT views (`UMK3_STAGE_PREVIEW`) and every launcher section; Mary
  approved the launcher. STAGE SELECT has not been played through by Mary
  in a real VS / online pick before release.

## Launcher renewal, PROFILE rebuilt, one fighter (2026-11-07)

- Mary's brief "Renovación visual integral del launcher", then her notes as
  it went: darker, bluish metal, dark fantasy; PROFILE redone; the banner's
  colour the gradient's; that banner on the ONLINE screen too; icon and
  favourite one; the fighter chosen in a window over a darkened screen;
  Esc's PROFILE page gone; the MOD MANAGER tidied, all its functions kept.
- Theme: `theme/materials.css` (generated by `ui/gen_materials.py`),
  `theme/tokens.css` (palette), `theme/base.css` (headings, inputs,
  buttons, tabs, scrollbars). Components: Page (frame + inner scroller),
  SecHead, SubNav (one row), Arrow, CmdBar, Desc, TitleBar, ProfileBadge,
  MainMenu, Backdrop; new PlayerBanner, FighterPicker, `lib/fighters.js`.
- Not changed: any IPC, account or friends call, the gradient picker's
  logic or presets, the game's online logic. `--t` (the text unit the
  comments in tokens.css name) has never been defined, so every size
  written in it falls back to the inherited size; left as it was, the new
  pieces size in `--u`.
- Seen: Claude captured every section before and after with the capture aid
  (`WORK/launcher-shots/before`, `after`). The game built in the test
  folder with the ONLINE banner and the one-fighter change; Mary has not
  yet seen them in the game.

## ONLINE: metal banners, last polish (2026-11-07)

- A fifth texture, the sheen (`OnMakeSheen`, `OnSheen`): each pixel white
  or black with its strength as alpha, so over any colour it reads as metal
  and keeps the colour -- the Player Banner's gradient (`OnBand`), the
  buttons. `OnGoldBar` relief, lit chosen buttons, engraved `OnRule`,
  `OnPale`/`OnDim` brighter, the editor windows' fills black and their old
  blue frames bronze/gold. COMING SOON (`PortOnlineLater`) lists TAG TEAM,
  SIMUL and KING OF THE HILL.
- Mary's rule: every section keeps its UMK3 stage; the finish is laid over
  the stages, never replacing them.
- Built into the test folder; not seen on screen by Claude.

## ONLINE: materials (2026-11-07)

- Mary's brief "PULIDO VISUAL FINAL DEL MENU EN LINEA" (Deception /
  Armageddon: aged gold, bronze, black steel, stone, deep red; layout
  approved, untouched).
- `limeTextureFromRGBA` (draw_gl.c; a stub in lime_platform.c's headless
  half): a texture made in memory, cached by key like a file's.
- FrontEnd.c makes four textures on the first ONLINE frame (`OnTexture`):
  a metal bar (`OnMakeMetal`: lip, groove, engraved line, brushing,
  tarnish, scratches; also turned on its side for uprights), stone
  (`OnMakeStone`, tiling), and an ornament sheet (`OnMakeOrn`: a corner
  bracket, a sigil, a chevron, a stud -- original shapes, not the series'
  dragon). Tinted by `OnMat` into gold, bronze, steel, red, black steel.
  Used by `OnPanel`, `OnGoldBar`, `OnRule`, `OnHeading`, `OnButton`,
  `OnStatus`, the title bar and the backdrop. `OnText` draws a shadow.
- Built into the test folder; Claude has not seen it on screen (Mary uses
  the computer; no scripted clicks). The brief arrived cut at its point 8
  (the Player Banner: keep it as it is), which is untouched.

## ONLINE skin, a stage per section, the menus' click (2026-11-07)

- **Skin** (FrontEnd.c): only the drawing helpers changed -- `OnPanel`
  (black, gold frame, flared top: `OnGoldBar`), `OnRule` (a fine gold
  line), `OnHeading` (a dark pill edged in gold), `OnButton` (black edged
  in gold, MAIN oxblood, gold words under the mouse), the title bar (gold
  bars, end caps, gold arrows), the palette (`OnWhite` bone, `OnPale`
  silver, `OnDim` stone, `OnAmber` aged gold). Layout untouched. The
  references Claude could open: MK9 Gearworks (fightersgeneration), MK11
  (daanishsyed.com), MKA's Armory (mortalkombatwarehouse), MK3's stages
  (fightersgeneration); Sprung Studios' page did not load; then Mary's
  screenshots of MK Deception / Armageddon's online screens, which the
  skin follows. Unused now: `OnBrushed`, `OnBevel`, `OnRivet` (kept for the
  pieces that still call them).
- **Stages**: `PortOnlineBackdrop` draws the section's CS_BG sheet
  (CS_BG2, CS_BG, CS_BG1, CS_BG4; HOME the select screen's own), loaded
  on entering ONLINE and freed when leaving it or when a fight starts.
- **Menu clicks**: `port_menu_clicks` (game_main.c, umk3.ini
  `menu_clicks=`, the settings menu's AUDIO); `limePlaySound` skips
  `SFXHandle[26]`, the one sound every menu press plays.
- Built into the test folder; not yet seen by Mary. A test run of Claude's
  clicked in Mary's browser once (the game's window did not come to the
  front): scripted clicks are not used while she is at the computer.

## 0.4.1 beta (2026-11-07) — the ONLINE screen's finish

Released as `v0.4.1-beta` (PRs 196 and 197): the skin after MK Deception /
Armageddon, a UMK3 stage per section, steel Player Banners under the
player's gradient, AUDIO > MENU CLICK SOUND. Mary approved the look in her
test folder; she has not played fights on it.

## 0.4.0 beta (2026-11-06) — the new ONLINE screen

Released as `v0.4.0-beta` (PRs 192, 193 and 194 merged): the ONLINE
redesign's stages 1-2 with PROFILE (MY PROFILE, friends, requests), Player
Banners and the gradient window; updates that always recompile; the
intros' ambient occlusion. The gradient window (FrontEnd.c
`PortGradWindow`, `PortColourPicker`) replaced the detailed in-panel editor
Mary asked for and then turned down; its CSS is read by `OnParseCss`
(what the launcher's picker takes, strictly). Mary heard two tunes once on
entering ONLINE from the banner; the log shows one (MainMenu.mp3), and two
games were open then -- not reproduced.

## MY PROFILE: the detailed gradient editor (2026-11-06)

Audit: the launcher's GradientPicker.svelte (a dial 0..359, FROM / TO,
presets, the CSS `linear-gradient(<deg>, #from, #to)` or one colour, COPY,
CLEAR) is already ported to the game's settings menu (settings_menu.c
`gp_*`, `plat_ui_gradient`); both write profiles.ini's colour, dark (C),
color2 and angle, which the launcher syncs with the account. MY PROFILE
(FrontEnd.c `PortOnlineMe`) now has, in its panel: `OnTextBox` kinds
TB_HEX / TB_NUM / TB_CSS; FROM / TO hex boxes applied live
(`OnParseHex`); the angle by 5 and typed, with a dial; `PortGradPresets`
(Mary's ten); ADVANCED replacing the rows while open: `OnParseCss` takes
what syncFromValue takes, strictly (anything else is refused and said),
`OnGradCss` writes the CSS as gp_state does (light and dark as their top
and bottom colours at 180 degrees). DEFAULT sets only the gradient
(colour 3A8EE6, light). Persistence is profiles.ini, as before; nothing
new. Checked: built; the editor and ADVANCED drawn at 1920x1080; Mary
pressed its buttons in the test window (the log's "online ui: button"
lines). Not checked by Claude: typing a hex and a CSS, the pad.

## ONLINE: PROFILE, players online, EDIT PROFILE, the session left open (2026-11-06)

- **Sections**: `OS_HOME, OS_PROFILE, OS_LOBBIES, OS_QUICK, OS_PARTY`;
  PROFILE's pages `PS_ME, PS_FRIENDS, PS_IN, PS_OUT` (FrontEnd.c).
- **friends.txt** (main.js `writeGameFriends`) now also has
  `incoming|...` and `outgoing|...` lines; gamecode_stubs.c gives each entry
  a kind (0 friend, 1 fight invite, 2 request received, 3 request sent).
  An older game reads the new lines as friends: update both together.
- **Orders from the game** (online_invite.txt, main.js `gameAsked`): `add`,
  `accept` (POST /v1/friends), `reject`, `cancel`, `remove` (DELETE
  /v1/friends), `find CODE` (GET /v1/users, answered in online_find.txt as
  `CODE|name|look|state`), `rename NAME` (account.rename, answered in
  online_result.txt). Nothing new on the server.
- **MY PROFILE** edits a copy of struct profile (`PortDraft`); SAVE writes
  profiles.ini and, for a new name, waits for the server's answer (the old
  name back if taken). The draft's banner is the picture code "*" for
  online_ui.c (`PortOnlineDraftLook`); the gallery's fighters are "#n".
  The favourite is profiles.ini's ninth field (`fav`, "-" none) in
  profiles.c and lib/profiles.js; it never touches the icon.
- **Notices**: requests and invites seen are kept by key in
  online_seen.txt (gamecode_stubs.c `port_online_seen_*`).
- **Players online**: mp_eos.c makes a second lobby per game in the bucket
  `umk3-online` while the ONLINE screen is open and counts that bucket's
  lobbies every 15 s (`mpeos_players`, max 200). Checked on one PC: the
  count showed 0 right after the login (before the lobby was made); not
  yet checked with two machines.
- **Esc / AUDIO / VIDEO refused after ONLINE**: BACK pops the screen
  deferred, so it ran a few frames more and `startMP()` opened the session
  again; settings_menu.c's `online_now()` then refused. FE_Task_Online now
  keeps `PortOnlineLeaving` (reset when a frame is missed, PortTick from
  game_main.c) and ends the session on the way out. The debug menu is
  refused and closed while `mpnet_session_exists()`.
- **Main menu**: `PortMainBanner` (FrontEnd.c, after FE_Task_Main_Menu in
  the dispatcher) replaces set_menu_badge's badge; OPTIONS' fourth entry
  EDIT PROFILE calls `PortOnlineOpenProfile`.
- Each press of the screen's buttons is logged ("online ui: button N").
- Not checked yet: the requests with a second account, the rename's
  answer, the gallery and the editor with the pad.

## ONLINE screen: the visual redesign, Player Banners, the stats load (2026-11-06)

Mary's brief: commercial Xbox 360 / PS3-era look, profiles as console
player cards, gradients and depth; then Player Banners (the fighter as a
transparent PNG out of a horizontal banner) with the profile's own gradient
over the whole banner, and HOME's profile with statistics.

- **Drawing**: `limeFillRectGrad` (draw_gl.c; counted headless in
  lime_menu.c), a quad with a colour at each corner. FrontEnd.c's
  `OnPanel`, `OnButton` (BT_NORMAL / BT_MAIN / BT_OFF; state 1 mouse, 2 keys
  or pad, 3 pressed, from `OnArea`), `OnBand`, `OnCard`, `OnStatus`,
  `OnHeading`. The profile's gradient (`OnProfileSky`) is the sky of
  `prof_icon_rgba` (profiles.c): the custom one with an angle along CSS's
  gradient line corner to corner, the others top -> middle -> bottom; both
  linear, so corner colours reproduce it exactly.
- **The fighters**: `prof_art_rgba` (profiles.c) gives the VERSUS art alone,
  256 square with its alpha (the second outfit's via `alt_art`).
  FrontEnd.c lists what to draw (`PortOnlinePicCode/Px/Kind`) and
  online_ui.c draws it over the frame with `ui_picture_at` (debug_menu.c,
  now any width and height).
- **Stats**: the binary has one block at 0x00183c84 (`_Stats`); the port had
  two, `Stats` (counted, saved by Write_Stats) and `Stats_` (filled by
  Load_Stats, read by nothing), so every start began at zero. Load_Stats
  and the per-character play counter (GameCode.c) now use `Stats`.
  Checked: after the fix HOME shows BEST WIN STREAK 7 from Mary's save,
  0 before.
- **Invites**: DECLINE writes "drop CODE" to online_invite.txt; main.js
  drops it on the server as it does a JOIN's.
- No presence on the server, so no on line / off line for friends; the
  only states shown are real ones (inviting you, invite sent, this
  player's connection). No registration date exists anywhere the game can
  read, so it is not shown. Friends' statistics are not on the server.
- Checked by running the game (Mary's permission) at 1920x1080: every
  section, mouse, keys. Not checked: 4:3, 21:9, a pad, two machines. The
  Xbox Live Dashboard reference (gamereactor.eu) answers 404.

## ONLINE redesign, stage 2: sections and HOME (2026-11-06)

`FE_Task_Online` (FrontEnd.c) is drawn again, all of it the front end's own
drawing: `limeFillRect` panels and the game's font, laid out in the menu's
units across the whole screen (`OnX`/`OnY`, not `FE_X`, which sends x <= 90
and >= 390 to the screen's edges on wide screens). Each button is
`OnArea`: TouchAreaWH's test in those units plus `PortNavTarget`, so
pad_nav.c drives it; a click is a release after a press inside. The mouse's
place, pressed or not, is `PortMouseX/Y` (game_main.c) for the hover, ignored
while the pad's highlight shows (`PortNavHover`). The code box listens only
after a click (`PortOnlineListening` starts at 0: while it listens
game_main.c gives the keys to it, so it could not stay on by default with
the keys moving between sections). online_ui.c draws this player's badge at
`PortOnlineMePx` and the friends' at `PortOnlineFrPx`; the old box outline is
gone. Rows: six (badge slots 1..6). Mary confirmed the plan's questions:
Combo Slide is KOMBO SLIDE, EOS Lobbies for lobbies/Quick Match/party, and
the special modes' rules (the VS kodes) go in the lobby rules.

Checked by running the game in the test folder (`--screen 51`, Mary's
permission) with clicks and keys sent from PowerShell and screenshots at
1920x1080: the six sections, the hover, the sliding bar, typing
AB12-CD34-EF56, Esc, the arrows and Enter. A first build lost the Spanish
accents (escapes written through a shell heredoc came out as raw bytes);
fixed and checked (CÓDIGO, RÁPIDA). Not checked: 4:3 and 21:9, a pad, a
real search between two machines.
## Updates always reach the player (2026-11-06)

Mary: players who updated from the launcher did not get the update's
changes. `lib/update.js` apply.ps1 now stops what still runs from the
folder after its wait (launcher\bin's processes and `umk3-*` in the root)
before copying, and on success deletes `build\obj` / `build\obj64` and
writes `update\needs-build` (apply.sh: the same, `kill -9` after its
minute). `main.js` exits with `app.exit(0)` after killing the game it
started. `update.needsBuild` makes `startGame` and `replays:play` answer
`{ rebuild: true }`; the page (`rebuildAfterUpdate`, app.svelte.js) goes to
BUILD and compiles; a successful `build:start` deletes the mark.
`afterUpdate` also compiles when only the mark is there (the launcher opened
by hand). Checked: launcher tests (21 pass, a new one for the mark); the
generated apply.ps1 parses with PowerShell's parser; in the test folder,
with `update\needs-build` written, the new launcher compiled on opening and
removed it. Not checked: a real update from GitHub with the forced close.
## Unreleased (after 0.3.1b)

Built in Mary's test folder; she played it on Direct3D 12 and confirmed the fix.

- **AMBIENT OCCLUSION in the intros, again**: the stage's occlusion was
  still painted over the fighters in some intros (Mary: Motaro on the
  balcony). In those intros the fighters are drawn blended, and the
  occlusion's depth pass skips blended draws, so the fighters' pixels read
  the occlusion of the wall behind them (the diagnostic log said
  `fighters' draws 1 (blended 1, ...)`). The fighters are now a layer of
  their own: the depth pass marks them in the alpha channel, the occlusion
  pass and the blur only mix samples of the same layer, and a fighter's
  pixel only takes the fighters' occlusion -- none at all when the fighter
  is not in the depth (`rgl_ff.c` `ao_passes`, `shaders/ff.frag`,
  `shaders/ff.hlsl`). `tests/rgl_test.c`: OpenGL passes; Vulkan and
  Direct3D 12 fail the same 5 shadow checks as before this change (checked
  against a build of main).

## ONLINE menu redesign, stage 1: audit (2026-11-06)

Mary asked for a full redesign of the ONLINE menu (HOME, FRIENDS,
INVITATIONS, LOBBIES, QUICK MATCH, PARTY; lobby rules; matchmaking). Stage 1
is a read of what exists, in
[research/ONLINE-MENU-AUDIT.md](research/ONLINE-MENU-AUDIT.md). No code
changed. Findings worth knowing without reading it all:

- There are no lobbies or matchmaking today: the EOS lobby is a 2-member
  directory entry named after the player's code, which nobody joins.
- Best of 1/3/5 is `WinsNeeded` 1/2/3 (GameCode.c, Task_GameInit); the
  round banners stop at "ROUND 4", so Best of 5 needs a fifth.
- Combo Slide is the port's KOMBO SLIDE (issue #114), forced to the
  original's rule online today (`game_main.c`).
- The binary's VS kodes (table at 0x00176c04: blocking off, throws off, dark
  kombat, power handicaps...) are the rules the engine already has.
- With rollback the host has no frame advantage; it has player 1's side and
  the stage. The frame advantage exists only with `UMK3_NETCODE=classic`.
- A version or setup mismatch is only logged (`rollback.c`), never blocks.
- Two of Mary's reference links return 404 (gamereactor, postimg 1f0w4wn3).

## 0.3.1b beta (2026-11-06) — frame time and LOW LATENCY

Published 2026-11-06 as the GitHub pre-release `v0.3.1-beta.b`: the fix
below and the two entries after it (no plain 0.3.1 was published). Played
by Mary in her test folder (Direct3D 12).

- **AMBIENT OCCLUSION in the intros**: the occlusion of the stage was
  painted over the fighter (Mary: Ermac in the graveyard). The intros clear
  the depth before drawing the fighters, so they stand in front of the
  stage whatever is nearer; the occlusion's depth pass skipped that clear,
  so where a piece of the stage was nearer than the fighter, the depth was
  the stage's and so was the occlusion. The pass now keeps the clear
  (`rgl_ff.c`, `ao_passes`; the log says `ambient occlusion: a depth clear
  between the scene's draws, kept`, seen in Mary's run). Also guarded, not
  seen: a fighter with a projection or viewport of his own goes into the
  depth from his own draws, each placed by its viewport.

## LOW LATENCY, Sindel's smooth idle, the moves list's mod portrait (2026-11-06, after 0.3.0)

- **Input latency** (port): the frame loop already polls the window's
  messages, reads the pads and runs the tick in one go after
  `pace_frame()`'s sleep, so nothing queues on the input side. What queued
  was the present: Direct3D 12 let DXGI hold up to three (its default
  frame latency; `wait_gpu` waits for the GPU, not the display), Vulkan's
  FIFO up to images - 1. `rgl_low_latency` (`low_latency=1`, settings menu,
  launcher): `rgl_d3d12.c` makes the swap chain with
  `DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT` (kept through
  `ResizeBuffers`), `SetMaximumFrameLatency(1)` (3 when off) and, with
  VSYNC, waits on the latency object after `Present`; `rgl_vk.c` enables
  `VK_KHR_present_id` + `VK_KHR_present_wait` when both are listed (falls
  back to the plain device if creation refuses them) and waits for the
  last present of a frame; `sdl_gl.c` adds `glFinish` after the swap. The
  swap now returns at the refresh on all three, which is what
  `pace_frame()` assumes. Design: `docs/research/INPUT-LATENCY.md`.
- **SMOOTH ANIMATIONS, Sindel's idle**: `port_smooth_pose` (GameCode.c) no
  longer applies `IsLiaProblem` (0x0005ba98). Its frames are, from
  `framelists/sindelframes.txt`, 241 LIWALK1, 248 LIWALK8, 249 LIWALK9,
  257 LIASTANCE1, 261 LIASTANCE5. A diagnostic run on Mary's replay showed
  101 of 132 changes blended, none refused, after the change. Mary: the
  idle and the walk look right.
- **Moves list portrait**: `load_picture` (draw_gl.c) asks
  `mods_find_texture` first for `Textures/` pictures, as `load_rgba` does.
  `PortMvPreloadPortraits` (GameCode.c) loads both fighters' at the end of
  Task_GameInit, before `DeleteLoadingScreenTexture`; the slow-frame line
  showed 42-100 ms on the first open with HD NINJAS' 1080x1080 PNGs.
- Seen in the same logs, not changed: opening the settings menu took
  ~150 ms over two frames (Mary reports it gone in 0.3.1b; nothing was
  changed for it, cause unknown); one 931 ms tick in a fight with nothing
  logged around it.

## After 0.3.0: frames back under 16.7 ms (2026-11-06)

Mary saw stutters in SMOOTH ANIMATIONS (Sindel) and drops in fps: fights
ran 17-19 ms a frame, and every frame past 16.7 ms runs two ticks, which
the frame blending shows. Two costs of ENHANCED LIGHTING cut
(`rgl_ff.c`): smooth normals are no longer summed every frame for a mesh
past 20,000 triangles (SMOOTH MODELS' level 2: Sindel 60,000) -- the
shaders take each face's from the derivatives, the same on so dense a
mesh; and the point lights' shadows send each cube face only the
triangles it sees, not the fighters six times a light.

## 0.3.0 beta (2026-11-06) — ENHANCED LIGHTING

Published 2026-11-06 as the GitHub pre-release `v0.3.0-beta`. Played by
Mary in her test folder through every step below (Direct3D 12); Vulkan
built and run by the same code, OpenGL without any of it.

**ENHANCED LIGHTING** (Vulkan and DirectX 12; `rt_shadows=1`, the GRAPHICS
page and the launcher), everything in the entries below since 0.2.1:
real-time shadows; relief and specular on every texture, the game's and a
pack's; mipmaps; every glow a coloured light, the two strongest casting
the fighters' shadows; each stage lit by its sky; per-stage lighting files
(`lighting/<scene>.ini`); emissive materials; AMBIENT OCCLUSION (on/off).
Also: PVRTC's block grid smoothed (every renderer); every fighter's
KOMBOS in the moves list; the launcher no longer drops the game's own
settings.

Lighting files ship for Kahn's Kave, The Rooftop, The Bridge, The Bell
Tower, Jade's Desert, The Graveyard, The Balcony and The Temple; the rest
are lit as measured.

## Since the last entry: AO over everything, emissive materials, The Temple and The Balcony (2026-11-06)

- **AMBIENT OCCLUSION** fixed and made visible. Mary's debug views (the
  debug menu's AMBIENT OCCLUSION VIEW: the occlusion after and before the
  blur, the depth, the normals, the final contribution) showed the depth
  and normals right and the occlusion all but empty: the radius was given
  in world units, but the occlusion works in the camera's, which the
  game's view scales about 5x -- it was a fifth of what it meant. Now
  converted by the view's own scale (`ao_radius` 0.6 world units); HBAO
  takes at least four directions (two left most pixels blind); the
  result is squared; it is applied last, over the dynamic lights and the
  fighters' light, a fighter as much as the stage. One on/off option in
  the menu and the launcher (`ao=` still picks Crytek/Alchemy by hand).
- **Emissive materials**: the game's fullbright meshes and a stage file's
  `emissive=` ones are drawn self-lit (no shadow, occlusion or tint) and
  each lights its surroundings in its texture's colour (`rgl_ff.c`, the
  `lime_port_mesh_fullbright` hook). Kahn's Kave's lava and fires.
- **Specular maps** were already there, made from each texture as the
  relief is.
- **The Temple**: `relief=1.6` (a new key), its four braziers warm on the
  fighters (the middle two with shadows), the openings behind its arches a
  cool green. **The Balcony**: its torches stronger.
- **The startup stall** (the GPU seconds on the first frame: the driver
  finishing the shader): the HLSL loops are no longer unrolled, the DXBC
  38% smaller. Shorter; may not be gone.
- Jade's Desert (warm daylight) and The Graveyard (night, moonlight)
  lighting files; The Bell Tower's windows are the night sky.

## AMBIENT OCCLUSION; The Bridge's and The Bell Tower's lighting (2026-11-06, after 0.2.1)

Part of ENHANCED LIGHTING (Vulkan, Direct3D 12). Mary played it: no lag
once made cheaper.

- **AMBIENT OCCLUSION** (`umk3.ini ao=0..3`, the settings menu's AMBIENT
  OCCLUSION row: off, Crytek SSAO, HBAO, Alchemy AO; HBAO by default),
  after `research/AMBIENT-OCCLUSION.md`, written from the papers. Each
  flush (`rgl_ff.c` `ao_passes`): the scene's distance into a target at
  half the 3D resolution -- the stage's held opaque draws, and the
  fighters from their base meshes (the triangles held for the key light's
  map; sending the smoothed ones again cost ~3 ms a frame, Mary saw the
  drop) -- then a full-screen occlusion pass and a 5x5 blur that keeps to
  its own depth. Every lit draw darkens its own colour by it (never the
  dynamic lights'), a fighter by 70%, less where the map's shadow already
  is, never below 0.40. Keys: `ao_radius` (1.0), `ao_intensity` (1.8),
  `ao_bias`, `ao_samples` (8), `ao_blur`, `ao_scale` (0.5), `ao_floor`.
  The backends got a fourth texture, the screen map (`screen_map`: Vulkan
  binding 4, D3D12 t3); the light block carries the projection, the
  viewport and the settings.
- **The Bridge**: its sky (`skyplane`) and far skyline (`4`) without
  relief: on the painted clouds it looked lumpy.
- **The Bell Tower**: light the colour of its picture, not its sky (warm
  amber), the night sky's cool blue through its three windows, and a warm
  light on the wooden floor from above.
- **The startup freeze** came back (3.6 s in one present before the main
  menu, all in running the frame's commands, no pipeline made). The D3D12
  diagnostic now splits it into the texture uploads since the last
  present (count, lists, MB, time run and waited for, time releasing).
  Not fixed yet.

## Each stage's sky, lighting files, smoother PVRTC (2026-11-06, after 0.2.1)

Part of ENHANCED LIGHTING unless said. Mary played each step: The Rooftop
reddish, Kahn's Kave toned down, the select screen back to normal, the
sky's grid gone.

- **Each stage's light from its own sky** (Mary: The Rooftop's red sky).
  The stage's far draws give its sky's colour, each weighed by its size
  times its saturation squared, so the dominant hue wins over a grey
  skyline (`rgl_ff.c` `sky_note`, `sky_build`). It tints everything the
  lights reach (stage and fighters alike), the hue at white's brightness
  mixed in at 0.80 from above and 85% of that from below; a grey sky adds
  nothing. Only while a stage's `_LEVEL_SCENE` is loaded
  (`lime_port_meshset_event`): the select screen's fighters came back red.
- **A dark stage lights its fighters slightly** (Mary: 0.1-0.2): up to
  0.15 of their texture's colour as the stage's mean brightness falls
  from 0.08 to 0.04 (linear).
- **Lighting files per stage**: `lighting/<scene>.ini` beside the game
  (shipped in `launcher/lighting/`, copied at extraction and in the
  release; `README.txt` has the keys): `sky_strength`, `sky_color`,
  `fighter_lift`, `glow_power`, `no_relief=<meshes>`, and up to 8
  `[light]`s (point, spot, directional) placed in the world or anchored to
  a stage mesh by name -- RenderMesh.c names each mesh as it is drawn
  (`lime_port_mesh_name`), and the log lists them with their places as a
  stage loads. `shadows=1` gives a file's point light the fighters'
  shadows ahead of the glows. Kahn's Kave: sky at 0.45, fighters' light
  0.15, a warm light at the lava, a spot on the throne. The Rooftop: sky
  at 1.5, its backdrop and swirl without relief.
- **The fighters react more to the glows' colours** as they near them:
  their response 90% (was 60%), and the falloff softer (1 + 4x^2).
- **PVRTC's block grid smoothed** (all renderers, with or without
  ENHANCED LIGHTING): Mary saw a grid of lines in The Rooftop's sky; it is
  `ROOFTOP_BACKDROP.pvr`'s own 4x4 compression blocks. At decode,
  `lime/pvr.c` `pvr_deblock` blurs (binomial 5x5) where a 5x5 window's
  colour range is under 10/255, fading out by 26: gradients only, never an
  edge.
- **The startup freeze** Mary saw (a 2.5-5 s present before the main
  menu, three runs) did not come back; `rgl_d3d12.c` prints a
  `d3d12 slow present:` breakdown and any pipeline compiled in play,
  should it.

## The other 11 fighters' kombos in the moves list (2026-11-06, after 0.2.1)

Mary played it: works.

- **The "entry kinds" 0x6 / 0xc were not kinds.** The low byte of an
  entry's first word is the input window in frames: `t_comb0` (0x00032c90)
  reads it with `ldrb` as the length and waits `n * 3 / 2` frames for the
  next button. Every tree uses 6, 9 or 0xc. With that check dropped, all
  23 fighters' trees decode.
- **Two real special cases**, both from the binary: `+4 == 0x1111` means
  +0x14 is a routine, not a list (`t_comb2`, 0x00032958); the walk ends the
  string there (only Sonya and Nightwolf have one, and both have their own
  section 3). A list that leads back to one already on the path (Sub-Zero's
  `ct_sz_elbow3`) ends the string too.
- **Duplicates:** a list can hold one button twice (Mileena's U+ kombos;
  combo_scan_a11 takes the first, the port's UP rule reaches the second).
  Rows are compared after mapping to the atlas codes and shown once, which
  also merges HP/LP rows on the 5-button layout.
- `PortKomboFromEngine` (Cyrax only) is gone: every fighter whose
  `MovesListTab` entry has `rows3 = 0` uses the trees. At most 8 rows
  (Kabal), which fits `PORT_KOMBO_ROWS`.

## Cyrax's kombos in the moves list (2026-11-06, after 0.2.1)

Mary played it: works.

- **Cause:** `MovesListTab[8]` (0x0010d918 + 8 * 52) has `rows3 = 0`, as in
  the binary, so `PortMvAllPage` drew "-". 12 of the 23 entries have no
  section 3. The table, `Cyrax_Moves5/6` and his GameText ids
  (0x1e2-0x1ee, 0x2f7-0x303) were checked against the binary and
  `english_text.dat`: all match.
- **Fix:** `PortKombosRead` (GameCode.c, port) walks the engine's kombo
  trees: `ochar_elbow_combos[c]` (0x001663fc, the list after a landed high
  punch, `t_do_elbow`) and `ochar_knee_combos[c]` (0x0016645c, high kick,
  `t_do_knee`), the 0x18-byte entries `combo_scan_a11` walks (+0 bit 15 ends
  a list, low bits 9; +4 animation >> 8; +8 low byte the button in
  `last_switch_ram` order, 0 HP 1 LP 2 BL 3 HK 4 LK 5 RUN; +0x14 the next
  list when > 0x100). Each path is one kombo. The button order was checked
  against the trees of Sonya, Jax, Jade and Scorpion, whose kombos the
  binary's lists do print: same buttons, same order. Animation 0x15 on a
  kick (`ct_*_roundh*`) is shown as B+HK, as those lists print it; the scan
  itself reads buttons only.
- Cyrax (`ct_cyrax_*`, 0x1660e4-0x1661a4): HP HP LP; HP HP HK HP HK HK;
  HK HK B+HK. Only Cyrax is switched on (`PortKomboFromEngine`); other
  fighters' trees hold entries of kind 0x6 and 0xc (and Sub-Zero's loops),
  not decoded, and a walk that meets one shows "-" rather than a guess.

## DYNAMIC LIGHTS' shadows, phase 5 (2026-11-06, after 0.2.1)

Mary played it: everything looks right, though the change is subtle.

- The two strongest point lights (power times reach) cast the fighters'
  shadows all round, as a cube map: six views a little over 90 degrees
  (tan 1.05, so a filter does not run off a face) into 512-texel tiles of
  one target, three across and two rows a light (`rgl_ff.c`
  `point_shadows`). Only the fighters cast, on the stage and the other
  fighter; a fighter skips his own texels. The texel is the key light's
  (packed depth + caster id), so the same shader mode writes it.
- The shaders (`point_shadow`) pick the face the point lies most along,
  turn its depth back into a distance, and take nine taps kept inside the
  tile.
- Backends: a third texture (`shadow_map2`: Vulkan binding 3, D3D12 t2).
- The log says `dynamic lights: point shadows on` the first time.

## DYNAMIC LIGHTS, phases 1-2 (2026-11-06, after 0.2.1)

Part of ENHANCED LIGHTING (Vulkan and Direct3D 12). Mary played it: "se ve
bien".

- **Every glow is a light.** Each additive draw of the scene (a fireball, a
  glow, sparks, a teleport) becomes a point light of its own colour where it
  is: the texture's mean colour (`tex_avg`, measured at upload) times the
  draw's vertex colour. Draws close together are merged, up to 16
  (`rgl_ff.c` `emit_note`, `lights_build`). Radius 6x the draw's size,
  2.5-12 units; power 2.5. The log prints a `dynamic lights:` line every
  600 flushes with the count, the first light's place, radius and colour.
- **Per pixel, on the stage and the fighters**, added over the game's own
  light (Blinn-Phong in linear light, a smooth window to 0 at the radius,
  spot cones by smoothstep); a stage with no glows looks as before. Spot
  and directional lights are in the shader and the block but nothing places
  them yet (a stage's lighting file, phase 4).
- **Normals.** The stage's are the `.meshset`'s own: the 12 bytes the loader
  skipped after u, v are unit normals matching the faces (checked over the
  stage and fighter files). Kept outside the engine heap, keyed by the
  mesh's vertex block (`RenderMesh.c` `pn_keep`), sent with
  `glNormalPointer` only while ENHANCED LIGHTING is on
  (`lime_port_dyn_normals`), so the GL-trace tests see the original calls.
  The fighters' light is baked per frame, so their smooth normals are made
  from their triangles in `rgl_ff.c` `tris_indexed` (a mirrored fighter's
  winding flipped by the matrix's determinant).
- **Renderer**: `rgl_vtx` gained the world normal and position (68 bytes);
  `rgl_frag` gained `lit`; the light block (`rgl_light_block`, 1088 bytes)
  is a dynamic uniform buffer in a ring in Vulkan and a root CBV in the
  upload buffer in Direct3D 12 (`lights` backend call).

Not yet: shadows from these lights (phase 5), each stage's sky colour,
lighting files per stage and fighter, OpenGL
([research/DYNAMIC-LIGHTING.md](research/DYNAMIC-LIGHTING.md)).

## ENHANCED LIGHTING (2026-11-06, after 0.2.1)

REAL-TIME SHADOWS became **ENHANCED LIGHTING** (the same `rt_shadows=1`
in umk3.ini, so a setting already on stays on), Vulkan and Direct3D 12.
Mary saw it in her test folder: the stage relief, the far textures without
moire, and the backdrop with no seams. Not yet played as a whole.

- **Relief on every texture** (Mary, after NormalmapGenerator and DK's GTA
  SA normal map plugin): the shader takes each texture as its own normal
  map as it draws -- its brightness a height, its Sobel slopes the tilt,
  plus the slopes two mip levels down for the large shapes -- the game's
  textures and a pack's alike, with nothing to prepare. Each texture's mean
  slope is measured once at upload (`rgl_ff.c` `tex_bump`) so a flat iPhone
  texture and a busy HD one come out at the same depth; a flat colour gets
  none. The stage at 1.5, a fighter's skin at 0.15 (their light is painted
  in). Not on what adds light (glows, sparks).
- **Specular** (Blinn-Phong, after the stackgl lighting walkthrough): a
  glint where a bump turns to the light, its specular map the texture's own
  (bright and grey shines; dark or strongly coloured does not); and the
  relief and the glint worked in linear light (gamma 2.2).
- Both in **the texture's own space**, lit from a light fixed there: a
  first version took the normal from each triangle's flat face and shaded
  every face on its own, a seam at each edge (Mary saw them in a backdrop).
- **Mipmaps on every 3D texture** (Mary: a far building broke into moire):
  the levels are made for every texture, and the 3D scene samples them
  trilinear and 16x anisotropic though the game asked for none. Not a
  texture changed in place (its levels would be stale).
- **The launcher kept losing the game's own settings** (Mary: "the
  launcher's settings are not saved"): every change there rewrote
  umk3.ini from the keys it knows, dropping the ones only the game writes
  (`p2key_pause`, `p2key_moves`, `p2key_ok`, `replay_scale`). `lib/ini.js`
  `save` now keeps every line it does not write.
- `rgl_frag` gained `bump` (20 bytes of push / root constants); the
  shaders were rebuilt with `shaders/build.py`.

Next: real-time dynamic lighting (point and spot lights, their shadows, on
the stage and the fighters), planned in
[research/DYNAMIC-LIGHTING.md](research/DYNAMIC-LIGHTING.md).

## Settings in one order, pause menu, corner buttons (2026-11-05, released in 0.2.1)

- **The game's panel** (FrontEnd.c `PortControlsPanel`, settings_menu.c
  `g_framed`): VIDEO SETTINGS (`set_menu_open_video`, every category but
  AUDIO) and AUDIO SETTINGS (`set_menu_open_audio`, from the SETTINGS
  screen's one AUDIO tile, which replaces `drawPage2x2BigForSettings`' two
  volume tiles) turn into each other with L1 / R1. `framed_columns` lays the
  rows out in columns of FR_COL (15) that start at a heading; two at a time,
  the pair with the selection, and a scroll bar beside them. A bar row
  (`"\003"`) is drawn as a well with a red-to-gold fill there too, its text
  in ASCII (the font has no degree sign).
- **Bars** (ui_alert.c): the label and the value on the row's upper part,
  the well under them from UI_BAR_X0 0.04 to UI_BAR_X1 0.96;
  `ui_geo_bar` takes the row's lower half only.
- **Pause menu** (GameCode.c, the six rows): with `PortHideControls` rows 3
  to 6 are MOVES LIST (`GamePaused = 2`), BUTTON SETUP, AUDIO SETTINGS and
  VIDEO SETTINGS. Online they do not open (`online_now`).
- **`corner_buttons=`** (`port_corner_buttons`, game_main.c, outside the
  save states): DrawHUD skips INFO and PAUSE; `TogglePauseMenu` ignores a
  touch unless `hud_keys` made it (`PortKeyTap`, 8 frames).
- **Moves list:** two pages (`MoveListPage ^= 1`), this side's fighter then
  the other's; the header is `PortMvPortrait` (IPAD<NAME>PORTRAIT.PNG via
  `lime_load_res_picture`, draw_gl.c, outside the game's memory), the name
  in gold, `P1 / 5 BUTTONS`. `PortMvText` and `PortMvSpacing` shrink what
  does not fit a column. Checked at 4:3, 16:9 and 21:9.
- **Invites:** `port_online_tell_pending` (gamecode_stubs.c) is 1 while
  online_invite.txt is there; once the launcher has taken it, SENT ends a
  second later.
- **Launcher:** SECTIONS has no `controls`; GFX_TABS ends in `ctl`, which
  shows SecControls (`embedded`, `Page bare`); left / right walk CONTROLS'
  own pages first. ini.js `cornerButtons`.
- **docs/SUBZERO-ICE-BALL.md:** how Sub-Zero's Ice Ball is programmed, from
  `t_do_sz_forward_zap` to `t_r_freeze`.
- Not checked by script: the launcher's new SETTINGS (Mary), the stage
  list's scroll bar.

## Online after 0.2.0, stale objects, moves list (2026-11-05, released in 0.2.1)

- **Rollback off:** Mary's online logs since the 11:33 builds had
  `savestate: arena full at 1043940768 bytes; save states off` at tick 3 one
  boot in two, then `rollback: NO SNAPSHOTS`, 0 rollbacks and hundreds of
  holds. The 84 sheets read ahead (draw_gl.c `pf_work`) decode at once, and
  their decoders' malloc (runtime/lime, a state file) was the arena's, whose
  power-of-two classes never merge. `st_heap_this_thread` (savestate.c, a
  `__thread` flag) sends those threads to the C heap. Six boots: no arena
  full.
- **Desyncs:** every hash check (one a second) had differed since Mary's
  30 October fights, against the same Windows player; on 29 October none
  did. Two games on one PC over the LAN (`--screen online`,
  `UMK3_ONLINE_FIND`, scripted keys; the guest in a folder of its own) gave
  0 desyncs over 3,600 frames, and a recorded fight replays the same 1,714
  ticks in another process: the game is deterministic on one build. The
  likely cause is the other player's build: compile.js kept an object when
  no source in its .d was newer, and an update's sources carry the
  release's dates, so after an update their exe mixed versions (the same
  player's later build failed on `rb_sound_ok`, defined in a new
  rollback.c their old rollback.o lacked). compile.js now writes a .stamp
  beside each object, every dependency's mtime and size, and keeps the
  object only on an exact match; a failed link deletes the .rsp files.
  Tested: a changed rollback.c dated 2020 is compiled again.
  `-ffp-contract=off` for all, and `-mcpu=x86_64` on Linux, where zig took
  the host CPU (AVX2, FMA) without a `-target`; Windows' `-target` was
  already the baseline. Not yet confirmed by an online fight between two
  machines.
- **Settings menu online:** `set_menu_toggle` / `set_menu_open_controls`
  refuse to open while `GameMode == 1` or an online session exists.
- **`--screen 51`** (the launcher's invites) read as -1: `parse_screen`
  allowed numbers below DBG_SCREENS (51) only.
- **Moves list:** `MovesList` (GameCode.c) page 0 is `PortMvAllPage`: three
  columns, sections 1 and 2 of `MovesListTab` and the third section
  (`rows3`, the kombos, after the other two in the same table; named KOMBO
  1..n), each entry centred by measuring it first (`PortMvMeasure`,
  `PortMvScale` in `DrawMoveListEntry`). Pages 1-3 are the basic moves; the
  original's two section pages (`DrawCharacterPage`) are no longer reached.
  Checked with Sonya and Jax at 1920x1080.
- Not found: "the X button over START when joining" (Mary); no screen
  showed it in the scripted LAN runs. Possibly the broken `--screen 51`.

## KOMBO SLIDE, AUDIO, the profiler (2026-11-05, released in 0.2.0)

- **KOMBO SLIDE** (`port_kombo_slide`, kombo_slide=): `PortNoKomboSlide`
  (mkreact.c, set by game_main.c each tick, offline outside replays only)
  makes `t_ccp3` take the plain pop instead of `t_separate_us`, and
  `away_x_vel` (other.c) drop a hit's push once the punch count (field4c)
  is 2 or more. `kombo push:` lines in the log. Mary, Liu Kang: works.
- **AUDIO**: `port_music_pct` / `port_sfx_pct` (lime_menu.c) over the
  game's own volumes; the bar rows (`"\003" + 000..100 + text`, drawn by
  ui_alert.c, `ui_geo_bar` / `ui_bar_value` in debug_menu.c, the well
  UI_BAR_X0..X1 of the row); SOUND OUTPUT and GRAPHICS CARD rows
  (`plat_audio_names`, `rgl_gpu_names`), at the next start. Launcher:
  GRAPHICS > AUDIO (AudioSliders.svelte), music_volume= / sfx_volume=.
- `UMK3_PROFILE=1` (win32_gl.c): the game's thread sampled every ms; a
  slow frame's commonest places as exe offsets in the log.

## Frame drops, load times, devices (2026-11-05, released in 0.2.0)

Mary: the frame drops other players see in fatalities and hits, the load
times, the renderers, the Steam Deck controls; then her three performance
briefs. Measured in scripted fights on her PC (`UMK3_ARCADE=0,0` so a
`--fight` has a FINISH HIM; `UMK3_DBG_KEY="600:0;1100:0"` two KOs;
`UMK3_DBG_FIN="1000:2"`). The audit and the roadmap: [PERFORMANCE-AUDIT.md](PERFORMANCE-AUDIT.md).

- **The hits' drops were the session log.** `open_session_log` set stdout
  unbuffered: every printf a disk write, ~4 ms; a hit prints its sounds and
  voices. Now a 64 KB buffer, flushed once a frame and first thing in
  `on_crash`. Before: 485-578 slow frames in a fight; after: 6.
- **SMOOTH MODELS stencils** (`umk3_subsurf.c` `umk_subsurf_make_stencils`):
  the surface and the correction pass's vertex points are linear in the
  welded control points; probed with a distance-2 colouring of the faces'
  one-ring supports (27-34 colours, three per probe), checked against the
  two syncs on a pose of its own (3.0e-7 relative) and dropped if it does
  not match. Built on the build thread (13-30 ms); dropped and rebuilt with
  `umk_subsurf_set_sharp`. `port_tick_unseen`: catch-up ticks draw plain.
  `port_smooth_wait`: a fight's second frame waits for the builds the first
  started.
- **Boot** (`draw_gl.c` read-ahead): `umk3-preload.txt` (sheets over 15 ms)
  decoded on up to 8 threads; `lime_par_for` runs a second caller's job
  alone; **the save-state arena's allocator has a lock** (`savestate.c`):
  `runtime/lime` is a state file, its decoders' malloc is the arena's, and
  unguarded the boot crashed 4 times in 5. A C-heap free skips the lock
  (the smoothing builds free thousands).
- `no_power_throttling` (win32_gl.c): EcoQoS off for the process.
- **Buttons** (`game_main.c`): the launcher's `buttons=` is applied once at
  boot; after that a change from the game's own menus is the layout and is
  written to umk3.ini (`port_ini_put_buttons`, settings_menu.c).
  `port_buttons_set` sets `Player1NumButtons` too (not online).
- **Babality** (GameCode.c, after `ArcadePosTo3dPos` in the fighters' draw):
  checked against armv7 `_t_turn_into_a_baby` 0x4fe40 and
  `_ArcadePosTo3dPos` 0x1c464 instruction by instruction, and the baby
  frames' boxes (`_FrameInfo` 0x10df1c; `_FrameInfo2` is all zero and never
  written) byte by byte: the binary places the baby at floor less its arcade
  sprite's height (44 Sub-Zero/Scorpion/Kano ... 60 Sindel). Drawn lower by
  (h - 44) / 64; the logic keeps the binary's position. Port, not in the
  binary.
- **Devices**: `gpu=` (rgl_front.c `rgl_gpu_match`; rgl_d3d12.c orders the
  adapters by name match then dedicated memory; rgl_vk.c +10 for a match;
  `NvOptimusEnablement` / `AmdPowerXpressRequestHighPerformance` for OpenGL),
  `audio_device=` (win32_audio.c waveOut by name, sdl_audio.c
  `SDL_OpenAudioDevice`), `--list-gpus` / `--list-audio` ("gpu<TAB>name",
  "audio<TAB>name"); the launcher's GRAPHICS > VIDEO lists them.
- Debug menu MODE / CPU DIFFICULTY (`dbg_fight_mode`, `port_cpu_difficulty`
  over `RoundParam[3]` in `Task_GameInit`); `UMK3_CPU_DIFF` for scripts.
- Checked: `tests/rgl_test.c` on OpenGL, Vulkan and Direct3D 12 (0 failed);
  `tools/ci_compile_linux.py` (85 of 85); 8 boots in a row without a crash.
- **Not checked:** the Steam Deck itself; the fights' remaining 1-tick
  spikes at a round's start (100-500 ms) vary from run to run with the test
  window in the background -- Mary to look in front.

## FRIENDS in the game's ONLINE menu (2026-10-31, released in 0.1.23)

Mary: the invites belong in the game's ONLINE menu, with the friends' names
and icons, and JOIN there. Played: works.

- **Launcher** (main.js): `writeGameFriends` writes `friends.txt` beside
  umk3.ini with every `pollFriends` answer ("invite|CODE|name|look",
  "friend|CODE|name|look"; removed for a guest); `gameAsked` reads the
  game's `online_invite.txt` every two seconds while it runs ("invite CODE"
  -> `POST /v1/invite`, "join CODE" -> `DELETE /v1/invite`).
- **Server** (private repo 3fdcda8): the friends' and invites' rows carry
  `look`, the synced profile's fields after the name. `deploy.cmd`: the
  tests, then `wrangler deploy`.
- **Game:** gamecode_stubs.c `port_online_friend` / `_look` / `_tell`;
  FrontEnd.c `PortOnlineFriends` (four rows, invites first; INVITE writes
  "invite", JOIN writes "join" and finds the code as FIND MATCH);
  online_ui.c draws each row's badge (slots 1..4; `ui_badge_at` now has 8).

## 0.1.22: invites, friend requests, the late press's sounds, mods' bones online (2026-10-31, released in 0.1.22)

Mary: a friend's name was not found; she wanted notices of requests,
REMOVE EMAIL and the recovery code in a window; Nightwolf "mute, only air"
when he hits; the guest's screen black after an online fight.

- **Not found:** the friend's account had no `pcode` / `pname` (his
  launcher predates 0.1.21, `claim()` never ran). The Worker now takes both
  from every `PUT /v1/progress` (`adoptProfile`), and migrates the database
  itself on the first request after a deploy (`migrate()`: columns,
  tables, then the profile of every account that lacks one). Private repo,
  commit a536d7c; no migration is run by hand any more.
- **Recovery code:** kept sealed (`accounts.recovery_seal`), `GET/POST
  /v1/recovery`; the launcher shows it in its own window (main.js,
  `recoveryWindow`). Accounts older than this have none: a new one for the
  password.
- **Requests:** `pollFriends` (main.js) every minute; `account:requests`
  sets `app.frIn` (the red dot, MainMenu and SubNav `dot`).
- **"Nightwolf mute":** an online fight, Nightwolf the other player's. His
  attack voice (voice group 2, sounds 119/120, Dfatt1/2) was asked for 32
  times and played 0: the frame that brought his late press only ever ran
  inside a rollback, and `limePlaySound` skipped every sound while
  `rb_quiet`. `rb_sound_ok` (rollback.c) keeps the sounds each frame played;
  a frame run again plays the new ones. His character sound 1 (`st_indian`
  row 1) is "" in the binary too (0x17a7cc), left as it is.
- **Desyncs:** Mary's 2026-10-30 fight: 78 desyncs; the day before, none.
  Her Sonya mod has a `.bones` (KEEP PROPORTIONS). `mods_online` already kept
  `.bones` out, but the menu's Sonya was loaded with it and the fight reused
  her. `port_skin_bones_online` (skin_mats.c, from `mods_online(1)`) puts the
  game's offsets back and drops the root height. The guest's black screen
  is likely this (the two machines ended different fights); not confirmed
  online yet.
- **The guest's STAGE SELECT:** the guest waited in `Task_GameInit`
  (`rb_host_level`) with nothing drawn. The host sends the stage it shows
  (`PORT_PKT_STAGE` 24, six frames apart, debug_menu.c `st_tell_guest`);
  the guest draws the same window without buttons (`stage_menu_watch_draw`,
  game_main.c) and waits on while packets come (two seconds without one
  ends it).
- **Invites:** the Worker's `invites` table (`POST/DELETE /v1/invite`,
  `invites` in `GET /v1/friends`, three minutes, friends only; private repo
  3c44d13). main.js `startGame`: `--screen 51` for both, `UMK3_ONLINE_FIND`
  for the one who joins; a game already running reads `online_join.txt`
  (gamecode_stubs.c `port_online_join_code`, FrontEnd.c FE_Task_Online).
  `pollFriends` every 15 s.
- **FPS:** fights froze 250 to 900 ms as SMOOTH MODELS' mesh arrived:
  `adopt` ran `umk_subsurf_set_sharp` (a full CCG sync) on the game's
  thread. It runs in `build` now. Stages' first-frame events still pause
  (STREET up to 1.3 s), not looked into.
- **Loading:** the first menu took 6.5 s; a mod's model was baked again at
  every load (`port_bake_lighting`, kept now by skin file, its time logged).
  The launcher's `init` asks for glyphs, logo and hero at once.
- **Not tried online with two players.** Published at Mary's request.

## 0.1.21: friends, live leaderboards, no help from the debug menu (2026-10-31, released in 0.1.21)

Mary asked for friends (found by profile name or by a code tied to the
account), unique profile names, the scores sent as soon as a run ends
(a friend's run had not shown until he closed the game), new profile names
shown on the boards, a run with the debug menu's help left off the boards,
and ACCOUNT and FRIENDS moved into PROFILE. She played it and confirmed.

- **Server** (private repo, commit bbb83a4; migration `0002_friends`,
  applied to the live database). `accounts.pcode` / `pname`, unique
  (`pname` under NOCASE). `PUT /v1/profile {code, name}`: the code is stored
  once and returned after; a taken one is `code_taken`; a taken name leaves
  the stored one and answers `taken`. `GET /v1/users?q=` (the code exactly,
  or a name prefix of 2+ characters, 10 rows). `GET/POST/DELETE
  /v1/friends`: a row is "src asked dst", both rows are a friendship. The
  boards show `COALESCE(pname, scores.name)`.
- **Launcher** (`lib/account.js`). `claim()` after every pull and after the
  game: sends the profile's id and name; takes the stored code back into
  profiles.ini; a `code_taken` (two accounts on one PC) gets a new id; a
  taken name goes back to the stored one. `rename()` from PROFILE's name
  field (on change). `friends`, `findPlayers`, `addFriend`, `removeFriend`.
  `live()` every 10 s while the game runs (`main.js`, `stepAside`):
  `flushScores` then `boards`, written to `leaderboards.txt.tmp` and renamed.
  UI: `SecProfile.svelte` with `PROF_TABS` (PROFILE, ACCOUNT, FRIENDS;
  `ProfAccount.svelte`, `ProfFriends.svelte`); the conflict at PLAY opens
  PROFILE > ACCOUNT.
- **Game** (Port). `gamecode_stubs.c`: `mayhem_load` reads
  `leaderboards.txt` again when its time or size changed; a post with
  `PortDbgTainted` set is dropped (and logged). `game_main.c`:
  `PortDbgTainted` set by any debug request but SAVE STATE, by `fight_key`,
  and in a fight while INFINITE HEALTH, FREEZE CLOCK or another speed is on
  (`dbg_taint_watch`, each frame); cleared when `GameMode` changes and when a
  run starts (a Karnage fight; Survival's first, `SurvivalStage == 0`).
- **Checked:** Worker tests (profile, search, friends, board names);
  launcher tests (20 pass); Mary in game and launcher.

## 0.1.20: the game's leaderboards on the account server (2026-10-31, released in 0.1.20)

Mary asked for the leaderboards back, now that accounts exist; then for the
profile name instead of the account's, the frame fixed on wide screens and
the gamepad handled as ACHIEVEMENTS does. She played it and confirmed.

- **Game** (`gamecode_stubs.c`, Port, not in the binary). The front end's
  calls into EA's Mayhem stay where they were; their answers now come from
  two files beside umk3.ini that the launcher carries to and from the
  server. `leaderboards.txt` (`user=<profile name>`, `board=<key>`, then
  `<name>|<score>` rows, best first, 100 at most) makes
  `EASDK_ConnectedToNetwork` 1; without it (a GUEST) it is 0 as before, and
  `FE_Task_Select_Leaderboard` shows its own no-internet modal.
  `EASOC_MayhemPostStatWithData` (called by the Karnage and Survival
  summaries with `shaokahn_med` / `survival_easy`) appends
  `<key> <score>` to `scores.txt` and places the score in the board in
  memory. `EASOC_MayhemGetLeaderBoard` calls
  `FE_DrawLeaderBoardEntriesCallback` once a row (ranks 1..8 on the page)
  and returns the page's row count -- 7 for a full last page, since every
  period but 5 enables Next for any full page. `game_main.c` hands the
  folder over with `mayhem_set_dir(g_ini_path)`.
- **Front end** (`FrontEnd.c`, Port). `FE_Task_LeaderboardsSK` and
  `FE_Task_Leaderboards`: the `FEBits3` frame is `FE_W(468) + PortFEExtraX`
  wide, as in `FE_Task_Achievements` (the callback puts the score 60 in from
  the screen's right edge, which fell outside a 468-wide frame on 16:9); with
  `PortHideControls` no buttons, `PortMovesTurn` for the pages,
  `PortPagesExit` to leave and `PortPagesLine` for the hints.
- **Launcher** (`lib/account.js`, `main.js`). `boards()` before PLAY
  (`/v1/scores/<key>?limit=100`, both boards; a guest's file deleted, an
  offline one kept); `flushScores()` when the game exits, before the
  progress push, the best per board posted with the profile's name; what
  fails stays in `scores.txt`. Log-out and deleting the account delete
  `leaderboards.txt`. Both files are git-ignored.
- **Server** (private repo, commit 856237c): `scores.name` (migration
  `0001_scores_name`, applied to the live database), the profile name the
  boards show, the username when there is none.
- **Checked:** Worker tests; launcher tests (20 pass); boards / flushScores
  against the live server with a throwaway account (posted, best kept,
  deleted with the account); Mary in game: boards, profile name, frame,
  gamepad.

## 0.1.19: MULTIPLAYER over LAN, accounts and cloud progress (2026-10-30, released in 0.1.19)

Mary asked for accounts (username, password, optional email, a recovery
code, hashed and encrypted secrets, progress synced across devices, the way
back to leaderboards), a GUEST mode without leaderboards, a warning against
personal emails and reused passwords, and PLAY > MULTIPLAYER working again
as ONLINE does but over the LAN alone, Radmin VPN included. She played all
of it in her test folder and confirmed.

- **MULTIPLAYER** (Port, not in the binary). `FE_Task_Multiplayer`
  (0x0001782c) is the iPhone's Bluetooth lobby; its peer list came from
  `getNumberOfPeers` / `getPeerNumber` / `connectToPeer`
  (limeMPGameSpecific.c, 0x000afbcc / 0x000afac4 / 0x000afbfc), which
  returned nothing. The PLAY menu now calls `mpnet_set_lan_only(1)` before
  `startMP` for MULTIPLAYER and `0` for ONLINE. In LAN-only mode
  `mpnet_session_create` (mp_net.c) skips EOS; each game broadcasts a
  `K_HELLO` with its profile every second and lists who it hears (dropped
  after 3.5 s of silence); `connectToPeer` asks that game by its code with
  the usual `K_JOIN`, also sent straight to the address it was heard from.
  From there it is the online fight (GameMode 1, rollback). Every broadcast
  (HELLO and JOIN, ONLINE's too) now goes to 255.255.255.255 **and** to each
  adapter's own broadcast address (`SIO_GET_INTERFACE_LIST` on Windows,
  `getifaddrs` on Linux): Windows sends the limited broadcast down one
  adapter only, which missed Radmin VPN's 26.0.0.0/8.
- **Accounts** (launcher only; the game is unchanged). `lib/account.js`
  talks to a Cloudflare Worker + D1 database at
  `https://umk3-accounts.umk3-accounts.workers.dev`, whose code is in
  Mary's private repository (MaryNCRT-Universal-Game-Services,
  `umk3-accounts/`; she asked for the server to stay out of this public
  one). Server side: PBKDF2-SHA256 (100,000 rounds, 16-byte salt) sealed with
  AES-GCM under a Worker secret for passwords and recovery codes; AES-GCM
  for emails; SHA-256 of session tokens; a 15-minute lock after ten wrong
  passwords; limits per IP; every account-bound route takes the account
  from the session, never from the request. Client side: `account.ini`
  (git-ignored, never packed) keeps the user, the session token sealed by
  Electron's safeStorage, and the last synced version and hash; no
  password. Synced: the `profile=` line of profiles.ini and the save files
  `savedata`, `achievementsdata`, `statsdata`, `survival`, `towerdata`,
  `unclaimedtreasure*`. `pull` before PLAY, `push` when the game exits;
  conflicts (both changed) are settled on the ACCOUNT page, the replaced
  side copied to `save/backup/<date>/`.
- **Checked:** the Worker's own tests (every route, against node:sqlite
  standing in for D1); the launcher client against that server on one
  machine with two simulated PCs (upload, download with the profile id,
  conflict, resolution, guest refused by the leaderboards, no password in
  account.ini); the deployed server with a throwaway account (made, email
  sealed and read back, progress uploaded, deleted). Mary: account, sync
  and MULTIPLAYER in her test folder.
- **Not done (then):** the game's own leaderboards; done on 2026-10-31,
  section above.

## 0.1.18: Noob Saibot on the roster, EXPORT ALL, settings by category (2026-10-30, released in 0.1.18)

Mary asked for five things; all played in her test folder and confirmed.

- **Noob Saibot.** `SetupLockedCharacters` (FrontEnd.c) already sets
  `CharacterAvailable[23] = 2`; `CS_Layout` / `CS_Layout2` (0x00101630,
  0x001016a0) just have no cell for 23. `drawCharacterSelection` now writes
  23 into the empty cell [3][6] when `port_noob_saibot` (umk3.ini
  `noob_saibot=`, read in game_main.c, written by the launcher's ini.js and
  the Esc menu) is on and `GameMode` is neither 1 (online: both grids must
  match) nor 2 (the one-character mode), and -1 otherwise. Port, not in the
  binary.
- **Online and character mods.** No code change: `mods_online(1)`
  (runtime/mods.c, from `rb_online_begin`, classic netcode included) puts
  every data.ini word back and serves only models and textures. The
  CHARACTER EDITOR's note (`edOnline`) said the opposite and now says this.
- **Esc menu categories** (settings_menu.c): `PAGE_VIDEO`, `PAGE_GFX`,
  `PAGE_TEX`, `PAGE_GAME` instead of one GRAPHICS page; the game's own video
  panel (`g_framed`) still shows them all on one page. GAME holds the
  interface rows and NOOB SAIBOT ON THE ROSTER.
- **Resolutions** sorted by width then height in `k_res` (settings_menu.c),
  `RES` (lib/ini.js, app.svelte.js); the ini stores width and height, so
  saved settings keep their size.
- **TEXTURES: EXPORT ALL** (ModTextures.svelte `exportMany`): the shown
  fighter's or stage's textures, or the whole group's, 16 at a time through
  `exportSave`.
- Also looked at, nothing changed: Mary's replay
  `20261030-185205_sonya_vs_smoke.umkr`, where human Smoke (CPU) only hit
  Sonya at FINISH HER and raised his arms. `t_drone_execute_fatality`
  (0x000707cc) offers mercy only with `H[0] > 0 && H[1] > 0` (both won a
  round; this fight was 2-0), else picks fatality 1 or 2 on a coin toss;
  `_ochar_fatalities2[22]` is `t_non_violent_finish`, a plain hit. The
  original's behaviour.

## 0.1.17: kombos that share a start, CHARACTER EDITOR KOMBOS (2026-10-30, released in 0.1.17)

Mary: Mileena's HK, HK, D, F + LK and HK, HK, U + LK, U + HK start alike and
the game always gives the first.

- **Traced to the binary.** `combo_scan_a11` (0x326d8) walks the 0x18-byte
  entries of the next list and stops at the first whose button (word 2's
  low byte, a switch id) was pressed; the stick is not read.
  `ct_mileena_knee3` (0x1659dc) holds two entries, both switch 4 (LK): the
  first goes on to `ct_mileena_dummy1`, the second to `ct_mileena_knee4`,
  which no input reaches. A scan of the 114 `ct_*` lists finds the same in
  `ct_tusk_knee3`, `ct_sonya_roundh`, `ct_swat_knee2`, `ct_kano_post_elbow2`
  and `ct_sonya_elbow3`. The original behaves so; nothing was mistranscribed.
- **Port rule** (`mkcombo.c`, marked in the code): on a match, with up held
  (the stick word `joystick_in_a0_px` reads, bit 1), the next entry of the
  list with the same button is taken. No proc field is touched; without up
  the scan is the binary's.
- **Switch ids**, from `_swtab` (0x16f10c) and checked against known kombos
  (Liu Kang HP, HP, BL, LK, LK, HK, LK; Jax HP, HP, BL, LP, HP): HP 0, LP 1,
  BL 2, HK 3, LK 4; 6 to 9 the stick.
- **CHARACTER EDITOR → KOMBOS** (`ModEditor.svelte`): from
  `ochar_elbow_combos` (HP starter) and `ochar_knee_combos` (HK starter),
  every path through the lists, a list running on into the next table in
  address order as the binary's does (`ct_swat_knee2` continues in
  `ct_swat_elbow2`). Each hit's button (word 2, low byte) and strike (word
  4, bits 8+, an index into `combo_strike_table`) go to `data.ini`. The
  strike's damage is shown, not edited: the `stk_combo*` rows are shared by
  every fighter. Checked against all 24 fighters with a script over
  `build/logic_tables.c`.
- **Played by Mary** in her test folder: both work.

## 0.1.16: MOD HUB (2026-10-30, released in 0.1.16)

Mary asked for a hub inside the launcher where players download the mods
that she and her collaborators publish, installed into `mods\` and
updatable.

- **Storage:** the public repository MaryNCRT/UMK3-IOS-Mod-Hub. `index.json`
  on `main` lists each mod (id, folder, name, author, version, category,
  description, thumbnail, url, size, sha256); its files are a `.zip`
  attached to the release `<id>-v<version>` (HD NINJAS is ~920 MB, past
  git's 100 MB limit; a release file may be 2 GB). Its `publish.js` zips a
  mod folder, creates the release with `gh` and writes the entry; its README
  says how collaborators publish. Published: HD NINJAS, Sonya Blade MKX,
  Rain (from Mary's test folder).
- **Launcher:** `lib/hub.js` reads the index (an entry whose download is not
  a release of that repository is dropped), downloads with
  `lib/update.js`'s `download()` (SHA-256 checked), unpacks it itself
  (zlib, each file CRC-checked: Linux's GNU tar cannot read a zip, which
  the PR's Linux CI caught),
  replaces `mods\<folder>` and adds it to `mods.ini` on, at the top (an
  update keeps its place and on/off). What came from the hub is kept in
  `mods\hub.json` (id, folder, version); UPDATE shows when the index's
  version is newer by `compareVersions`. IPC `hub:list`, `hub:install`
  (by id, from the list fetched last); page `sections/mods/ModHub.svelte`;
  the UI harness answers both.
- **A mod already here** (Mary's report: she had all three by hand and the
  HUB offered DOWNLOAD): a mod counts as installed when `hub.json` names it
  or `mods\<folder>` exists. Its files are compared with the zip's central
  directory, read with HTTP ranges (GitHub's release storage answers 206;
  it refuses suffix ranges, so the index's `size` gives the offsets): sizes
  when the list loads, CRC-32 on UPDATE / CHECK, which downloads only the
  entries that differ (each its own range, inflated and CRC-checked) and
  deletes files the zip lacks (`mod.meta.xml` kept). A folder whose
  `mod.ini` has no version is judged by its files only.
- **Small window** (Mary's report: the HUB cut off on the right): `.app`'s
  grid had no column size, so the MODS tab row, one tab longer, made the
  column wider than the window. It is `minmax(0, 1fr)` now and the tab row
  wraps when it does not fit; at full width nothing changes.
- **Checked:** `node --test test/*.js` (new `test/hub.test.js`: index
  parsing and filtering, installed/update status, `mods.ini` registration,
  a real zip installed and then updated in place, a bad hash refused).
  **Played by Mary** in her test folder (her mods detected, update, small
  window): works.

## 0.1.14 to 0.1.15: retarget, proportion trick, own materials, stage pictures, replay fixes, STAGE VIEWER, shape keys (2026-10-29 to 2026-10-30, released in 0.1.14, 0.1.14b and 0.1.15)

Branch `claude/viewer-tabs`. Built into
`WORK\release-0.1.12\UMK3-PC-0.1.12-beta` for Mary to try; **not played
yet**. Asked by Mary after trying the first round:

- **Replays were not recorded right and did not show in the launcher.**
  Two causes, found in her logs and files:
  - Arcade's rival still changed after Task_GameInit step 42 (her
    `20261029-162545_liukang_vs_stryker.umkr` keeps Stryker, 5, in its
    setup, and the log loads LIUKANG vs KITANA, 15). `rb_fight_rival` is
    now also called at step 48 with `PLAYER2MODEL`, right before
    `LoadLevelCharacters`: the recording keeps (and is named after) the
    rival loaded; a replay puts it back there.
  - The launcher's REPLAYS page accepted only `UMK3RPL3` files; every
    recording since the rival fix is `UMK3RPL4` (`lib/replays.js`).
- **Replay HIDE is a toggle**: the click that hid the player also brought
  it back on release (it only stayed hidden while held). Now a new click
  is needed (`game_main.c`, `g_rp_hide_wait`).
- **STAGE SELECT**: smaller buttons that no longer cover the names, a
  RANDOM button, and a picture for every stage: `STAGE_<SCENE>.PNG` (a mod
  or res, for pictures added later), else the game's CS_BG sheet, else the
  stage **rendered by the launcher** (`mods/stagepics.js`, once per stage
  into `aditional textures/stages/<SCENE>.png`, when the game is ready),
  else one drawn in the game (a gradient with the name).
- **REPLACE MODEL**:
  - The bar at the foot (Enter / Esc / F11) no longer shows over the
    preview window (`app.overlay`).
  - **Every material gets its own texture** (`<skin>_M<n>`, and its
    `_ICE`): a material with no picture is its colour (FBX DiffuseColor,
    GLB baseColor, else grey); THE GAME'S is a copy of the outfit's. So the
    model's UVs are kept and no texture other models share is touched
    (Mary's Sonya mod had turned other models black; the cause was not
    found in the game's draw code, this removes any shared texture from
    the path).
  - The materials' textures are listed in REPLACE TEXTURE after the model
    is saved.
  - **Fighters drawn black with a large model, found and fixed.** Mary's
    Sonya (6,009 faces) unwelds to ~18,000 vertices; the binary's skinning
    scratch holds 15,000 vertices and 3,333 faces (`SkinnedVerts`,
    `RenderIndexes`, `RenderUVs/RGBs/Verts`), so `DrawSkinnedMesh2` wrote
    past them into the animation frames and palette. And the fighter's
    baked `STATICLIGHTING/<name>.lighting` is sliced by the skin's own
    vertex count: read past its end, colours came from the heap. Now the
    scratch holds `PORT_SKIN_VERTS` (65,536, a uint16 index's reach;
    `lime.h`), and a lighting file that does not fit the skin is replaced by
    its average light (`Players.c port_fit_lighting`, logged `flat light`).
    The importer refuses a block over 65,535 vertices once unwelded.
  - **STAGE VIEWER, stages as the engine plays them (Mary 2026-10-30; built
    into the test folder, not tried by Mary yet).** The MODEL VIEWER is now
    the CHARACTER VIEWER and stages have their own page
    (`mods/stagerun.js`, `StageViewer.svelte`). What was missing: a stage's
    `.events` fire effect scenes (Scislac's whole sky is `SCISLAC_VORTEX`,
    the Street's newspapers, the Kave's lens flares, the Pit's blades), and
    the viewer, the export and STAGE SELECT's pictures only drew the scene.
    Now, read from the code: each tick AnimateBG advances the frame
    (looping or held per LEVEL_INFO +0x20) and fires the keys on it,
    LIME_UpdateEvents runs each spawned effect (step, repeat, repeat2,
    delay, cap, group, following), LIME_RenderScene's rules draw every node
    (key above 0.03; 0.97 and over opaque, ALPHA... blended without depth
    writes, ATST... clipped at 0.9; below 0.97 additive, no culling), an
    effect tinted by its track's colour and lit from its `.lighting` plus
    the level's ambient when its `.lights` says so; the Temple's 32 window
    glow slices (RenderLevelBG). Each level's place, scale (the Street's
    0.010651, not 0.0133), loop flag, ambient and second scene come from
    LEVEL_INFO in the binary. Unlit, raw colours, on black. A click picks an
    element: its properties, ISOLATE (numpad /), FRAME (F). The export
    writes everything drawn over the stage's length, each spawn its own
    object, with the material's blend (GLB alphaMode/extras + unlit, FBX
    opacity, USD opacity / threshold). STAGE SELECT's launcher pictures are
    made again this way (`.v3`). Checked by eye in a local test page:
    Scislac, Street, Temple, Pit.
  - **Stage viewer, second pass (Mary 2026-10-30):** Jade's Desert had no
    sky and Cyrax blinked. The sky: the game's projection has no far plane
    (`CreatePerspectiveMatrix` puts 2fn/(n-f) where w is taken: depth stays
    under 0.5), so its sky ~870 units out is drawn in the game; the viewer
    and pictures cut at 400. Now 100,000. Cyrax: `DESERT_CYRAX` is a
    12-mesh flipbook, and each mesh drew untextured for the frame its
    texture took to arrive: every texture of the stage and its effects is
    loaded first and meshes are kept, not rebuilt. Also as the engine: an
    effect wrapping back draws frame 0 (not the last), depth test GL_LESS
    (coplanar pieces no longer swap). All 17 stages checked by eye in a
    local page. Scislac Busorez is not in LEVEL_INFO (the game never loads
    it); its events are the main menu's vortex sphere, textured by
    DrawVortex3D's code, so it shows black. Pictures redone (`.v4`). STAGE SELECT's
    list moves with the mouse wheel (a row a notch; `stage_menu_mouse`).
    CHARACTER VIEWER: VIEW > STAGE BEHIND puts a stage behind the fighter
    as the fight has it (ModViewer.svelte `setStage`): the StageView of
    stagerun.js playing at 30 a second, on black, the floor hidden, the
    fight's camera (GAME CAMERA button), log depth for the far skies; its
    textures marked sRGB there, as the fighter's are in that view. Not
    yet seen by Mary.
  - **The slide mid-kombo (issue #114, Mary 2026-10-30: "a slight slide";
    checked against the binary, one real difference fixed in
    `mkrepell.c`; built into the test folder, not tried yet).** The issue's
    own log names the rule: `separate us: character 13, punches 3, hits 1,
    edge 0`. That is the punch chain, and every step of it is the binary's,
    read instruction by instruction: `t_cc_hi_punch` (0x415c4) / `t_cc_lo_punch`
    (0x41604) set 6 / 4 and 5 / 3; `t_ccp3` (0x477bc) takes the smaller
    number when the one hit is the machine (`am_i_joy`: proc+0x10 bit 0) or
    a player holding away, and compares the punch count at proc+0x4c, which
    `t_r_hi_punch` / `t_r_lo_punch` bump (`inc_p_block`) and only
    `back_to_normal_px` clears -- so in a kombo, where the one hit never gets
    back to normal, the 3rd low punch (4th high) against the machine sends
    him to `t_separate_us` (0x43250): `t_stumble_back_vel` at 3.0 a tick, or
    at a wall the attacker is moved instead. The corner rule
    (`t_avoid_corner_trap`, 0x47b50, 1 hit within 103 of the level limit)
    also matches. `tools/decomp/factdiff.py` over `mkreact.c`, `mkcombo.c`
    and `other.c` against `armrecomp` transcriptions, the handler
    addresses resolved by name: no store, call or handler differs but the
    port's diagnostics and hooks. So the slide is the original's (the issue
    thread found it in videos of the original too). **One real difference,
    fixed:** `repell_func` (0xa51e4), which pushes two fighters closer than
    60 apart at 3.0 a tick: when the first vertical test passed with y1 at
    or past `Pp+0x40`, the binary goes on to the second test (0xa5246 ->
    0xa52b8) and the C skipped to the arbitration, so a fighter over the
    other (a juggle) was not pushed apart. Checked with the binary's own
    code: `recompiled.c` from `armrecomp` and the C on 200,000 random
    states, 3,278 differed before, 0 after (the test is a scratch harness:
    `tools/decomp/difftest` makes no test of a function that only reads
    globals, and its build no longer compiles mk3logic.h without
    `-include savestate.h`). The note in `mkrepell.c` doubting which global
    the second test reads is settled: `_Pp`'s slot, 0x000f3158, both times.
  - **Unbroken select-screen music into STAGE SELECT, a smaller ESC menu
    on 4:3, every mod in TARGET MOD, TEXTURES in the STAGE VIEWER (Mary
    2026-10-30; built into the test folder, not tried by Mary yet).** After
    CANCEL the select screen came back silent. The tune now never stops on
    the way: `Task_FEDestroy`'s stop and the front end's fade to the fight
    are skipped when STAGE SELECT comes next (`stage_menu_keeps_tune`), the
    window only sets the volume, and on the first front-end frame after
    CANCEL `stage_menu_fe_frame` starts `CharacterSelect.mp3` again if it is
    not playing (`plat_music_playing`, new in both audio backends); the log
    says which happened (`stage select: the tune ...`). The ESC menu on 4:3
    ran off both sides: it is drawn over the whole 16:9 window while the 4:3
    picture shows the middle, so `draw_ios` now sizes the box from the
    picture's shape (`port_aspect`, game_main.c) and draws it at 90% below
    3:2. TARGET MOD was a `<datalist>`, which lists only the names that
    start with what is in the box; `ModTarget.svelte` lists every mod under
    a button (character viewer, TEXTURES). The STAGE VIEWER has a TEXTURES
    tab: the stage's textures with pictures, the one picked large, REPLACE
    TEXTURE into a mod (with LOW / LITE / ICE copies) and the stage opened
    again with it; a texture name in PROPERTIES opens it there.
  - **STAGE SELECT: the select screen's music, CANCEL goes back (Mary
    2026-10-30; built into the test folder, not tried by Mary yet).** The
    window opens after `Task_FEDestroy`, which had stopped the tune, so
    turning the volume up played nothing: `st_music` now starts
    `CharacterSelect.mp3` again at the player's volume, as `Task_FEMain`
    does, and stops it on a pick, as `Task_FEDestroy` had. CANCEL (and
    Esc / the pad's back) went into the fight on the game's own stage; it
    now goes back to the select screen: `CurrentTask = 2` (`Task_FEInit`,
    as after a fight, with the loading picture already made), the select
    screen's pop on the way out undone (`PendingPop` / `PendingPopAll`, for
    training), and the tune plays on (the front end's load latches
    `FETuneSelection` to it). Online the host's CANCEL still takes the
    game's own stage, since the guest is waiting on it.
  - **Shape keys for fighters, a fuller timeline, 4:3 fixes, stage-select
    music (Mary 2026-10-30; built into the test folder, not tried by Mary
    yet).** REPLACE / EDIT MODEL has a SHAPE KEYS tab: Basis (the model as
    the game draws it) and named keys with a value slider, a key button and
    mute; SCULPT grabs the vertices under the brush with a smooth falloff
    into the key picked, worked out in the skin's rest space so it holds in
    any pose (`ModelImport.svelte` shapeDeltas / posedDeltas); with an
    animation chosen the values are keyed per clip frame (I, Alt+I, REC,
    linear / bezier). Kept in `<skin>.import.json` (`shapes`); the game does
    not draw shape keys. `KeyTimeline.svelte` is now Blender-like:
    transport (first, previous key, play, next key, last), a frame field,
    a tick a frame where they fit, a Summary row, the playhead with its
    frame, the wheel steps a frame. The editor windows are put on the page's
    top (`lib/portal.js`), so the launcher's bar and the player's card no
    longer show over them; the menu's description box shrinks a text that
    does not fit (`Desc.svelte`; MODS' English ran out of it). Mary saw
    "500 Internal Error" after SCULPT in the stage editor: not reproduced in
    a browser with the same data (`launcher/app/scripts/ui-harness.js`
    serves the UI with the preload's calls over HTTP); the window now
    refuses any navigation (`will-navigate`) and SCULPT's drag prevents the
    native drag, the likely cause, but this is unconfirmed. Game: the ONLINE
    code box drew in the overlay's 3:2 space and ran off a 4:3 screen; the
    menu now hands over where it drew it (`PortOnlineBoxPx`, FE_X/FE_Y/
    FE_W/FE_H) and `online_ui.c` maps it as `ui_nav_frame` does. The
    settings panel in 4:3 sized its box from the last 2D pass's width (the
    whole 16:9 window): `draw_ios` now takes the width from its own
    viewport, and shrinks the panel if it is still wider. STAGE SELECT
    plays the select screen's tune at the player's volume while it is open
    (the select screen had faded it to 0) and quiets it again for the
    loading (`st_music`, debug_menu.c). Built: `npm run ui`, the game
    (x64, test folder), the test folder's app.asar.
  - **STAGE VIEWER editing, as Blender (Mary 2026-10-30; built into the
    test folder, not tried by Mary yet).** `mods/stageedit.js`,
    `StageEditor.svelte`, `KeyTimeline.svelte`. A picked stage element (the
    scene's objects and the Temple's glow; effects are spawned and die with
    their events, so they are not editable) is moved, turned and scaled in
    place with G / R / S (X / Y / Z an axis, again its own, Shift a plane,
    typed numbers, click or Enter keeps, Esc or right button drops) or the
    MOVE / ROTATE / SCALE handles. I keys the placement on the frame shown,
    Alt+I deletes the frame's keys, REC keys every change, LINEAR / BEZIER
    (Blender's auto-clamped) sets new keys and the frame's own, Ctrl+Z /
    Ctrl+Y. The play bar's slider is now a dope-sheet timeline (drag to
    scrub, a diamond row for the placement and each shape key). The edit
    rides on top of the engine's animation about the mesh's centre, as the
    CORRECTIVE ANIMATION LAYERS ride on the fighters'; a change on a keyed
    element that is not keyed goes when the frame changes. EDIT opens the
    element in a model editor window (its mesh, texture, vertices,
    wireframe, UVs over the texture, exact T / R / S fields, the same keys
    and timeline) with SHAPE KEYS: Basis plus named keys, a value slider,
    a key button and mute each; SCULPT (Tab) grabs vertices with a smooth
    proportional falloff into the key picked (radius [ ] or the wheel while
    dragging). Kept a stage in `<game>/stage edits/<ID>.json` (IPC
    `stageedits:load/save`), reloaded with the stage. The export writes them:
    placement baked into each bone's frames, the Basis edits into the
    vertices, shape keys as GLB morph targets with a `weights` animation
    (`extras.targetNames`), FBX BlendShape / BlendShapeChannel / Shape with
    an animated DeformPercent, USD BlendShape prims bound through
    `skel:blendShapes` and SkelAnimation `blendShapeWeights`. Checked:
    `npm run ui` builds; `node launcher/app/test/stageedit.test.mjs` (curves,
    keys, shapes, the three exporters' shape data). Not checked: the files
    opened in Blender or pxr (not on this machine), and the editor by hand.
  - **STAGE SELECT named the Street twice (and the Balcony, the Kave).**
    Levels 4, 10 and 11 have a second scene and the fight starts in it
    (Task_GameInit step 51, CurrentScene = 1): the Subway, the Soul Chamber,
    the Lair. The select now names and pictures a level by that scene
    (`debug_menu.c st_scene`), so all 16 are different.
  - **EDIT MODEL shows the T-pose too** (T-POSE / ORIGINAL POSE at rest, as
    the viewer); bones can be edited in either.
  - **0.1.14b beta published** (2026-10-30, pre-release `v0.1.14b-beta`,
    zip and Linux tar.gz): the 0.1.14 packages with the new `src/`,
    CMakeLists.txt and launcher (`0.1.14-beta.b`, read by the updater as
    0.1.14b). Nothing in it played by Mary yet.
  - **Liu Kang's scream that never stops: found, Mary 2026-10-30 (built
    into the test folder, not tried yet).** Her words: it repeats for ever.
    The Windows mixer (`platform/win32_audio.c`) kept each voice's place in
    the sound as 16.16 in 32 bits, which ends at 65,536 frames (4.1 s at
    16 kHz). Three of the game's 497 sounds are longer: Liu Kang's death
    scream `Lkdeath.wav` (67,093 frames, 4.19 s), `Skdiemix.wav` and
    `Vpdeath.wav`. Past the end of the range the place wrapped to 0, never
    reached the file's end, and the voice played on without stopping. The
    place is 64-bit now. Also checked on her replay's log
    (`20261030-013216_liukang_vs_shaokahn`): every voice the game asks for
    is asked once (`group_sound` 0x580a4 and `t_do_flip` 0x30634 match the
    binary instruction for instruction; the jump yell is one a diagonal
    jump, as on the device); his hit screams `Lkwast1` / `Lkwast2` are
    twice anyone's length (2.31 s / 1.94 s). Linux's SDL mixer gave a sound
    played again a second voice on top of the first; it now starts it over
    as `-[Sound play]` does and as the Windows mixer already did.
  - **Arms and hips still stretched: the file's weights; SMOOTH WEIGHTS,
    Mary 2026-10-30 (test launcher repacked, not tried yet).** Measured on
    her Sonya against the game's own, edge by edge over every frame (p99 of
    the stretch from the bind, by the bone a vertex hangs on): the bones
    and their lengths and directions match the game's within 0-3 degrees,
    and her file's weights are kept exactly, but those weights jump: no
    finger weights, the hands holding 12% of the vertices up the forearm,
    the right upper arm 0.7% (its sleeve hung on the clavicle and the
    forearm). Upper arm L 4.57 against the game's 1.95, forearm R 4.81
    against 1.50, thigh R 3.77 against 2.14, pelvis 4.97 against 3.05.
    Tried and dropped, as measured: Blender's Preserve Volume (dual
    quaternions; no gain, the stretch is not twist), copying the fighter's
    weights (Data Transfer; worse, her coat is not Sonya's shape),
    weighting again by distance (arms better, chest and neck far worse).
    Kept: SMOOTH WEIGHTS, as Blender's Smooth Vertex Weights (factor 0.5,
    neighbours by triangle and across UV seams, painted vertices held):
    3 passes bring those to 2.87, 3.20, 2.82, 3.85 with nothing worse; 8
    empties the chest. 3 by default on a file just picked; a model opened
    again keeps what it was saved with (hers: 0, so it needs the slider).
  - **The `.lighting` bake decoded; a mod's model gets its own, Mary
    2026-10-30 (built into the test folder, not tried yet).** In a fight a
    fighter is lit from `STATICLIGHTING/<X>.lighting`, not live. A REPLACE
    MODEL skin has another vertex count, so `port_fit_lighting` gave it one
    flat grey: no shading. The file turned out to be LightVert on each
    skinned normal, every frame, one byte an unwelded vertex
    (`docs/formats/LIGHTING.md`); checked byte for byte on Sonya, Scorpion
    and Liu Kang. `port_bake_lighting` (Players.c) now bakes it at load for
    a mod's skin (`port_skin_custom`): GenerateMatrices for each frame, then
    DrawSkinnedMesh2's lit path with the shipped lights, put back after.
    Automatic for every imported model, and it follows the mod's own
    `.skinanim`.
  - **Still crushed: a GLB's bone names lost their dots, Mary 2026-10-30
    (test launcher repacked, not tried yet).** Her Sonya GLB (the
    exporter's 49 bones, through Blender) showed 13/49 bones and 1688 of
    3337 vertices weighted automatically: three.js's GLTFLoader takes '.',
    ':', '/' and brackets out of node names, so clavicle.L came in as
    clavicleL and only the 13 names without a dot matched; arms, hands and
    legs were weighted again by distance. The importer now reads each
    bone's name from the file's own node (checked on her file: clavicle.L,
    upperarm.L, ... all 49). A mod saved before this needs EDIT SAVED MODEL
    and saving again.
    - REPLACE MODEL's player got the viewer's: SMOOTH (blended between
      frames), the frame number, SPEED, PLAY from the start at the end.
    - Not changed (not asked): `<skin>.source` keeps every file picked
      beside the model; hers is 135 MB of unrelated pictures.
  - **A custom model crushed at the elbows and wrists in the moves, Mary
    2026-10-30 (test launcher repacked, not tried yet).** KEEP PROPORTIONS
    put the fighter's bones at the model's joints but kept the fighter's
    bone frames: a T-pose model on an A-pose fighter played with its arms
    45 degrees off, and each twist of a forearm or hand turned about an
    axis beside the model's limb, shearing it. Now each bone's frame is
    turned with the model's limb (the turn from the fighter's segment to
    the model's; ends and bones the file lacks take their parent's), the
    skin is bound to those frames and the offsets are written in them, as
    a retarget in Blender binds a mesh to bones along its own limbs. The
    moves' turns, the same in the world as the fighter's, then carry the
    model's limbs where the fighter's go, whatever its rest (T, A, ARM
    ANGLE). Checked by hand on an arm chain; `proportions` in
    `mods/modelin.js`.
  - **Bones moved and turned as Blender does; POSE A fixed, Mary
    2026-10-30 (test launcher repacked, not tried yet).**
    - **The gizmo** on the bone picked (Blender's Move / Rotate /
      Transform tools, three.js `TransformControls`): an arrow moves
      along one axis, a square on a plane (2D), the middle freely on the
      view (3D); a ring turns about one axis, the white one about the
      view, inside it the trackball. MOVE / ROTATE / MOVE + ROTATE (the
      default) / NONE, and GLOBAL or LOCAL (the bone's own axes).
    - **G / R as Blender's modal transform:** X / Y / Z an axis, again
      the other orientation, again none; Shift+X / Y / Z the plane
      without it; a middle-button drag picks the axis; typed numbers
      (Tab the next field, - the sign); Ctrl steps of 1 unit / 5 degrees
      (Shift 0.1 / 1); Shift alone ten times finer; R twice the
      trackball; Enter, Space or a click keeps it, Esc or the right
      button puts it back. Along an axis the point under the pointer is
      taken (the closest point of the axis to the ray), as Blender does,
      not the view's plane.
    - **CLEAN A POSE** left a model without a skeleton in T: the angle was
      measured from the file's arms, which such a model has none of. It
      now measures from the fighter's arms there (the ones it turns).
  - **The file read as Blender reads it; the gizmo under the buttons, Mary
    2026-10-30 (test launcher repacked, not tried yet).**
    - **The gizmo:** a click on an axis did nothing (the click looked for
      where the ends were drawn on a fresh list that had none); it now
      looks down that axis. It sits under the view's buttons (RIG,
      FLOOR, SOLO) instead of over them (`ViewNav` `below`).
    - **FBX as Blender's importer:** each model's RotationOrder (Maya's
      ZXY and the rest; it was always XYZ), GlobalSettings' axes (a Z-up
      file stands up), every LimbNode as a bone (end bones, bones with no
      vertices; their rest from the BindPose, else the scene), and no
      made-up normals when the file has none (worked out from the faces).
      The order and axes go through `globalM` and the clusters, so a
      take imported from the same file (REPLACE ANIMATION) moves the same
      way.
    - **GLB:** shape keys at the mesh's weights, and a part hung under a
      bone without a skin (helmet, weapon) moves with that bone.
    - Checked in node: a Z-up file's up and front land on Y and +Z; ZYX
      order turns X to +Z for (90, 0, 90). The game's skeleton is fixed,
      so bones the fighter has no match for still move with the nearest
      matched bone above them.
  - **0.1.14 beta: REPLACE MODEL like Blender, Mary 2026-10-30 (built,
    not tried yet).**
    - **Published** as v0.1.14-beta (pre-release, 2026-10-30): the 0.1.13
      zip and tar.gz with the repository's src/, CMakeLists.txt and the
      new app.asar put in (the Windows and Linux asar are the same
      files); everything else as 0.1.13 shipped it. The hand repacks had
      left out `build/icon.ico` (the launcher window's icon,
      package.json `build.files`); it is back in.
    - **Bones and weights while posed:** a clip's frame shown (or
      playing: it holds while a bone is moved, paint goes on as it
      plays) no longer jumps to the rest. A move is taken back to the
      rest through the parent's turn in that frame, a turn about its
      axis through the bone's (`editDeltas`), so the game plays what
      was set.
    - **Blender's camera** in the importer and the viewer
      (`mods/viewnav.js`): the navigation gizmo (click an axis to look
      down it, again for the other side, drag to orbit), the numpad
      (1 / 3 / 7, Ctrl the other side, 9, 4 / 6 / 8 / 2, 5) or the top
      row's digits, Auto Perspective (an axis view is orthographic;
      orbiting off it goes back), the view's name bottom left. Checked
      in node with a stubbed DOM: the views keep the distance, ortho
      in and out, 9 the opposite.
    - **EDIT MODEL** in the viewer: the fighter's skin as it is (the
      mod's model, by its parts and textures; `fighterDesc` `parts`)
      opened in REPLACE MODEL's window as an exporter GLB, no file to
      pick. With a `<skin>.source` it opens that instead.
    - **The file's own rig by default:** a model with a skeleton
      (humanoid or the exporter's names) opens with KEEP PROPORTIONS,
      its own bones. With the exporter's names that now keeps its
      joints too (`proportions` for any mapped rig).
    - **A model without a skeleton:** POSE T / POSE A / DEFAULT turn
      the fighter's arms to the model's pose before its vertices are
      weighted (`bareAdjust`, `fighterAngles`).
    - **The preview as the game plays it:** the game reads the mod's
      `<skin>.bones` the same way (offsets, root height on Y only,
      `skin_mats.c` / `RenderSkinned.c`). The window played the game's
      animations, though, where the fight plays the mod's .skinanim
      (REPLACE ANIMATION, corrective layers). It now plays the mod's
      (`gameFighter`: the game's bones and skin, the mod's .skinanim).
  - **REPLACE MODEL: undo, bone rotations, clean T / A, edit a saved
    model, a model over another, Mary 2026-10-29 (built, not tried yet).**
    UNDO / REDO (Ctrl+Z, Ctrl+Y or Ctrl+Shift+Z, and two buttons): every
    change in the window (joints, rotations, paint strokes, angles, scale,
    fit / keep, turn, materials) is kept before it is made, a slider's run
    as one, up to 100. Each bone has Blender's LOCATION and ROTATION X / Y /
    Z fields (a slider and a number): the rotation turns its children
    about its joint, about the game's X, then Y, then Z, parents first
    (`modelin.js movedJoints` `o.turns`), mirrored to the other side (X
    the same, Y and Z the other way); R with an axis adds to that field.
    RESET: CLEAN T POSE / CLEAN A POSE drops every change and turns the
    arms level or 45 degrees down from the new model's own rig (its arms
    when keeping proportions or with the exporter's names, else the
    fighter's joints it is fitted to). **A model over an earlier one**
    (Mary: the rig and the weights were laid over the old ones): the
    window was given the viewer's fighter, which carried the mod's .skin
    and .bones, so the new model was fitted to the old one's bones; it is
    now given the game's own fighter (`store.svelte.js gameFighter`, layer
    ''). **EDIT SAVED MODEL**: SAVE now also keeps the model it was made
    from in the mod, `<skin>.source` (the file, what was beside it and the
    pictures chosen for its materials; `packSource` / `unpackSource`,
    checked round trip), and the viewer, on a mod that has one, opens it
    in the window again as `<skin>.import.json` says it was set, to save
    over it. `.source` counts as the mod's own file in mod.meta.xml.
  - **Bones and weights by hand in REPLACE MODEL, Mary 2026-10-29 (built,
    not tried yet).** Mary: move and turn them with the mouse, as Blender
    does. RIG tab, EDIT BONES: a click on a joint's dot picks it, a drag
    moves it; G moves the joint picked and R turns it (its children go
    round its joint, the joint itself stays), X / Y / Z keep to that axis
    (drawn through it in Blender's colours), a click or Enter keeps it,
    Esc or the right button puts it back; MOVE (G) / ROTATE (R) on the
    side do the same. Both end as BONE POSITIONS' offsets (the other side
    mirrored), so they are saved as before. WEIGHT PAINT: the bone picked
    is shown as Blender's weight colours (blue 0, red 1) and painted with
    a brush (ADD, SUBTRACT or Ctrl, SMOOTH; RADIUS in screen pixels, [ and ]
    change it; STRENGTH); the other bones are scaled so each vertex adds
    up to one, a vertex with no other bone gives the rest to the bone's
    parent. Painted weights are kept per vertex of the file
    (`buildSkin o.paint`, `res.src` maps each written vertex back to the
    file's) and saved in `<skin>.import.json`; CLEAR PAINT drops them.
    Editing and painting stop a playing clip and work at rest. The camera
    is no longer put back after each rebuild.
  - **Second pass on REPLACE MODEL's rig, Mary 2026-10-29 (built, not
    tried yet).** The side has two tabs, RIG and MATERIALS. RIG: FIT TO THE
    FIGHTER / KEEP PROPORTIONS, the file's pose, AUTOMATIC T / A POSE now
    **off by default** (Mary: it moved models that were fine), the arm and
    leg angle and roll sliders whenever the bones are known (a humanoid rig
    or the exporter's own names; with the names the model itself is
    turned), SCALE about 0,0,0, and **BONE POSITIONS**: a joint picked by
    clicking its dot on the view or from the list, moved in X/Y/Z, its
    other side mirrored (MIRROR L / R), each alone with its children left
    (`modelin.js movedJoints`; the offsets go into `<skin>.bones`), RESET
    BONE / RESET ALL, and RECOMPUTE WEIGHTS (every vertex to the nearest
    bones, the file's weights left). The rest shown is the one the skin is
    bound to (`buildSkin` returns it). The animation bar under the preview
    never appeared: `pf` was not reactive in Svelte 5 -- fixed, the game's
    clips play on the imported model. What the window was set to is saved
    beside the skin as `<skin>.import.json`.
  - **CORRECTIVE ANIMATION LAYERS** (the viewer's CORRECTIVE tab,
    `mods/corrective.js`): layers of turns on the game's animations, each
    on one clip or all, on/off and a weight; a bone picked, X/Y/Z degrees
    about its own axes, keyed on frames (KEY, DELETE KEY, the keys listed
    to jump to) or recorded as they are set (REC); straight in between,
    held outside. Shown live; SAVE TO THE MOD bakes them into the mod's
    `.skinanim` (each frame's bone quaternion turned, as the file stores
    it) and keeps `<fighter>.layers.json` and the animation they were put
    on, `<fighter>.skinanim.orig`, so they open again to edit and a later
    REPLACE ANIMATION goes into that original and is baked again. Checked
    here: a 90-degree key gives the 90-degree quaternion, a half-weight
    layer half of it.
  - **mod.meta.xml** in every mod (`lib/mods.js writeMeta`), rewritten when
    the mod changes: name, author, version, category, description, date and
    every file with its size and the game file it replaces (`own="1"` for
    the mod's own: mod.ini, the import settings, the layers). Checked on a
    test mod.
  - **EXPORT RIG / ANIMATIONS** in the import tab: the rig, or the rig with
    every clip, as FBX or GLB.
  - **Liu Kang's sounds** (Mary: they play wrong, "strange"): checked
    against the binary -- his voice group (6, `ochar_voice_groups`
    0x16f55c), the ten group tables (`group_choices` 0x17b2e0,
    `group_table` 0x17b308, every name) and the 26 character tables
    (`ochar_sound_tables` 0x17b278, every name) are the binary's, and his
    23 WAVs are the same format as every other (PCM 16 kHz 8-bit mono). Her
    18:02 log plays his voice from group 6 as the binary would. Not found;
    the `voice:` lines stay in the log. Needs what is heard and when.
    Also checked against the binary: `limePlaySound` (0x65344) is
    `[sound play]; [sound setGain:]` on one Finch `Sound` (one OpenAL
    source) a loaded file, `-[Sound play]` restarts it if it still sounds
    -- the port's mixers already do the same (one voice a sound) -- and
    `limeLoadSound` (0x65ad0) takes the first empty of 512 slots, as the
    port does. Mary: screams repeat that should not sound. The log now
    names every sound played (`sound: <file> (<slot>)`), not only the
    voices, so the next fight with it shows which file and when.
  - **REPLACE MODEL: the rig before it is put on, arm/leg angle and roll,
    T or A pose** (Mary, with gtastuff.com's viewer as the reference for
    the floor, the joints and the weight colours). Over the preview:
    TEXTURES / SOLID / WEIGHTS (each vertex coloured by its bones,
    `mods/viewkit.js`) / WIREFRAME, RIG (the bones as lines and the joints
    as dots, moving with the animation chosen) and FLOOR. A humanoid rig
    shows the file's pose (`T` above -20 degrees of arm rise, else `A`) and
    its leg spread beside the fighter's, and four sliders, mirrored on both
    sides: ARM ANGLE (raise/lower), ARM ROLL, LEG ANGLE (spread), LEG ROLL
    (`modelin.js adjustments`). Roll turns the model's limb about its own
    length, each vertex by its weights. KEEP PROPORTIONS turns the model's
    limbs before the bones are moved to its joints, and AUTOMATIC T / A POSE
    (on by default) first turns the file's arms to the fighter's rise, so an
    A-pose model plays the moves with its arms where the fighter's are.
    FIT TO THE FIGHTER puts the angle on the fighter's joints instead: the
    bones' offsets, written as `<skin>.bones` as the proportion trick's
    are; the bone frames keep the fighter's turn, so a large angle bends
    the elbow about the fighter's axis. The game's animations already play
    on the imported model in the preview (the clip list under the view).
  - **The model viewer**: FLOOR (a grid under the model, not on stages),
    SOLID, WEIGHTS (a fighter's) and the joints as dots with the bones.
  - **GLB export** (`export.js toGlb`): EXPORT's formats now include GLB,
    glTF 2.0 binary with the skeleton, the skin, one animation a clip and
    the PNG textures inside, in metres (a root node scales the game's
    centimetres). Checked here: the file's header, JSON and every accessor
    against the buffer, on a two-bone test; not opened in Blender yet.
  - **Liu Kang's repeated screams** (Mary, 2026-10-29): not found. Her
    17:19 log (Liu Kang vs Shao Kahn) shows one `death scream` from the
    game logic. The build now logs every voice it plays
    (`voice: kind K, voice group G, sound S` for a group sound,
    `voice: character C, sound N -> S` for a character's), so the next log
    of a fight where it happens shows which sound repeats and from where.
  - **Frames lost with a custom model.** A REPLACE MODEL skin is drawn a
    material at a time (`skin_mats.c`), each part a run of indices into the
    whole model's vertices, and the Direct3D 12 / Vulkan path
    (`render/rgl_ff.c tris_indexed`) transformed every vertex 0..max for
    each part -- or, when a part named few vertices of a big array, fell
    back to one transform per index and a malloc. Now only the vertices the
    indices name are transformed, once a draw (a stamp a vertex). And a skin
    a mod brings (`mods_find` on the skin file, `port_skin_custom`) is left
    alone by SMOOTH MODELS and what it does to the plain skin (the tuck
    under a hat, the cover pieces): such a model is already dense, as Mary
    asked; the log says `is a mod's model: no SMOOTH MODELS on it`. SMOOTH
    ANIMATIONS still apply (bones only, no cost in the vertices). Not
    measured here.
  - Every material is its own texture by default again (the materials as
    the model has them); REPLACES a game texture only when chosen.
  - **SCALE** in the importer: the model's size about its pivot (the floor
    under the fighter's root): mesh, every bone offset and the root height
    together, written in `<skin>.bones`, so the animations play on it.
  - **FBX**: parts with pivots (`RotationOffset/Pivot`, `ScalingOffset/
    Pivot`) and a geometric offset (`GeometricTranslation/Rotation/
    Scaling`) are placed right; a part with no material gets its own grey
    one; a part not skinned but hanging under a bone moves with that bone;
    diffuse, normal and specular maps are read (the preview shows all
    three; the game's fixed-function renderer draws the diffuse only); a
    material without pictures shows its colour (`DiffuseColor` times
    `DiffuseFactor`).
  - **STAGE SELECT pictures** rendered from the camera a round starts with
    (eye 1.5 over the floor, 8 back, looking at 1.25, 25 degrees); the
    older renders are made again once (`<ID>.auto2`, `.v2`).
  - **Each picture chooses the game texture it replaces** (REPLACES
    `SONYA_DIFFUSE`, an outfit, block 2's texture, or NEW TEXTURE): it is
    saved as that texture (and its `_ICE`), and the game draws it on the
    model's own UVs with no `.mats` part. By default each picture replaces
    its block's texture. Mary saw the model's pictures not arrive in the
    game; this is the direct route. The player's badge is hidden while the
    importer is open.
  - **Humanoid retarget** (`mods/retarget.js`): the file's bones are known
    by name from Mixamo, AccuRig / Character Creator (`CC_Base_*`),
    ValveBiped, 3ds Max Biped, Unreal, Unity / VRM, Blender / Rigify and
    Daz, and the file's **own weights** move the model on the fighter's
    bones (twist and helper bones with their limb, fingers with the hand,
    the rest with the nearest bone above). The placement is fitted on the
    body's joints (not the arms: T or A pose). Two ways, chosen in the
    preview: FIT TO THE FIGHTER (each part turned and stretched to its
    bone) or KEEP PROPORTIONS -- the **proportion trick**: the fighter's
    bone offsets become the model's, written as `<skin>.bones`; the game
    puts them in the bones it loads (`skin_mats.c`
    `port_skin_bones_loaded`) and scales the animations' root height
    (`lime_port_root_y` in `CreateMatrixPaletteForGeneratingMesh`), and the
    viewer reads them the same (`assets.js`).
- **Frozen copies of custom textures**: REPLACE TEXTURE (viewer, editor,
  TEXTURES) writes `<stem>_ICE` too when the game has one (a fighter's
  `_DIFFUSE_ICE`) or it is a replaced model's material, as the game's are
  made: brightness on pale blue (blue 255, red 113 + 0.55 L, green
  205 + 0.19 L, measured on four fighters). A box turns it off.
- **Sonya's second outfit picture** is `SONYA_2_VERSUS.pvr` (the others
  `<NAME>_VERSUS2.pvr`): the profile icon finds it, in the launcher and
  the game.

Checked here: the C files pass `gcc -fsyntax-only`; the launcher UI
builds; the bone roles were checked on 40 names from those rigs. Not
checked: any of it in the game or with a real Mixamo/AccuRig/Valve file.

## After 0.1.13: model viewer, REPLACE MODEL (FBX/GLB/OBJ, a texture per material), replays, VSYNC (2026-10-29, released in 0.1.14)

Branch `claude/viewer-tabs`. **Nothing here has been built into a game exe
or played by Mary yet.** The C files pass `gcc -fsyntax-only` with the
build's flags; the launcher UI builds (`npm run ui`).

- **Model viewer** (MODS): the right panel in tabs (VIEW, LAYERS, TEXTURES,
  IMPORT, EXPORT); each fighter lists its derived models (babality, frozen,
  cut in half, headless, ...) found by the meshsets' names
  (`ui/src/lib/mods/derived.js`); LAYERS hides or shows each mesh; the
  texture editor shows thumbnails, grouped, with a large preview.
- **REPLACE MODEL** takes FBX, GLB (three.js GLTFLoader, MIT) or OBJ
  (+ .mtl) and opens a preview window with the model on the fighter, its
  animations and its textures. **Each material keeps its own texture**:
  the skin's triangles are written grouped by material and
  `<FIGHTER>_STANDARD.skin.mats` lists the parts
  (`block first count alpha texture`). The game draws each part with its
  texture (`src/runtime/skin_mats.c`, hooked through function pointers in
  `RenderSkinned.c` / `RenderMesh.c` and `Players.c`): UVs as the file has
  them, GL_REPEAT past 0..1, transparent parts last (alpha test 0.1 +
  blend); frozen uses each part's `_ICE` copy, written by the launcher.
  GLB reads the UV set each material names and `KHR_texture_transform`.
  The preview and the viewer show each part on its own (eye, "1" = alone,
  click = large picture). A block with parts is not smoothed (SMOOTH
  MODELS) in the game or the viewer. Online loads `.mats` too (visual).
- **Online is vanilla**: `mods_online(1)` puts back every data.ini word a
  mod changed and only models and textures are taken from mods
  (`mods.c`, called from `rollback.c`).
- **Replay player**: HIDE (a click or Esc shows it again) and SIZE
  (75/100/125/150 %, umk3.ini `replay_scale`); the launcher steps aside
  while the game runs and comes back where it was.
- **Replays: the wrong rival.** Arcade's VS screen picks player two inside
  the fight's loading, after the setup was written, so a recording kept
  the previous rival (Mary: `liukang_vs_stryker` was a fight with Kitana;
  `scorpion_vs_nightwolf` replayed against Old Sub-Zero). Task_GameInit
  step 42 now calls `rb_fight_rival`: recording writes the real one into
  the setup and names the file after it; a replay (`UMK3RPL4`) puts it
  back. Old `UMK3RPL3` files still play but keep their old name.
- **Replays: seeking stops what still sounds** (`plat_audio_stop_all` in
  `rp_seek`).
- **Select screen, the same fighter on both sides**: TheFECharacters has
  one record per fighter, drawn for each side; the second
  `port_smooth_pose` call took the first one's frames for the game's blend
  and started over every draw (no smoothing, the smoothed pose remade).
  Now once a frame per PLAYER (`port_frame_no`, counted in `limeBegin`).
- **VSYNC** option: umk3.ini `vsync=0/1`, the game's options menu and the
  launcher's video page; OpenGL swap interval, Direct3D 12 interval 0,
  Vulkan mailbox/immediate. Applied at once.

**Death screams (open).** Mary's last replay
(`20261029-131108`, Liu Kang's decapitation) and the log of the fight it
recorded show **one** death scream per fatality from the game logic
(`group_sound`, kind 9); the repeats in the replay's log are Mary going
back over the end. So the logic does not ask twice; what is heard twice
is still unknown. Needs Mary to say which sound repeats and where
(fight or replay, which fatality).

- **STAGE SELECT** after the fighters in VS (GameMode 6), training (2)
  and online (1, the host; the guest takes the host's level and now waits
  up to a minute for it). `Task_GameInit` step 0 waits on
  `stage_menu_gate` (`debug_menu.c`), and the window takes the frame as
  the settings menu does, over `FE_SELECTFIGHTER`: the stage's picture
  large with arrows, or a list of all of them with their pictures (LIST,
  TAB, the pad's Y); CANCEL goes back to the select screen (online, the game's own stage),
  SELECT (Enter, A, START) picks. The pictures are the game's `CS_BG` ..
  `CS_BG4` (960x640 on a 1024 sheet): Subway, Bell Tower, Soul Chamber
  (a guess from the picture), The Graveyard, Temple. The other stages show
  their name only. A debug fight and a replay skip it.
- **Online select: START presses PLAY**, as in VS and Arcade.

## After 0.1.13: an update stopped by a leftover update\new (2026-10-29, released in 0.1.14)

Mary's update failed with "ENOTEMPTY: directory not empty, rmdir
...\update\new\UMK3-PC-0.1.11-beta\launcher\bin\resources". `unpack`
(`launcher/app/lib/update.js`) cleared `update\new` with one `fs.rmSync`.
An earlier update's copy was still there: apply.ps1 removes it with
`-ErrorAction SilentlyContinue`, and Windows would not let a file in it go
(the usual holder is an antivirus still reading what was just unpacked).
So the update threw before it began.

Now:
- `unpack` retries the removal for two seconds (`maxRetries`).
- What still will not go is left, and the update unpacks into
  `update\new-<time>` beside it.
- Every leftover `new*` is tried again at the next update.
- apply.ps1 / apply.sh remove the folder that update used.

Checks: a test case in `test/update.test.js` (a removal that throws
ENOTEMPTY, then the next update clearing both); launcher tests 14 pass.

The fix runs in the launcher doing the update, so it helps from the next
release on: a launcher of 0.1.13 or older still stops on a leftover. Until
then, close the launcher, delete the `update` folder by hand and update
again (or download the release zip).

## Release 0.1.13 beta (2026-10-29): replays, online delay by ping, Vulkan / Direct3D 12 stutters, 4 GB

Published as the GitHub pre-release `v0.1.13-beta`, packaged as 0.1.12 was:
`UMK3-PC-0.1.13-beta.zip` (`launcher/make_release.py` over `electron-builder
--win dir`) and `UMK3-PC-0.1.13-beta-linux-x64.tar.gz` (`electron-builder
--linux dir`, then `launcher/make_release_linux.py`). It carries the five
"After 0.1.12" sections below. Before publishing, the game was built from
the 1.2.59 .ipa in the unpacked Windows package. Known problems taken off at
Mary's word: Reptile's fatalities (it was not Reptile's alone) and the
Vulkan / Direct3D 12 stutters (fixed below). **Mary has not played this
build yet.**

## After 0.1.12: REPLAYS (2026-10-29, in 0.1.13)

Not yet played by Mary. Asked for so that a fight can be watched again to
find bugs and take logs of them (Melee Unlocked's replays as the model).

**Recording** (`rollback_probe.c`, `GameCode.c`). The probe's recorder
(`UMK3_REPLAY_RECORD`, which replayed a fight identically over 3038 ticks)
now records every fight but an online one, by default, to
`replays/recent/<date>_<p1>_vs_<p2>.umkr` beside the exe; only the newest 5
stay, and one shorter than a second is not kept. umk3.ini `replays=0` turns
it off. The file is the setup -- the fighters, the level, the mode, the ten
`Settings` words and training (`PortPractice`), 18 words now -- the two
seeds, then each tick's two engine words and its result's hashes. A replay
takes the recorded settings back for its one fight, since the buttons and
the difficulty change how it plays. While recording the frame step is pinned
to 1, as online: below 60 FPS the game slows instead of skipping ticks.
Online fights are not recorded yet (their ticks go through `rollback.c`).

**Playing** (`umk3-game --replay replays/<folder>/<file>`, a path inside the
exe's folder). The game goes straight into the fight, as `--fight` does, and
`rp_frame` steps it in `GameCodeMain`'s place. A panel along the bottom
(`debug_menu.c`, drawn like the launcher: violet glass, light rules, buttons
with a rim, play lit) holds the status line, a bar to click or drag, and
buttons: to the start, back 5 s, back a frame, play / pause, on a frame, on
5 s, slower / faster (x1/4 .. x4), and the settings menu; each names itself
when the mouse is over it. Keys: Enter or P play / pause, left / right 5 s
(paused, a frame; held, they repeat), up / down speed, M the start, Esc the
settings. Going back loads the nearest keyframe (a rollback snapshot,
`st_rb_*`, every 120 ticks or more, 47 at most) and runs the ticks between
silent and undrawn, 20 ms of them a frame. Pausing draws the next frame and
puts the state back. At the last tick the player stops. Each tick's result is
compared with the recorded one: a difference shows on the panel and goes to
the log (`replay: tick N DIFFERS`, then `replay: the end ... the same as the
recording` or `DIFFERS`). Windows only for going back and pausing: the
snapshots are Windows only.

**Launcher.** A REPLAYS line on the menu (the eight lines re-centred on the
ring) opens the page (`SecReplays.svelte`, `lib/replays.js`): the keep-the-
last-5 switch, the last fights and the kept ones, each with WATCH, KEEP FOR
GOOD (recent to `replays/saved/`), EXPORT… and DELETE, and IMPORT… and OPEN
FOLDER for the kept ones. `play` passes `--replay` to the game.

**The player's top corners** (asked after the first look at the plan). A
REPLAYS button at the top left opens a list of the last fights and the kept
ones (the newest 8), the one playing marked; picking another switches to it
in the same game: this replay ends (logged as `switched to another
replay`), the game leaves the fight as the debug menu's FIGHT does and the
`--fight` path starts the new one's fighters and level, behind a LOADING
screen with its name; the sticks rest and the keys and mouse do nothing on
the way (`rp_switching`). (The first version started a second copy of the
exe instead; Mary asked for no restart.) An X at
the top right closes the game. Nothing else is drawn across the top, so the
health bars stay in sight; the replay's name moved into the status line.

Checks: Windows build without warnings in the new code, Linux compile 84/84,
launcher tests pass, the page and the menu seen in launcher captures. The
panel and playback have not been seen in the game yet.

## After 0.1.12: online lag over the internet (2026-10-29, in 0.1.13)

Not yet played by Mary. She saw lag in an online fight against another PC.
No 0.1.12 online log was on hand; the last one (0.1.11, over EOS) showed, per
600 frames, 75 to 128 holds (a frame shown again while waiting for the other
side), rollbacks always at the deepest the window allowed (7), and the other
side 6 to 9 frames behind. The input delay was fixed at 2 frames, enough on a
local network, not over the internet. Changes (`rollback.c`, `mp_net.c`):

- Inputs go on the wire when they are taken (`mpnet_flush` ticks EOS), not at
  the next frame's poll: about a frame less each way.
- The input delay follows the round trip, measured from the other side's
  acknowledgements: once a second, one frame toward the delay that keeps
  rollbacks near 3 frames, between 2 and 6. Each side's delay is its own (the
  other only receives inputs by frame), so it can move mid-fight: frames it
  skips take the same input, a frame it overlaps drops the newer one.
  `UMK3_RB_DELAY` still fixes it.
- Rollback window 8 -> 12 frames (4 more snapshots, ~25 MB).
- The log's `rollback: frame ...` line and NET STATS show the ping, the delay
  and the longest rollback in ms.

Also seen in that 0.1.11 log, not touched: the second fight (this side player
2) logged a DESYNC every second. Built into Mary's 0.1.12 test folder; not
yet tried between two PCs.

## After 0.1.12: REAL-TIME SHADOWS' note on a row of its own (2026-10-29, in 0.1.13)

Mary saw the note beside REAL-TIME SHADOWS' value ("WITH VULKAN OR DIRECT3D
12") drawn over the label: the row shrinks its text to fit, down to a floor,
and this one was still too long. The note is now a dimmed row of its own under
the option, shown, not chosen (`settings_menu.c`): ONLY WITH VULKAN OR
DIRECT3D 12 on OpenGL, EXPERIMENTAL on the others. Seen right by Mary.

## After 0.1.12: the game's memory below 4 GB, limeMalloc's heap 2 GB (2026-10-29, in 0.1.13)

Not yet played by Mary.

The 64-bit build kept the game's heaps below 2 GB, because a `long` holding an
address was feared to sign-extend. That fear was checked two ways.

**The compiler.** Clang's `-Wint-to-pointer-cast` was run over every source
of the 64-bit build. It found 320 integer-to-pointer casts, and all of them
are from `uint32_t`, which zero-extends: `P32` is `__ptr32 __uptr`, and the
game's `uintptr_t` is `uint32_t`. None are from a signed type, and
`-Wint-conversion` found no implicit ones.

**Running it.** With `UMK3_HIGH_MEM=1`, a test switch in `savestate.c`'s
`reserve_low`, every region starts at 2 GB: the arena at 0x81000000 and the
heap at 0xC1000000. With all of the game's memory above 2 GB, the game:
- booted;
- fought;
- went through FINISH HIM, the continue screen, character select and the main
  menu (8,000 ticks);
- ran a 6,000-tick fight with a finisher request, with no fault.

What changed:
- `reserve_low` now searches below 4 GB, still first fit from the bottom. The
  game's memory sits where it was; only what it never used before can go past
  2 GB.
- limeMalloc's region (`lime_platform.c`) now tries 2048 MB first (was 768) and
  gets it: `lime_heap: 2048 MB`. It is a reservation, and pages are committed
  as they are used. A fight with SMOOTH MODELS uses about 386 MB in all.
- The save-state arena stays at 1024 MB.

Linux keeps `MAP_32BIT`, so it stays below 2 GB. It falls back through the
size list to what fits. Linux compile: 84/84.

## After 0.1.12: Vulkan / Direct3D 12 stutters, compiled shaders, Sub-Zero's strap (2026-10-29, in 0.1.13)

Not yet played by Mary.

**The stutters on Vulkan and Direct3D 12 (Mary's 180 Hz screen).** Each 60 Hz
tick was presented with a swap interval of one refresh (5.6 ms at 180 Hz).
The frame's work (10-12 ms) varies by a few ms, and a frame that ended just
past a refresh was shown one refresh later. The result was 22 ms, then 11 ms,
several times a second. That is what was measured on 0.1.12: 150-330 of
~2,400 frames late. Changing vsync made no difference, because the late
refresh came from where the frame ended, not from vsync.

Now, on a 120/180/240 Hz screen, each frame stays up 2/3/4 refreshes
(`rgl_swap_interval`, set in `game_main.c`'s `pace_frame`):
- Direct3D 12 presents with that sync interval.
- Vulkan's FIFO has no interval, so `rgl_vk.c` keeps a copy of the frame and
  presents it again once for each extra refresh.
- The loop is paced as on a 60 Hz screen.

Measured on Direct3D 12 and Vulkan at 180 Hz:
- Swaps hold at 16.66 ms with 0 late frames a second through a fight.
- A few frames are still late when the frame's work goes past 16.7 ms.
  `UMK3_LOG_PACE=1` now prints the late frames a second.

OpenGL is unchanged.

**Where a fight's frame time goes (measured, D3D12, SMOOTH MODELS 2).**
- `rgl_ff` (transform, index gather, hand-off): ~3 ms.
- Catmull-Clark of the two fighters: ~7 ms.
- With 1 / 4 / 8 threads, the intro had 64 / 38 / 23 frames over 13 ms, with
  smoothing averaging 12.4 / 9.9 / 9.7 ms. The pool stays at 4.
- Open: a fight intro still has frames of 15-19 ms of CPU work. The next
  step is to make the smoothing cheaper.

**COMPILE SHADERS (Khronos' pipeline_cache sample, Microsoft's
D3D12PipelineStateCache).**
- Every pipeline a backend makes is a line in `umk3-pipelines-vk.txt` /
  `umk3-pipelines-d3d12.txt` beside the game, and the driver's compiled
  pipelines are kept in `umk3-pipelines-vk.bin` (`VkPipelineCache`) /
  `umk3-pipelines-d3d12.bin` (`ID3D12PipelineLibrary`, names carrying the
  shaders' hash).
- When the backend opens, it makes them all again, from its own seed list
  (`render/rgl_pipes_*.h`: menus and two fights, 18 / 17 pipelines) and the
  file. This takes 1-7 ms, and no pipeline is compiled in the middle of a
  fight.
- `umk3-game --compile-shaders` does only that and exits.
- The launcher's PLAY has COMPILAR SHADERS ANTES DE JUGAR
  (`compile_shaders=1`), which runs it before the game.

**Sub-Zero's strap stretched to his fist (Mary, his intro, player two, with
SMOOTH MODELS).** The weld was measured on the first pose a skin is drawn in.
In Sub-Zero's intro his hand touches the strap there, and the two were welded
for good. `DrawSkinnedMesh2` (armv7 0x608d8) unwelds the skin by UV: each
record vertex is a copy of the skin vertex its corner names (SKININFO +0x18).
The weld now joins two vertices only when, besides being close, their skin
vertices have the same four bone bytes and weights (+0x20, +0x24):
`umk_subsurf_new_keyed`. For his mesh, 3 of 670 welds were refused, and the
strap stays on his back (captures at ticks 105, 108 and 159). With SMOOTH
MODELS off the strap was always right.

Checks:
- rgl_test: 0 failed on OpenGL, Vulkan and Direct3D 12.
- Linux compile: 84/84.
- Launcher tests: pass.

## Release 0.1.12 beta (2026-10-29): fatality lag, several cores, no vertex-buffer ceiling, shadows, flawless

**Scorpion's fatality lag (Mary: lag in that fatality only).** Measured
with a per-second log of the draws (Scorpion vs Sonya, practice, finisher 2):
in the late phase ~150 draws of 180,216 vertices a frame (the copies of
Scorpion, each a smoothed body expanded to one vertex per triangle corner),
~1 GB sent to the GPU, frames of 889-968 ms (651-679 ms in the scene's
draws). Two causes:
- SMOOTH MODELS' budget of smoothed triangles read `limeRenderedPolyCount`,
  which the game's tick clears; a slow frame runs several ticks between its
  draws, so the budget never filled (logged: 0 draws over it). Now its own
  count, cleared before each present (`port_smooth_frame`, game_main.c),
  250,000 triangles: the two fighters and a third body; copies past it are
  drawn as the model is.
- Direct3D 12 and Vulkan grew their vertex buffer up to 256 MB; past that,
  every overflow waited for the GPU and made a new 256 MB buffer, 3-4 times a
  frame. Now the buffer grows to what the frame needs with no ceiling, and the
  old one is kept until the next flush instead of waiting partway.
After: one 52 ms frame in the whole fatality, the rest under the slow-frame
threshold. rgl_test 0 failed on OpenGL, Vulkan and Direct3D 12; Linux
compile 84/84. Not yet played by Mary.

**Open: random stutters on Vulkan and Direct3D 12 (Mary, RTX 4060: OpenGL
smooth).** Measured on Direct3D 12 (Liu Kang vs Sonya, practice, 40 s, a
180 Hz screen): ~150-330 of ~2,400 frames take 20-23 ms instead of 16.7,
then one ~11 ms frame (the next tick is already due); they come about every
100 ms. Ruled out: vsync (`Present(0)` changed nothing, 289 vs 318), GPU
waits (2 a frame, 0.6 ms), textures rewritten mid-frame or read back (0).
The frame work before the present is ~10-11 ms on Direct3D 12 against
~5.5 ms on OpenGL (the `pace:` log), so the CPU side of rgl_ff (transforming
and expanding every vertex) is the next place to look. Not fixed.

**Several cores.** zig cc ships no OpenMP runtime, so Blender's subdivision
ran on one core: `src/thirdparty/blender/omp_lite.c` implements the
`__kmpc_*` calls (a pool of at most 4 threads, measured fastest; `UMK3_THREADS`
overrides), `CCG_OMP_LIMIT` lowered to 20000, rgl_ff's indexed expansion in
parallel, a ring of 8 recent poses per smoothed mesh.

**Engine memory (Mary asked for more).** The game keeps pointers in 32-bit
words and longs that sign-extend, as on iOS, so its two heaps must sit below
2 GB: the save states' arena reserves 1024 MB and limeMalloc's heap 768 MB
(read at start). A 1024 or 896 MB heap was tried and does not fit beside the
exe; that space is full. Going past 2 GB would mean every pointer read in the
decompiled code zero-extended instead, a change across the whole game.
Measured use is ~386 MB for the whole process, so the heap is not what
limits the frame rate. Everything else (textures, vertex buffers, smoothed
meshes, shadows) is ordinary 64-bit memory with no limit of the engine's.

**Also since 0.1.11:** REAL-TIME SHADOWS drawn the same frame with a steady
light box; Kung Lao's hat in the fight, not only the intro; round end as the
binary's two blocks (FLAWLESS VICTORY on match point, DrawHUD 0x2902c /
0x290a6); Linux keys mapped by scancode (not tested on Linux);
`UMK3_PRACTICE=1` runs a `--fight` as TRAINING.

## Release 0.1.11 beta (2026-10-23): updates that finish, window resize, loads, profile picker, sharp edges

Everything below, "After 0.1.10b", plus Kung Lao's hat and the Esc menu's
picker. Not played by Mary yet.

**Kung Lao's hat pierced by his head (Mary, with a picture).** Measured in
the rest pose with the viewer's own code: 4 head points through the hat
unsmoothed (the original's), 13 at level 1, 45 at level 2; sharp edges
change nothing. The cause is SMOOTH MODELS' correction pass (added for Jax
and Sektor): it makes the surface pass through the model's vertices, and
between them a convex part bulges past the faces; the hat is a scene mesh on
the head bone and is not smoothed. Tried: smoothing the hat too made it worse
(24 / 102: the cone's tip rounds down onto the head); lowering the
correction everywhere fixed it but doubled every fighter's shrink. Done: the
skin inside a piece on its bones (its box, 2 cm wider) gets no correction --
`umk_subsurf_set_fit` per vertex; the game boxes each bone-attached scene
mesh `LIME_RenderScene` draws, for the skin `RenderPlayer` names (a frame
uses the boxes of the one before); the viewer from the attachments it shows.
Measured: 0 and 0 points through the hat, the rest of the body as before.
`tests/subsurf_test.c` I covers the per-vertex share. The game was not run:
its log says `smooth models: N vertices of a skin under a piece on its
bones` the first time it engages -- if Mary's log never shows it for Kung
Lao, the box is in the wrong space.

**The Esc menu like the launcher.** PROFILE's background row opens the
launcher's gradient picker, drawn in software by `plat_ui_gradient`
(`ui_alert.c`) from the component's CSS (colours, sizes, the dial, the 18
presets eight across, the CSS and COPY / CLEAR), over the menu as the
colour list is; the mouse drags the dial and clicks the rest, the keys and
the pad move between the controls (left / right turn the dial 5 degrees, as
the launcher's arrow keys). FROM and TO open the game's colour list. OUTFIT 1
/ 2 is a row. GRAPHICS gains SHARP EDGE ANGLE and SHARP EDGE PRESERVATION
(5 degrees and 5% a press), off with SMOOTH MODELS, as in the launcher. The
launcher's fullscreen frame picture is not in the game (it picks a file).

## After 0.1.10b: updater, window resize, load times, profile picture, sharp edges (2026-10-23, released in 0.1.11)

What Mary reported on 0.1.10b, in the order she sent it, and what was done.
Nothing here has been played by Mary yet; a test build is in
`WORK/test-after-0.1.10b/` (main checkout).

**Launcher update "deletes the game, asks to download everything again".**
Reproduced with the real 0.1.10 and 0.1.10b zips in a scratch folder.
`lib/update.js` mirrored `decomp\`, `runtime\`, `tools\` and `launcher\`:
`decomp\` and `runtime\` have not been in a release since 0.1.6, robocopy
answered 16 for them, and **every Windows update since then ended as "could
not be copied"** (Mary's own `update\apply.log` shows it); the archive stayed
in `update\` (four of them, 570 MB, in her folder) and with 0.1.10b's
self-offer the launcher asked for the same download again. Mirroring `tools\`
whole also **deleted `tools\eos\`** (the EOS SDK and `eos.ini` that 0.1.10
shipped). Now only `src\`, `launcher\` and `tools\build\` are mirrored, and
only when the release has them; the rest is copied without deleting; the
unpacked copy and every archive go either way. Checked: a 0.1.10 install with
a fake game, mods, saves and `tools\eos\` updated to 0.1.10b ends as
installed, keeps all of those, and drops a source the new release lacks.
The game itself (exe, `res\`) was never touched by the script; what Mary saw
as the game deleted is not explained beyond the failed copy -- if it happens
again, `update\apply.log` and the launcher's state are what to look at.

**Losing to Motaro in the debug menu softlocks.** Not reproduced and not
changed: no log of it on this machine, and the code paths (DBG_BOSS, the
debug fight's save/restore in `game_main.c`, `QuitAsLose` -> the continue
screen) do not show it by reading. Needs Mary's `logs\umk3-*.log` of that
session and the exact steps (NEXT IS MOTARO, or a debug fight with Motaro as
fighter 2).

**Resizing and moving the window a few times crashes.** Three causes found
and fixed, none seen crashing here (the game is Mary's to run):
- Direct3D 12: after `ResizeBuffers` the back buffer index was not read again
  (drawing into one buffer, presenting another), and a failed resize went on
  with no buffers. Now the index is re-read, a failed resize keeps the old
  buffers, and drawing is skipped while there are none.
- Vulkan: a failed swapchain re-creation left a retired handle in use; now
  there is no chain until the next frame tries again. The chain was compared
  to the surface's extent, which can be a pixel off the window's, and was
  re-made every frame.
- The render buffer (`render_alloc`, multisampled and window-sized) was made
  again on every frame of a drag; now once the size has held 0.25 s.

**EOS on other PCs.** 0.1.10b was packaged in a worktree without `TOOLS/eos`
and went out with online on the local network alone. `make_release.py` and
`make_release_linux.py` now refuse to package without the SDK and `eos.ini`
(`UMK3_EOS_DIR`, else `tools/eos`, else `TOOLS/eos`; `UMK3_NO_EOS=1` on
purpose). At Mary's request the SDK is now in the repository, only what
online needs: `tools/eos/SDK/Include` (the 45 headers `mp_eos.c` includes on
Windows and Linux, checked by compiling it for both), `tools/eos/SDK/Bin`
(`EOSSDK-Win64-Shipping.dll`, `libEOSSDK-Linux-Shipping.so`) and Epic's
`ThirdPartyNotices`. The product's `eos.ini` (its client secret) is not: the
session's safety checks refused to publish it, so the release scripts take it
from `UMK3_EOS_INI` or the main checkout's `TOOLS/eos/eos.ini`. Without it a
build plays online on the local network alone.

**The "image" file.** `launcher/aditional textures/image.png`, the home
screen ring's picture, is now in the repository (Mary: "inclúyela"), so
every release and compile carries it; the launcher also looks for it in the
release's `launcher\` folder before the first compile.

**Load times.**
- D3D12 and Vulkan: every texture upload made its own command list, submitted
  it and waited for the GPU -- hundreds of waits per load. Uploads are now
  recorded in one list that runs before the next draws.
- Load screens run 100 ms of steps per frame, not 50 (the draw and the vsync
  wait took a fifth of every load).
- The launcher's compile is incremental (an object is kept when its arguments
  match and nothing in clang's `.d` is newer); the `.ipa`'s files are written
  only when their CRC changed (`res/.extracted.json`), the generated tables
  only when their text did. A compile with nothing changed: 13.9 s -> 1.2 s
  here; extraction 3.3 -> 0.5 s, sources 10 -> 0.1 s.
- The 77 s "loading: menus" in one of Mary's logs is the settings menu left
  open during a load, not a load.

**Lag and memory over a long session.** Textures are looked up by name every
frame (the menus' button pictures, hints, the move list), and the lookup was
a `strcmp` walk of every texture loaded so far -- it grew with every stage and
fighter visited. Now a hash. Textures are still never freed (by design, see
`savestate.h`): memory grows with the distinct textures a session sees, up to
the game's set. The log gets a line every five minutes, `memory: N MB, N
textures (N MB of pixels), after N min`, to see whether anything else grows.

**Character editor error with Motaro / Shao Kahn.** Motaro's strike table
names `stk_dummy` three times and the hit box drawing keyed its boxes by name
(Svelte refuses duplicate keys): his page failed. Each strike is drawn once.

**Profile: gradient picker and the second outfit.** Mary's `GradientPicker`
(two colours, an angle dial, presets) replaces the colour / shade / second
colour boxes in PROFILE; the icon can show the fighter in his second outfit
(`<NAME>_VERSUS2.pvr`, framed as the first one's PNG -- measured: the PNG is
the .pvr shrunk 2.12 times on its bottom left; Sonya has no second). The
game draws the same icon; `profiles.ini` gains `|angle|alt` (older files and
versions read as before); online carries both in the look word's high bits.

**Sharp edges for SMOOTH MODELS.** Mary's two specifications (automatic sharp
edge detection; two sliders). In `umk3_subsurf.c`: each interior edge's
dihedral angle, measured once on the positions the mesh is made with; an edge
over the threshold gets Blender's crease (`strength * levels`), and CCG's own
crease and corner rules keep it -- fractional strength is Blender's
semi-sharp crease. Open edges keep their crease; three-face and degenerate
edges are never sharp; 180 degrees or 0% is the old subdivision exactly.
Default 80 degrees, 100%: over the fighters' 74,646 interior edges 38% turn
by more than 30 (Blender's auto smooth angle would make them blocky), 9.6% by
more than 80. Sliders in GRAPHICS (under SMOOTH MODELS) and in the model
viewer (live), `umk3.ini sharp_edge_angle= sharp_edge_strength=`; the game
reads them at start. `tests/subsurf_test.c` A-H all pass (cube corners kept
exactly, smooth tube unchanged, threshold monotonic, levels 1-3, corners,
open sheet, non-manifold/degenerate, regression).

**Tests run:** `tests/rgl_test.c` on OpenGL, Vulkan and D3D12, x64 and x86:
0 failed. `tests/subsurf_test.c`: all checks passed. Launcher tests
(`extract`, `ini`, `update`): pass. Full compile of the game with the
launcher's pipeline: OK. The game was not run.

## Release 0.1.10b beta (2026-10-23): video settings, two columns

Published as the GitHub pre-release `v0.1.10b-beta` (package version
`0.1.10-beta.b`), packaged as 0.1.10. New: the settings screen's
VIDEO SETTINGS box (`FE_Task_Settings`, port-only BOXRT at 0x145, 0x59,
answer 5, `set_menu_open_video`); two columns in every settings list
(`ui_menu_split` in debug_menu.c breaks at a "\002" heading, half way when
there is none or a column would pass 16 rows; `plat_ui_menu` and
`PortControlsPanel` take that split; `ui_geo_row` maps the mouse); a row
too long for its column is drawn smaller (`al_width`, `rich_width`);
CONTROLS split into FIGHT / MENU headings. **Mary saw the first version**
(columns split half way) and asked for whole sections and the FIGHT / MENU
split; that version is built but not yet seen by her. Left/right still
change a value; they do not move between columns.

**Tried by Mary at this release:** the Linux package works on a Linux
machine (after the Linux fixes of 0.1.6-0.1.10), and the Vulkan and
Direct3D 12 renderers play. Neither is a known problem any more.

**Launcher bug in the published 0.1.10b:** `compareVersions` cut
`0.1.10-beta.b` at the `-` and read it as 0.1.10, so this launcher offers
`v0.1.10b-beta` as an update to itself (noted in the release's known
problems). Fixed in `lib/update.js` with test cases after publishing
(PR #117); GitHub's immutable releases refuse new assets, so the fix
ships with the next version.

## Release 0.1.10 beta (2026-10-23): kombos, SMOOTH MODELS, GPL

Published as the GitHub pre-release `v0.1.10-beta`, packaged as 0.1.9 was:
`UMK3-PC-0.1.10-beta.zip` (`launcher/make_release.py` over `electron-builder
--win dir`) and `UMK3-PC-0.1.10-beta-linux-x64.tar.gz` (`electron-builder
--linux dir`, then `launcher/make_release_linux.py`). It carries everything
in the three "After 0.1.9" sections below, and the kombo fix (issue #114).
Before packaging, the game was built from the 1.2.59 .ipa in Mary's test
folder (64 and 32 bits, both succeed). **Mary has not played this build
yet**: the kombo fix, the TEXTURES page, the folders and the animated stage
export are untested by her; the repeated death screams are still open.

## After 0.1.9: smooth models fixed in the game, stage animation export, folders, TEXTURES page (2026-10-23, released in 0.1.10)

**SMOOTH MODELS: dark wedges and black spots (fixed, Mary confirmed both in
the viewer and the game).** Two causes:
- UVs: Blender 2.79's subdivided UV mesh moves a UV island's rim like any
  boundary, and where the rim bends inwards it leaves the island and samples
  other parts of the texture. Now each output UV is its face's own corner UVs
  mixed with the loop weights (`umk3_subsurf.c` build_output), so it stays in
  the face's UV triangle (Blender 2.91+ "UV Smooth: None"). The UV mesh still
  decides which output vertices are shared. Checked on a flat grid with UV =
  position: interior UVs equal positions (level 1 exact, level 2 within 0.01).
- Light: the game took the skin's triangles and positions but the frame
  record's light through the record's indices; where those differ a corner
  took another vertex's light, some near black. `smooth_models.c` now builds
  the surface from the frame record alone, as `LIME_RenderMeshSingleIndexed`
  draws it: its indices, UVs and light per record vertex, positions from
  `RenderVerts`. A cache entry is keyed by the skin and an FNV-1a hash of the
  record's indices and UVs.

**Builds into the test folder take `src/` from the test folder**, not from the
repository (`node launcher/app/cli.js <ipa> --arch x64 --root <folder>`
compiles `<folder>/src`). Copy the changed sources there first, then check the
exe holds a string from the change. Three builds this session missed their
changes this way.

**Exports and mods by place (Mary).** `launcher/app/ui/src/lib/mods/owners.js`:
- Exports: `exports/Characters/<fighter>/<FORMAT>`, `exports/Stages/<stage>/<FORMAT>`,
  `exports/Models/<model>/<FORMAT>`; a texture alone goes to its fighter's or
  stage's `Textures`, or `Interface`, or `Effects`. The viewer's texture and
  rig exports and the character editor's go to the same places.
- Mods: a replaced texture goes into the mod at the same place
  (`Stages/The Pit III/PIT1.png`); a model imported from Blender into
  `Characters/<fighter>/`. The game takes a mod's files by name from any of
  its folders (`runtime/mods.c` walks them), so nothing changed in the game.
  `lib/mods.js` putFile takes a path and removes a same-named copy elsewhere
  in the mod; exportSave takes a folder path (each part a safe name, four
  deep at most).
- A texture's owner: a texture a stage's meshset uses is that stage's (so
  JADE_SKY is Jade's Desert's, not Jade's); a `*_COMPLETEMAP` is the
  interface's; a stem naming a fighter (at its start first) is that
  fighter's; a texture another meshset uses is an effect; anything else is
  the interface's. 1582 textures sort into 27 fighters (1065), 16 stages (164),
  88 effects and 265 interface.

**TEXTURES page in MODS (Mary: stage and menu textures in their own
section).** Fighters, stages (a list each), interface and menus, effects:
every texture with SEE, REPLACE (PNG) into the chosen mod and EXPORT (PNG);
the mod's own ones are marked.

**Issue #101, animated stage export.** EXPORT > STAGES > WITH ITS ANIMATION
(FBX, USDA, USDC, USDZ): each scene object that is ever shown is a bone of its
own with its mesh bound to it; each frame's key gives the bone its palette
rotation, translation and scale relative to its first shown key, and a key at
alpha 0.03 or below scales it to nothing. FBX gets `Lcl Scaling` curves and
USD `SkelAnimation` scales samples when a pose has a scale. Checked: frame 0
equals the static export exactly; on Scorpion's Lair (1001 frames, 43
objects) every shown vertex at frames 3, 400 and 999 matches the scene's own
placement within 0.0004. **Not opened in Blender or a USD viewer yet.**

**Issue #114 (Liu Kang's 7-hit kombo, the opponent slides away): a real
difference found and fixed, not yet tried in the game.** The chain rules all
match the binary: `t_r_hi_punch` / `t_r_lo_punch` bump the punch count at
proc+0x4c (`inc_p_block`), `t_cc_hi_punch` (6, or 4 for the machine or a
player holding away) and `t_cc_lo_punch` (5 / 3) with `t_ccp3` push the pair
apart through `t_separate_us` once the count reaches the threshold, and
`back_to_normal` (from `t_local_reaction_exit`) clears it. Every writer of
proc+0x4c in the binary was listed (a scan of all `str ..., #0x4c]`):
`inc_p_block`, `t_avoid_corner_trap_b`, `t_block_exit`, `back_to_normal_px`;
the two in `t_combo_air_pause` are its literal pool.

The difference is in the combo recogniser. `combo_scan_a11` walks a combo
table (entries of 0x18 bytes, `field48` moving along) looking for the button
just pressed. On a match the binary writes the list's start to 0x1c only
(0x32780, 0x3278e) and leaves `field48` on the matched entry; the port also
put `field48` back at the start. `t_comb2` then reads the next move from
`field48 + 4` / `+ 0x14`, so in the port any kombo whose button matched a
later entry went on with the first entry's continuation. Only a player's
kombos pass through the scan (`t_comb0`: the machine goes straight to
`t_comb8`). Also fixed: `t_r_combo0` skips `set_no_block` when proc+0x10 bit
0 is set (0x45da8 branches to 0x45d32).

`tools/decomp/factdiff.py` over `mkcombo.c` and the combo and punch
reactions in `mkreact.c` (transcriptions from `armrecomp/recomp.py --func`):
the only differences left are the handler addresses stored into the frame,
which the reader does not resolve to names, and the port's `printf`
diagnostics (`separate us:`, `corner trap:`), still in place until Mary
confirms.

**Death screams in friendships and animalities (open).** `t_friendship_complete`,
`t_end_friend_proc`, `t_friend_ender` and `death_blow_complete` match the
binary. The `death scream:` line now also names the handler the thread loop is
running (`port_mk3_running`, mk3.c) and the caller of `group_sound`. Needs a
log from the current build (its PDB is kept in `WORK/pdb-0928/`).

## After 0.1.9: SMOOTH MODELS, crash report context, GPL (2026-10-23, released in 0.1.10)

**SMOOTH MODELS** (Mary): an option, OFF / LEVEL 1 / LEVEL 2, that draws the
fighters through Blender's Weld and Subdivision Surface (Catmull-Clark)
modifiers, "extracted from Blender's code". Mary chose copying Blender's code
over a clean reimplementation, knowing it makes the project GPL.

- `src/thirdparty/blender/`: Blender 2.79b's CCGSubSurf files unchanged (the
  last Blender whose own C does Catmull-Clark; later ones use OpenSubdiv),
  stand-in headers for the Blender headers they include, and
  `umk3_subsurf.c`: the weld ported from 4.2.0 (`kdtree_impl.h`
  calc_duplicates_fast, `mesh_merge_by_distance.cc` "All" mode: mean of a
  merged group, faces with a repeated vertex removed, the first of faces with
  the same vertices kept) and the subsurf glue from 2.79b `subsurf_ccg.c`
  (positions and UVs as two CCG surfaces, `BKE_mesh_uv_vert_map_create` for
  the UV vertices and seams, `get_ss_weights` for per-corner data). See its
  README for which file is which.
- Game: `src/runtime/smooth_models.c`, called from `RenderAnimatedCharacter`
  (Players.c) for the body, the second skin and the shadow, in place of
  `LIME_RenderMeshSingleIndexed` when the option is on. Positions are the
  skin's (`SkinnedVerts`, from the `DrawSkinnedMesh2` just before), topology
  and UVs the skin's own, the light the frame record's per corner. The weld
  distance is Blender's default, 0.001 m = 0.1 game units (centimetres). One
  surface per skin, dropped when `LIME_FreeSkin` frees it.
- Viewer: SMOOTH MODEL (OFF / LEVEL 1 / LEVEL 2) and SMOOTH next to LOOP for
  smooth animations: the same C as WebAssembly (`mods/subsurf.js`,
  `scripts/build-subsurf.js` regenerates `subsurf_wasm.js`; the CSP allows
  'wasm-unsafe-eval'), and frames blended like the game's GetSlerpedQ
  (`rig.js` framePoseBlend).
- Option: `smooth_models=0|1|2` in `umk3.ini`, the launcher's GRAPHICS > VIDEO,
  the in-game GRAPHICS > VIDEO row (applies at once).

**Verified:** `tests/subsurf_test.c` (a triangulated cube with seam
duplicates: the weld merges all 16, the result is closed, wound outwards,
inside the cube, UVs and corner values in range; levels 1 and 2). The
WebAssembly gives the same counts. On real skins (Kabal, Kano, Scorpion,
Ermac) no NaN, level 2 evaluates in 1.4-4.4 ms; the open edges left are the
models' own openings (none within 2 units of another shell for Kano, Scorpion,
Ermac; Kabal's 41 near ones are merged by the weld). Both exes build from
Mary's .ipa; 83 of 83 sources compile for Linux. **Not seen in the game or the
viewer yet:** Mary runs it.

**Linux had no sound at all (issue #104, fixed, not heard on Linux yet).**
The Linux package builds with `UMK3_NO_SDL_MIXER` (no library beyond SDL2),
and in that mode every audio entry point of `platform/sdl_audio.c` was empty.
Now that mode mixes on an SDL2 device itself: 16 effect voices (the mixer
path's conversion and voice stealing) and one music stream, the MP3 decoded
by libmpg123 loaded with dlopen when the first song plays (Fedora / Bazzite:
mpg123-libs). Without libmpg123 the log says so and only the music is
missing. 83 of 83 sources compile for Linux. The same issue's 6-button High
Punch on Y and the moves-list button: the SDL pad goes through the same
configured masks (`port_pad_action`, `g_pad6`) as Windows; the report is from
0.1.6, before that configuration existed. Not changed; to be checked again on
0.1.9 or later.

**SMOOTH ANIMATIONS on the select screen and in the intro (fixed, not seen
yet):** there PlayerAutoSmoothAnims blends with its own windows (40, 20)
nearly all the time, and `port_smooth_pose` left any blend of the game's
alone, so the option changed nothing there. With the option on it now blends
from the frame the game's blend is mostly on.

**Open, from Mary 2026-10-23:**
- Death screams repeat in friendships and animalities (fatalities fixed).
  Checked and ruled out: a state that screams and sleeps without moving on
  (none), the sound-number order before each sound call against the binary
  (`str [rX, #0x1c]` before `bl`: three candidates, all three false or
  faithful -- tl_bomb33 stores 0 from `sl`; the script interpreter's opcode 15
  stores into obj and calls ochar_sound(ref), as the binary does). The
  `death scream:` diagnostic names the handler: a log of a friendship and an
  animality from the 2026-10-23 09:28 build (its PDB is in the test folder)
  will name it.
- Issue #114: in Liu Kang's 7-hit kombo the opponent slides away and the
  kombo cannot be finished. Not investigated past the corner rule
  (`t_avoid_corner_trap`).
- Issue #101: export the stages with their animations and textures.

**Mary's first look at SMOOTH MODELS: holes and lag (fixed, not seen yet).**
- Holes in cloth (a fighter's trousers): the weld removed faces with the same
  three vertices everywhere; Blender's does it only among faces touching a
  welded vertex (`weld_poly_loop_ctx_alloc`, `is_vert_ctx`). The game's models
  draw cloth both ways with the same corners, so the back faces went. Now as
  Blender.
- A piece over another showing what is under it (Kano's eye plate, Sektor's
  helmet): Catmull-Clark pulls an open rim inwards. Open edges now get crease
  1.0 (Blender's own crease, creaseFactor = the level).
- Closed pieces that overlap (Jax's head in his neck): Catmull-Clark shrinks
  each, opening a gap. **Not Blender:** one correction pass in
  `umk_subsurf_eval` -- each control point moved by how far its subdivided
  self fell short, then subdivided again -- so the surface passes near the
  model's own vertices (a cube's corner within 0.13 at level 1). Sharp corners
  bulge a little in exchange.
- Lag: every frame did a full CCG sync (hash maps, allocations); now one full
  sync when the mesh is made and CCG's partial sync per frame, and an
  unchanged pose is not evaluated again. Native cost per fighter per frame,
  with the correction pass: ~1.2 ms at level 1, ~4 ms at level 2. The shadow
  draws the plain mesh again. Under Vulkan / Direct3D 12 indexed triangles
  were transformed once per index (`rgl_ff.c`); each vertex is now
  transformed once and gathered (`tris_indexed`), rgl_test 0 failed on all
  three renderers, 64 and 32 bit.

**Crash reports and the session log** start with the version (`UMK3_VERSION`,
passed by the launcher that compiled the game), 32/64-bit, the system
(Windows version by RtlGetVersion, Wine if present; uname on Linux), the
renderer drawing and the one asked, the GPU (GL_RENDERER / GL_VERSION, which
names the card under Vulkan and Direct3D 12 too), the video settings,
language, smooth animations / models and how many mods are on
(`port_report_context`, game_main.c). Linux still has no crash report of its
own; the session log carries the same block.

**Licence:** GPL-2.0-or-later from here on (`LICENSE`); 0.1.9 and earlier stay
MIT.

## After 0.1.9: SMOOTH ANIMATIONS (2026-10-22, released in 0.1.10)

Mary asked for an on/off option that makes the fighters' animations look
smoother, drawing only, without changing the animations.

- **What the game does:** a fight frame is held for several 60 Hz ticks and
  drawn as a hard cut. The iOS original ran `PlayerAutoSmoothAnims` with a
  window of 2 in fights (a delayed blend); the port sets it to 0 because the
  delay felt like input lag (game_main.c).
- **The option** (`port_smooth_anims`, `smooth_anims=` in `umk3.ini`, the
  launcher's GRAPHICS > VIDEO checkbox, the in-game GRAPHICS > VIDEO row) runs
  `port_smooth_pose` (GameCode.c) from `RenderPlayer` (the fight and the
  select screen) and before both intro draws, with one state per PLAYER; the
  fight's projectile slots are skipped. The first version only covered the
  fight, and Mary saw no change in the intro. When the game's frame changes, the drawn pose blends from the
  previous frame into the new one over as many ticks as the previous one was
  held, at most 5 (up to 4 ticks, 67 ms, behind the logic frame while
  blending). It writes only `frameB` (+0x520) and `t` (+0x524); `frameA`
  stays the game's frame, so the mesh record, the second skin and the scene
  events are the game's. No blend across a non-skinned frame, a second-skin
  change, a character/model change, 16/35..41, or IsLiaProblem /
  IsOstrichProblem; a blend the game set itself is left alone.
- **Verified:** both exes build from Mary's `.ipa`; launcher tests pass
  (ini round trip includes `smooth_anims`). **Not seen in the game yet:**
  Mary runs it.

**Crash when a fighter takes Kabal's zap (fixed).** Mary's next log printed
`csound: character 297758 out of range (event param 0x48b1e38)`. 0x48b1e38 is
`G + 0x390` in the 64-bit exe with character 10 (Kabal) added as `10 << 8`:
player 0's hit queue, which `uhq_entry` leaves in 0x1c at every reaction
start. `t_r_tusk_zap` (armv7 0x46324), the reaction to Kabal's zap, stores
`field1c = 0` BEFORE `bl his_ochar_sound` (0x46396 / 0x46398); the port had
the store after the call, so the sound number was the pointer. On iOS that
read a wrong entry quietly; on the PC it crashed. `factdiff` compares stores
as a multiset, so a store moved past a call is invisible to it.

**Fatality death screams repeat, fatalities that do not finish (open).**
Every fatality, Mary says. Ruled out: the event queue (cleared at every
`mk3_update`), the scene events (visual only), the rollback probe (off unless
set), `instck` (no -3 refusals the binary lacks). Diagnostics in the build,
to find the handler instead of guessing: `death scream: character N, handler
0x..., token 0x..., level N` (other.c group_sound, kind 9) and `mk3: tick
abandoned, handler 0x... refused token 0x...` (mk3.c). The handler address
minus 0x400000 is its offset in the 64-bit exe (llvm-symbolizer with the PDB).

**Crash when two projectiles meet.** SCORPION vs KABAL, both throwing
at once: `AddNewGameEvents` -> `get_csound` read past `ochar_sound_tables`
(26 rows) -- a character sound event (MKEvent 2/3, param = char << 8 + n)
carried a character number of 26 or more. The four senders (`ochar_sound`,
`ochar_sound_n`, `ochar_sound_c`, `his_ochar_sound`, armv7 0x57b94..0x57bfc)
match the binary, so the bad number comes from what calls them. Until the
sender is found, Blood.c skips such an event and prints `csound: character N
out of range (event param 0x...)` to the log: the next report gives the value.
Mary also reports screams repeating when a fighter takes a fatality, and
fatalities whose animation does not finish: not investigated yet.

## Release 0.1.9 beta (2026-10-22): Vulkan and Direct3D 12, Linux fixes

### Renderers (src/runtime/render)

Mary chose renderers written for the game over a translation layer (Mesa's
Zink / D3D12 drivers were offered).

- `rgl_front.c` defines every GL 1.1 call the tree makes (the list
  `platform/win32_gl_cdecl.c` had, now deleted) as plain C on every target.
  With OpenGL it forwards to the driver's entry point, fetched by name
  (opengl32.dll; libGL.so.1 by dlopen, so Linux no longer links libGL).
  `platform/gl.h` strips dllimport/stdcall on all of Windows, not only
  32-bit.
- `rgl_ff.c`: OpenGL 1.1's fixed function as the game uses it -- three
  matrix stacks, enables, blend, alpha test, depth, cull, colour mask,
  viewport and scissor, current colour, texture environment, one texture
  unit with its parameters and mipmaps (box-filtered on the CPU), client
  arrays and glBegin/glEnd, pixel store, glPushAttrib, and the framebuffer
  objects game_main.c's 3D resolution and antialiasing use (answered
  through plat_gl_proc). Draws are assembled into transformed triangles
  or lines and handed to a backend with a pipeline key.
- `rgl_vk.c` (Vulkan 1.0, loaded at run time) and `rgl_d3d12.c` (Direct3D
  12, Windows): one frame in flight (OpenGL drew with glFinish after each
  swap), one command buffer in the game's order with a flush when a texture
  in use is rewritten or pixels are read, render passes / targets that
  load, clears inside the scissor, pipelines cached by state, MSAA targets
  resolved, scaled blits (vkCmdBlitImage; a textured quad on D3D12).
- Shaders: `render/shaders/ff.vert`, `ff.frag` (glslang 16.6.0 -> SPIR-V)
  and `ff.hlsl` (fxc, SM 5.1), embedded by `shaders/build.py` into
  `rgl_shaders_vk.h` / `rgl_shaders_d3d12.h`; the game's build needs
  neither tool.
- Vulkan headers 1.3.296 in `platform/vulkan-include` (Apache-2.0 / MIT).
- Chosen with `renderer=opengl|vulkan|d3d12` (game_main.c read_config),
  GRAPHICS > VIDEO in the launcher, or Esc > GRAPHICS > RENDERER (from the
  next start). A backend that does not start falls back to OpenGL.
- **Checked:** `tests/rgl_test.c` draws the same calls on a hidden window
  with each renderer and reads the pixels back: clear, an untextured quad,
  a 2x2 texture's orientation, MODULATE / REPLACE, two blend modes, the
  alpha test, depth, culling (back and front), a scissored clear, the 3D
  resolution path (a 4x multisampled buffer resolved, then scaled onto the
  window) and three presents. 22 checks, all pass for OpenGL, Vulkan and
  Direct3D 12, 64-bit and 32-bit, on an RTX 5070. Vulkan's front face had
  to be counter-clockwise (the first guess, clockwise, failed the cull
  checks). **The game itself has not been run on them: Mary's test.**

### Move list (GameCode.c DrawCharacterPage)

A tester reported the fatality page showing the previous page's entries.
Both sections of a MovesListTab entry point at the same table (Kano:
0x103958 for both, read from the binary), and page 4 reads the notation at
`(section 1's rows + row) << 6` (armv7 0x1fd74..0x1fd7e); the port started
section 2 at row 0, so the finishers' names came with the specials'
buttons. Fixed; not yet seen in the game.

### Linux

- The game reads `umk3.ini` and `res/` beside its executable
  (`/proc/self/exe`), as on Windows; before, `res` came from the current
  folder and umk3.ini was never read, so nothing the launcher set reached
  the Linux game.
- `text.c` included no `<stdarg.h>` (Windows' headers bring it); found by
  `tools/ci_compile_linux.py`, which compiles every Linux source with the
  bundled headers only (78 of 78), and runs in `.github/workflows/linux.yml`
  with the launcher's tests. It cannot link: the data tables come from the
  .ipa.
- `launcher/app/cli.js` with `build-game.sh` / `build-game.cmd`: the
  launcher's build from a terminal, run with its own Electron as Node.
  `install-shortcut.sh` writes a .desktop entry; `README-linux.md`
  (packages by distribution, what to run, writable folder, renderer,
  internet play); `eos.ini.example`; `make_release_linux.py` packs the tar
  with the executable bits.
- From a tester's notes (Mary relayed them): AppImage was not made; the
  CI cannot build a known .ipa (it is copyrighted) or run the game under
  xvfb.

## After 0.1.8: in-game language, viewer layout, texture replacement (2026-10-22, released in 0.1.9)

What Mary asked for after 0.1.8, before the Vulkan and DirectX 12 work. The
list of what works and what comes next is now [GOALS.md](GOALS.md).
**Mary has not tried any of it yet.**

### Game

- **LANGUAGE in the settings menu** (GRAPHICS > INTERFACE, settings_menu.c):
  the system's, English, Spanish, French, German, Italian, Korean, Chinese,
  taken at once. `port_language_set` (game_main.c) sets `Language` as
  start_app does (English when Info.plist has no `TOS_URL_` for it) and
  loads the text table again as Task_LoadGeneralData does
  (`LoadTextData(LANGUAGE_TEXT_xx)`); the old table stays allocated, since a
  screen may still hold one of its strings. The port's own menus follow
  `Language` already. Written to umk3.ini as `language=`, the launcher's key.
  Compiled for both builds; not run.
- **A mod's texture now serves the game's smaller copies** (mods.c
  `mods_find_texture`): X_LITE and X_LOW by X, X_LITE2 and X_LOW2 by X2. At
  IPHONE texture quality a fighter is drawn with its 256 `_DIFFUSE_LITE`
  skin (Players.c `port_load_lite`), so a mod with only `KANO_DIFFUSE.png`
  did not show in a fight: the likely reason behind Mary's "it does not
  apply". Checked standalone against a mods folder (all seven names
  resolve).

### Launcher

- **Linux link fix** (launcher/app/lib/compile.js): Mary's Linux build got
  as far as linking and stopped at `ld.lld: error: /usr/lib/libGL.so.1 is
  incompatible with elf64-x86-64`. On Fedora and its kin /usr/lib holds the
  32-bit libraries and /usr/lib64 the 64-bit ones; the library search
  started at /usr/lib. Now the 64-bit directories come first and each
  library is checked for the build's ELF class before it is passed to the
  linker. Not yet rebuilt on Linux.
- **Checked on Mary's Rain mod** (OLDSUBZERO_DIFFUSE2.png, 1024): `putTexture`
  run in Electron wrote OLDSUBZERO_DIFFUSE2_LOW.png (512) and
  OLDSUBZERO_DIFFUSE2_LITE.png (256), the game's own sizes; the viewer's
  reader (lib/mods.js `resRead`, now with the same LOW / LITE / LITE2 /
  LOW2 fallbacks as the game) returns the mod's three files with SHOW WITH
  Rain and the game's for the rest.

- Every font size is in a new unit `--t` (tokens.css), `--u` x 0.82: all
  the text is smaller, the boxes stay the same size. The hitbox editor's
  label too.
- MODS uses the whole window (App.svelte `.stage.wide`).
- **Viewer**: the list on the left, the model in the middle, its options on
  the right (animation, outfit, bones, wireframe, the target mod, textures,
  Blender, export); FULL SCREEN (the page's fullscreen, Esc leaves);
  REFRESH FOLDERS (`reloadMods`: the mod list and every cached mod file read
  again, the open item opened again; the manager's REFRESH does the same).
- **TEXTURES by fighter**: a fighter list over the texture list
  (`^(IPAD)?<ID>(_|BABY|BABILITY|PORTRAIT|X_)`); SEE ITS TEXTURES from a
  fighter.
- **REPLACE TEXTURE** in the viewer for fighters, stages, models and
  textures, and in the editor's TEXTURES (`lib/mods/image.js`
  `putTexture`): any picture the window decodes (PNG, JPEG, WebP, GIF, BMP,
  ICO, AVIF, SVG) and TGA (own decoder, checked on plain and RLE files),
  written as the texture's PNG, and with MAKE THE LOW AND LITE COPIES (on
  by default) each smaller copy the game has, at that copy's own size.
  With it off the editor lists the copies to replace one by one.
- Viewer, fighters: TEXTURE QUALITY NORMAL / LOW / LITE shows the outfit
  with the game's smaller copy (the separate TEXTURES list there repeated
  the OUTFIT one and is gone); REPLACE TEXTURE takes the outfit shown.
  SPEED 0.1x to 3x beside the frame bar. The home menu keeps its old text
  size (Mary).
- Viewer: Reptile and Noob Saibot showed Scorpion's texture. Their meshsets
  carry a mesh textured SCORPION_DIFFUSE of the same triangle count as
  their own, and the block's texture was taken from the first match; now
  the fighter's own <NAME>_DIFFUSE wins (assets.js loadFighter).
- Viewer: Kung Lao's hat. What rides a fighter's bones is in its .scene: a
  key per frame with the visibility, a placement matrix (palette) and, in
  byte +4, the bone (RenderScene.c scene_attach_to_bone; parseScene now
  reads it). The meshset meshes it names are placed by the key's matrix
  and then the bone's, frame by frame: the hat on bone 7 (head) or in a
  hand (11, 19) when a throw has it there. ACCESSORIES turns them off.
- **COVER** takes any picture too, made a PNG no wider than 640 in the
  window. Before, the file was copied as it was and a cover over 4 MB (a
  photo) was never shown.

## Release 0.1.8 beta (2026-10-22): character editor, mods in the viewer, Blender round trip, playable bosses

Published as the GitHub pre-release `v0.1.8-beta`, packaged as 0.1.7 was
(`launcher/make_release.py` over `electron-builder --win dir`; `electron-
builder --linux tar.gz` repacked with exec bits). On top of the MODS section
below (unreleased until now), what Mary asked for next:

### Motaro and Shao Kahn as players (debug menu FIGHTER 1/2)

- Mary's crash report (`running address 0x04840a04`, SHAO KAHN vs MOTARO,
  both builds, "always been there"). Reproduced with no window: the headless
  fight simulator (`fight_headless.c`) built with a crash handler, Shao Kahn
  as player 1 holding one button. The game never hands a boss to a player,
  and the per-fighter rows a player's buttons read stop at 24 or 25 words:
  - `DoSwitchJump` (other.c) read `row[25]` past the button rows and called
    the next table as code. Port guard: no button handler for c >= 24.
  - `get_char_ani*` / `get_his_char_ani*`: the bosses' animation tables hold
    38 animations, the others 73, and Motaro's second table is not a table.
    A flip read frame data as an animation (`find_last_frame` from
    `t_do_flip`). Port guard `ani_fetch`: a boss's missing animation is its
    stance.
  - `get_char_stk`: Motaro's strike row has 7 entries and Shao Kahn's 6
    (22 to 27 for the others). Port guard: none, and the two strike checks
    treat a missing strike as no hit.
- Checked: 736 headless fights, both bosses as player 1 and 2 against four
  fighters with 46 held inputs each, none crash; ordinary fights unchanged.
  **Mary has not played it yet.** The bosses only do what the game gives them.

### Mod data: `data.ini` over the fight tables

- Both table generators (`launcher/app/lib/extract/logic_tables.js`,
  `tools/build/logic_tables.py`) end `logic_tables.c` with
  `umk3_logic_names[]`: every word table by its name in the binary, its
  address and length.
- `mods_apply_data()` (runtime/mods.c), called after the asset root is set:
  each mod's `data.ini` lines `table[word] = value`, lowest priority first.
  Unit-tested standalone (priority, signed values, unknown names reported).
- A strike record (`stk_*`, 7 words, `strike_check_regs`): reach, top,
  width, height (signed 16-bit, measured from the fighter facing right:
  left = x + reach - width), reaction, damage (high byte full, low byte chip
  on block), squeeze. Shared rows: the six ninjas use `nj_strikes`, the
  three robots `robo_strikes`, the three female ninjas `fn_strikes`.
- Data mods change the fight: online, both players need the same mods.

### Launcher

- **CHARACTER EDITOR** (`sections/mods/ModEditor.svelte`, new tab): per
  fighter, the basic strikes (damage, chip, box, reaction) with a visual
  hitbox editor (`HitboxEditor.svelte`, drag to move, corner to size); the
  special moves and finishers the move list names (`seq_<fighter>_*`), with
  the missing ones marked (Noob Saibot, Motaro and Shao Kahn have no
  specials; Reptile and the hidden ninjas lack finishers); every per-fighter
  numeric table; the game's texts (a copy of `<language>_text.dat` in the
  mod: names, move list); the fighter's textures replaced by PNG. Reads
  `build/logic_tables.c` (`gameTables` in lib/mods.js).
- **Viewer**: SHOW WITH the game alone, the mods that are on, or one mod
  (`resRead(rel, layer)`, pictures told apart by their bytes); EXPORT ITS
  TEXTURES; EXPORT RIG (FBX); REPLACE ANIMATION / REPLACE MODEL from an FBX
  (`ui/src/lib/mods/fbxin.js`): a binary FBX reader, the FBX transform
  chain, and a similarity fit from the file's cluster rests to the game's
  T-pose or bind pose, so Blender's axes and units do not matter. An
  animation replaces one clip's frames in the `.skinanim` (resampled to the
  clip's length); a model is written as a new `.skin` on the same bones
  (each material to one of the fighter's blocks). Checked through Blender
  5.2 (import and export with defaults): Kano's clip back within 0.05
  units, Sindel's model (2 blocks) within 0.14; from the T-pose rest the
  model within 3.7 (the T-pose fit's own error). **The game has not loaded
  a replaced .skin yet: Mary's test.**
- Manager: COVER (cover.png/jpg, preview.* still read), SEE IN THE VIEWER.
- Not done: duplicating a fighter into a new slot (27th). Every per-fighter
  table of the game (strike rows, animation tables, the select screen's 26
  places, names, sounds, portraits) would have to grow; a session of its own.

## After 0.1.7: MODS section, game-side mod overlay, Linux build fixes (2026-10-22, released in 0.1.8)

Mary asked for a MODS option in the launcher's menu: a mod manager, a viewer
of the game's files and an exporter for Blender. All three are in, plus the
two Linux faults she reported on 0.1.6/0.1.7.

### The game reads mods (`src/runtime/mods.c`)

- `<game>/mods/<folder>/**` is indexed by lowercased file name at start-up
  (`mods_init`, called from `set_asset_root`). A mod replaces a game file by
  carrying a file of the same name, in any sub-folder.
- `mods/mods.ini` holds the order, highest priority first, as `on=<folder>`
  / `off=<folder>` lines; folders it does not name are on, after the rest.
  The first mod in the order that has a name wins.
- Hooked in `lime_platform.c` `resolve()` (every `limeLoadFile`, sound and
  music path) and in `draw_gl.c` `load_rgba`, where textures also match by
  stem (a `.png` in a mod replaces the game's `.pvr`) and a mod's `X` also
  serves `X_LOW`.
- `mod.ini` and `preview.*` at a mod's top level are the mod's own and are
  never served. Tested standalone (priority, sub-folders, _LOW, unnamed
  folders on).

### Launcher: MODS (`ui/src/lib/sections/SecMods.svelte`, `lib/mods.js`)

- **Manager**: create a mod (name, author, category: textures, audio, music,
  models), order (up/down = priority), on/off, category filter, preview
  picture, details with every file and the game file it replaces (files that
  replace nothing are flagged), add files, open the folder, delete (a second
  press). Writes `mods/mods.ini` and `mods/<mod>/mod.ini`.
- **Viewer** (three.js 0.170): fighters, stages, other models and textures
  from `res/`. Fighters are skinned on the CPU from the game's `.skin`,
  `.bones` and `.skinanim`; one clip or all, play/pause/frame, outfits,
  bones, wireframe, T-pose or the game's own pose. Textures can be copied
  into a mod to edit.
- **Exporter**: FBX (binary 7.4: skeleton, skin, one action per clip), USD
  as USDA, USDC (crate 0.8.0, written by `ui/src/lib/mods/usd.js`) or USDZ,
  and OBJ (mesh only); textures as PNG. Fighters with every animation, one,
  or none; rest pose T-pose or bind; their other outfits as PNG. Written to
  `<game>/exports/<name>_<FORMAT>/`.
- The T-pose: the rest pose is not in `.bones`, which is why exports came
  out broken. `ui/src/lib/mods/rig.js` solves the bind pose from the clips
  (least squares over rigid fits), finds hips/spine/arms/legs from the
  skeleton's shape, faces the figure along +Z by its knees, turns the head
  to the front by symmetry (Kano's head was sideways), straightens it, and
  fits a rest mesh so Blender's skinning reproduces the game's within about
  2 mm on average. Motaro (centaur) keeps the bind pose. Sindel's hair took
  the wrong texture; blocks now take their texture from the meshset mesh
  with the same triangle count.
- Checked by importing into Blender 5.2 headless (FBX, OBJ, USDA, USDC,
  USDZ: bones, actions, textures) and by opening the USDC in pxr 26.03.

### Linux

- `fatal error: 'GL/gl.h' file not found` (Mary's 0.1.7 log): the launcher
  now ships the GL, KHR and SDL2 headers in
  `src/runtime/platform/linux-include/` (Mesa/Khronos MIT, SDL zlib; see its
  README) and links `libSDL2-2.0.so.0` / `libGL.so.1` by soname when the
  `-dev` symlinks are missing. The runtime cross-compiles for
  x86_64-linux-gnu with Zig against those headers alone; **linking on a real
  Linux machine is untested.**
- "could not unpack the update" (0.1.6): the updater took the Windows zip.
  It now picks the `linux*.tar.gz` asset, unpacks it with the system `tar`,
  and installs with a shell script (`apply.sh`) that waits for the launcher
  to exit, swaps the folders, keeps `res/`, `mods/` and the ini files, and
  restarts it. Linux users on 0.1.7 still have the old updater and must
  download the next release by hand once.

## Release 0.1.7 beta (2026-10-22)

Published as the GitHub pre-release `v0.1.7-beta`, built the same way as
0.1.6 (`launcher/make_release.py` over `electron-builder --win dir` for the
Windows zip; `electron-builder --linux dir` repacked with exec bits for the
Linux tar.gz). On top of 0.1.6: the launcher rework and the 64-bit debug
crash fixes below, the SvelteKit port of the launcher's window, and the
Linux Zig download fix. Mary asked for the release before testing the debug
fixes; the port's launcher was in her test folder (`launcher/bin`) and
opens there.

### The launcher's window is a SvelteKit app (`launcher/app/ui/`)

- Svelte 5 + SvelteKit 3 (`@sveltejs/kit` 3.1, `adapter-static`, hash
  router), built into `launcher/app/renderer/` by `npm run ui`
  (`scripts/build-ui.js`), which electron-builder also runs before it packs
  (`build.beforePack`). `renderer/` is generated and git-ignored.
- `build-ui.js` makes SvelteKit's root `/_app/` paths relative (the page is
  loaded from disk) and recomputes the Content-Security-Policy hashes of
  the inline start-up script and of SvelteKit's route announcer's style.
- SvelteKit 3 notes: the config lives in `sveltekit({...})` in
  `ui/vite.config.js` (no `svelte.config.js`); `$lib` is gone, the code
  imports `#lib/...` through `ui/package.json`'s `imports`; no page options
  with the hash router.
- One theme: `ui/src/lib/theme/tokens.css` names every colour, surface,
  finish and size; `base.css` holds the shared controls. State is one
  `$state` object in `app.svelte.js`; sections and pieces are components.
- Matched to Mary's high-quality capture of the console's main menu:
  eight-block rings (36 degrees a block, 9 between) with brushed-silver rims
  and a lavender glow, 39 units between the rings' halos; a thin ring round
  the picture; the menu's curve, text size and spacing measured off it; the
  selection orb is a glass sphere with a red M turning in it; the command
  bar higher, slanted ends, fine lines; the cloud crimson top left and
  bottom right with a blue streak down the middle; the theme in lavender,
  silver and navy, the pages' glass deeper so text reads over the traces.

### Linux: Zig download stopped at once (`EXIT CODE: -1`)

- The log said only `Build failed:` -- an error with no message, which is
  what Node's `https` gives (an AggregateError) when every address of the
  server runs out of its connect time: Node 20 tries IPv6 then IPv4 for
  250 ms each. `lib/toolchain.js` now allows 5 s per address, retries over
  IPv4 alone, and reports the parts of such an error (`describeError`).
- Checked on Windows: the Linux archive downloads and its SHA-256 matches.
  The original failure could not be reproduced here (a fast link); **not
  yet run on Linux**.

## Launcher rework (2026-10-22, not yet tested by Mary)

- Menu: smaller lines and orb; PLAY moved second, under COMPILE YOUR .IPA.
- No game compiled in either build (`root:get` -> `any`): the menu shows
  COMPILE alone; the first successful compile relaunches the launcher
  (`app:relaunch`, app.relaunch + exit) so the whole menu appears.
- A section opened from the menu fills the window, after the console
  release's online pages: its name between blue arrows (Q / E, the pad's
  triggers or bumpers step through sections), the GRAPHICS and CONTROLS
  pages in a second row between arrows (left / right, the d-pad), the
  chosen page with light lines over and under it; Esc / B returns to the
  menu, which keeps its old layout.
- Backdrop shared by both: a generated cloud of red, purple and blue light
  (`nebulaURL`), dark circuit grooves with grey edges, a big ring of short
  thick marble blocks and, on the menu only, a smaller one to the right.
- Home screen laid out as the console's main menu, in the rings' own
  1600 x 900 box (`--k` in the theme's tokens.css), so it holds at any window size:
  the title top right with a dark border, a white-blue halo and light rays
  behind it; the player's picture `aditional textures/image.png` (read at
  run time by `hero:get`, never shipped: it is game art) inside the small
  ring, tinted blue and faded towards every edge; the description box under
  it; the menu down the left 70 units a line. The version moved to the top
  left corner.

## Debug crashes on 64-bit, fixed (2026-10-22, not yet tested by Mary)

Both from Mary's crash logs, symbolized with the build's .pdb:

- Opening the debug menu, or its STAGE list: `stage_name` (debug_menu.c)
  read Level_Info's name field (+0x1c, a 32-bit word) as an 8-byte pointer
  and snprintf crashed. Now `const char *P32`.
- HITBOXES on: `hb_draw` (game_main.c) read the fighters at G +0xbc /
  +0x214 the same way and `hb_body` crashed. Now `P32` too.

Both files compile for x86 and x64. Mary also reported that the stage of
a debug fight stays chosen afterwards. Not changed: her logs show no debug
fight in the session where CAVE repeated (Arcade, then Survival, then
Karnage), and Karnage and Survival keep `LevelSelect` by the iOS game's
own rule (FrontEnd.c, modes 3/4/5). Waiting for her steps.

## Reported by Mary on 0.1.6 beta, to fix after the launcher rework (2026-10-22)

Not investigated yet; each needs its mechanism traced in the binary first.

- **64-bit:** the FLAWLESS VICTORY text is not shown (fine in 32-bit).
  Fixed: Mary confirmed it on 2026-10-22.
- **Reptile's fatalities** sometimes did not work fully; in one of them he
  only raised his arms. Taken off the known problems on 2026-10-29 at
  Mary's word: it was not Reptile's alone.
- **Hitboxes** (the debug view) crash the game. Fixed, see above.
- **Linux:** compiling in the launcher fails at once:
  `1/5 Preparing compiler toolchain... Starting download of Zig 0.13.0
  compiler / Build failed: / EXIT CODE: -1` (lib/toolchain.js).

## Release 0.1.6 beta (2026-10-22)

Published as the GitHub pre-release `v0.1.6-beta`, two packages:

- `UMK3-PC-0.1.6-beta.zip` (Windows): `launcher/make_release.py` over the
  `electron-builder --win dir` output. It now copies all of `src/` (the old
  file list had lost `mp_eos.c` and `ui_alert.c` and still named the
  removed .ps1 scripts), the EOS SDK from `TOOLS/eos` (headers, the Win64
  DLL, eos.ini; git-ignored, never in the repository), and builds the stub
  with zig when llvm-mingw is missing. Checked: the release folder compiles
  umk3-game64.exe (with EOS) and umk3-game.exe from the 1.2.59 .ipa.
- `UMK3-PC-0.1.6-beta-linux-x64.tar.gz`: `electron-builder --linux tar.gz`,
  repacked so the launcher and helpers are executable (a tar made on
  Windows has no exec bits). The EOS SDK lands in `resources/tools/eos`
  (Windows merges TOOLS/ into tools/), so `findEosDir` in compile.js looks
  for both spellings. **Never run on Linux.**
- Known: the launcher's updater takes the first .zip, so a Linux launcher
  would offer the Windows zip; Linux players update by hand.
- Open question for Mary: whether the EOS SDK headers may be redistributed
  under Epic's licence, and whether eos.ini's client credentials are a
  game-client policy (they are public in the zip).

## Debug menu, mouse wheel, iPhone-style boxes on Linux (2026-10-22, tested on Windows)

Port, not in the binary. Built for Windows x64 and x86; the Linux files
pass a zig `x86_64-linux-gnu` compile with the SDL2 lint header, but nobody
has run them on Linux yet. Mary tested all of it on Windows on 2026-10-22.

- **Debug menu (F2)** is laid out like the settings menu (Esc): a side panel
  with three categories (FIGHT = fighters + round + Arcade + cheats, MENUS,
  TOOLS/OPCIONES = options + tools + save states), sections under headings,
  a list that scrolls, and a list of values that opens with Enter or a
  click. Labels are Spanish or English, following the game's language.
  Picking a SCREEN or a FINISHER from its list does it at once.
- **New debug options:**
  - INFINITE HEALTH (player 1, 2 or both) and FREEZE CLOCK. These are the
    PortDbgHealth/PortDbgClock hooks in logic/other.c's bar_reducer and
    t_clock4, beside training's. game_main.c forces them off in an online
    fight.
  - FRAMES PER SECOND and ONLINE NUMBERS (rb_stats: frame, delay, remote
    lead, rollbacks, deepest, holds, desyncs), drawn under the INFO line.
- **Mouse wheel:** plat_mouse_wheel (WM_MOUSEWHEEL, SDL_MOUSEWHEEL) moves
  the cursor in both menus and in their open lists.
- **ui_alert.c:** the iPhone OS 3 boxes now live in one file shared by both
  backends: the alerts (plat_ask), the menus, the grid, the badge, and the
  pad button pictures.
  - Windows supplies GDI's Arial and its raw keys (ui_alert.h).
  - Linux uses stb_truetype (platform/stb, public domain/MIT) with the first
    font it finds: "aditional textures/fonts/ui_bold.ttf"/"ui.ttf", then
    Liberation Sans, DejaVu, Noto, then fontconfig. Linux also gets the
    keyboard and pad pictures, and the pad's kind comes from the SDL vendor
    id.
- **Alerts with the pad:**
  - Left / right (pad or arrow keys) light a button.
  - South or START presses the lit button, or OK when none is lit.
  - East is CANCEL.

## Rollback netcode for ONLINE fights (2026-10-22, in 0.1.6 beta)

Status: **tested by Mary on one PC, two windows (LAN), 64-bit:** fights run on
both, 0 desyncs, snapshots 0.8 ms / 6.1 MB, a few holds. Not yet tested over the
internet or 64 vs 32 bits. Port, not in the binary.

Fixed while testing (2026-10-22):
- `limeMalloc` takes its blocks from the save-state arena during a rollback fight;
  its own region is not rolled back, so a re-run frame freed a block twice.
- Snapshots skip `PreloadedCharacters` (60 MB the fight only reads); the copy was
  66 MB and 11 ms a frame.
- The guest waits, before loading the fight, for the host's hello and takes its
  level. Before, each side loaded its own random level; with the classic netcode
  the host's level arrived mid-fight and the guest crashed in `RenderLevelBG`.
- Multiplayer versus screen: the kode wheels each side may press were transcribed
  wrong (armv7 0x16b98: host 0..4, guest 7..9); portraits and wheels now sit at
  the screen's edges as on `FE_Task_VS_Screen`.
- 64-bit crash reports unwind the stack (.pdata) and print exe offsets.

- `src/runtime/rollback.c`: both machines run the fight from both players' inputs;
  only inputs travel (packets 20 INPUT, 21 HELLO, 22 HASH over `mp_net`). The
  remote input is predicted as the last confirmed one; a late input that differs
  rolls the state back and re-runs the frames silent and undrawn. Input delay 2
  (`UMK3_RB_DELAY`), at most 8 frames predicted, a desync hash every 60 frames
  (`DESYNC at frame` in the log). `UMK3_NETCODE=classic` turns it off.
- `src/runtime/savestate.c`: per-frame snapshots (`st_rb_*`) of `.umkstd/.umkstb`
  plus the arena pages written during the fight (MEM_WRITE_WATCH). Files built with
  `UMK3_NO_ROLLBACK` (lime_menu, lime_platform, lime_app, wav, limeMPGameSpecific)
  keep their state out of it; `PreloadedCharacters` too.
- Determinism: `random32` uses `umk3_rand`, held in the state; the frame step is
  pinned to 1. A recorded fight replays identically on x64 over 3038 ticks; x86
  differs only in the event queue (address-derived arguments), not yet fixed.
- No pause in a rollback fight yet (a synced pause is still to do).
- Runs over the LAN transport and over EOS (0.1.6 beta).

## Mileena's fatalities (2026-10-22)

Both were reported by the tester and both are confirmed fixed in her build.

- **Nail fatality (BIG CUP in the wrong place):** checked against the binary function by function (`RenderLevelPlayers`, `RenderPlayer`, `RenderAnimatedCharacter`, the bone attach in `LIME_RenderScene`, `limeMatrixMult`). The missing piece was the `else` arm of `RenderAnimatedCharacter` at 0x5c2f4: a frame whose body is not skinned still calls `GenerateMatrices`. Without it, `MatrixPalette2` kept the other fighter's pose and the cup followed his hand.
- **Suck-kiss fatality (victim's body kept reappearing):** `RenderLevelPlayers`, the event code (`LIME_TriggerEventFromSceneH`, `LIME_UpdateEvents`, `LIME_RenderEvents`, `CountEventsMatching`, `LIME_TriggerEventsFromSceneOffsetIfFollowing`), `mk3_update`, `t_r_kiss_suck`, `t_mframew` and `fastxfer_thread` all match the binary. The divergence was a port-only block that replaced a frame-list `-1` with the last pose. The victim's frames 1399..1405 are `-1`; held at 327, an invisible fighter re-fires that frame's events every draw. The block now applies only to Classic Sub-Zero.

## What was built and verified in this session (2026-10-18)

1. **Pure Node.js Extraction Pipeline (`launcher/app/lib/extract/`)**:
   - `zip.js`: Zero-dependency PKZIP reader supporting uncompressed (0) and Deflate (8) streams using Node's standard `zlib`.
   - `macho.js`: 32-bit universal (fat) and thin Mach-O parser verifying armv7 slice, UUID (`90d6f56a18e2303f8f2053b02a42742e`), and FairPlay encryption (`cryptid == 0`).
   - `level_info.js`: Extracts the anonymous arena string pool and pointer relocations into `level_info.c` (verified 100% byte-for-byte identical to Python).
   - `seq_data.js`: Extracts playback scripts into `seq_data.c` (verified 100% byte-for-byte identical to Python).
   - `logic_tables.js`: Reads data tables and performs 4,291 pointer relocations across 1,118 symbols into `logic_tables.c` (verified 100% byte-for-byte identical to Python).
   - `low32_static.js`: Generates 64-bit low-pointer fixups (`umk3_globals_fixup`) for `gamecode_globals64.c`.
   - `ipa.js`: Orchestrates binary verification, asset unpacking (`res/`), and C table generation in ~2 seconds.

2. **Standalone Toolchain & Parallel Compiler (`launcher/app/lib/toolchain.js` & `compile.js`)**:
   - Automatic download and extraction of pinned Zig 0.13.0 with SHA-256 verification (fallback to system Zig if already present).
   - Multi-threaded compilation pool compiling 74 C source files in parallel.
   - Successful build and link of native 64-bit Linux binary (`umk3-game`) with `-DUMK3_LOW32`, `-no-pie`, and low-pointer memory mapping.
   - Verified native execution on Linux: `UMK3_SHOT=10 ./umk3-game` executed cleanly, producing valid PPM frame capture (`851x1413`).

3. **Packaging Configuration & Release**:
   - Linux: `.tar.gz` portable archive and `.AppImage` standalone executable via `electron-builder`.
   - Windows: `.zip` archive and portable executable (`UMK3-Launcher-Windows.exe`).
   - Packaged and published GitHub Release `v0.2.1` with all 4 release binaries attached.
   - Removed legacy `build_game.ps1` and `setup_res.ps1`.

4. **Full English Localization**:
   - All build stages, progress bars, compiler messages, dialog boxes, and update alerts localized to English.
   - Default UI language set to English (`EN`) while keeping the multi-language toggle for Spanish.

5. **Linux LP64 Memory Model Compatibility & Freeze Resolution**:
   - Diagnosed runtime game freeze during character mesh loading: `sizeof(long)` is 4 bytes on ARMv7 iOS and Win32/Win64 (LLP64), but 8 bytes on Linux x86_64 (LP64).
   - In `Players.c:1918`, `meshbaseFile` pointer arithmetic `base + 1` and `hdr[0]` doubled offsets, causing `meshCount` to read as 4.5 quintillion and triggering an infinite loop on `LAC: meshbase out of ram`.
   - In accordance with the project rule to never modify the 1:1 decompiled C files in `src/decomp/`, the fix was implemented in the runtime layer: `src/runtime/savestate.h` includes standard/POSIX and GL headers before defining `#define long int` for state files under Linux 64-bit builds, with `compile.js` passing `-DUMK3_NO_LONG_REMAP` for `text.c`.
   - Verified in GDB and runtime: Kano (`who=0`, `meshCount=366`) and Sonya (`who=1`) loaded successfully and the game loop proceeded into active gameplay.
   - Launcher UI dynamically detects platform (`window.umk3.platform`): displaying `LINUX` with `64 BITS (UMK3-GAME)` on Linux hosts, and targeting the native `umk3-game` executable.

---

## Verification Suites

1. **Static & Structural Checks (`bash tools/decomp/check.sh`)**
   - Compiles all `src/decomp/` and `src/runtime/` units with `-Wall -Wextra -O2`.
   - Zero errors across the entire tree.
2. **Banned Words & Clean-Room Audit (`python3 tools/decomp/check_banned_words.py`)**
   - Passes with 0 errors.
3. **Launcher Unit Tests (`node --test test/*.js` in `launcher/app/`)**
   - 15 unit tests passing covering configuration, ZIP reader, Mach-O parser, globals transformation, and launcher state.

## 2026-12-10 -- Noob Saibot: Disabler, first part (port code, draft)

D,F,LP is now the Disabler: Ermac's zap routines copied (port_noob.c) with
the MUGEN character's cloud drawn in place of the projectile's body, its
sounds, and the curse aura on the victim for 210 ticks, Ermac's fire gone.
Seen in game. Not done: the throw animation (frames 338..340 are written but
Ermac's wind-up plays other frames -- find which), the timings against
action 1200, the white pulse, the stagger reaction, the cloud's start in
front of him (it starts behind). Data and mapping:
docs/research/NOOB-MUGEN-DISABLER.md. The user also reports a "strange
tremor" in his animations: the idle steps on the same schedule as Reptile's
and Scorpion's, so where it shows is still to be asked.

Full review of the MUGEN character (every special, the curse rules, the
stagger, the finishers) against the public move lists:
docs/research/NOOB-MUGEN-CHAR.md. Key finding: the Disabler's curse makes
Noob unhittable by the victim and his attacks unblockable until the round
ends; the 210 ticks are only the aura.

### 2026-12-10 -- Disabler throw animation, cloud start, idle seam

- The Disabler's throw (Ermac's SZICEPRO1..3 on Noob) now plays the MUGEN
  poses written to frames 338..340, at 3 ticks a frame with the kneel held 39
  ticks more (MUGEN: 3, 3, 42). Those frames were invisible at first: a frame
  is only built when its header's first word reads above 0.5, and frames the
  list never names do not; they take frame 216's. Seen in game.
- The cloud starts 63 MUGEN px in front of Noob, toward the opponent. Seen.
- Idle "tremor" the user reported: the loop's first pose (216) was out of
  step -- 216->217 moved the most-moved joint 12.6 units, every other step
  under 7.8. Frame 216 is now the half-way pose between 224 and 217 at load
  (seam steps 6.4 and 6.8, measured on the offline copy). Not yet confirmed by
  the user in game.
- Still to do: the victim's reaction is Ermac's knockdown (the collision system
  picks it, not the zap routine); MUGEN's is the 28-tick stagger 21238, the
  white pulse, and the curse rules (Noob unhittable by the victim, his attacks
  unblockable). The 4+4-tick rise back to stand is not played.

### 2026-12-10 -- Disabler: the victim stays standing and turns white; the kneel from the arcade

- The victim's reaction is picked by the strike entry the zap names (strike
  0x19 of the ninjas' shared row; byte 1 of its fifth word indexes
  `_reaction_table`, 0x77 = `_t_r_ermac_zap`, the knockdown). Noob gets his own
  copy with reaction 2 (`_t_r_hi_punch`): pushed back on his feet, as MUGEN's
  stagger. Hook in `get_char_stk` (other.c) -> `port_noob_strike`
  (port_noob.c); the shared row is untouched. Seen in game. The hi-punch
  reaction spits blood, which MUGEN's does not.
- The victim pulses white for 210 ticks (the game's white tint, two ticks in
  three, period 12) -- MUGEN's palfx. Seen.
- The kneel (frame 340) refitted to the user's arcade capture: front hand
  raised high, the back one low and forward. Seen.
- The Disabler is on Noob's moves page as INHABILITADOR / DISABLER (D,F,LP).
- Idle loop: confirmed fixed by the user.
- Still to do: the curse rules (Noob unhittable by the victim, his attacks
  unblockable while it lasts), the second cloud flying back, the rise from
  the kneel.
