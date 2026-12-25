# Mortal Kombat (2011) for PS Vita: getting the models out

Port tooling, not in the iOS binary. Written 2026-12-25 for Mary's request. The
setting, the bone map and the costume table are in
[mods/HD-MODELS.md](../mods/HD-MODELS.md); this file is the way from the
player's own `.xxx` to a fighter in a fight.

## Result so far

| Stage | State |
|---|---|
| 1. Files the PC can read | **blocked**: the dump at hand is encrypted |
| 2. Opening a package, listing and taking out its objects | built (`tools/hdmodels/ue3pkg.py`); proven on another UE3 game, not on MK9 |
| 3. An object to a mesh (PSK) | spiritovod's UE Viewer has the Vita code and runs here; **not yet given a readable MK9 file** |
| The check for the first file | built (`tools/hdmodels/check_vita.py`), waits for `CHAR_Scorpion_E.xxx` |
| 4. PSK into the port, with skeleton and weights | built (`psk.js`), proven |
| 5. PSK to GLB for Blender | built (`tools/hdmodels/psk2glb.mjs`), proven |
| 6. Fitting, textures, HD mod, in a fight | built, proven with a stand-in |

**No MK9 model has been extracted.** Everything below says what was measured,
what comes from someone else's source, and what nobody here knows.

## Formats

