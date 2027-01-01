# Rigging and animating a fighter

## 1. How a fighter moves here

This decides everything else. **The game does not use Godot's animation system for the
fighters**: there is no Skeleton3D, AnimationPlayer or AnimationTree in `godot/`.

1. The original game poses its own skeleton (32 bones on most fighters), at 60 ticks a second.
   Its frames decide who hits whom, so online play depends on them.
2. `src/runtime/hd_rig.c` poses the HD model's skeleton (45 to 256 bones) from that one,
   or plays the model's own clip where the `.hdrig` says so, and skins it on the processor.
3. `godot/fighter.gd` draws the finished points.

What follows from it:

- An HD animation may change how a move **looks**, never how long it **lasts** or where it hits.
- The original models are drawn exactly as they are with HD off or F4.
- AnimationTree suits new things that no fight looks at (menu figures, stage props). Moving
  the fighters to it would mean a second copy of the state the original already keeps, for no gain.

The clip kinds, and what the runtime does with each, are at the top of
`launcher/app/ui/src/lib/mods/hdrig.js`.

## 2. Rigging

- **Never change a skeleton without checking who uses it.** Bones go by number in the
  `.hdrig`, `.cloth`, `.glow` and hand-made clips (`hdmade.js`): one added in the middle breaks them all.
- **Rest pose.** Most retargeting faults are two rest poses that do not say the same. Compare them
  first, side by side in Blender. Shang Tsung's thrown-back head was this: his original's rest head
  looks 35 degrees down and the new one's does not.
- **Turns, not places.** A retargeted bone takes the original's turn and keeps its own length. Copying
  places stretches the limbs. Only the hips take a place, scaled by hip height.
- **Weights.** Four bones a point at most (the format's limit), adding up to 1, none empty. Edge loops
  at elbows, knees and shoulders: two or three, or the joint collapses.
- **Twist.** Share a forearm's roll between the elbow, a twist bone and the wrist. All of it on the
  wrist makes the "sweet wrapper". The same goes for the upper arm and the thigh.
- **Volume.** Where a deep bend still thins, use a corrective shape or a helper bone. The `.hdrig`
  carries shapes only for faces (`MRPH`), so for bodies it is a helper bone.
- **IK and FK.** FK for arms that swing free; IK for feet on the ground and hands on something.
  Pole targets in front of the knee and behind the elbow, far enough that they do not flip. Bake to
  plain turns before exporting: neither the `.hdrig` nor glTF carries constraints.
- **Hands** go wrong most when crossing games: line up wrist to knuckles, not the bone's axes.
- **Size.** Height in the *same pose* as the original, not in each one's own stance.

## 3. Animating: what each move needs

Every fighting move is start-up, contact and recovery. The original's frames give the length of the three.

| Move | Watch |
|---|---|
| Stance | Breathing from the hips up, feet still, weight on both; last frame equal to the first |
| Walk, run | One foot on the ground at the ground's pace; in place, the travel written in the clip |
| Guard | Up in two or three frames; the head behind the hands |
| Punch, kick | Hips lead, then shoulder, then hand. The contact pose held a frame or two. No easing *into* the hit |
| Uppercut | Low before, whole body long at contact; **ends when the original ends** |
| Jump, crouch | Weight gathers first; landing sinks and comes back |
| Throw | Both bodies made together, one fighter's hands on the other's bones |
| Hit | Answers on its first frame, in the direction of the blow; head late, then the arms |
| Knocked down | Hips have the original's arc; loose limbs drag; settles without a second bounce |
| Getting up | Something must bear the weight: a hand or a knee before the hips rise |
| Victory, fatality, special | Room for the face and the character's own gesture. Objects appear on their frame |

Of the twelve principles, four decide in a fighting game: clear silhouette, anticipation as short as
the original's start-up allows, overlap (head, hair and cloth late) and timing. Squash and stretch
hardly applies to realistic bodies.

What the later Mortal Kombats show, to look at and not to assume how they are built: they hold the
contact, exaggerate the body's line and not its length, and let cloth and hair finish after the body.

**Blending.** Enter a hit in no more than two frames; leave into the stance in about eight. Blend turns by
the shorter way round (`mix` in `hd_rig.c` does). Never blend a planted foot with a lifted one.

**Hand-made moves** (`hdmade.js`, `keyframe-coach`): block the original's key poses at their frames,
then the in-betweens, then face and fingers. Compare a sheet of both every time.

## 4. Checking a fighter

```powershell
python tools/hdmodels/rig_check.py "<the game>/mods/HD KITANA"
```

| It says | It means | Usually |
|---|---|---|
| `BROKEN` | Weights, turns or parents are wrong | Fix in the converter |
| `open` | A loop's last frame is not its first (over 3 degrees) | Crossfade the last frames into the first |
| `jumps` | One step turns over 25 degrees with calm around it | Fingers or toes in one frame; look before touching |
| `stretch` | A limb changes length over 10% | A clip with places from another body |
| `tears` | Sides of triangles over three times as long | Weights at a hip, armpit or neck |
| `slide` | No foot goes at the ground's pace | A walk whose speed is not even |
| `sunk` | Points under the floor | Hair, skirts, hips too low |

`187@6%` is bone 187, at 6% of his height. A line is a place to look, not a verdict: someone who
floats "slides". Then look, always, in Blender beside the original, in the same frames.

## 5. Out of Blender

**To this game:** through the launcher's converter (`launcher/app/ui/src/lib/mods`), which writes the
`.skin` and `.hdrig`. Not through glTF.

**To Godot** (props, stages, menu figures). From Godot 4.8's own documentation:

1. Apply the object's scale and turn, and leave the armature in its rest pose.
2. Front towards -Y in Blender, which is +Z in Godot, the way its models face.
3. Add a Triangulate modifier and export with Apply Modifiers: Godot can do it, less predictably.
4. Export **glTF 2.0 (`.glb`)**, the format Godot recommends. A `.blend` goes through glTF too.
5. Bake constraints to keys. Name loops with `-loop` or `-cycle`.
6. In the import: `animation/fps` is 30 by default. **Set 60** for anything that goes with the fight.
7. Leave lights out and light it in Godot.

**Sharing animations in Godot** needs the same bone names *and* the same rests: a `BoneMap` with
`SkeletonProfileHumanoid` in the import, then *Rest Fixer > Overwrite Axis* (it can ruin a skeleton
whose rest matters) and *Normalize Position Tracks*, which scales travel by hip height. In Godot 4 a
bone's pose **includes** its rest; in Godot 3 it did not, so old recipes are wrong.

**Which node for what:**

| Need | Use |
|---|---|
| One clip after another | `AnimationPlayer` with a blend time |
| States with rules | `AnimationTree` + `AnimationNodeStateMachine`; `Immediate`, `Sync` or `At End` transitions |
| A gesture over a stance | `OneShot` or `Blend2` with a filter by bones |
| Walk to run | `BlendSpace1D` with a cyclic sync mode, so the steps match (4.8; replaces `sync`) |
| Feet or a look corrected afterwards | A `SkeletonModifier3D`, which runs after the animation |
| Something in a hand | `BoneAttachment3D` |
| Clips for several models | `AnimationLibrary` |

Cost: stop trees nobody sees, share one library instead of copying clips, leave out tracks that
never change (`animation/remove_immutable_tracks`, on by default).
