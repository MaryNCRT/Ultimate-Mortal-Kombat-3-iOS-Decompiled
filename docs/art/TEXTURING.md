# Texturing: Blender, Substance Painter, Blender, the game

Checked against Painter 12.2.1's own Python documentation (installed with it) and Godot 4.8's.
Adobe's web pages refused to be read, so what depends on them is marked *not verified*.

## 1. The way through

| Step | Where | Leave with |
|---|---|---|
| 1. Low model | Blender | UVs untouched if it has them, scale applied, one material per texture set, triangulated |
| 2. High model | Blender | Same place, parts named the same (`belt_low`, `belt_high`) |
| 3. New project | Painter | The low model, **normal format chosen by hand**, 2048 |
| 4. Bake | Painter | Normal, world normal, occlusion, curvature, position, thickness, ID; look for errors before painting |
| 5. Paint | Painter | Base materials, then wear by masks, then hand work |
| 6. Export | Painter | `painter_export.py`, `umk3` or `godot` |
| 7. Pack | Here | `painter_to_game.py` into a **new** folder |
| 8. Look | Blender | Pictures on the posed model, beside the original |
| 9. Check | Here | `texture_check.py`, then the game |

The skeleton never goes through Painter: send it a mesh in its rest pose, and bring back only pictures.
Never re-import Painter's mesh over the rigged one.

## 2. DirectX or OpenGL

The one mistake that looks almost right: bumps become dents.

| Where | Green goes |
|---|---|
| Godot's materials (`StandardMaterial3D`, `ORMMaterial3D`) | **OpenGL**, up (Y+) |
| This game's sheets (`.lit`, read by `mkx_light`) | **DirectX**, down. The Mortal Kombat X maps come so |
| Painter | Whichever the project says. The export presets here name it, so it does not matter |

To turn one into the other, invert the green (`255 - g`). In Godot it is the import option *Normal Map
Invert Y*. To find out: `python tools/hdmodels/texture_check.py --normal x.png`. It measures and says when
it is not sure; then light it from above and see whether the brow or the hollow is bright.

## 3. The channels

| Channel | Colour space | Rule |
|---|---|---|
| Base colour | sRGB | No shadows or lights painted in. Metals carry their reflection's colour here |
| Metallic | Linear | 0 or 1; in between only for dirt or wear |
| Roughness | Linear | Where the character is: a flat one looks like plastic |
| Normal | Linear | 8 bits is enough for the final one; bake in 16 |
| Occlusion | Linear | Kept apart, never multiplied into the colour |
| Emissive | sRGB | Only what shines in the source game. Do not add eyes or pupils |
| Height | Linear | For baking and masks; put it in the normal, not in Godot's height map (it is costly) |

**The game's two pictures** (`hdlight.js`, `mkx_light`):

- `_L`: colour, before any light.
- `_S`: red and green, the normal (DirectX); alpha, the occlusion; blue, one of two things. In Mortal Kombat X
  it chooses between the material's two sets of numbers. When the first number of the `.lit` line is `2`,
  it is each point's roughness: `rough / 2` for skin and cloth, `1 - rough / 2` for metal.

**Godot's**: ORM, with occlusion in red, roughness in green and metal in blue, in an `ORMMaterial3D`.

Do not turn a material into PBR when it has none of this to say. The original models stay as they are.

## 4. Baking

| Setting | Start with | If it goes wrong |
|---|---|---|
| Size | The final one, or twice it | |
| Match | By mesh name | A finger's shadow on the leg: names missing |
| Front and rear distance | Small, about 1% of the height | Holes: raise it. Another part's detail: lower it |
| Cage | None; a hand-made one for tight places | Armpits, fingers, the chin |
| Anti-aliasing | 4x at the end, none to try | Jagged edges |
| Skew | Straighten where detail leans | Rivets that look slanted on a wide smooth face |

- Hard edges need a cut in the UVs there; a cut does not need a hard edge.
- Mirrored halves: move one a whole tile away before baking.
- The normal must be baked and drawn with the same tangents. Triangulate **before** baking.
- Names of the settings by Python (`OutputSize`, `HipolyMesh`...) are in
  `resources/python-doc/substance_painter/baking.html`; list them from the project, not from memory.

## 5. Painting

- **Smart material**: a base with its wear ready. Good to start, seen everywhere: change its scale and wear.
- **Generator**: a mask from the bakes (edges from curvature, dirt from occlusion). Without good bakes, noise.
- **Anchor point**: lets a layer above answer to one below, such as rust around a scratch painted later.
- **ID map**: a colour a material, to fill by selection.
- Order: base, large variation, wear on edges, dirt in hollows, hand work. Hand work last, and it is what makes it a person.

Outfits that change colour keep a **zone map** (`*_ZONES.png`, `hdtints.js`): paint those zones in
neutral, and make palettes from them, as Mortal Kombat X does.

## 6. Sizes and memory

