# How it was made

The whole path from an iPhone game file to a native PC game with online play,
in the order it happened. Each step links to the document that has the detail.

**In numbers:** the project started on 2026-08-13. The first playable build
came out on 2026-10-08 and release 0.7.6 beta on 2026-12-04, after more than
1,800 commits. The tree holds about 167,000 lines of decompiled C and 95,000
lines of port runtime. All 2,572 game functions are transcribed.

---

## 1. The starting point: one binary

Everything comes from one file: the armv7 slice of *Ultimate Mortal Kombat 3*
1.2.59 for iPhone (EA Mobile, 2011), taken from a legally owned copy. It
turned out to be an unusually good subject:

- **not encrypted** (`cryptid = 0`)
- **not stripped**: 29,076 symbols, plus an intact STABS debug table with
  21,112 entries
- 4,342 named functions across 135 source files, almost all Thumb code

The symbols and debug table gave the original file layout and the function
names, which is why the decompiled tree mirrors EA's own source files.
[ARCHITECTURE.md](ARCHITECTURE.md) has the binary's facts, and the trap that
garbles every disassembly if you miss it (Thumb is marked in `n_desc`, not in
bit 0).

**The rule from the first day:** the binary is the only source of truth.
Nothing enters the tree that was not derived from it and checked against it:
no leaked source, no other releases of the game, no memory
([AGENTS.md](../AGENTS.md)). This is what keeps the project a defensible
clean-room reverse-engineering effort.

## 2. Mapping the game

The tools in `tools/decomp/` (`macho.py`, `stabs.py`, `xref.py`, `rank.py`,
`slices.py`) split the binary along the seams EA left in it:

| Part | Functions | What was done with it |
|---|---:|---|
| LIME, EA's portable 3D engine | 109 | decompiled |
| Front end, HUD, sound, scenes | 291 | decompiled |
| The arcade fight engine (moves, AI, kombos, finishers) | 2,172 | decompiled |
| The iOS platform layer (window, GL ES, OpenAL, touch) | 229 | **replaced** by new PC code |
| EA's commerce and social SDK | ~1,412 | **dropped**: not needed to play |

The fight engine turned out to be table-driven: the characters live in data,
not code. That made it practical to transcribe it exactly.
[LIME-ENGINE.md](engine/LIME-ENGINE.md) and
[HOW-THE-GAME-WORKS.md](HOW-THE-GAME-WORKS.md) describe the engine and the
game loop.

## 3. Decompiling: two routes that must agree

A decompiler's output is a guess that can be wrong while looking right.
Ghidra's version of the vector-length function returns an uninitialised
register, because EA's compiler did scalar maths with 2-lane NEON
instructions. So every function was built twice, by independent routes:

1. **Readable C**, written from the disassembly (`disasm_range.py`), with
   Ghidra only as a draft.
2. **The oracle**: `tools/decomp/armrecomp/recomp.py` translates the ARM
   instructions mechanically into C. It is unreadable but faithful by
   construction.

The two are compared statement by statement (`factdiff.py`: stores, calls,
handlers) and by running both on thousands of generated inputs
(`tools/decomp/difftest/`). A function is done only at zero divergences.
Behaviour the recompiler cannot reach (indirect calls, jump tables) was
checked by watching the original game run in touchHLE with a two-byte patch
([TOUCHHLE-PATCH.md](engine/TOUCHHLE-PATCH.md)).

[METHODOLOGY.md](METHODOLOGY.md) and [VERIFICATION.md](VERIFICATION.md) cover
this in full, including the bugs it caught.

## 4. The asset formats

Every LIME file format was worked out and checked by running EA's own loader
(recompiled) over the real game files and comparing the results byte for
byte. One example: 7,326 meshes from 590 files. The specifications are in
[`docs/formats/`](formats/) (meshes, skins, bones, animation, scenes, events,
PVRTC textures, fonts, lighting).

## 5. No game data in the repository

The game's 229 data tables (move lists, frames, finishers and more) are
**extracted at build time from the player's own binary** (`tools/build/`), and
the graphics and sounds are copied from the player's own `.ipa`. The
repository holds only code and documentation, so it can be fully open source
while the game stays its owners' property.

