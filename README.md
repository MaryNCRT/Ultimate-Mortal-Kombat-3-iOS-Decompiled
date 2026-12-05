<div align="center">

<img src="docs/img/banner.jpg" alt="Ultimate Mortal Kombat 3 Recomp" width="880">

# Ultimate Mortal Kombat 3 — iOS Decompilation & Native PC Port

**A clean-room decompilation of the 2011 iOS release of *Ultimate Mortal Kombat 3* (v1.2.59): all 2,572 game functions transcribed to C and checked against the original binary, with a native PC port for Windows and Linux built from the player's own copy of the game.**

[Getting Started](docs/GETTING-STARTED.md) · [How the Game Works](docs/HOW-THE-GAME-WORKS.md) · [Architecture](docs/ARCHITECTURE.md) · [Methodology](docs/METHODOLOGY.md) · [Progress](docs/PROGRESS.md) · [Changelog](docs/CHANGELOG.md) · [Español](README.es.md) · [Support on Patreon](https://www.patreon.com/cw/MaryNCRTProjects)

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

The only source of truth is the binary. Nothing enters the tree that is not derived from it and checked against it ([AGENTS.md](AGENTS.md) explains why, and [AI Disclosure](docs/AI-DISCLOSURE.md) who did what).

## Status

| Component | Progress | Notes |
|---|---|---|
| **Decompilation** (`src/decomp/`) | **2,572 / 2,572 (100%)** | LIME 3D engine (109), front end & scenes (291), arcade fight engine (2,172). |
| **Verification** (`tools/decomp/`) | **100%** | Differential tests against the `armrecomp` ARM→C oracle; 229 data tables checked at build time (`ctest`). |
| **PC port** (`src/runtime/`) | **Playable — v0.7.6 beta** | OpenGL, Vulkan, Direct3D 12; Windows and Linux; 3:2 / 4:3 / 16:9 / 21:9; keyboard and pads (about 870 pads known through SDL_GameControllerDB); local 2 players, LAN (MULTIPLAYER, Radmin VPN too) and online with rollback; replays; mods. |
| **Launcher** (`launcher/`) | Windows and Linux | Compiles the game with a bundled `zig cc` (nothing to install), updates itself, MODS tools, PROFILE with ACCOUNT (optional; progress in the cloud, the game's leaderboards live) and FRIENDS, STEAM (adds the launcher to the Steam library as a non-Steam game with SteamGridDB artwork). |

Every release is tested by the project's tester, Mary, before the next one builds on it; the [Changelog](docs/CHANGELOG.md) says for each change whether she has played it yet.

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

**The game, as on the device.** Every mode of the iOS game (arcade tower, VS, training, survival, karnage, treasures, kodes), its menus, HUD, finishers, sounds and music, from the decompiled code. The iPad build's layout is used on 4:3.

**Added by the port:**
- **Renderers:** OpenGL, Vulkan and Direct3D 12 (`src/runtime/render/`), HD textures, antialiasing, ENHANCED LIGHTING (real-time shadows, relief and specular on every texture, mipmaps, every glow a coloured light, each stage lit by its sky, per-stage lighting files, ambient occlusion, contact shadows), GRAPHICS QUALITY presets (ORIGINAL / ENHANCED) with bloom and tonemapping over the fight that leave the HUD alone, VSYNC, LOW LATENCY (at most one frame queued between the keys and the screen), pipeline caches compiled ahead of play.
- **Screens:** 3:2, 4:3, 16:9 and 21:9; menus and panels laid out for each.
- **SMOOTH ANIMATIONS** (frames between the game's frames) and **SMOOTH MODELS** (Blender's weld + Catmull-Clark subdivision, with sharp-edge controls).
- **TAG TEAM** (PLAY > TAG TEAM, **experimental**): two fighters a side, in the arcade mod UMK3 TAG's design, built on the game's own endurance mechanism. It has tags with a flip in and a backflip out, assists that do the partner's own special, a Kombo Breaker, a Team Fatal Blow, the bench healing red life, the round lost when both of a team are down, a CPU that tags, and the mod's HUD ([docs/research/TAG-TEAM.md](docs/research/TAG-TEAM.md)).
- **SIMUL** (PLAY > SIMUL, **experimental**): two fighters a side on the screen at once, each with his own bar; the humans play the first pick and the CPU the partners; one out of health falls and stays down while his partner fights on ([docs/research/SIMUL.md](docs/research/SIMUL.md)).
- **TRAINING's screen** (0.4.5): the fighter's moves in the left corner and every input pressed in the right one, with the pad's own buttons; the pause menu turns them. **DUEL against the CPU** (0.4.5): beside OK, PLAYER 2 or CPU and its level; player two joins with START.
- **Dynamic stage music** (port, `dynamic_music=0` in umk3.ini turns it off): FINISH HIM jumps the stage tune to a critical stretch, the winner gets an ending one, and an uppercut through the ceiling to another stage switches to that stage's tune.
- **PC performance** (0.5.5): fighters go to the GPU indexed and the scene's shadow, occlusion and light passes use every core (finishers that fill the screen with bodies no longer lag on Direct3D 12); textures upload through one buffer kept for the session and their mip levels are made on every core (the boot to the menus 3.6 -> 1.55 s with HD packs).
- **Button icons** of Xbox, PlayStation 5 / 4, Nintendo and SEGA DREAMCAST (0.5.5) pads, in the game and the launcher.
- **STAGE SELECT** before VS, training and online fights, with a picture of every stage; the select screen's music plays on through it.
- **Online** over LAN or the internet (Epic Online Services), rollback netcode with an input delay that follows the ping; online fights always use the game's own data (only models and textures from mods).
- **The ONLINE screen** (0.4.0): HOME, PROFILE, LOBBIES, QUICK MATCH and PARTY; PROFILE edits the player's banner (name, fighter, favourite, gradient) and holds the friends and friend requests; players online counted; the main menu's banner and OPTIONS > EDIT PROFILE open it. LOBBIES came in 0.4.6; since then both games check they have the lobby's same rules before a fight (no fight, and a notice, when not), HOST ADVANTAGE OFF draws the side and the stage, and a fight ends back in the lobby. Since then a lobby opens its own room page: 1 VS 1 or ROTATION, a line the leader orders, the stage picked in the room (the leader, a vote, the fighters, the loser), joining on request, fights until the room is closed; several fights in a row in one session now hold together (checked with two and three copies on one PC, 0 desyncs). QUICK MATCH finds an opponent on the same version, or waits for one, and starts the fight by itself; PARTY makes a private room of friends where the leader calls each fight. A lobby's rules can be TAG TEAM or SIMUL: two fighters a player. The rules (rounds, a series of fights, time, kodes, kombo slide) are built and already used by the local versus, where SELECT on the select screen opens them. 0.4.1 gives it the MK Deception / Armageddon finish (aged gold, bronze, stone, ornaments) over each section's own UMK3 stage, steel Player Banners, and AUDIO > MENU CLICK SOUND. 0.4.2 renews the launcher in the same family (dark blued steel, gold, red), rebuilds its PROFILE around the Player Banner, makes the icon the favourite fighter, and draws STAGE SELECT in the ONLINE skin.
- **Discord Rich Presence:** the mode, the fighters and the time on the player's Discord profile, with a Join button in an online lobby; through the Discord app already open, no account to link ([docs/DISCORD-PRESENCE.md](docs/DISCORD-PRESENCE.md)).
- **REPLAYS:** every local fight recorded and played back in the game with a full player (pause, frame step, seek, speed).
- **Mods:** a folder per mod in `mods\`, files named like the game's replace them; data overrides for the fight tables (`data.ini`).
- **RTX** (0.7.0; GRAPHICS > RTX, Direct3D 12 on a card with DXR 1.1 -- NVIDIA RTX 20 and later, AMD RDNA 2 and later, Intel Arc): ray-traced sun and light shadows, ray-traced ambient occlusion and one bounce of the lights' colour, planar reflections on the floor (a faint polished floor, not wet), street lamps as downward spots, a glow in the air around every light, parallax relief from each texture near the fighters (the sky and far backdrops are left as they were), all in-house (DXR inline ray queries, no NVIDIA SDK in the game).
- **DLSS 5** (0.7.0): community neural rendering built in. The game brings our own ReShade build and DLSS5 ReShade AIO build; the player adds NVIDIA's two DLLs with the launcher's ADD NVIDIA FILES (only NVIDIA-signed DLLs are accepted) and turns on GRAPHICS > DLSS 5. The HUD, texts and menus are kept out of the neural pass; NEURAL RENDERING on/off, presets (REALISTIC, CINEMATIC, VIVID, SUBTLE) and SCALING (DLAA, QUALITY, BALANCED, PERFORMANCE). Direct3D 12, NVIDIA RTX 50 ([docs/DLSS5-MOD.md](docs/DLSS5-MOD.md)).
- **Outfits that add** (0.4.8): a mod whose `mod.ini` says `type=skin` replaces nothing: it is another outfit for one fighter, with its own model and its own COLOR 1, COLOR 2 and frozen sheets (any file names; `skin=`, `model=`, `color1=`, `color2=`, `ice=`), beside the original. On the select screen the OUTFIT list (the gi in the top corner, or triangle / Y, or T) picks it, and the preview shows it; the COLOR list is beside it. Online, the other player sees it only if they have the same outfit, else the original; the fight is the same either way.
- **Debug menu** (`F2`): any fighter including the bosses, stage, round, hitboxes, save states.

**The launcher's MODS section:**
- **MOD MANAGER:** order, on/off, new mod, open folder.
- **MOD HUB:** mods published by Mary and her collaborators in [UMK3-IOS-Mod-Hub](https://github.com/MaryNCRT/UMK3-IOS-Mod-Hub), downloaded into `mods\` with a click and updated when a newer version is out.
- **CHARACTER VIEWER:** inside a fighter, MODELS / TEXTURES in the bar above, then the model chosen with the whole window; OUTFIT slots (1 the original, the outfits that add, + NEW OUTFIT as a copy of the original) and COLOR 1 / 2 / FROZEN with the chosen sheet and REPLACE TEXTURE under it; every fighter with its derived models, animations, a stage behind it; texture replacement; **REPLACE MODEL** from FBX, GLB or OBJ (humanoid rigs retargeted, weights painted and smoothed, bones posed with a Blender-style gizmo, shape keys with a keyed timeline); corrective animation layers; exports for Blender.
- **STAGE VIEWER:** a stage played as the engine plays it, with its effects; elements picked, isolated and edited as in Blender (move / rotate / scale, keyframes, a dope-sheet timeline, shape keys and sculpting), kept per stage and exported as GLB, FBX or USD; its textures seen and replaced.
- **CHARACTER EDITOR:** a fighter's attacks, kombos, data and texts.
- **TEXTURES:** every texture of the game by where it belongs, replaced into a mod.
- **EXPORT:** fighters, stages, models and textures as FBX, GLB, USD (USDA/USDC/USDZ) or OBJ with PNG textures.

## Known problems (0.7.6 beta)

- **Online hiatus:** 0.7.6 is the last online update for now. Pending for later: KING OF THE HILL on one PC, the final test between two machines, a friend's state and statistics and the banner's stage in friends' lists (both need the account's server), SIMUL with a human partner.
- The redesigned ONLINE screen (0.7.6) was checked here with screenshots of every section at 1920 x 1080; Mary has not played it yet.

- Vulkan: in finishers that fill the screen with bodies (Scorpion's fatality 2) the frames still wait on the GPU (~50 ms); Direct3D 12 is smooth there.
- The SEGA DREAMCAST icons have not been seen in the game with a pad connected yet.
- TAG TEAM and SIMUL are experimental. Mary played TAG TEAM's first fights (her replays found floating clones, fixed in 0.7.2); SIMUL has only been checked in scripted fights. Online, both were checked with two copies on one PC only. In SIMUL the human keeps the point fighter (when he is down, the CPU partner fights on alone) and the camera does not zoom out for four.
- With DLSS 5 (DLAA), 8x antialiasing and RTX shadows together, Mary's log showed 40-50 ms frames spent waiting on the card ("presenting"), not in the game.
- Online: 0.5.4's fixes were checked with two games on one PC over a line made bad on purpose (120 ms of ping, 10% of the packets lost): no desync. Not yet played between two machines.
- Steam Deck / Linux: the 6-button fix (#171, #253), player two's pad and the choice of Steam's virtual pad were compiled and checked in the generated code, not yet run on a Deck.
- Pads read through SDL_GameControllerDB on Windows (PlayStation, Switch, 8BitDo in D-input, arcade sticks, generic USB pads): not yet tried with such a pad here.
- The VS screen's announcer says the two names; the game has no "versus" voice (a mod's `res/audio/Skversus.wav` plays between them).
- Colours 3 to 6: the VERSUS art (the endings') of Sonya, Jax and Liu Kang keeps colour 1 or 2. Colours and outfits that add are not yet tried online between two PCs.
- Joining online, a pad's X glyph showed over START once; not reproduced yet.
- Some stages still pause up to ~1.3 s on their first frames (THE STREET), as their events load.
- ENHANCED LIGHTING, AMBIENT OCCLUSION and CONTACT SHADOWS are Vulkan and Direct3D 12 only; with OpenGL GRAPHICS QUALITY gives only BLOOM and TONEMAPPING. GRAPHICS QUALITY has been checked in Direct3D 12 only.
- RTX is Direct3D 12 only and was measured on one card (RTX 5070: 56-58 fps at 1080p with x8 antialiasing and DLSS 5). Its shadows come from the stage's geometry as drawn, without the parallax relief.
- DLSS 5: the first time in a session NVIDIA makes its neural model, a pause of 4-6 s while the game starts (a notice says so). SCALING lowers what the neural pass works on; the game itself still draws at full size.
- PHOTO MODE's saved presets, HEIGHT and the fighters' depth order are new in 0.7.0 and not yet played by the tester.
- On Linux the stage's music is still decoded on the game's thread (Windows decodes it on a thread of its own).
- MOD HUB: the mods' downloads come from GitHub releases; a network that blocks those cannot download mods.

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

The launcher's interface is a SvelteKit app built with `npm run ui` in `launcher/app` (see [Getting Started](docs/GETTING-STARTED.md)).

## How the work is done

- **The binary is the reference.** A function is written from its disassembly (`tools/decomp/disasm_range.py`), never from memory or from other releases of the game.
- **Each function is checked.** `tools/decomp/armrecomp/recomp.py` translates the ARM code mechanically into C (the oracle); the hand-written C is compared with it fact by fact (`factdiff.py`: stores, calls, handlers) and by running both on thousands of generated inputs (`tools/decomp/difftest/`). Data tables are checked at build time.
- **Behaviour the tools cannot reach** (indirect calls, jump tables) is checked by observation against the game running in touchHLE ([touchHLE patch](docs/engine/TOUCHHLE-PATCH.md)).
- **Port code is marked.** Anything the binary does not have is labelled `Port, not in the binary` where it is.
- **The tester plays every build** before it counts as working; problems are traced to the binary's own mechanism before anything is changed.

[Methodology](docs/METHODOLOGY.md) and [Verification](docs/VERIFICATION.md) describe all of it in detail.

## Repository layout

```text
├── build.py              one-command build from a 1.2.59 .ipa
├── CMakeLists.txt        umk3-game and umk3-fight-headless
├── src/
│   ├── decomp/           the decompiled C (2,572 functions)
│   │   ├── lime/         LIME 3D engine (matrices, meshes, scenes, fonts, camera)
│   │   ├── gamecode/     front end, HUD, stage and fighter drawing, sound, multiplayer
│   │   └── gamecode/logic/  the arcade fight engine (moves, AI, combos, finishers)
│   ├── runtime/          the PC port around it (window, renderers, audio, input,
│   │                     online, replays, mods, menus added by the port)
│   └── thirdparty/       Blender's subdivision code (SMOOTH MODELS)
├── tools/
│   ├── build/            build-time extractors (.ipa, Mach-O, the 229 data tables)
│   └── decomp/           reverse-engineering tools (armrecomp, difftest, factdiff, disassembler)
├── launcher/             the desktop launcher (Electron + SvelteKit), updater, release packager
├── tests/                differential tests of the LIME engine modules
└── docs/                 documentation (below)
```

## Documentation

- **Start here:** [Getting Started](docs/GETTING-STARTED.md) · [How the Game Works](docs/HOW-THE-GAME-WORKS.md) · [Architecture](docs/ARCHITECTURE.md)
- **How it is made:** [Methodology](docs/METHODOLOGY.md) · [Verification](docs/VERIFICATION.md) · [Contributing](docs/CONTRIBUTING.md) · [AGENTS.md](AGENTS.md)
- **Where it stands:** [Progress](docs/PROGRESS.md) (current state, open problems) · [Handoff](docs/HANDOFF.md) (how to pick up the work) · [Changelog](docs/CHANGELOG.md) (every release) · [Goals](docs/GOALS.md)
- **Asset formats** (`docs/formats/`): [MeshSet](docs/formats/MESHSET-FORMAT.md) · [Skin & Bones](docs/formats/SKIN-FORMAT.md) · [Scene](docs/formats/SCENE-FORMAT.md) · [Events](docs/formats/EVENTS-FORMAT.md) · [PVR / PVRTC](docs/formats/PVR-FORMAT.md) · [Fonts](docs/formats/FONT-FORMAT.md) · [Lighting](docs/formats/LIGHTING.md) · [Animation Streams](docs/formats/ANIMATION-STREAMS.md) · [Frame Lists](docs/formats/FRAMELISTS.md) · [X-Tables](docs/formats/X-TABLES.md)
- **Engine reference** (`docs/engine/`): [LIME Engine](docs/engine/LIME-ENGINE.md) · [Physics](docs/engine/PHYSICS.md) · [Moves Tables](docs/engine/MOVES-TABLES.md) · [Fatality Tables](docs/engine/FATALITY-TABLES.md) · [Game Events](docs/engine/GAME-EVENTS.md) · [Roster](docs/engine/ROSTER.md) · [Stages](docs/engine/STAGES.md) · [Game Bugs](docs/engine/GAME-BUGS.md) · [Hidden Content](docs/engine/HIDDEN-CONTENT.md) · [iPad Build](docs/engine/IPAD-BUILD.md) · [MAME Arcade Reference](docs/engine/MAME-ARCADE.md) · [Mesh Viewer](docs/engine/MESH-VIEWER.md) · [touchHLE Patch](docs/engine/TOUCHHLE-PATCH.md)

## Support MaryNCRT Projects

This port is part of **MaryNCRT Projects**: free, open-source native PC ports of classic games, built through clean-room reverse engineering. Everything is and always will be free.

If you would like to help, you can support the work on Patreon: **[patreon.com/MaryNCRTProjects](https://www.patreon.com/cw/MaryNCRTProjects)**

Contributions fund research and reverse engineering, new ports and features, the preservation of games from discontinued platforms, and the maintenance of the ports already released, including the AI tools used in development, which shortens the wait between updates. Members vote on which planned feature comes next; see the [Patreon page](https://www.patreon.com/cw/MaryNCRTProjects) for the tiers. Supporters are acknowledged in [SPONSORS.md](https://github.com/MaryNCRT/.github/blob/main/SPONSORS.md), only with their permission.

## Legal & credits

*Ultimate Mortal Kombat 3* was created by **Midway Games** (1995) and ported to iOS by **EA Mobile** (2011). This project is an independent clean-room reverse-engineering effort for interoperability and software preservation, unaffiliated with Warner Bros. Entertainment or Electronic Arts. No copyrighted code or assets are distributed here.

The project is released under the [GNU GPL, version 2 or later](LICENSE): it contains code from [Blender](https://www.blender.org) (`src/thirdparty/blender`, the weld and Catmull-Clark of SMOOTH MODELS). Releases up to 0.1.9-beta were MIT and stay so. Banner renders by [ermaccer](https://github.com/ermaccer) ([CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)); UHD logo by [u/JuananoLaGarza](https://www.reddit.com/r/MortalKombat/comments/mvm4uo/ultimate_mortal_kombat_3_logo_redone_in_uhd/).
