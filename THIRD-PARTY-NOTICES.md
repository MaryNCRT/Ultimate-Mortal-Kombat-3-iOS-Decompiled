# Licences and third-party components

## The project

Everything written for this project is open source under the
[GNU General Public License, version 2 or later](LICENSE). That covers the
decompiled C (`src/decomp/`), the PC runtime (`src/runtime/`), the launcher
(`launcher/`), the tools (`tools/`), the tests (`tests/`) and the
documentation (`docs/`). Releases up to 0.1.9-beta were published under MIT
and stay MIT.

The project is GPL because it contains Blender code (see below). Anyone may
use, study, change and share it under the GPL's terms.

**No part of the original game is in this repository.** No code, binary,
graphics, sound or text. *Ultimate Mortal Kombat 3* belongs to its rights
holders; every player builds the port from their own copy of the iOS game.

## Third-party code and data in the repository

Each keeps its own licence, which is compatible with the GPL.

| Component | Where | Licence |
|---|---|---|
| Blender: Weld and Catmull-Clark subdivision (SMOOTH MODELS) | `src/thirdparty/blender/` ([README](src/thirdparty/blender/README.md)) | GPL-2.0-or-later |
| SDL 2.30.9 headers (the Linux build) | `src/runtime/platform/linux-include/SDL2/` | zlib (`SDL2/LICENSE.txt`) |
| Mesa `GL/gl.h`, Khronos `GL/glext.h`, `KHR/khrplatform.h` | `src/runtime/platform/linux-include/` ([README](src/runtime/platform/linux-include/README.md)) | MIT (in each file) |
| Vulkan headers | `src/runtime/platform/vulkan-include/` | Apache-2.0 or MIT (`LICENSE.md`) |
| stb_truetype | `src/runtime/platform/stb/stb_truetype.h` | MIT or public domain (end of the file) |
| SDL_GameControllerDB | `src/runtime/platform/gamecontrollerdb.txt` | zlib (`gamecontrollerdb-LICENSE.txt`) |
| DLSS5 ReShade AIO feeder shader, modified | `launcher/neural/DLSS5_AIO_Feed.fx` | Apache-2.0 (kibblerz/DLSS5-Reshade-AIO; the header says what changed) |
| "Free Input Prompts" by Julio Cacko (button pictures) | `launcher/aditional textures/glyphs/` (`CREDITS.txt`) | CC0 1.0 |
| Sega Dreamcast button pictures (StrategyWiki, from Kenney's Input Prompts) | `launcher/aditional textures/glyphs/dc/` | CC BY-SA, as StrategyWiki gives it |
| Banner renders by [ermaccer](https://github.com/ermaccer) | `docs/img/banner.jpg` | CC BY 4.0 |
| UHD logo by [u/JuananoLaGarza](https://www.reddit.com/r/MortalKombat/comments/mvm4uo/ultimate_mortal_kombat_3_logo_redone_in_uhd/) | the launcher's logo | fan artwork, credited; it shows the game's trademark and is not covered by the GPL |

The launcher's npm dependencies (Electron, SvelteKit and the rest) are
installed by `npm install` and keep their own licences (`package-lock.json`
lists them).

## Built or downloaded, not stored here

| Component | How it arrives | Licence |
|---|---|---|
| Zig (the `zig cc` compiler the launcher uses) | downloaded by the launcher the first time | MIT |
| ReShade, for DLSS 5 | built from source by `tools/neural/build_reshade.py` | BSD-3-Clause |
| DLSS5 ReShade AIO | built from source by `tools/neural/build_aio.py` | Apache-2.0 |

## Not open source, and kept out of the repository

| Component | Why it is needed | How to get it |
|---|---|---|
| **Epic Online Services SDK** | online play over the internet | Download it from the [Epic Developer Portal](https://dev.epicgames.com/portal) under Epic's own licence. Point `UMK3_EOS_DIR` at it, or put it in a `tools/eos` or `TOOLS/eos` folder in the repository or above it. Without it the game builds and plays online on the local network only. |
| `eos.ini` (the online product's ids) | the project's own EOS product | Never committed. To run your own product, see `launcher/eos.ini.example`. |
| NVIDIA's DLSS DLLs | DLSS 5 | Each player adds their own copy through the launcher (ADD NVIDIA FILES). |
| The account server (PROFILE > ACCOUNT, friends, leaderboards) | cloud progress and friends | A Cloudflare Worker that is not public. Only its client (`launcher/app/lib/account.js`) is in this repository. The game works without an account. |
| The game itself | everything | The player's own `.ipa` of *Ultimate Mortal Kombat 3* 1.2.59 for iPhone |