## 6. The PC runtime

The 229 iOS functions that were replaced became `src/runtime/`, new code
written for Windows and Linux:

- **Window, input and sound:** Win32 and SDL2 back-ends, keyboard and pads
  (about 870 pads known through SDL_GameControllerDB), two sound mixers.
- **Rendering:** the game drew with OpenGL ES 1.1's fixed pipeline. The port
  draws it through one fixed-function layer (`render/rgl_ff.c`) on OpenGL,
  Vulkan and Direct3D 12, at any resolution and at 3:2, 4:3, 16:9 or 21:9.
- **Files and saves**, crash reports, the 60 Hz frame loop.

Anything the original does not have is marked `Port, not in the binary` where
it is written, so the decompiled game and the additions never blur.

## 7. Building on the player's machine

The launcher (`launcher/`, Electron + SvelteKit) takes the player's `.ipa`,
checks the binary, extracts the tables, compiles the game with a bundled
`zig cc` (nothing to install) and lays out a folder ready to play. It also
updates itself, configures everything and holds the modding tools.
[GETTING-STARTED.md](GETTING-STARTED.md) covers building it.

## 8. What was added on top

Once the game ran as on the device, the port grew features the original
never had, each one built around the game's own mechanisms:

- **Graphics:** ENHANCED LIGHTING (real-time shadows, relief, dynamic lights,
  ambient occlusion, contact shadows), GRAPHICS QUALITY presets, **RTX**
  ray-traced shadows, occlusion, bounce light and reflections written
  in-house on DXR (no NVIDIA SDK in the GPL game), and **DLSS 5** through our
  own ReShade build with the HUD kept out of the neural pass
  ([DLSS5-MOD.md](DLSS5-MOD.md)).
- **Smoothing:** frames between the game's frames, and Blender's
  Catmull-Clark subdivision for the models.
- **Online:** LAN and internet play with rollback netcode, lobbies, quick
  match, parties, KING OF THE HILL ([ONLINE.md](ONLINE.md)).
- **Modes:** TAG TEAM and SIMUL (experimental), STAGE SELECT, a training
  display, duels against the CPU.
- **Replays, mods, PHOTO MODE, dynamic stage music, Discord Rich Presence,
  Steam library integration** ([PHOTO-MODE.md](PHOTO-MODE.md),
  [DISCORD-PRESENCE.md](DISCORD-PRESENCE.md),
  [STEAM-INTEGRATION.md](STEAM-INTEGRATION.md)).
- **Modding tools** in the launcher: viewers, Blender-style model and stage
  editing, texture replacement, a character editor, exports to FBX, GLB, USD
  and OBJ, and the [MOD HUB](https://github.com/MaryNCRT/UMK3-IOS-Mod-Hub).

The design studies behind the bigger features are in
[`docs/research/`](research/).

## 9. Testing

- **Mechanical:** differential tests, the data-table checks (`ctest`), unit
  tests for the launcher and the online rules, and a Linux compile check in
  CI.
- **Scripted runs:** the game takes test switches (`--fight`, screenshots,
  simulated bad connections, scripted lobbies) so fights and online sessions
  can be run and compared without a person at the keys.
- **A person plays every build.** Mary tests each release in a separate
  folder before the next one builds on it. The [CHANGELOG](CHANGELOG.md) says,
  for every change, whether she has played it yet.

## 10. Who did it

Mary directs the project, decides what gets built, and tests it. Most of the
code and documentation was written by AI agents under her direction: mainly
Anthropic's Claude through Claude Code, with research from DeepSeek and the
first SDL2 back-end from Devin. They work in relay under
[AGENTS.md](../AGENTS.md), and every commit names its author.
[AI-DISCLOSURE.md](AI-DISCLOSURE.md) explains what that means and why the
verification, not the author, is what makes the code trustworthy.

The project is open source under the GPL; see
[THIRD-PARTY-NOTICES.md](../THIRD-PARTY-NOTICES.md) for every component and
its licence.
