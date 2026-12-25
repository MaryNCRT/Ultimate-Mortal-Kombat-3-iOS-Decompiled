# Added skins from outside models (Noob Saibot's three outfits)

Port tooling and port code, not in the binary. How a model that was not made
for this game becomes a `type=skin` mod: an outfit that adds beside the
fighter's own and is picked with the SKIN box.

## What a skin mod holds

```
mods/Noob Saibot MK4/
  mod.ini                       type=skin, skin=MK4, character=NOOBSAIBOT,
                                model=NOOBSAIBOT_MK4.skin
  NOOBSAIBOT_MK4.skin           the mesh on the fighter's bones
  NOOBSAIBOT_MK4.skin.mats      which triangles take which picture
  NOOBSAIBOT_MK4_M1.png         colour 1
  NOOBSAIBOT_MK4_M1_C2.png      colour 2
  NOOBSAIBOT_MK4_M1_ICE.png     frozen
```

`mods.c` serves every file of the skin under the name `@S<n>@<NAME>`. The
fighter's bones, frames and lighting stay the game's (Players.c,
`LoadGameCharacter`).

### The .skin

The layout is in `docs/formats/SKIN-FORMAT.md`; the launcher's `fbxin.js`
`writeSkin` and `tools/mods/obj_rigid_skin.py` `write_skin` write it. Each
vertex has four bones, four weights (/65536), four weighted positions and four
weighted normals, each in its own bone's space (world = local R + T, row
vectors). A vertex placed at p in the pose (R_b, T_b) is stored as
w (p - T_b) R_bᵀ.

### The .mats: parts with their own pictures

```
# block first count alpha texture [texture2]
smooth
0 0 4344 0 NOOBSAIBOT_MK4_M1.png NOOBSAIBOT_MK4_M1_C2.png
```

- One line is one part: a run of triangles of a block and its picture.
  COLOR 2 draws `texture2` (or `<texture>2.png`). Frozen draws
  `<texture>_ICE.png`. The fighter's colours 3 to 6 are not offered for a
  skin made only of parts.
- `smooth` (port change, `skin_mats.c` `port_skin_mats_smooth`) lets SMOOTH
  MODELS round the skin. A skin with parts is drawn unsmoothed otherwise,
  because the subdivided mesh had no part runs. `smooth_models.c` now draws
  the subdivided mesh part by part. `umk_subsurf_out_range` turns a part's
  triangle run into the subdivided run: kept faces stay in order and each
  makes the same number of triangles. Only skins that ask for it change;
  every other mod draws as before.
- `mods.c` `skin_parts` reads the .mats when the mods load. A skin whose parts
  have a COLOR 2 picture offers two colours, even without a
  `<CHAR>_DIFFUSE2` sheet. Part pictures are no longer taken for outfit
  colours (`skin_guess_colors` read `..._M2.png` as colour 2).

### The SKIN box for Noob Saibot

Noob (fighter 0x17) borrows Kano's `PlayerDefs` row in the front end, so
`skins_of` looked up Kano's skins for him. It now asks for `NOOBSAIBOT`
(FrontEnd.c), and his skins are offered.

## Fitting a model to the fighter

The fighter's rig is dumped with the launcher's own readers:

```
node tools/mods/fighter_dump.mjs <Test>/res NOOBSAIBOT 216 rig.json
```

The dump has the bones, the bind pose, a frame's pose (216 is SCSTANCE1), the
launcher's T-pose (`rig.js` `tPose`), the mesh in each of them and every
vertex's weights.

### MK Gold rips: `tools/mods/gold_skin.py` (the three skins in use)

```
python tools/mods/gold_skin.py rig.json "<Noob Saibot>/mk gold" MK4 <mod dir>
```

| Skin | Rip | Picture |
|---|---|---|
| MK4 | `noob 1/NoobSaibot_Default` | NNS_GEO.png |
| LIGHT BLACK | `Noob 2/NoobSaibot_Alternate1` | NNS_A_GE.png |
| WHITE HOOD | `Noob 3/NoobSaibot_Alternate2` | NNS_E_GE.png |

Each rip has one OBJ object per bone and a COLLADA `.dae` with a 17-bone
skeleton and rigid weights: each object weighs 1 on its own bone.

