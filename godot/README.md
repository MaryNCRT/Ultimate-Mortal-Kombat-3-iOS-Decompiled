# The game inside Godot

Godot is the engine from 2026-12-25 on (Mary). First everything moves as it
is; then each part is made again with Godot's own nodes, a little at a time.
It is a version apart: the launcher's PLAY keeps starting the one it compiles,
and PLAY IN GODOT starts this one, with a folder of its own.

## The first screen

`choice.gd`, with its pictures in `ui/` (ours) and `base/ui/` (the covers, from the original art, not in git).
To make them again: `tools/godot_ui/make_art.py`, `make_models.py` (Blender), `make_covers.py`.
Tests skip it with `UMK3_GODOT_CHOICE=none`, or `UMK3_FIGHT`.

## START and the main menu

`menu.gd` (with `rooftop.gd`, the stage in 3D, and `letters.gd`, the lettering shared with `choice.gd`) stands over the
game's own main menu, which waits under it. START's pictures are the original art: `tools/godot_ui/make_start.py`, `make_reborn.py`, and the mode's GOLD logo, fire and box: `make_gold.py`
makes them into `base/ui/` (not in git). Tests: `UMK3_GODOT_MENU=none` the old menu; `"options"`, `"menu 2!"` opens at
that page and row, and `!` picks it.

`select.gd` is the character select, over the same Rooftop; `fighter.gd` draws in it the fighter the game poses
(`src/runtime/godot_select.h`). `UMK3_GODOT_MENU="menu 0"` with `UMK3_GODOT_PADS="7:accept"` opens it.

The Rooftop's light is `rooftop.gdshaderinc`, the same file for the menu and the fight: change it there and rebuild the
fight's shaders. The pad's buttons (`ui/glyphs`) are drawn by `tools/godot/glyphs.py`.

## How it works now

`src/` is compiled as a GDExtension, `bin/umk3-godot.dll`, with one class,
`UMK3Game` (`src/runtime/platform/godot_host.c`). `main.gd` runs one frame of
it a frame and shows what it drew.

- **The loop.** The game's `main()` runs on a stack of its own, on Godot's
  main thread. Each `plat_swap` goes back to Godot, the next frame goes on
  from there.
- **The picture.** The Vulkan backend (`rgl_vk.c`) uses Godot's own device
  and queue instead of making them, and draws into an image that Godot
  samples as a `Texture2DRD`. The shaders are the same ones.
- **The window.** Godot's. Size and fullscreen from the game's options are
  asked of Godot (`window_request`). Keys and mouse are read from the same
  window's messages, pads and sound as before.
- **Memory.** The game keeps addresses in 32 bits: the library is linked at a
  fixed address below 4 GB and the loop's stack is made there too.

**Not here yet:** RTX, displacement and DLSS 5, which are Direct3D 12 only
(Godot runs on Vulkan here); Linux; an exported exe (Godot's export templates
are needed for it, so the release brings Godot 4.8 beside it).

## Nothing of the .ipa in the library

The library is compiled once, for everyone, with its data tables empty.
`tables.js` writes them so, with a list of which bytes of the iOS binary go
where, and stops the build if a byte would be left unfilled. At each start
`godot_host.c` fills them from the player's own binary.

The first screen (`setup.gd`) asks for the `.ipa` once, checks its version,
and takes `res/` and that binary (`UMK3.ios`) into the game folder. Nothing is
compiled. On its first start the game makes the fighters' colours 3 to 6
there, as the launcher's build does.

## What is built in

`base/`, made by `build.js`, git-ignored: `textures/` (the launcher's
`aditional textures`: HD menu and loading pictures, portraits, stages, button
pictures) and `mods/Essentials`. The game looks there when the game folder has
no file of that name (`godot_base`).

## The towers

`options.gd` is the menu's options, a screen of its own over THE STREET (`street.gd`): categories as tabs, submenus, every row of the game's
settings panel. The game writes the rows and does the changes (`src/runtime/godot_settings.h`). `plates.gd` has what it shares with the pause.

