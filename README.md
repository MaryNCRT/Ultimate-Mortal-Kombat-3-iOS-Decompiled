<div align="center">

<img src="docs/img/banner.jpg" alt="Ultimate Mortal Kombat 3 Recomp" width="880">

# Ultimate Mortal Kombat 3 — iOS Decompilation & Native PC Port

**A clean-room decompilation of the 2011 iOS release of *Ultimate Mortal Kombat 3* (v1.2.59): all 2,572 game functions transcribed to C and checked against the original binary, with a native PC port for Windows and Linux built from the player's own copy of the game.**

[How It Was Made](docs/HOW-IT-WAS-MADE.md) · [Getting Started](docs/GETTING-STARTED.md) · [How the Game Works](docs/HOW-THE-GAME-WORKS.md) · [Architecture](docs/ARCHITECTURE.md) · [Rigging and Textures](docs/art/README.md) · [Roadmap](docs/GOALS.md) · [Progress](docs/PROGRESS.md) · [Changelog](docs/CHANGELOG.md) · [Español](README.es.md) · [Support on Patreon](https://www.patreon.com/cw/MaryNCRTProjects)

</div>

---

> [!IMPORTANT]
> **No copyrighted assets or binaries are distributed in this repository.**
> To build and play you need your own legally obtained copy of **Ultimate Mortal Kombat 3 for iOS (v1.2.59)** (`.ipa`, `armv7` UUID `90d6f56a18e2303f8f2053b02a42742e`). The launcher compiles the game from it on your machine.

## What this project is

The iOS game is a 2011 EA Mobile port of Midway's 1995 arcade game: Midway's fight engine (moves, AI, combos, finishers) running inside EA's own 3D engine, LIME. This repository holds:

1. **The decompilation** (`src/decomp/`): every function of the game's armv7 binary written as readable C, each one checked against the binary (see [Methodology](#how-the-work-is-done)).
2. **The native port** (`src/runtime/`): what the iPhone gave the game, written for a PC — the window, OpenGL / Vulkan / Direct3D 12 drawing, sound, keyboard and pads, files, online play — plus features the original never had (replays, mods, smoothing, wide screens).
3. **The launcher** (`launcher/`): a desktop program that takes your `.ipa`, compiles the game, configures it, updates it, and has a full set of modding tools (viewers, texture and model replacement, Blender-style editors, exports).

The only source of truth is the binary. Nothing enters the tree that is not derived from it and checked against it ([AGENTS.md](AGENTS.md) explains why, and [AI Disclosure](docs/AI-DISCLOSURE.md) who did what). [How It Was Made](docs/HOW-IT-WAS-MADE.md) tells the whole story, from the first disassembly to online play.

**Fully open source.** Everything in this repository is GPL-2.0-or-later: the decompilation, the port, the launcher, the tools and the documentation. Anyone can study it, build it, change it and share it. Third-party parts keep their own licences, including the Epic Online Services SDK in `tools/eos`, which online play needs: see [Third-Party Notices](THIRD-PARTY-NOTICES.md).

## Status

| Component | Progress | Notes |
|---|---|---|
| **Decompilation** (`src/decomp/`) | **2,572 / 2,572 (100%)** | LIME 3D engine (109), front end & scenes (291), arcade fight engine (2,172). |
| **Verification** (`tools/decomp/`) | **100%** | Differential tests against the `armrecomp` ARM→C oracle; 229 data tables checked at build time (`ctest`). |
| **PC port** (`src/runtime/`) | **Playable — 1.0.1** | OpenGL, Vulkan, Direct3D 12; Windows and Linux; 3:2 / 4:3 / 16:9 / 21:9; keyboard and pads (about 870 pads known through SDL_GameControllerDB); local 2 players, LAN with no accounts (Radmin VPN and Hamachi too) and online with rollback; replays; mods. |
| **Godot version** (`godot/`) | **Playable — 1.0.1** | The same C code inside Godot 4.8. A first screen chooses **GOLD**, the new version (its own START, main menu, options, pause, towers, VERSUS with rules and CPU difficulty, training, extras with every fighter's story and ending, fatality practice, photo mode, no loading screens), or **iOS Legacy**, the original game with the port's additions, whose code is on the branch [`legacy`](https://github.com/MaryNCRT/Ultimate-Mortal-Kombat-3-iOS-Decompiled/tree/legacy) ([godot/README.md](godot/README.md)). Windows only for now. |
| **Launcher** (`launcher/`) | Windows and Linux | Compiles the game with a bundled `zig cc` (nothing to install), updates itself, MODS tools, PROFILE with ACCOUNT (optional; progress in the cloud, the game's leaderboards live) and FRIENDS, STEAM (adds the launcher to the Steam library as a non-Steam game with SteamGridDB artwork). |

Every release is tested by the project's tester, Mary, before the next one builds on it; the [Changelog](docs/CHANGELOG.md) says for each change whether she has played it yet.

## Screenshots

Version 1.0.0, with the game's own models.

<p align="center">
  <img src="docs/img/screenshots/1.0.0-gold-start.jpg" alt="GOLD's START screen" width="880">
</p>

| | |
|---|---|
| ![GOLD's main menu](docs/img/screenshots/1.0.0-gold-menu.jpg) | ![A fight in GOLD](docs/img/screenshots/1.0.0-gold-fight.jpg) |
| ![A fight in Legacy](docs/img/screenshots/1.0.0-legacy-fight.jpg) | |

## Playing it

1. Download the latest release from the [Releases page](https://github.com/MaryNCRT/Ultimate-Mortal-Kombat-3-iOS-Decompiled/releases): `UMK3-PC-<version>.zip` (Windows) or `UMK3-PC-<version>-linux-x64.tar.gz` (Linux).
2. Unpack it anywhere and open **`UMK3-Launcher`**.
3. Give it your `.ipa` (**COMPILE YOUR .IPA**). It unpacks the game's data into the folder, extracts the binary's data tables, and compiles the game. Nothing of the game leaves your machine.
4. **PLAY.** Graphics, controls, language and the rest are in the launcher and in the game's own settings menu (`Esc`).

Later versions arrive through the launcher's own updater. Your mods, saves, replays and settings stay in the folder.

### Controls

| Action | Player 1 (keyboard) | Pad |
|---|---|---|
| Move | `W` `A` `S` `D` or arrows | D-pad / left stick |
| High punch / low punch | `U` / `I` (numpad `7` / `8`) | West / North |
| Block | `O` (numpad `9`) | Right shoulder / trigger |
| High kick / low kick | `J` / `K` (numpad `4` / `5`) | South / East |
| Run | `L` (numpad `6`) | Left shoulder / trigger |
| Pause / move list | `P` / `M` | Start / Back |
| Settings | `Esc` | configurable (`pad_settings`) |
| Debug menu (`debug_keys=1`) | `F2` (`F3` HUD, `F9`/`F10` KO, `F11`/`F12` match) | `L3 + R3` |

All of them can be changed in the launcher (CONTROLS) or in the game (`Esc`).

## What the port has

**The game, as on the device.** Every mode of the iOS game (arcade tower, VS, training, survival, karnage, treasures, kodes), its menus, HUD, finishers, sounds and music, all running from the decompiled code. On 4:3 screens the port uses the iPad build's layout.

**Graphics**
- **Renderers:** OpenGL, Vulkan and Direct3D 12 (`src/runtime/render/`), any resolution, antialiasing, HD textures, VSYNC, LOW LATENCY (at most one frame queued between the keys and the screen), pipeline caches compiled ahead of play.
- **Screens:** 3:2, 4:3, 16:9 and 21:9, with menus and panels laid out for each.
- **ENHANCED LIGHTING** (Vulkan, Direct3D 12): real-time shadows, relief and specular on every texture, mipmaps, every glow a coloured light, each stage lit by its sky, per-stage lighting files, ambient occlusion, contact shadows. **GRAPHICS QUALITY** presets (ORIGINAL / ENHANCED) add bloom and tonemapping to the fight and leave the HUD alone.
- **RTX** (Direct3D 12 on a card with DXR 1.1: NVIDIA RTX 20 and later, AMD RDNA 2 and later, Intel Arc): ray-traced shadows from the sun and the lights, ray-traced ambient occlusion and one bounce of the lights' colour, planar floor reflections, street lamps as spots, a glow around every light, parallax relief near the fighters. Written in-house with DXR inline ray queries; no NVIDIA SDK in the game.
- **DLSS 5** (Direct3D 12, NVIDIA RTX 50): community neural rendering through our own ReShade and DLSS5 ReShade AIO builds. The player adds NVIDIA's two DLLs with the launcher's ADD NVIDIA FILES (only NVIDIA-signed DLLs are accepted). The HUD, texts and menus stay out of the neural pass. Presets and SCALING ([DLSS5-MOD.md](docs/DLSS5-MOD.md)).
- **SMOOTH ANIMATIONS** (frames between the game's frames) and **SMOOTH MODELS** (Blender's weld and Catmull-Clark subdivision, with sharp-edge controls).
- **PHOTO MODE:** the fight frozen, an orbiting camera with zoom, saved presets, and PNG photos without the HUD, in fights and replays ([PHOTO-MODE.md](docs/PHOTO-MODE.md)).

**Play**
- **Controls:** keyboard and pads, rebindable for fights and menus; about 870 pads known through SDL_GameControllerDB; button icons for Xbox, PlayStation 5 / 4, Nintendo and SEGA DREAMCAST pads, in the game and the launcher.
- **Local:** 2 players on one PC, DUEL against the CPU, STAGE SELECT with a picture of every stage, the TRAINING screen with the fighter's moves and every input pressed.
- **TAG TEAM** (**experimental**): two fighters a side, one in the fight at a time, after the design of the arcade mod UMK3 TAG. It has tags, assists, a Kombo Breaker, a Team Fatal Blow, the bench healing red life, and a CPU that tags ([TAG-TEAM.md](docs/research/TAG-TEAM.md)).
- **SIMUL** (**experimental**): two fighters a side on screen at once, each with their own bar; the humans play the first pick and the CPU the partners ([SIMUL.md](docs/research/SIMUL.md)).
- **REPLAYS:** every local fight recorded, played back in the game with a full player (pause, frame step, seek, speed), with a page per mode.
- **Outfits and colours:** colours 3 to 6 for 23 fighters, and mods that add outfits beside the original, picked on the select screen.
- **Custom palettes** (**in progress**, 2026-12-18): EXTRAS > PALETAS PERSONALIZADAS, after MK4's CUSTOMIZE -- a studio of its own (no fight): the fighter in his stance before a stage, a full colour picker with COLOR, LIGHT and SATURATION, turn and zoom, a photo of the palette; the palettes in a list with their photos, to rename, edit or delete; picked on the select screen under COLOR > PERSONALIZADA. Never sent online.
- **Dynamic stage music:** FINISH HIM jumps the tune to a critical stretch, the winner gets an ending, and an uppercut to another stage switches to its tune.
- **Debug menu** (`F2`): any fighter including the bosses, stage, round, hitboxes, save states.
- **Rain** (**in progress**, port code, 2026-12-17): fighter 26, which the binary does not have -- every per-fighter table grown to 27 for him. On the select screen under Noob Saibot, on Scorpion's model in his six purples, with his own portrait and VS picture; his own lightning, water orb, super roundhouse, storm fatality and elephant animality since 2027-01-01, with his biography and ending (the player's texts). [docs/research/RAIN.md](docs/research/RAIN.md).
- **Noob Saibot** (**in progress**, port code), part of the game since 2026-12-11: always on the roster, online too (the ESSENTIALS mod is required), with his biography and ending pages (texts from the player's `res/text/`). After the MUGEN character and the HD sprites: the DISABLER (down, forward, LP) -- the kneeling throw, the cloud, the victim staggered white, the curse (his hits miss, he cannot block; a second cloud turns it back on Noob); the SHADOW THROW (forward, forward, HP) -- his shadow (black) runs out, grabs the opponent and kicks him over its head, over Noob, as Noob's own throw; the TELEPORT SLAM (down, up) -- his own, after MUGEN: up with a trail of shadows, back from under the floor behind the opponent, caught, dropped from above. His animality, the centipede, since 2027-01-01. All on his moves page and in the training window.

**Online** ([ONLINE.md](docs/ONLINE.md))
- LAN (and virtual LANs such as Radmin VPN) and the internet through Epic Online Services: no Epic account and no ports to open.
- **Rollback netcode**, with an input delay that follows the ping, and spectators. Online fights always use the game's own data; mods supply only models and textures.
- **The ONLINE screen**, in the style of MK Deception and Armageddon: HOME, PROFILE (the Player Banner, MY RECORD, friends and requests), LOBBIES (search, filters, rooms with 1 VS 1 or ROTATION), KING OF THE HILL (crown, streaks, scoreboard, respect), QUICK MATCH and PARTY. Lobbies can play TAG TEAM or SIMUL.
- **Discord Rich Presence**, with a Join button in an online lobby ([DISCORD-PRESENCE.md](docs/DISCORD-PRESENCE.md)).

**Mods**
- A folder per mod in `mods\`: files named like the game's replace them, `data.ini` overrides the fight tables, and `type=skin` mods add outfits.

**The launcher**
- Compiles the game with a bundled `zig cc` (nothing to install), keeps every setting, updates itself from GitHub releases.
- **PROFILE** with an optional **ACCOUNT** (progress in the cloud, the game's leaderboards live) and **FRIENDS**.
- **STEAM:** adds the launcher to the Steam library as a non-Steam game, with SteamGridDB artwork ([STEAM-INTEGRATION.md](docs/STEAM-INTEGRATION.md)).
- **MODS:**
  - **MOD MANAGER:** order, on/off, new mod, open folder.
  - **MOD HUB:** mods from [UMK3-IOS-Mod-Hub](https://github.com/MaryNCRT/UMK3-IOS-Mod-Hub), installed and updated with a click.
  - **CHARACTER VIEWER:** every fighter with their models, outfits, colours, animations and a stage behind them; texture replacement; **REPLACE MODEL** from FBX, GLB, OBJ or PSK, with a [bone map](docs/mods/HD-MODELS.md) for skeletons it does not know (humanoid rigs retargeted, weights painted, Blender-style bones, shape keys with a keyed timeline); corrective animation layers.
  - **STAGE VIEWER:** a stage played as the engine plays it; elements picked, isolated and edited as in Blender (move, rotate, scale, keyframes, shape keys, sculpting), exported as GLB, FBX or USD.
  - **CHARACTER EDITOR:** a fighter's attacks, kombos, data and texts.
  - **TEXTURES** and **EXPORT:** every texture by where it belongs; fighters, stages, models and textures as FBX, GLB, USD or OBJ.

## Known problems (1.0.1)

**Not played by a person yet** (checked in scripted runs or on their own): VERSUS for two with two real pads, its rules and CPU difficulty, the photo mode's panel, fatality practice, EXTRAS and the arcade panel of controls (on main, not in 1.0.1), the new towers, life bars, pause menu and GAME OVER inside a whole game; Rain's and Noob Saibot's specials and finishers, in GOLD and in Legacy; the looks sent online between two PCs.

- **GOLD's character select:** the video driver stopped the game there twice; the cause is not known yet.
- **GOLD and Legacy:** in the Windows download only (Godot comes with it); GOLD has no RTX, displacement or DLSS 5 (Direct3D 12 only).
- **MOD HUB:** its repository is private while tests go on, so the launcher's list and downloads, ESSENTIALS included, fail until it is public again.
- **HD models** are not part of the project: they are made from the player's own games. Sindel's and Reptile's HD fists are seen a little past where the fight has them; MK Mobile's fighters do not blink.
- **SEGA Dreamcast pad:** its 3D model is not included, for lack of a free licence; the controls page shows the pad's buttons without it.
- **Rain** keeps Scorpion's stage fatality and has one fatality of his own.
- **Noob Saibot's added outfits** still bend with hard steps at the knee and the ankle, and his DISABLER kneel only approximates the original sprite.
- **Christmas hat:** placed by an automatic fit on 15 of the 28 heads.
- **Kabal's hookswords** do not show while he throws: the game's own data has none there.
- **TAG TEAM and SIMUL** are experimental; in SIMUL the camera does not zoom out for four. Online, both were checked with two copies on one PC only.
- **DLSS 5:** a flickering light in some fights; with `dlss5_hud_layer=1` the neural rendering does not show; the first start in a session pauses 4-6 s.
- **Vulkan:** finishers that fill the screen with bodies still wait on the card (~50 ms); Direct3D 12 is smooth there.
- **OpenGL** has no ENHANCED LIGHTING, AMBIENT OCCLUSION or CONTACT SHADOWS. **RTX** was measured on one card (RTX 5070).
- **Linux:** the stage's music is decoded on the game's thread; the Steam Deck's 6-button fix has not been run on a Deck.
- **Colours 3 to 6:** the endings' art of Sonya, Jax and Liu Kang keeps colour 1 or 2.

What each older release fixed, and whether it was confirmed in play, is in the [Changelog](docs/CHANGELOG.md).

## Roadmap

Patrons vote on the order of the planned features ([Roadmap](docs/GOALS.md)):

1. **Fully restored characters:** Noob Saibot, Rain, Shao Kahn and Motaro made fully playable, plus Raiden, whose 3D model is already in the game.
2. **More game modes.**
3. **Mortal Kombat Trilogy characters**, each with their own 3D model.
4. **New stages.**

**New platforms:** Android, macOS and Nintendo Switch (homebrew).

## Building from source

The launcher is the normal way. Without it:

```bash
# unpack and check the .ipa, extract the 229 data tables, compile umk3-game,
# and lay out a folder ready to play in dist/<platform>-<arch>/
python3 build.py path/to/UMK3_1.2.59.ipa

# the Windows .exe cross-compiled from Linux, and ctest
python3 build.py path/to/UMK3_1.2.59.ipa --platform windows --target all

# the 32-bit headless fight simulation and the table checks
python3 build.py path/to/UMK3_1.2.59.ipa --target headless
```

or with CMake directly:

```bash
cmake -S . -B build -G Ninja -DUMK3_IPA=path/to/UMK3_1.2.59.ipa
cmake --build build --target umk3-game
```

The launcher's interface is a SvelteKit app built with `npm run ui` in `launcher/app` (see [Getting Started](docs/GETTING-STARTED.md) and [the launcher's README](launcher/app/README.md)).

**Online over the internet** uses the Epic Online Services SDK in `tools/eos`, which the build and the release scripts pick up on their own (`UMK3_EOS_DIR` points them at another copy).

## How the work is done

- **The binary is the reference.** A function is written from its disassembly (`tools/decomp/disasm_range.py`), never from memory or from other releases of the game.
- **Each function is checked.** `tools/decomp/armrecomp/recomp.py` translates the ARM code mechanically into C (the oracle); the hand-written C is compared with it fact by fact (`factdiff.py`: stores, calls, handlers) and by running both on thousands of generated inputs (`tools/decomp/difftest/`). Data tables are checked at build time.
- **Behaviour the tools cannot reach** (indirect calls, jump tables) is checked by observation against the game running in touchHLE ([touchHLE patch](docs/engine/TOUCHHLE-PATCH.md)).
- **Port code is marked.** Anything the binary does not have is labelled `Port, not in the binary` where it is.
- **The tester plays every build** before it counts as working; problems are traced to the binary's own mechanism before anything is changed.

[How It Was Made](docs/HOW-IT-WAS-MADE.md) tells the whole story; [Methodology](docs/METHODOLOGY.md) and [Verification](docs/VERIFICATION.md) describe the checks in detail.

## Repository layout

```text
├── build.py              one-command build from a 1.2.59 .ipa
├── CMakeLists.txt        umk3-game and umk3-fight-headless
├── src/
│   ├── decomp/           the decompiled C (2,572 functions)
│   │   ├── lime/         LIME 3D engine (matrices, meshes, scenes, fonts, camera)
│   │   ├── gamecode/     front end, HUD, stage and fighter drawing, sound, multiplayer
│   │   └── gamecode/logic/  the arcade fight engine (moves, AI, combos, finishers)
│   ├── runtime/          the PC port around it
│   │   ├── platform/     window, input, audio (Win32 and SDL2)
│   │   ├── render/       OpenGL, Vulkan, Direct3D 12, shaders
│   │   └── *.c           online, rollback, replays, mods, menus and features added by the port
│   └── thirdparty/       Blender's subdivision code (SMOOTH MODELS)
├── tools/
│   ├── build/            build-time extractors (.ipa, Mach-O, the 229 data tables)
│   ├── decomp/           reverse-engineering tools (armrecomp, difftest, factdiff, disassembler)
│   └── neural/           builds ReShade and DLSS5 ReShade AIO for DLSS 5
├── godot/                the game inside Godot Engine: project, first screen, build
├── launcher/             the desktop launcher (Electron + SvelteKit), updater, release packager
├── tests/                differential tests, format tests, unit tests
├── docs/                 documentation (below)
└── THIRD-PARTY-NOTICES.md   every third-party component and its licence
```

## Documentation

- **Start here:** [How It Was Made](docs/HOW-IT-WAS-MADE.md) · [Getting Started](docs/GETTING-STARTED.md) · [How the Game Works](docs/HOW-THE-GAME-WORKS.md) · [Architecture](docs/ARCHITECTURE.md)
- **How it is made:** [Methodology](docs/METHODOLOGY.md) · [Verification](docs/VERIFICATION.md) · [Contributing](docs/CONTRIBUTING.md) · [AGENTS.md](AGENTS.md) · [How the ONLINE screen is made](docs/ONLINE-UI.md)
- **Where it stands:** [Roadmap](docs/GOALS.md) · [Progress](docs/PROGRESS.md) (current state, open problems) · [Handoff](docs/HANDOFF.md) (how to pick up the work) · [Changelog](docs/CHANGELOG.md) (every release)
- **Port features:** [Online](docs/ONLINE.md) · [DLSS 5](docs/DLSS5-MOD.md) · [Photo Mode](docs/PHOTO-MODE.md) · [Discord Presence](docs/DISCORD-PRESENCE.md) · [Steam Integration](docs/STEAM-INTEGRATION.md) · [Performance Audit](docs/PERFORMANCE-AUDIT.md) · design studies in [`docs/research/`](docs/research/)
- **Licences:** [LICENSE](LICENSE) (GPL-2.0-or-later) · [Third-Party Notices](THIRD-PARTY-NOTICES.md)
- **Asset formats** (`docs/formats/`): [MeshSet](docs/formats/MESHSET-FORMAT.md) · [Skin & Bones](docs/formats/SKIN-FORMAT.md) · [Scene](docs/formats/SCENE-FORMAT.md) · [Events](docs/formats/EVENTS-FORMAT.md) · [PVR / PVRTC](docs/formats/PVR-FORMAT.md) · [Fonts](docs/formats/FONT-FORMAT.md) · [Lighting](docs/formats/LIGHTING.md) · [Animation Streams](docs/formats/ANIMATION-STREAMS.md) · [Frame Lists](docs/formats/FRAMELISTS.md) · [X-Tables](docs/formats/X-TABLES.md)
- **Engine reference** (`docs/engine/`): [LIME Engine](docs/engine/LIME-ENGINE.md) · [Physics](docs/engine/PHYSICS.md) · [Moves Tables](docs/engine/MOVES-TABLES.md) · [Fatality Tables](docs/engine/FATALITY-TABLES.md) · [Game Events](docs/engine/GAME-EVENTS.md) · [Roster](docs/engine/ROSTER.md) · [Stages](docs/engine/STAGES.md) · [Game Bugs](docs/engine/GAME-BUGS.md) · [Hidden Content](docs/engine/HIDDEN-CONTENT.md) · [iPad Build](docs/engine/IPAD-BUILD.md) · [MAME Arcade Reference](docs/engine/MAME-ARCADE.md) · [Mesh Viewer](docs/engine/MESH-VIEWER.md) · [touchHLE Patch](docs/engine/TOUCHHLE-PATCH.md)

## Support MaryNCRT Projects

This port is part of **MaryNCRT Projects**: free, open-source native PC ports of classic games, built through clean-room reverse engineering. Everything is and always will be free.

If you would like to help, you can support the work on Patreon: **[patreon.com/MaryNCRTProjects](https://www.patreon.com/cw/MaryNCRTProjects)**

Contributions fund research and reverse engineering, new ports and features, the preservation of games from discontinued platforms, and the maintenance of the ports already released, including the AI tools used in development, which shortens the wait between updates. Members vote on which planned feature comes next; see the [Patreon page](https://www.patreon.com/cw/MaryNCRTProjects) for the tiers. Supporters are acknowledged in [SPONSORS.md](https://github.com/MaryNCRT/.github/blob/main/SPONSORS.md), only with their permission.

**Patrons — thank you:** Javlonbeck Rustamoff (Fighter) · CryoSting520 (Supporter)

## Legal & credits

*Ultimate Mortal Kombat 3* was created by **Midway Games** (1995) and ported to iOS by **EA Mobile** (2011). This project is an independent clean-room reverse-engineering effort for interoperability and software preservation, unaffiliated with Warner Bros. Entertainment or Electronic Arts. No copyrighted code or assets are distributed here.

The project is open source under the [GNU GPL, version 2 or later](LICENSE): it contains code from [Blender](https://www.blender.org) (`src/thirdparty/blender`, the weld and Catmull-Clark of SMOOTH MODELS). Releases up to 0.1.9-beta were MIT and stay so. Every third-party component and its licence is listed in [Third-Party Notices](THIRD-PARTY-NOTICES.md). Banner renders by [ermaccer](https://github.com/ermaccer) ([CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)); UHD logo by [u/JuananoLaGarza](https://www.reddit.com/r/MortalKombat/comments/mvm4uo/ultimate_mortal_kombat_3_logo_redone_in_uhd/).