- `NoobSaibot_*.obj` is MK Gold's rest pose, every limb pointing up its bone,
  with the knees above the hips. `*_TPose_Manual.obj` is the same mesh in a
  T-pose, and the fitter uses it against the launcher's T-pose of the fighter.
- The file is Z-up. `to_game` turns it to the game's Y-up with no mirroring:
  (x, y, z) -> (x, z, -y). The rip then faces +Z with its `_L` on +X, like
  the game's fighter. A first try judged the front from the feet of the rest
  pose, where the legs point up, and turned the model round. Mary saw it
  backwards, with the knees bending the wrong way.
- **Since 2026-12-18 the skins are built with `--keep-tpose`.** The ninjas'
  T-pose in the launcher is now Mary's own (posed in Blender on Scorpion,
  `launcher/app/ui/src/lib/mods/ninja_tpose.js`), already close to the
  rips' `*_TPose_Manual`. The skins are fitted on that pose as it stands, and
  the step below (the fighter's bones turned onto MK Gold's) is skipped:

  ```
  TPOSE_RIGID=1 node tools/mods/fighter_dump.mjs <res> NOOBSAIBOT 216 rig.json
  python tools/mods/gold_skin.py rig.json "<Noob Saibot>/mk gold" MK4 <out> --keep-tpose
  ```

  `TPOSE_RIGID=1` dumps her pose **without her joint shifts**. Her pose moves
  the feet about 22 units and the head 8 units off their joints. A skin built
  on those shifts came apart in the game, where every bone sits on its
  offset: the foot stood off the shin in the stance. The launcher shows Noob's
  outfits on that same rigid pose (`RIGID_POSE_IDS`), so the viewer shows
  each skin as it was fitted. Noob's default model is Scorpion's `.skin`,
  byte for byte, and takes Scorpion's T-pose whole, shifts included.
  With the fighter's limbs left as they are, each MK Gold limb piece
  (thigh, shin, forearm) is turned onto the fighter's own bone, knee to
  ankle, elbow to wrist. Without that turn, the shin ended 11 to 20 degrees
  off the ankle the foot sits on, and the boots of all three skins came
  apart in the viewer (Mary).
  The neck and head still turn onto MK Gold's head, as before
  `--keep-tpose`. Built on the launcher's head instead, MK's head sat about
  30 degrees bowed and parted from its neck in the moves (Mary: holes at the
  neck, WHITE HOOD's face hidden). Those turns are written beside the model
  as `<model>.skin.tpose` ("bone r00 .. r22" a line, as rig.js `turn` takes
  them). The launcher applies them to the T-pose (`applyTpose`), so the
  viewer shows the head upright. The game reads no such file.
  The skins from before this change are kept in the Test folder,
  `backup-noob-skins-2026-12-18`.
- **The legs (2026-12-25)**: after gold_skin.py, run
  `tools/mods/noob_legs.py` on the `.skin` (its header has the commands). It
  gives the thighs, shins and feet new weights, with figures for each skin.
- **Before 2026-12-18: the fighter's T-pose was rebuilt on MK Gold's.** The launcher's T-pose
  (`rig.js` `tPose`) left the ninjas with the head and hands badly set and the
  toes up. Mary named MK Gold's Noob (the MK4 skin) as the reference. Each
  bone is turned about its joint:
  - the clavicles, arms and legs to run the way MK Gold's segments do;
  - the neck until the fighter's head sits over the shoulders where MK
    Gold's does (the game's head joint is 11 units behind its neck);
  - then the head, the hands and the feet until the fighter's own piece
    covers MK Gold's.

  The skin is built against that pose.
- `rig.js` `tPose` itself now keeps the head and feet as they are in the rest
  pose, points the feet ahead and lines the hands up with the forearms. That
  pose is closer, but MK Gold's fit above is what the skins use.
- Each limb piece's joint is put on the fighter's, and the piece is stretched
  to the bone's length. MK Gold's knee is lower, so the thigh is stretched by
  1.17 and the shin by 0.83.
- The T-pose is always fixed with the MK4 rip's pieces. The three rips share
  one skeleton, and WHITE HOOD's hood is not the shape of a head: seated on
  the game's head, it came out turned 90°.
