# UMK3 Launcher

The desktop launcher of the PC port: Electron for the window and the system,
SvelteKit for the interface. It builds the game from the player's `.ipa`,
keeps every setting, updates itself and holds the modding tools. Node.js is
needed only to build and package it, not to run it. Licence: GPL-2.0-or-later,
like the rest of the project.

## Layout

```
launcher/app/
  main.js          Electron main process: window, IPC, game folder, play
  preload.js       the API the interface sees (window.umk3.*); no Node in the page
  cli.js           the same build without a window (build-game.sh / .cmd, CI)
  lib/             the work behind the interface
    build.js, compile.js, toolchain.js   the build: zig cc, the game's sources, EOS when present
    extract/       the .ipa, Mach-O and the 229 data tables, read in JavaScript
    ini.js         umk3.ini
    profiles.js, account.js, hub.js, mods.js, replays.js
    steam.js, steamsync.js, vdf.js, artwork.js   the STEAM section
    dlss5.js       ADD NVIDIA FILES and the DLSS 5 files
    update.js      updates from the GitHub releases
    root.js        finds the game folder
  ui/              the interface (SvelteKit): sections/, components/, mods/ (viewers, editors,
                   importers, exporters), theme/, i18n.js (English and Spanish)
  scripts/         build-ui.js, build-subsurf.js (Blender's subdivision as WebAssembly), ui-harness.js
  test/            node --test unit tests
  build/icon.ico   the icon
```

## Run it from the repository

```sh
cd launcher/app
npm install
npm start          # builds the interface (npm run ui) and opens the launcher
```

The game folder is found by walking up from the working directory and from
the executable to a folder with `src/runtime`, `tools/build`, the game's
executable or `res/Info.plist`; `UMK3_ROOT` overrides it. From the
repository, that is the repository itself.

Build the game without the window:

```sh
node cli.js <your UMK3 1.2.59 .ipa> --root ../..
```

## Tests

```sh
npm test           # node --test test/*.js
```

They cover the `.ipa` extraction, `umk3.ini`, the MOD HUB, the stage editor,
the STEAM section, DLSS 5's files and the updater.

## Package it

```sh
npm run dist       # -> dist/win-unpacked/ (Windows) or dist/linux-unpacked/
```

Then `launcher/make_release.py <dist/win-unpacked> <out> --zip` (Windows) or
`launcher/make_release_linux.py` (Linux) makes the release: the launcher,
the port's sources, the build tools and the player's README.txt, never
anything of the game. On Windows, `launcher/stub/umk3_launcher_stub.c` is
compiled into the `UMK3-Launcher.exe` the player opens. It starts the
unpacked launcher in `launcher\bin\`, which opens in 0.7 s where the single
portable .exe took 9.3 s to unpack itself. The packagers need the Epic Online
Services SDK (not open source, not in the repository): see
[THIRD-PARTY-NOTICES.md](../../THIRD-PARTY-NOTICES.md) and
[HANDOFF.md](../../docs/HANDOFF.md#5-releasing).

`signAndEditExecutable` is off (winCodeSign needs admin rights to unpack);
the window icon is set at run time.

## Updates

`lib/update.js` compares the newest GitHub release (pre-releases count)
against `package.json`'s `version`. **Bump it for every release**, or players
are never told. Windows takes the release's `.zip`, Linux its `.tar.gz`. The
update is unpacked, a script (`update/apply.ps1` or `apply.sh`) waits for the
launcher to close, copies the new files and starts it again, and the game is
compiled again from the player's `.ipa`. `umk3.ini`, `res/`, saves, mods,
replays and the toolchain are left alone.
