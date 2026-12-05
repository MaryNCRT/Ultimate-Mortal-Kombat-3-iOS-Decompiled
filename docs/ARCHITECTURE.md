# Architecture

What the original game is built out of, and how that maps onto the port.

---

## The binary

| Property | Value |
|---|---|
| Format | Mach-O fat binary — armv6 + armv7 |
| Slice used | **armv7** (offset `0x289000`, 2,348,400 bytes) |
| Encryption | **`cryptid = 0`** — no FairPlay DRM |
| Symbols | **not stripped**, 29,076 symbols |
| Debug info | **STABS table intact**, 21,112 entries |
| Functions | **4,342** named |
| Translation units | **135** across 19 directories |
| Instruction set | **100% Thumb** — only 2 ARM functions |
| Calling convention | **AAPCS soft-float** — floats in integer registers |
| Bundle | `com.ea.umk3.bv`, version 1.2.59, minimum iOS 3.0, built with SDK 4.3 |

Original build path, recovered from the binary:

```
/BuildServerX/reactive/mortalkombat_iphone/xcode/umk3_iphone_en/../../src/
```

### One trap worth knowing

This binary does **not** mark Thumb functions using bit 0 of the symbol value, which is the usual convention. It uses the **`N_ARM_THUMB_DEF` flag (`0x0008`) in `n_desc`**.

Get this wrong and every disassembly comes out as garbage, with no obvious indication why. `tools/build/macho.py` and `tools/decomp/macho.py` handle it.

---

## The LIME engine

EA Mobile built this on an in-house engine called **LIME**. The source tree splits cleanly into portable engine, platform layer, game logic, and commercial SDK — which is exactly the seam a port needs.

```
src/
├── lime/
│   ├── common/          109 fn   portable engine        → DECOMPILE
│   └── iphone/          229 fn   iOS platform layer     → REWRITE NATIVELY
│       └── Finch/                OpenAL audio
├── gamecode/            291 fn   game logic             → DECOMPILE
│   └── logic/         2,172 fn   fight state machine    → DECOMPILE
└── EA_SDK/            ~1,412 fn  commerce, social       → DELETE / STUB
    ├── microedition/             Java ME / BREW heritage
    ├── FBConnect/                Facebook
    └── (eamtx, DMG, Social, JSON, TouchXML)
```

### `lime/common` — the portable engine (109 functions)

Platform-independent. This is what gets decompiled first, because it is the smallest self-contained block and nothing renders without it.

| File | Functions | What it does |
|---|---|---|
| `Events.cpp` | 22 | event system |
| `RenderSkinned.cpp` | 20 | skinned/animated mesh rendering |
| `RenderMesh.cpp` | 19 | static mesh loading and rendering |
| `RenderScene.cpp` | 14 | scene graph |
| `Matrix.cpp` | 11 | 4×4 matrix maths |
| `LIMEDS_Misc.cpp` | 8 | miscellaneous |
| `DS_DebugWin.c` | 7 | debug overlay |
| `limeFont.cpp` | 6 | text rendering |
| `limeVector.cpp` | 2 | vector maths |

### `lime/iphone` — the platform layer (229 functions)

**This is not reverse engineered — it is replaced.** These functions talk to iOS; the port's own code in `src/runtime/` talks to Windows and Linux instead, written from scratch and marked `Port, not in the binary`.