`pause.gd` is the pause of a fight and the moves list; the game does what is picked and writes the moves to
`godot-pause.json` (`src/runtime/godot_pause.h`). Its Buttons, Video and Audio open `options.gd` over the fight.

`hold.gd` is whose each pad is before a duel (or the CPU, and how hard), `rules.gd` the duel's rules over it, `photo.gd` the photo mode's panel, `finisher.gd` the fatality practice's page, over the select, and `drill.gd` what a practice
shows over its fight; the last two read `godot-trainer.json` (`src/runtime/godot_trainer.h`).
`stages.gd` is where the fight is, in VERSUS: after `select.gd` has been gone through for both fighters.

`fighters.gd` is KOMBATANTS, a page of EXTRAS: the grid of fighters and a page for each with the story and the ending, which the game writes to
`godot-tales.json` (`game.tales`). `kave.gd` is the stage behind it, KAHN'S KAVE. The controls' pages of `options.gd` are drawn as an
arcade's panel (`draw_arcade`), with the pictures of `tools/godot_ui/arcade_panel.py`.

`over.gd` is CONTINUE or GAME OVER after a fight lost in the arcade; the countdown and the answers are the game's (`src/runtime/godot_over.h`). Also the screen of a run that was left.

`pads3d.gd` draws the pad in use for the options' Pad page, from `ui/pads/` (credits in its `CREDITS.md`; made with `tools/godot_ui/pads_free.py`,
`pad_dreamcast.py` and `pads_out.py`). `rooftop.gdshaderinc` lights ROOFTOP, THE STREET and, in its fight, KAHN'S KAVE (kinds 40 to 49).

`tower.gd` draws the arcade's towers over the game's own, which keeps the opponents, the times and the input
(`src/runtime/godot_tower.h`). `tower/` has its models and stone, made by `tools/art/towers.py` (Blender) and
`tools/art/towers_painter.py` (Substance 3D Painter). F4 changes their light and their portraits.

## The bars of a fight

`src/runtime/hud_bars.c`: health, run, the fighter's eyes over a moving fire, clock and coins. The eyes are cut from the portraits
(`tools/art/hud_eyes.py <portraits folder>`), figures and coin made by `tools/art/hud_art.py`; both go in `base/textures/`.

## Build and run

    node godot/build.js <UMK3 1.2.59 .ipa> [launcher's game folder]

then open this folder in Godot 4.8 and press Play. With a game folder, the
project is also put in its `godot/`, where the launcher finds it
(`launcher/app/lib/godot.js`), and that folder's added textures and Essentials
go into `base/`.

The game folder is `game/` here, or the one in `game_dir.txt` (chosen with
I ALREADY HAVE THE GAME INSTALLED), or `UMK3_GAME_DIR`. The library is not
reloaded while the editor is open: close the editor to build again.

Test aids: `UMK3_GODOT_IPA=<file>` answers the first screen by itself,
`UMK3_GODOT_SHOTS="8,20"` saves what Godot shows at those seconds as
`godot-8.png` in the game folder and closes after the last (that way of
closing, with the game still running, can end in a crash; the window's X does
not). The game's own `UMK3_*` ones work too.

## HD models' games

`sources.gd` looks for Mortal Kombat X, Mortal Kombat 1, Mortal Kombat 11 and the MK Mobile .apk on the player's PC; HD MODELS
in the first screen lists them. A mod's `from=` (mkx, mk1, mk11, apk) says which one it needs: without it, that
fighter stays the original. Each game has its own converter and settings (docs/PROGRESS.md, 2026-12-26). HD objects are
drawn only with HD models on.

## The HD pictures, compressed

`bc7.gd` compresses the HD fighters' pictures for the card (BC7) in the background while the menus are up, into `<game>/bc7`;
one that would look different stays as it is. Deleting that folder only makes them again.