| Format | What is known | From |
|---|---|---|
| `.xxx` | an Unreal Engine 3 package under another extension: header, name, import and export tables, then the objects. Tag `9E2A83C1` | UE Viewer's source; read here on real UE3 packages |
| MK9 on PC / PS3 | version 472, licensee 46, with Midway's own header fields | UE Viewer `GameDatabase.cpp`, `UnPackage3.cpp` |
| MK9 on Vita | "optimized" skeletal meshes, textures with the console's own swizzling and other format numbers, custom materials. Version, compression and exact layout **not known** here | spiritovod, [forum, posts 164 and 166](https://www.gildor.org/smf/index.php?topic=775.150) |
| PSK / PSKX | chunks of points, corners, faces, materials, bones, weights; `VTXNORMS` (a point's normals) from some builds only | UE Viewer `Psk.h`, `ExportPsk.cpp` |
| GXT | a Vita texture container: `GXT` tag, a 0x20-byte entry a texture, swizzled or linear data | [vitasdk](https://docs.vitasdk.org/group__SceGxtUser.html) |

Whether MK9 keeps its textures as GXT, or as pixels inside `Texture2D` objects
as UE3 does, is not known. No GXT decoder was written for a file nobody has seen.

### The package header of version 472/46

After tag and version: headers' size, Midway's tag and its own version, package
group, flags, count and offset of names, exports, imports, one more field when
Midway's version is 16 or more, one more from version 391, a GUID (no depends
offset, no generations), engine and cooker versions, compression flags, list of
compressed chunks. An export has a component map and ends in a GUID, without the
list of net objects. `ue3pkg.py` has it as code.

## Tools

| Tool | For | Notes |
|---|---|---|
| `tools/hdmodels/ue3pkg.py` | inventory; objects' raw bytes | ours, plain Python 3. zlib and LZO; not LZX |
| `tools/hdmodels/check_vita.py` | is a package readable, what is in it, does UE Viewer give a rigged PSK | ours; only reads the package |
| [UE Viewer](https://www.gildor.org/projects/umodel), public (umodel, MIT) | needed for its DLLs | its [table](https://www.gildor.org/projects/umodel/compat) has Mortal Kombat 2011: meshes and textures yes, **animations no**. **No Vita**: none of the 1592 commits of its source (to 2024-02-23) names it |
| **UE Viewer, spiritovod's "materials" build** | Vita meshes and textures to PSK and DDS | next section |
| `tools/hdmodels/psk2glb.mjs` | PSK to GLB | ours, Node |
| Blender | looking, cleaning, FBX | in the background: `--background --factory-startup` |
| [DirectXTex](https://github.com/microsoft/DirectXTex) | DDS on PC | not needed so far |
| [GXTConvert](https://github.com/xdanieldzd/GXTConvert), Scarlet | GXT to PNG | not tried |

### The UE Viewer that knows MK9 for Vita

It is not topic 10931 (that address answers *410, missing or off limits*, so it
could not be read). It is in the forum's Mortal Kombat 9 topic, read 2026-12-25:

| When | Who | What |
|---|---|---|
| 2026-02-01 | Kabalstein03, [#163](https://www.gildor.org/smf/index.php?topic=775.150) | `Wrong package tag (110391EE)` in the Vita's `CHAR_Rain_E.xxx` |
| 2026-02-02 | spiritovod, #164 | that file is still encrypted by PFS; support and autodetection for the Vita's **skeletal meshes** added to his own build |
| 2026-02-02 | Kabalstein03, [#165](https://www.gildor.org/smf/index.php?topic=775.165) | the Vita has models the other versions do not: one shared by every ninja |
| 2026-02-03 | spiritovod, #166 | **textures** added too: an entry in the platform list. Materials are custom and may not be fixed |
| 2026-02-03 | Kabalstein03, #167 | thanks, with a picture (no longer there) |
| 2026-04-20 | spiritovod, #169 | export textures as DDS: DXT is then not converted. Some have an alpha channel that hides part of the picture |

- **File:** `umodel_materials.zip`, linked as "specific build" in the first post of
  [topic 7906](https://www.gildor.org/smf/index.php/topic,7906.0.html) (edited
  2026-12-15). Inside: `umodel_materials.exe`, `umodel_materials_ue5.exe`,
  `ActorXImporter_mod.ms`. No version number; any copy from before 2026-02-03
  lacks the Vita. MK9 is not in that post's list of games.
- **To run it:** the public UE Viewer first, and this `.exe` in the same folder: it
  comes without the DLLs ([his words](https://www.gildor.org/smf/index.php/topic,8304.msg43662.html)).
- **Source:** asked for in that topic, never answered. Not found.
- **PSK:** he says the build writes normals to PSK. Nobody in the topic says a Vita
  mesh was exported to PSK; it is what the first test must show.
- **Animations:** nothing said for the Vita; for MK9, the public one has none.
- **The copy used here:** compiled 2026-12-02, "build 1579 based", 2,199,552 bytes,
  SHA-256 `3F5C2AC1B50695800AC3601C0E34E41F9E130F05A77E6938545A7823E5883E77`. It has
  `DecodeVita` and `UntileCompressedVitaTexture` inside. Windows Defender finds nothing.
- **Its switch is `-vita`**, which `-help` does not list: this build takes it, and
  refuses `-psvita`; the public one refuses `-vita`. Game tag: `mk`.
- On the encrypted Scorpion_E it says `Wrong package tag (065EE6FA)`, as it should.

## 1. Readable files (PFS)

The dump in `PS VITA/app/PCSE00023` is under the console's file protection:
1085 of 1085 `.xxx` have no Unreal tag, 7.99 to 8.00 bits a byte over their
first 64 KB, and `sce_pfs/` is beside them. This comes **before** anything of
Unreal's: no Unreal tool can help, and a package's own compression is a later,
separate matter.

Two things that are not the same: **PFS** is the console's encryption of each file
of an installed game; the files keep their names, so a folder that looks right can
be unreadable. **Unpacking** is what comes after, inside a readable `.xxx`.

### From the player's own console, with VitaShell

VitaShell opens an installed game with the console's own licence (its changelog,
1.7: "open applications in decrypted mode"; menu entry *Open decrypted*, in
`main_context.c`). The entry shows only on a folder that has `sce_pfs` inside.

1. VitaShell, `ux0:app/`, the cursor on `PCSE00023`, not inside it.
2. Triangle, **Open decrypted**. It goes into the folder.
3. `Asset/`, the cursor on `CHAR_Scorpion_E.xxx`, triangle, **Copy**.
4. `ux0:data/`, triangle, **Paste**. This copy is the readable one.
5. SELECT (USB or FTP, as VitaShell's settings say), and take it to
   `D:\MK3 PROJECT\PS VITA LEGIBLE\`. Not from `ux0:app` over USB: that is the
   encrypted file again.

Nothing in the game's folder is changed. Steps from VitaShell's source, not tried
on a console here. The game must be installed and start.

### psvpfstools

[psvpfstools](https://github.com/motoharu-gosuto/psvpfstools) takes the same layer
off on a PC. It needs the title's licence data, leans on an outside service for one
step, calls itself under development, has no releases and shows no licence. It is
**not used here**: the console already does this, and the project does not decrypt
or carry a decryptor. The forum also points to a site that hands out games: not
for this project, which works from the player's own copy.

### Is it readable, is it whole

    python tools/hdmodels/check_vita.py "PS VITA LEGIBLE/CHAR_Scorpion_E.xxx" --encrypted "PS VITA/app/PCSE00023/Asset/CHAR_Scorpion_E.xxx" --out <folder>

| | Encrypted | Readable |
|---|---|---|
| First four bytes | anything (Scorpion_E: `fa e6 5e 06`) | `c1 83 2a 9e` |
| Bits a byte | 7.99 to 8.00 | says little: a compressed package is high too |
| `VITATOC.txt` | symbols | text |

Whole: every table and object lies inside the file and every compressed block gives
the size it says. There is no list of right checksums to compare with; the report
keeps the SHA-1, so two copies can be compared.

## 2. Looking into a package

    python tools/hdmodels/ue3pkg.py <folder>                     one line a package
    python tools/hdmodels/ue3pkg.py <file> --list                every object
    python tools/hdmodels/ue3pkg.py <file> --list --class SkeletalMesh
    python tools/hdmodels/ue3pkg.py <file> --dump <out>          raw bytes

If a Vita package has another version than 472/46 the tables are read as plain
UE3, and it says `error` rather than guess when they do not hold together.

## 3. The mesh

    python tools/hdmodels/check_vita.py <file> --out <folder> --umodel <umodel_materials.exe>

exports with it into a new folder (`-export -vita -dds`, then with
`-game=mk` if that gave nothing) and counts what each PSK has. Knowing the game's
name is not a pass: a PSK with points, bones and a weight for every point is.

If it cannot, `ue3pkg.py --dump` gives the `SkeletalMesh` bytes, and the layout has
to be worked out against the PC's in `UnMesh3.cpp`.

### Rest pose and idle

A PSK holds the bones as the mesh was bound: that is the reference pose, and the
importer turns it to the fighter's. The models then move with the UMK3 animations,
as every skin does. An idle of MK9's own would need its `AnimSet` read, which no
tool here does; `check_vita.py` lists whether the package has any. Nothing will be
made up in its place.

## 4. Into UMK3

REPLACE MODEL takes `.psk` and `.pskx`. Put beside the file
(or leave UE Viewer's folders as they are: `Material3`, `MaterialInstanceConstant` and
`Texture2D` next to `SkeletalMesh3` are looked in):

- the pictures, and UE Viewer's `<material>.mat` (its `Diffuse=` line names the
  picture; without it, the picture named as the material);
- `<model>.bones.txt` if the bones are not recognised
  ([the bone map](../mods/HD-MODELS.md#the-bone-map)).

`keep = on` keeps the model's proportions. The saved skin with `hd=1` in its
`mod.ini` is what HD MODELS switches. Renderer, animations and the present
importers are as they were.

What `psk.js` does with the file: turns Unreal's Z up to the game's Y up; builds
each bone from its parent (Unreal keeps a child's rotation as its conjugate, the
root's not); normalises weights; turns the triangles over when the body would be
inside out; refuses a file that is cut short or names something it does not have.
Normals are the file's when it has `VTXNORMS`, else made from the faces. Only the first UV set is read.

To see it in Blender:

    node tools/hdmodels/psk2glb.mjs model.psk model.glb

## Another fighter, step by step

1. `ue3pkg.py` on the package: `ok`, and a `SkeletalMesh` in the list.
2. UE Viewer to PSK and DDS; one folder a costume. REPLACE MODEL takes the pictures
   as PNG or TGA: convert them, keeping the names.
3. `psk2glb.mjs`, open in Blender: height, T-pose, texture, a bent elbow.
4. CHARACTER VIEWER > REPLACE MODEL with the PSK. If the window says the bones
   were not recognised, write `skeleton.bones.txt`: MK9's fighters probably share
   names, so one may do for all (to be checked).
5. Save, `type=skin`, `hd=1`, `character=`, `model=`.
6. A fight with it, HD MODELS on and off.

## Test characters

Packages by name in the dump (`_CT` left out). What each letter is was **not** seen.

| Fighter | Packages | To use |
|---|---|---|
| Kano | none, B | the default, `CHAR_Kano`: it wears the UMK3 clothes (Mary) |
| Scorpion | none, B, C, D, E | E |
| Sub-Zero | none, B, C, D, E, F | E |
| Reptile | none, B, C, D, E | E |
| Smoke | none, B, D, E | E |
| Kitana | none, B, C, D | to be seen: no E |
| Mileena | none, B, C, D, E | E |

## Checks

| Check | Result |
|---|---|
| `ue3pkg.py` on every package of HOMEFRONT (UE3 576/100, installed here) | 2033 of 2033 open, 1217 of them LZO, 421 skeletal meshes listed |
| the same on the Vita dump | 0 of 1085: `no-tag` |
| `test_ue3pkg.py`: made-up 472/46 packages, both byte orders, plain, zlib, whole-file; cut and random files | ok. Proves agreement with UE Viewer's source, not with a real MK9 file |
| `psk.test.mjs`: a random skeleton against UE Viewer's own steps, 16 and 32 bit faces, broken files | ok |
| the same with normals: taken when they look outward and there is one a point | ok |
| `check_vita.py` on the encrypted Scorpion_E, a missing file, a byte-for-byte copy, a real UE3 package with a mesh, a file that arrives while waiting | encrypted, no file, same bytes, readable, waits and reads. Its `--umodel` part was run on HOMEFRONT only |
| PSKs written by UE Viewer itself (HOMEFRONT's `CHW_01_US`, three meshes, public and modified build) | read whole: 88 bones, the same mesh from both, normals only from the modified one. In Blender with its picture; on Kano 19 of 51 bones by name, no vertex weighted again. That body lies on its back in its own game: the bones stand it up |
| the same with Scorpion, Sub-Zero, Reptile, Smoke, Kano, Kitana, Mileena, Shao Kahn written to PSK and read back | points off 0.00000, bones at most 0.005 units; every bone matched; no vertex weighted again |
| Scorpion, Kano, Shao Kahn as GLB in Blender | skeleton whole, no vertex without weight, rest pose equal to the mesh, arms move only their part |
| In the game: Noob's MK Gold skin as a PSK with bones named `Bip_00`.., a bone map, `.mat` and picture, `keep = on`, onto Scorpion as HD | 48 of 48 bones, drawn with its texture in a fight |

Not checked: the REPLACE MODEL window with a PSK by hand, the Vita models' normals,
materials and scale, online. Not played by Mary.

## Limits

- No animation comes from MK9: UE Viewer does not read them. The idle would need
  its own work once the files open.
- Normal and specular maps are not used by the `.mats` parts.
- LZX packages (Xbox 360) and Mortal Kombat X are refused.
- Nothing of the game's is in the repository, nor will be.