| iOS | What replaced it in the port |
|---|---|
| `EAGLView.m`, `UMK3AppDelegate.m` | `platform/win32_gl.c` (Windows) and `platform/sdl_gl.c` (Linux, SDL2): window, events, the 60 Hz loop in `game_main.c` |
| `ES1Renderer.m` (GL ES 1.1, fixed pipeline) | The game's fixed-function calls are kept. `render/rgl_front.c` sends them to OpenGL directly, or to `render/rgl_ff.c`, which rebuilds OpenGL 1.1's fixed function for the **Vulkan** (`rgl_vk.c`) and **Direct3D 12** (`rgl_d3d12.c`) back-ends |
| `Texture2D.m`, `PVRTexture.m` | `lime/pvr.c` and `lime/png.c` decode PVRTC and PNG to RGBA when the game loads them |
| `Finch/` (OpenAL, 56 fn) | `platform/win32_audio.c` and `platform/sdl_audio.c`: the port's own mixers for the game's 497 WAVs. Finch itself is a vendored copy of [zoul/Finch](https://github.com/zoul/Finch) (MIT); see [LIME-ENGINE.md](engine/LIME-ENGINE.md) |
| `GBMusicTrack.m` (AudioToolbox) | MP3 music: Windows' own ACM codec (`win32_audio.c`), SDL2_mixer on Linux (`sdl_audio.c`) |
| touch input (`joy.c`) | keyboard and pads mapped to the same button mask (`pad_nav.c`, SDL_GameControllerDB for pad layouts) |
| `limeMPSession.m` (GameKit Bluetooth) | `mp_net.c` over UDP and `mp_eos.c` over Epic Online Services ([ONLINE.md](ONLINE.md)) |
| `limeLoadFile` and saves | standard file I/O in `lime_platform.c` |

### `gamecode` — the game (2,463 functions)

`gamecode/` (291 functions) holds `GameCode.cpp`, `Players.cpp`, `Blood.cpp`, `Particles.cpp`, `FrontEnd.cpp`, `achievements.cpp`, `explosion.cpp`, `fatal_HUDgfx.cpp`, `sound.cpp`, `text.cpp`, `training.cpp`.

`gamecode/logic/` (2,172 functions) is the fight engine — a state machine inherited from the arcade original:

| File | Functions | |
|---|---|---|
| `mkdrone.c` | 394 | AI |
| `moves.c` | 357 | move tables |
| `other.c` | 333 | |
| `mkreact.c` | 207 | hit reactions |
| `mkzap.c` | 174 | projectiles |
| `mkfatal.c` | 149 | fatalities |
| `mkboss.c` | 104 | |
| `mkprop.c` | 80 | |
| `joy.c` | 73 | **input — the gamepad hook** |
| `mkanimal.c` | 63 | animalities |
| `mkstat.c` | 62 | |
| `mkslam.c` | 60 | |
| `mkfriend.c` | 45 | friendships |

Note that the per-character files (`a_kano.c`, `a_lk.c`, `a_jax.c` …) contain almost **no functions**. The character-specific behaviour lives in **data** — `moves_data.x` and `frames.x` — not in code. That is good news: it means the fight engine is table-driven, and characters are content rather than logic.

### `EA_SDK` — commercial scaffolding (~1,412 functions)

Store, Facebook, analytics, JSON, XML, social features. **None of it is needed for an offline game.**

Empirically confirmed: running the game under touchHLE with only a single function patched, `Mayhem`, `EASDK_Handler` and the achievement system all initialised without complaint. The commerce layer does not block anything.

Two exceptions must be implemented rather than stubbed:

- **`LocaleManager.mm`** (26 functions) — the game reads it to load text. Stubbing it to nothing breaks localisation.
- **`SystemIPhone.mm`** — `getProperty` feeds `LocaleManager`.

And one rule, learned the hard way: **no stub may call `assert()`.** There are 59 assertions in the binary, all of them in the EA SDK, none in `gamecode` or `lime`. EA's code checks invariants that a port cannot satisfy, and a failed assertion takes the whole process down.

`EA_SDK/microedition/` (`JArray`, `JString`, `DataInputStream`) is a fossil: it shows the game was ported from a **Java ME / BREW** version. That explains why the game logic is so self-contained and has so few platform dependencies — it had already been through one port.

---

## Backend services (all stubbed)

Nothing here is required offline:

| Service | Endpoint |
|---|---|
| EA Synergy | `synergy.eamobile.com`, `sy-tr.eamobile.com` |
| Asset CDN | `cdn.skum.eamobile.com/skumasset/gameasset/` |
| Mayhem analytics | `sngames.eamobile.com/mh`, `cvt.mydas.mobi` |
| Facebook Connect | — |
| GameKit / StoreKit | — |

There is also a hardcoded internal development IP: `10.253.13.208`.

---

## Asset formats

| Format | Status | Notes |
|---|---|---|
| `.meshset` | ✅ **solved and verified** | static geometry, three variants — see [MESHSET-FORMAT.md](formats/MESHSET-FORMAT.md) |
| `.lighting` | ✅ documented | per-vertex lighting byte |
| `.skin` | ✅ **solved and verified** | skinning weights, 29/29 files — see [SKIN-FORMAT.md](formats/SKIN-FORMAT.md) |
| `.bones` | ✅ **solved and verified** | skeleton hierarchy, **29/29** — two variants, 25 and 24 bytes per bone |
| `.skinanim` | ✅ **solved and verified** | skeletal animation, **29/29** — two header layouts, 12 and 16 bytes |
| `.scene` | ✅ **solved and verified** | 545/547 files; scene graph nodes + per-object tracks — see [SCENE-FORMAT.md](formats/SCENE-FORMAT.md) |
| `.events` | ✅ **solved and verified** | effect tracks, **545/545** — two variants — see [EVENTS-FORMAT.md](formats/EVENTS-FORMAT.md) |
| `frames.x`, `moves_data.x` | ✅ **plain text** | 6,831 frame names; 144 secret-move tables as C — see [X-TABLES.md](formats/X-TABLES.md) |
| `.pvr` | ✅ **measured** | 1,400 files, only PVRTC 2bpp and 4bpp, no mipmaps — see [PVR-FORMAT.md](formats/PVR-FORMAT.md) |
| `.png` | ✅ **decoded** | 221 files, 8-bit, colour types 6/2/3 — **183 exist only as PNG, including nearly every stage atlas** — see [PVR-FORMAT.md](formats/PVR-FORMAT.md) |

**Every LIME asset format is solved.** Geometry, skinning weights, skeleton, animation, effect tracks, textures and the scene graph all read correctly against the shipped data. The game's own data tables (moves, frames, finishers: 229 of them) are extracted from the player's binary at build time by `tools/build/`.

---

## Key functions

Useful entry points, with addresses in the armv7 slice:

| Function | Address | Why it matters |
|---|---|---|
| `_LIME_LoadMeshSet` | `0x0005ea34` | mesh loading — format verified against it |
| `_CreatePerspectiveMatrix` | `0x0005e0a0` | **the widescreen hook** — `aspect` divides the X term only |
| `LocaleManager::setLocale` | `0x0009e8c0` | **the touchHLE patch point** |
| `_LIME_RenderMesh` | — | static rendering |
| `_LIME_RenderMeshSingleIndexed` | — | |
| `_limeMatrix3x4RotateSkin` | — | skinning transform |
| `joy.c` (73 functions) | — | **the gamepad hook** |

---

## The port, in outline

```
src/decomp/        C recovered from the binary, function by function (2,572)
├── lime/              the engine (LIME), 109 functions
└── gamecode/          the game: front end, HUD, sound, scenes, multiplayer packets
    └── logic/             the fight engine, 2,172 functions
src/runtime/       the PC side, written for the port
├── game_main.c        boot, the 60 Hz frame loop, test switches
├── platform/          window, input, audio (Win32 and SDL2), pad database, bundled headers
├── render/            OpenGL, Vulkan, Direct3D 12; rgl_ff.c (fixed function), rgl_post.c (bloom, tonemap), shaders
├── lime/              readers for the asset formats (meshset, skin, scene, events, PVR, PNG)
├── lime_*.c, draw_gl.c   what was iOS: files, saves, touches, sound, textures, 2D
├── fight_runtime.c    the state the menus and the fight engine share
├── gamecode_globals.c storage for every global (generated by tools/decomp/mkglobals.py)
├── mp_net.c, mp_eos.c, rollback.c, online_*.c, lobby_queue.c   online play
├── savestate.c        the game's heap and snapshots (save states, rollback)
├── mods.c, palettes.c, skin_mats.c   mods, extra colours and outfits
├── settings_menu.c, debug_menu.c, photo_mode.c, pad_nav.c   the port's own menus
├── adaptive_music.c, gfx_preset.c, neural_mod.c, discord_presence.c   added features
└── profiles.c         the player's profile
src/thirdparty/blender/  Blender's weld and Catmull-Clark subdivision (SMOOTH MODELS)
launcher/          the launcher (Electron + SvelteKit): build, settings, updater, MODS tools, release packaging
tools/build/       extractors run at build time (.ipa, Mach-O, the 229 data tables)
tools/decomp/      reverse-engineering tools (armrecomp, difftest, factdiff, disassembler)
tools/neural/      builds ReShade and DLSS5 ReShade AIO for DLSS 5
tests/             differential tests, format tests, unit tests
```

How these fit together at run time is in [HOW-THE-GAME-WORKS.md](HOW-THE-GAME-WORKS.md).

Assets are extracted at build time from the user's own copy. Nothing belonging to EA is ever committed or distributed.
