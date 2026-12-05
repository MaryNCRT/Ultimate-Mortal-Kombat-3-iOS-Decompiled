ULTIMATE MORTAL KOMBAT 3 - NATIVE PC PORT
=========================================

A native Windows and Linux port of Ultimate Mortal Kombat 3 for iOS
(version 1.2.59), made by decompiling the original game. Free and open
source (GNU GPL v2 or later).

THIS FOLDER CONTAINS NOTHING FROM THE GAME: no graphics, no sounds, no
executable. Everything is built from YOUR OWN copy of the game.


WHAT YOU NEED
- Windows 10 or 11 (64-bit), or x86-64 Linux with a desktop.
- Your own .ipa of Ultimate Mortal Kombat 3 1.2.59 for iPhone. The build
  checks the binary inside it; other versions (the iPad's 1.2.56 included)
  are refused.
- An internet connection the first time: the launcher downloads its
  compiler (Zig, from ziglang.org, checked by SHA-256). Nothing is installed
  system-wide.
- About 1.5 GB of free space.

Linux: see README-linux.md for the details (SDL2, where to unpack).


HOW TO PLAY
1. Unpack this folder somewhere you can write to and open UMK3-Launcher.
2. COMPILE YOUR .IPA: choose your .ipa. The launcher checks it, extracts
   the game's data into this folder and compiles the game. It takes about a
   minute after the first download.
3. PLAY.

Graphics, controls, language and everything else are in the launcher and in
the game's settings menu (Esc). New versions arrive through the launcher's
own updater; your settings, saves, replays and mods are kept.


DEFAULT CONTROLS (player 1, keyboard)
  Move ............................ W A S D or the arrows
  High punch / low punch .......... U / I
  Block ........................... O
  High kick / low kick ............ J / K
  Run ............................. L
  Pause / move list ............... P / M
  Settings ........................ Esc
Pads work out of the box (Xbox, PlayStation, Nintendo and many more). Every
key and button can be changed in the launcher (CONTROLS) or in the game.


ONLINE
PLAY > ONLINE plays over the internet (Epic Online Services, no Epic account
needed, no ports to open) or on the local network. PLAY > MULTIPLAYER is the
local network alone (Radmin VPN works too).


FILES
  UMK3-Launcher ....... the launcher
  res\ ................ the game's data, extracted from your .ipa
  umk3.ini ............ all the settings
  mods\ ............... mods (the launcher's MODS section and MOD HUB)
  logs\ ............... the build's and the game's logs
  save\ ............... saves
  replays\ ............ recorded fights


PROBLEMS
Open an issue on GitHub and attach the newest files from logs\ (and
build\last-build.log if the compile failed):
https://github.com/MaryNCRT/Ultimate-Mortal-Kombat-3-iOS-Decompiled/issues


LINKS
Source code ... https://github.com/MaryNCRT/Ultimate-Mortal-Kombat-3-iOS-Decompiled
Support ....... https://www.patreon.com/cw/MaryNCRTProjects

Ultimate Mortal Kombat 3 was created by Midway Games (1995) and ported to iOS
by EA Mobile (2011). This is an independent, unaffiliated project for
interoperability and preservation.
