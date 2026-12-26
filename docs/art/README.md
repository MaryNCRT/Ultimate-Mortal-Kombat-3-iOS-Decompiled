# Rigging, animation and textures: where everything is

Written 2026-12-26, for whoever works on the HD fighters or on a new model or stage.
Nothing in the game was changed to write it.

| Document | For |
|---|---|
| [RIGGING-ANIMATION.md](RIGGING-ANIMATION.md) | Skeletons, weights, retargeting, a fighter's moves, Blender to the game or to Godot |
| [TEXTURING.md](TEXTURING.md) | Blender, Substance Painter, Blender, game: baking, materials, export, fighters and stages, usual problems |
| [DIAGNOSIS-2026-12-26.md](DIAGNOSIS-2026-12-26.md) | What the checkers found in the 27 HD fighters, and the plan |

## Skills installed in this project (`.claude/skills`)

Call one by its name (`/keyframe-coach`) or ask for the task; the agent loads it.

| Skill | From (commit) | Use it for | What to know here |
|---|---|---|---|
| `keyframe-coach` | [Guilherme-M-Mateus/keyframe-coach](https://github.com/Guilherme-M-Mateus/keyframe-coach) `9d21312`, MIT | Making or reviewing a hand-made animation in Blender: poses, arcs, contacts | `scripts/audit.py` only reads. Its tool names (`mcp__blender__*`) are those of our Blender servers |
| `blender-animation-rigging` | [ra100/blender-claude-plugin](https://github.com/ra100/blender-claude-plugin) `78e9151`, MIT | Blender 5 Python for armatures, constraints, IK, F-curves, NLA | Documents only, no scripts |
| `substance-3d-texturing` | [freshtechbro/claudedesignskills](https://github.com/freshtechbro/claudedesignskills) `1da73fe`, MIT | Painter's channels, export presets, its Python | Made for the web (three.js, JPEG): for this project TEXTURING.md wins. See its errors there |
| `add-character`, `umk3-cross-game-asset-pipeline` | this project | Bringing a fighter in from another game | Were here before, not touched |

They were copied from a clone after reading every file, instead of with `npx skills add`:
the files are the same and no package's code was run.

**Read and not installed**, with why:

- `rehan-remade/animated-asset-skill` `ca70351`: needs a paid service (fal).
- `luccacerfz/character-factory-skills` `948b2c0`: the tools its steps call are not in the repository.
- `colinurbs/claude-modeling-skills` `cbdac4f`: tied to its own engine.

What was worth keeping from them is in RIGGING-ANIMATION.md: feet locked while they bear
weight, loops closed by a crossfade, evidence sheets, twist shared along the forearm.

## Tools (`tools/hdmodels`)

| Tool | Does | Writes |
|---|---|---|
| `rig_check.py <mods>` | Skeleton, weights, jumps, loops, stretching, tears, sliding, points under the floor | Nothing (`--json` a report) |
| `texture_check.py <mods>` | Sizes, memory on the card, repeats, flat ones, normals' direction. `--normal x.png` for one | Nothing (`--json` a report) |
| `painter_export.py` | Inside Painter: exports with this project's presets (`umk3`, `godot`) | Only to a folder with none of its files |
| `painter_to_game.py <in> <new out>` | Those exports into the game's two pictures, or into Godot's with an `ORMMaterial3D` | Only to a new folder |

All 27 fighters take about 20 seconds in each checker.
