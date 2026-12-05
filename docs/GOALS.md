# Roadmap

What the port has today and what comes next. Patrons choose the order of the
planned features ([Patreon](https://www.patreon.com/cw/MaryNCRTProjects)).
Everything stays free and open source. Day-to-day state is in
[PROGRESS.md](PROGRESS.md), every release in [CHANGELOG.md](CHANGELOG.md).

## Done (0.7.6 beta)

- **The whole game**, decompiled (2,572 of 2,572 functions) and playable
  from start to end on Windows and Linux, built from the player's own `.ipa`.
- **Graphics:** OpenGL, Vulkan and Direct3D 12; any resolution; 3:2, 4:3,
  16:9, 21:9; HD textures; ENHANCED LIGHTING; GRAPHICS QUALITY presets; RTX;
  DLSS 5; SMOOTH ANIMATIONS and SMOOTH MODELS.
- **Play:** keyboard and pads with rebindable controls and button icons for
  each pad family; local 2 players; TAG TEAM and SIMUL (experimental); STAGE
  SELECT; training display; replays; PHOTO MODE; dynamic stage music.
- **Online** is finished for now: LAN and internet, rollback netcode,
  lobbies, QUICK MATCH, PARTY, KING OF THE HILL, profiles and records
  ([ONLINE.md](ONLINE.md)).
- **The launcher:** builds and updates the game, all settings, MODS tools
  (viewers, Blender-style editing, character editor, textures, exports), MOD
  HUB, accounts and friends, Steam library integration.

## Planned features

Members vote on which comes first.

1. **Fully restored characters:** Noob Saibot, Rain, Shao Kahn and Motaro
   made fully playable, plus Raiden, whose 3D model is already in the game.
2. **More game modes.**
3. **Mortal Kombat Trilogy characters**, each with their own 3D model.
4. **New stages.**

## New platforms

- **Android**
- **macOS**
- **Nintendo Switch** (homebrew)

The port's code is already split between the decompiled game and a platform
layer (`src/runtime/platform/`, the renderers in `src/runtime/render/`), the
same seam that took the iOS game to Windows and Linux.

## Fixes planned

- **DLSS 5: a strange, flickering light in fights** (Mary, 2026-12-04): seen with DLSS 5 on (CINEMATIC, with RTX); not investigated yet.

## After the online hiatus

- A match between two different machines.
- KING OF THE HILL on one PC (several players taking turns).
- A friend's online state and statistics, and the banner's stage in friends'
  lists (both need new fields on the account server).
- SIMUL with a human partner.

## Known problems

The current list is in the README's
[Known problems](../README.md#known-problems-076-beta) section.