- **Welded as one model.** MK Gold's pieces overlap at the joints and share
  no vertices. Rigid, as the `.dae` weights them, they parted when a joint
  bent. Every limb vertex instead takes the original Noob's weights where it
  lies, limited to its bone and the bones it meets at its joints. The torso
  (not the head's bone) and the pelvis take the original's weights over their
  bones.
- The head, the hands and the feet are rigid: a face or a fist must not
  bend. The head takes no other bone at all; instead the torso's collar above
  the neck joint follows the head, so the head stays in it. The wrist behind
  the hand blends half into the forearm.
- The upper arm keeps its shoulder where MK Gold has it. The fighter's
  shoulder joint is about 5 units further out, and carried there the arm
  rose over the shoulder pad. The arm is turned and stretched to reach the
  fighter's elbow.
- The top of the upper arm and of the thigh, where they tuck into the torso
  and the pelvis, takes some of the body's own weights there: 60% (arm) and
  40% (thigh) at the joint, fading over the first quarter of the bone.
- The elbow is a hinge: the upper arm and the forearm are each on their own
  bone, and blend half into the other only within a few units of the elbow
  joint. The forearm blends into the hand the same way at the wrist. With
  the original's weights there, the elbow folded in when the arm bent far.
  The elbow parts up to about 4 units, the wrist up to about 2, in the most
  extreme frames.
- The upper arm takes no other weights.
- The knee is a hinge as well: the thigh keeps the hip's weights but never
  the shin's, the shin is on its own bone, and each blends half into the
  other only near the knee (the shin thinned under the knee in the
  uppercut). Above the ankle a boot is the shin's, all of it (LIGHT BLACK's
  boot sheared).
- The hands and the feet: the fighter's bones are not turned. Whatever turn
  the T-pose gives a bone, the fighter's frames carry it into every pose,
  and the feet stood tilted 22 to 45° off the floor. MK Gold's hand and foot
  turn instead, onto the fighter's own, and the foot is moved so its sole is
  where the fighter's is: the lowest point now matches the original's within
  a unit in the stance, the crouch and the knee combo.
- Every vertex has one rest place, its own piece's, whatever bones it
  blends between. Placed by each bone's own placement, a blended vertex was
  pulled between two places, and the ankles thinned. Above the ankle a boot
  keeps the shin's line: only what is under the ankle turns onto the
  fighter's foot.
- The hands stay rigid. MK Gold's fingers with the fighter's finger weights
  broke into spikes: the two hands do not overlap closely enough.
- LIGHT BLACK only: its torso takes half the clavicles' weight (the rest to
  their parent), so the bare shoulders do not rise as the stance hunches.
