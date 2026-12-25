# MK9 PS Vita (PCSE00023): extraction pipeline on Windows

How to get the classic costume models out of the player's own game, step by
step, and what each step rests on. Written 2026-12-25. Assets only: no renderer
or importer change. Background and history:
[MK9-VITA-ASSET-EXTRACTION.md](MK9-VITA-ASSET-EXTRACTION.md).

**State: stopped at step 1.** Every package in the dump is still encrypted, so no
MK9 mesh, texture or weight has been read. Each claim below is marked:

- **checked**: run or read here
- **reported**: a source says it; not tried here
- **unknown**: nothing found; not to be filled in by guessing

## Audit

Read only; nothing in the dump was changed.

| Item | Found |
|---|---|
| Game | `Mortal Kombat`, PCSE00023, content id `UP1018-PCSE00023_00-MKULTRA000000000`, version 01.00, category `gd`, system 1.61 (`param.sfo`, readable) |
| `Asset` | 1098 files: 1085 `.xxx`, 13 `.uncompressed_size` |
| Readable packages | **0 of 1085** |
| Readable files at all | `sce_sys/param.sfo` and the index in `sce_pfs/` (`files.db`, `unicv.db`, `pflist`) |
| UE Viewer, public | in `PS VITA/viewer`, build 1590, 2023-07-07 |
| UE Viewer, spiritovod | same folder, `umodel_materials.exe`, compiled 2026-12-02, SHA-256 `3F5C2AC1B50695800AC3601C0E34E41F9E130F05A77E6938545A7823E5883E77` |
| Python 3.12, Pillow 13, Node 26, Blender | present |
| psvpfstools, PkgDecrypt, texconv, GXT tools | not present; not needed below |

### The target packages

All seven names are real. Sizes and SHA-1 are of the **encrypted** files.

| File | Bytes | First 4 | SHA-1 |
|---|---|---|---|
| CHAR_Scorpion_E.xxx | 8159232 | `fa e6 5e 06` | 63059df41c004024395f01f1dbfa06932ff5beea |
| CHAR_SubZero_E.xxx | 8355840 | `88 4d b5 b1` | 68de10a5589880a293ca122aed297fe6a54b8dd3 |
| CHAR_Reptile_E.xxx | 7995392 | `7f 33 89 68` | 3823e861106e9ceb1a6448e64a70e157b9f4d057 |
| CHAR_Ermac_E.xxx | 8159232 | `f0 d7 ae 41` | 8c0adade71fd779b95d47bff9f957c2ca27d485b |
| CHAR_Rain_E.xxx | 8224768 | `ee 91 03 11` | 7651b65025b72548745acbe692ea9395a44c4a2f |
| CHAR_Smoke_E.xxx | 7012352 | `4a 1c 49 c2` | bca7ca44ba22e8279493587438db15340cc86ada |
| CHAR_Noob_E.xxx | 8060928 | `4f 7c e9 55` | 905646e28d92820adf26f5df0a1abe73b4b253a5 |

`CHAR_Mileena_E.xxx` is there too. That `_E` is the classic costume is **not
proven**: press named UMK3 costumes for exactly these seven fighters, and the
names fit. The other variants (`_B`, `_C`, `_CT`, `_D`, `SubZero_F`) are unread.

## 1. The encryption

**PFS is not an Unreal format.** It is the console's encryption of each file of an
installed game. File names stay, contents do not. It was identified by (checked):

- `sce_pfs/` with `files.db` and `unicv.db` beside the game;
- no `.xxx` starting with Unreal's tag, and about 7.997 bits a byte in the targets;
- the damage not being limited to packages: `VITATOC.txt`, the `.ini` files, the
  movies and the manual's pages do not read either;
- UE Viewer refusing the file for its tag, not for its version.