Uncompressed with mipmaps, as this game's renderer keeps them; a quarter in a compressed format.

| Size | Uncompressed | Compressed | For |
|---|---|---|---|
| 512 | 1.3 MB | 0.3 MB | Eyes, small props, tiled detail |
| 1024 | 5.3 MB | 1.3 MB | Faces, hands, weapons, original-like fighters |
| 2048 | 21.3 MB | 5.3 MB | An HD fighter's body, a stage's near floor |
| 4096 | 85.3 MB | 21.3 MB | Almost never: a sky or a photo-mode close-up |

A fighter is about 700 points tall at 1080p, so 2048 for his body is already more than one point a pixel.
Before lowering one, compare the two in the game, at the fight's distance and in the close intro.

In Godot 4.8:

- *VRAM Compressed* for anything in 3D; *Lossless* only for the menus.
- *Normal Map* on for normals (two channels, cleaner). A shader must then rebuild blue itself.
- Mipmaps on in 3D. Read a texture without sRGB unless it is a colour.
- Pack what shares a size: ORM saves two reads. Atlases help still props, not fighters whose UVs tile.

## 7. Fighters

- Skin: roughness from 0.35 (forehead, nose) to 0.6; veins and pores in the normal, fine.
- Leather 0.4 to 0.7, worn paler at the edges. Cloth 0.8 and up, with its weave as tiled detail.
- Metal: 1 in metallic, scratches in roughness before colour.
- Eyes: as the source has them. White eyes have no pupils.
- Blood, sweat and dirt on their own layers, so they can be left out.
- Look at him under the stage's red light and in the menu's, not only in Painter's room.

The look of each game, from seeing them; none of it is a rule taken from their files:

| Game | Reads as |
|---|---|
| Deception | Strong painted colour, light in the picture, large shapes |
| MK 2011 | Saturated, glossy, muscles very marked |
| X | Dark, desaturated, leather and grime. **This project's HD look** |
| 11 | Finer cloth and skin, cleaner metals |
| 1 | Brighter, ornate, clean cloth, gold |
| Gold | Large flat colour, few details: closest to the original iOS models |

Choose one for a fighter and keep it. Mixing X's grime with 1's gold on one body looks like two models.

## 8. Stages

- Load the skill `umk3-stage-lighting` first. Never remove a model or an effect.
- Tiled materials with a second UV set for shade, rather than one huge picture.
- The same density of points for everything at one distance: 512 a metre near, 256 behind, less in the far.
- Darker and duller behind the fighters. Nothing back there as contrasted as they are.
- Break a visible repeat with a second, larger pattern in the shader, not with a bigger picture.
- Emissive only on what gives light there.

## 9. Doing it by machine

In Painter's Python console, with the project open:

```python
import sys; sys.path.insert(0, r"<repo>/tools/hdmodels")
import painter_export as p
p.export(r"D:/new/folder", "umk3", dry=True)    # what it would write
p.export(r"D:/new/folder", "umk3", size=11)     # 2048
```

Then:

```powershell
python tools/hdmodels/painter_to_game.py "D:/new/folder" "D:/another/new/folder" --for umk3
```

`--for godot` writes the ORM set and a `.tres`. `painter_to_game.py` was tested on made-up pictures, and its
material opens in Godot 4.8. **`painter_export.py` has not been run in Painter yet**: it was written from
the documentation and needs one real project to try it.

In Blender the ORM picture goes through *Separate Color*: green to Roughness, blue to Metallic, with the
picture as *Non-Color*; the normal through a *Normal Map* node, which expects OpenGL.

Without Painter: Blender bakes and paints, Material Maker and ArmorPaint are open source, and
`painter_to_game.py` takes any program's pictures by their names.

## 10. Usual problems

| It looks | Because | Do |
|---|---|---|
| Bumps are dents | Green the wrong way | Section 2 |
| Seams on the body | Padding too small, or tangents that differ | `infinite` padding; triangulate before baking |
| All plastic | Flat roughness | Vary it before touching the colour |
| Grey, dull metal | Metallic around 0.5 | 0 or 1 |
| Black patches | Metal with nothing to reflect | The stage's surroundings, not the texture |
| Washed or too dark | A linear picture read as sRGB, or the other way | Only colour and emissive are sRGB |
| Glitter from afar | No mipmaps, or roughness too low on a fine normal | Mipmaps; raise the roughness |
| White patches | Occlusion or alpha missing where the game expects one | `texture_check.py`, the sheet's shade |

## 11. What the installed skill gets wrong

- "Substance uses OpenGL": the project decides. Name the map in the preset instead.
- `ambientOcclusion` as occlusion is only what was *painted*. `AO_Mixed` adds the baked one.
- Some of its Python has `//` comments and does not run.
- JPEG for colour is for web pages. Use PNG here.
- It has no preset for Godot; `painter_export.py` has.

*Not verified:* which normal format a new Painter project starts with, and its largest export size.