- The sheets are written opaque. No triangle samples their empty (alpha 0)
  areas, but filtered at the seams those let the background through (LIGHT
  BLACK's waist).
- The ankles as thick as the fighter's: MK Gold's are 65 to 80% of the
  width. The foot widens to the fighter's at the ankle line and at the sole,
  and the shin's bottom rounds out with it, fading over 12 units; only the
  ankle's own column deepens, not the toe that lies at the same height. Seen
  in his own idle (Players.c's noob_idle_q), not the file's SCSTANCE.
- The head is turned in the head bone's frame, where the fighter's head is
  even left to right: in his T-pose the head is turned, and world-axis
  measures leaned MK Gold's heads 24 to 33 degrees. Its forward lean comes
  from the base-to-crown line. It turns about its own base and stays where
  MK Gold has it, and the collar above the neck turns with it, more the
  higher, so the head stays in its neck.
- The neck is weighted as the original's: the neck bone and the chest
  only (the clavicles and spine3 mixed in had stretched and narrowed it);
  just its top edge, inside the head, follows the head.
- Per skin (PRESETS): MK4 `head_pitch` 12 (its head looked up, squashed
  seen from below), `neck_widen` 1.25, and `flat` for its front flap.
  SMOOTH MODELS smooths a whole model, but it welds two corners only when
  their weights match too (smooth_models.c `weld_keys`) and holds open
  edges as made: each triangle of a `flat` part gets corners of its own,
  weights a few 1/65536 apart and the face's normal, and stays as made.
- The feet are laid on the fighter's by what lies under the ankle only.
  LIGHT BLACK's feet are MK4's, every vertex 2 cm over, but laid by
  themselves they took a 42 deg tip against MK4's 22: `foot_like` lays them
  as MK4's are. WHITE HOOD keeps its first-fitted head, bowed 24 deg
  (`head_world`, `head_pitch`), as in MK Gold's stance.
- Crouched, Noob floated, the original too: his crouch frames are
  Scorpion's, root height and all, and on his skeleton the bent legs end
  short of the floor. Players.c `port_noob_duck_ground` sets each SCDUCK
  frame's root height so his lowest point is where it is in SCSTANCE1
  (heights measured offline from his own skin and frames, up to 12 units).
- The SKIN box previews Noob's skins on his own definition. The front end
  draws Noob with character 0's (Kano's) geometry, as the binary does, and
  his skins on Kano's bones drew nothing.

## Noob Saibot's colours 3 to 6

`tools/mods/noob_colors.py NOOBSAIBOT_DIFFUSE.png SCORPION_DIFFUSE3.png <dir>`
writes `NOOBSAIBOT_DIFFUSE3..6.png`: Noob's own sheet for the suit, and bare
skin (arms, hands, the face round the eyes) taken from Scorpion's sheet,
which has the same layout, tinted to each colour's tone. The eyes (the two
largest holes the skin closes round in the face) are Scorpion's as they are. Colours by eye from
Mary's pictures: black with dark brown skin, black with brown skin, slate
blue with tan skin, black with light tan skin. The game takes the files as
they are (palettes.c). They go in the test folder's `res/Textures`, never in
the repo. The added skins keep two colours for now (Mary).
  With the body's bones it meets in the original (spine3, the clavicle),
  half of the arm went with the chest and was dragged across it. The
  shoulder therefore parts up to about 6 units in the most extreme frames
  (SCSUMMON8, SCFLIPKICK1): a gap rather than a deformed arm.
- The head is held as the fighter's own head is. MK Gold's head is tilted
  back 8 to 11° from it, measured from the crown to the face, and is turned
  that much where it sits. Each foot blends into the toe bone ahead of
  its joint and into the shin above the ankle.
- The torso does not take the arms' or the head's weights: with them the
  shoulder pads rose. The pelvis does not take the thighs': with them the
  crotch stretched in the stance. The clavicle is not moved to meet the arm.
- Gaps found over all the frames, at the 90th percentile of the vertices at
  each joint, in units (Noob is about 190 tall), for MK4, LIGHT BLACK and
  WHITE HOOD:

  | Joint | Rigid (MK4) | Now, three skins |
  |---|---:|---:|
  | Hip | 11 | 2.6 |
  | Knee | 5.7 | 1.0 to 2.1 |
  | Ankle | 4.7 | 0.5 or less |
  | Wrist | 2 | 0.5 |
  | Elbow | 7 | 2.6 to 3.4 |
  | Shoulder | 7.6 | 2.0 to 3.4 |
  | Neck | 1.2 | 2.9 to 5.4 |

  Measured with `gaps2`: the child piece's vertices within 10 units of the
  joint and 6 of the parent piece in the stance, the 90th percentile of how
  far they get from the parent piece in any frame, less the stance's.