One more proof, from outside: the forum's
[post 163](https://www.gildor.org/smf/index.php?topic=775.150) shows
`Wrong package tag (110391EE)` for `CHAR_Rain_E.xxx`. This dump's file starts
`ee 91 03 11`, the same number, and gives the same message. The forum's answer was
that it is encrypted by PFS; with the file decrypted, that user reported it worked.

### Three tools, three layers

| Tool | Layer | For this dump |
|---|---|---|
| VitaShell, *Open decrypted* | PFS, on the player's own console with its own licence | **the way used here** |
| [psvpfstools](https://github.com/motoharu-gosuto/psvpfstools) | PFS, on a PC. Needs the title's licence data and an outside key service (or its cached answer). Last change 2022-02, last release v2.0 of 2018, no licence shown | described, not used: the project does not decrypt |
| [PkgDecrypt](https://github.com/St4rk/PkgDecrypt) (MIT) | the `.pkg` a game is **delivered** in, a different layer | does not apply: the dump is an installed folder, there is no `.pkg` |

The address given for psvpfstools (`TheOfficialFloW/psvpfstools`) does not exist
(404); the project is motoharu-gosuto's, and Vita3K keeps one of its own.

[rePatch reDux0](https://www.gamebrew.org/RePatch_reDux0_Vita) does not extract:
it makes a console load already decrypted files in place of a game's. The page
marks it obsolete. Of no use for this.

### Step 1: one readable file (on the console)

Steps from VitaShell's source; **not tried on a console here**.

1. VitaShell, `ux0:app/`, cursor on `PCSE00023`, not inside it.
2. Triangle, **Open decrypted**.
3. `Asset/`, cursor on `CHAR_Scorpion_E.xxx`, triangle, **Copy**.
4. `ux0:data/`, triangle, **Paste**.
5. SELECT (USB), copy it from `ux0:data` to `D:\MK3 PROJECT\PS VITA LEGIBLE\`.

One file first. Copy the rest only when step 2 says READABLE. Copying from
`ux0:app` over USB gives the encrypted file again.

## 2. Is it decrypted?

An Unreal package starts `c1 83 2a 9e` (or `9e 2a 83 c1`, the other byte order).
PowerShell, all targets at once (checked on the dump):

```powershell
Get-ChildItem 'D:\MK3 PROJECT\PS VITA LEGIBLE\CHAR_*.xxx' | ForEach-Object { $s=[IO.File]::OpenRead($_.FullName); $b=New-Object byte[] 4; [void]$s.Read($b,0,4); $s.Close(); $h=($b|ForEach-Object{$_.ToString('x2')}) -join ' '; '{0,-22} {1}  {2}' -f $_.Name,$h,$(if($h -in 'c1 83 2a 9e','9e 2a 83 c1'){'READABLE'}else{'ENCRYPTED'}) }
```

Today, on the dump: `CHAR_Scorpion_E.xxx    fa e6 5e 06  ENCRYPTED`, and the same
verdict for all eight `_E` files. Expected after step 1: `c1 83 2a 9e  READABLE`.

The full check, from the repository's folder:

```powershell
python tools/hdmodels/check_vita.py "D:\MK3 PROJECT\PS VITA LEGIBLE\CHAR_Scorpion_E.xxx" --encrypted "D:\MK3 PROJECT\PS VITA\app\PCSE00023\Asset\CHAR_Scorpion_E.xxx" --out "D:\MK3 PROJECT\WORK\claude-tests\mk9vita\check"
```

It prints `VERDICT READABLE` or `ENCRYPTED`, the version, the meshes, textures and
animations by name, and writes `report.json`. High entropy alone proves nothing: a
good package that is compressed is high too. The tag and the tables decide.

## 3. The package's own compression

A second, separate layer, inside a readable package.

- Unreal 3 packages can hold zlib, LZO or LZX blocks. UE Viewer opens them itself;
  **no separate decompressor is needed** if it takes the file.
- `tools/hdmodels/ue3pkg.py --list <file>` says which one is used, and opens zlib
  and LZO. It read 2033 of 2033 packages of another Unreal 3 game (1217 of them
  LZO), so the method is checked, but not on MK9.
- Which one MK9 uses on the Vita: **unknown**. The forum notes that `-lzo` cures
  compression errors for MK9 on PC (reported).
- Thirteen script packages (`Core`, `Engine`, `MK9Game`...) have an
  `.uncompressed_size` file and no `CHAR_` has. Unreal 3 writes those beside
  packages compressed whole, so the characters are probably compressed in blocks
  or not at all: a guess, to be settled by `ue3pkg.py`.

## 4. Meshes and weights

**The build:** spiritovod's `umodel_materials.exe`, linked as "specific build" in
[topic 7906](https://www.gildor.org/smf/index.php/topic,7906.0.html), in the same
folder as the public UE Viewer (it needs its DLLs). Vita meshes were added on
2026-02-02, textures on 02-03; older copies lack them. The public build has no Vita
support and refuses the switch (checked).

**The settings** (switches checked to be accepted; result on MK9 unknown):

| Switch | Why |
|---|---|
| `-vita` | the console's meshes and texture order. Not in `-help` |
| no `-game` first | it finds the game by itself; if that fails, `-game=mk` |
| `-dds` | textures as stored; advised on the forum for these, since some look incomplete as PNG because of their alpha |
| `-weights` | "all available bone weights/influences"; compare with a run without it |
| `-lods` | only to look at: the first level is the one to use |
| `-lzo` | only if it complains about compression |

```powershell
& "D:\MK3 PROJECT\PS VITA\viewer\umodel_materials.exe" -list -vita "D:\MK3 PROJECT\PS VITA LEGIBLE\CHAR_Scorpion_E.xxx"
```

```powershell
& "D:\MK3 PROJECT\PS VITA\viewer\umodel_materials.exe" -export -vita -dds -nooverwrite "-path=D:\MK3 PROJECT\PS VITA LEGIBLE" "-out=D:\MK3 PROJECT\WORK\claude-tests\mk9vita\export" CHAR_Scorpion_E.xxx
```

Today, on the encrypted file, both end in
`*** Wrong package tag (065EE6FA) in file CHAR_Scorpion_E.xxx. Probably the file is encrypted.`

Expected when it works, going by what the same program wrote for another Unreal 3
game: `Exported N/N objects`, and folders `SkeletalMesh3\*.psk`,
`Texture2D\*.dds`, `Material3\*.mat`, `MaterialInstanceConstant\*.mat`.

**Is the PSK good?** Finding the game's name is not a pass. `check_vita.py ...
--umodel <exe>` counts points, faces, bones, weights and normals and accepts only a
mesh with bones and a weight for every point. Keep the PSK as the master: it holds
the skeleton, the weights, the UVs and, from this build, the normals. Do not go
through OBJ, which has no bones or weights.

Known limits (reported): the Vita's materials are custom and may come out wrong;
nobody in the topic says in so many words that a Vita mesh went to PSK.

## 5. Textures

**Two different things are called Vita textures:**

- A **`.gxt` file** is a container with its own header.
- A **`Texture2D` inside a `.xxx`** is Unreal's object holding pixels in the
  console's order. UE Viewer's build has the code for that (`DecodeVita`,
  `UntileCompressedVitaTexture`, checked in the program).

Not one `.gxt` is in the dump, so a GXT converter is probably not needed. Use one
only if an object turns out to start with `47 58 54 00` ("GXT").

The GXT layout, from [vitasdk's `gxt.h`](https://github.com/vitasdk/vita-headers/blob/master/include/psp2/gxt.h)
and `gxm.h`, since psdevwiki's page refused to load (403). Little-endian:

| Header | | Texture entry, 0x20 bytes each | |
|---|---|---|---|
| 0x00 | tag, `GXT\0` | 0x00 | data offset |
| 0x04 | version | 0x04 | data size |
| 0x08 | number of textures | 0x08 | palette index |
| 0x0C | data offset | 0x0C | flags |
| 0x10 | data size | 0x10 | type |
| 0x14 | 16-colour palettes | 0x14 | format |
| 0x18 | 256-colour palettes | 0x18 | width, height (16 bits each) |
| 0x1C | padding | 0x1C | mipmaps (8 bits), padding |

| Type | | Base format | |
|---|---|---|---|
| 0x00000000 | swizzled, power of two | 0x85000000 | BC1 (DXT1) |
| 0x60000000 | linear | 0x86000000 | BC2 (DXT3) |
| 0x80000000 | tiled | 0x87000000 | BC3 (DXT5) |
| 0xA0000000 | swizzled, any size | 0x8A000000 | BC5 |
| 0x40000000 | cube | 0x80000000-0x83000000 | PVRTC |
| | | 0x0C000000 | 8 bits, four channels |

Which of these MK9 uses: **unknown**. For real `.gxt` files,
[Scarlet](https://github.com/xdanieldzd/Scarlet) is what the author of GXTConvert
points to; not tried.

### Channels, alpha, UVs

- **Alpha.** Keep the DDS as the master. A picture that looks half empty as PNG may
  be whole, with an alpha used for something else (shine, a mask). Look at the
  colour without alpha before calling it broken.
- **To PNG**, alpha kept, the DDS untouched (checked on DXT1 files). Save as
  `dds2png.py` and run it on the export's folder:

```python
import sys, pathlib
from PIL import Image
for f in sorted(pathlib.Path(sys.argv[1]).rglob('*.dds')):
    im = Image.open(f).convert('RGBA')
    im.save(f.with_suffix('.png'))
    print(f.name, im.size, 'alpha', im.getchannel('A').getextrema())
```

  `alpha (255, 255)` means it carries none.
- **Materials.** Each `.mat` names its pictures (`Diffuse=`, `Normal=`,
  `Specular=`). With custom materials these lines may be missing or wrong: then
  match by the textures' names and by looking.
- **UVs** go in the PSK, first set in the main chunk, others in `EXTRAUVS`. Do not
  turn the picture over by hand; if it is upside down, that is the reader's V axis.

## 6. Animations

- In the package: **unknown**. `check_vita.py` lists any `AnimSet`. By name, the dump
  has only `tower_elder_god_animations` and `tower_victory_animations`.
- Exportable: the public UE Viewer's own table says **no** for Mortal Kombat 2011.
  This build has an `-anims` switch, not tried on MK9.
- Without them: the PSK's skeleton gives the reference pose. An idle needs the
  game's own animation format worked out from readable files.

## Sources

| Asked for | Result |
|---|---|
| psvpfstools | given address 404; read at motoharu-gosuto's |
| PkgDecrypt | read |
| UE Viewer's page | read |
| gildor topic 775 | read, posts 163 to 170 |
| mksecrets t=49153 | **not read: 403**. Nothing here rests on it |
| psdevwiki GXT | **not read: 403**. vitasdk's headers used instead |
| gamebrew rePatch | read |

## What is missing

One readable `CHAR_Scorpion_E.xxx`. With it, in this order: step 2, `-list`, the
export, the PSK count, the pictures, and this page's "unknown" lines answered.