- **Every joint sealed** (2026-12-17; Mary saw MK4's head part from its
  neck: "une las partes del modelo y que nunca se vean separadas en ninguna
  animacion"). The joint-by-joint weights above narrowed the gaps but each
  piece still kept weights of its own where it touches the next, so a bend
  could open the seam. The last pass of `fit` gives the vertices of both
  pieces where they touch **the same weights**:
  - Two vertices with equal weights are moved by the same blend of the same
    bones. Their distance in any pose is never more than in the T-pose
    (a blended rotation of a short offset). So a sealed seam cannot open, in
    any frame of the file and in any pose the game writes at run time
    (Players.c's fitted poses for Noob) -- a guarantee, not a tuning.
  - The weights come from one field, the same function on both sides of the
    seam. At a point, each piece that meets the vertex's own piece (SEAL, a
    list of meeting pairs) counts by how near its **surface** is (its
    triangles, not only its vertices: a rim over a wide triangle is
    touching it), the vertex's own piece fully. Each piece's weights there
    are the inverse-distance mix of its four nearest vertices.
  - A rigid piece (the head, the hands, the feet, and a `flat` part) keeps
    its own weights, and the piece it meets takes them over the contact: the
    neck's top moves with the head, the head never bends. A `flat` part's
    corners are copied before this pass, so it is treated as rigid too.
  - Full field within `seal_in` (4) units of the other piece's surface,
    fading back to the vertex's own weights over `seal_fade` (6) more.
    Measured: 3 sealed the neck less (MK4 1.8), 5 opened the hips more
    (the bigger blend reached the crotch). `GOLD_SEAL_IN`,
    `GOLD_SEAL_FADE` try other values; `GOLD_NOSEAL=1` turns it off.
  - Sealing pair by pair (first try) lost the first seal when a vertex met
    two pieces: a thigh sealed to the pelvis, then to the loincloth, parted
    from the pelvis again. The one field fixed it.
  - Top 4 bones per vertex: the field can name more; the four strongest are
    kept and renormalised, which leaves the last fraction of a unit.
- Gaps with the joints sealed, **worst frame** of all 347 (rim: vertices
  within 3 units of the other piece's surface in the T-pose;
  `tools/mods/preview/joint_gaps.py`), MK4 / LIGHT BLACK / WHITE HOOD:

  | Joint | Before (MK4) | Sealed: MK4 | LIGHT BLACK | WHITE HOOD |
  |---|---:|---:|---:|---:|
  | Neck | 11.9 | 1.4 | 0.0 | 0.3 |
  | Shoulder | 35.1 | 1.5 | 1.6 | 1.6 |
  | Elbow | 4.3 | 0.2 | 0.3 | 0.4 |
  | Wrist | 3.0 | 0.2 | 0.5 | 0.2 |
  | Waist | 18.0 | 2.4 | 2.7 | 1.1 |
  | Hip | 12.5 | 4.0 | 3.3 | 4.6 |
  | Knee | 5.5 | 0.8 | 0.8 | 3.1 |
  | Ankle | 7.8 | 2.2 | 1.1 | 1.5 |

  Before, the neck was 11.9 to 16 in all three. The hip's figure is the
  crotch's middle: pelvis vertices weighted to both thighs, which cannot
  stay on both in a split (the game's own model neither); the rest of the
  hip is under 1.5. WHITE HOOD's knee is its shin's rim over the thigh's
  wide triangles in the deepest bends. Seen offline (closeup.py, neck and
  shoulder in frames 117, 258, 124, 216) and in a muted fight with LIGHT
  BLACK and WHITE HOOD: whole, nothing stretched.
- Edge stretch over all the frames, after welding: at most 19 to 27 units,
  on the torso during the uppercut and the sweeps.
- The rip has three vertices per triangle. They are welded by position within
  each object, which gives 2,100 to 2,300 vertices and 4,000 to 4,500
  triangles.


### Low-poly OBJs of rigid pieces: `tools/mods/obj_rigid_skin.py`

This is the first approach, for the PS1-style models in `Noob Saibot/*.obj`
(13, 10 and 9 pictures, about 400 vertices). Mary replaced them with the MK
Gold rips, but the tool stays for models like them.

- These models stand in a fighting stance, so the fitter matches them to
  SCSTANCE1.
- Pieces are found as connected meshes and given roles by height.
- Joints are estimated where pieces meet.
- Every picture becomes its own part.

## Colour 2

`obj_rigid_skin.colour2`: Noob's own `NOOBSAIBOT_DIFFUSE2` is his DIFFUSE with
every grey 1.964 times as bright (fitted on the neutral pixels) and the red
eyes unchanged. Each skin's picture gets the same treatment:

- Greys, with a saturation below about 0.35, are brightened by
  min(1.964 x, 255 (1 - (1 - x/255)^1.964)), so the whites are not burnt out.
- Coloured pixels keep their colour.

## Seen and not seen

- Offline renders of the skins posed on the game's frames: idle, walk,
  kicks, sweep.
- In the game: see docs/PROGRESS.md for what has been captured.
