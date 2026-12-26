# Diagnosis of the HD fighters, and the plan

2026-12-26. `rig_check.py` and `texture_check.py` over the 27 HD fighters as installed on Mary's machine,
plus the size and pose measures taken in Blender. **Nothing was changed.** These are measures; what a
line looks like in a fight still has to be seen.

> **Later the same day:** steps 1 to 6 of the plan are done and installed. Two lines below were wrong. **8**: they are not
> fingers but fast blows (Sonya's is her uppercut, a one-hand handstand). **6**: Liu Kang's feet do not really slide. And
> spreading a walk by the ground covered changed nothing (16% to 18%): what worked for Sonya was holding the planted foot.
> Easing the fingers was taken out again. BC7 is done too (PROGRESS).

## What is sound

- All 27 skeletons: parents in order, turns of the right length, no broken numbers.
- Weights add up to 1 on every point of 26 fighters; Sindel has one that hangs from nothing (her last).
- 24 of the 27 walk with a foot at the ground's pace. Ermac is not a fault: he floats.
- Animations weigh 109 MB in all, 0.7 to 8.4 a fighter.
- Sheets read the right way: 58 of 82 measure DirectX, as the game expects; the two looked at by eye do too.

## What is wrong, worst first

| # | Who | What | Measured | Cause |
|---|---|---|---|---|
| 1 | Shang Tsung | Head thrown back | 35 degrees between the two rest heads | Rest poses do not match. **Fixed in the converter, not installed** |
| 2 | Old Sub-Zero, Jax, Sub-Zero | Too big | 1.19, 1.15 and 1.08 times the original in the same pose | One size for all of 1.1. **New sizes written, not installed** |
| 3 | Shang Tsung | No expressions | One jaw movement, in his throw | His model's face has only a jaw |
| 4 | Shao Kahn | Hips stretch as he walks | 1.88 times ahead, 1.5 back; loop open 24.8 degrees | Places taken from another body |
| 5 | Sonya | Feet slide | 32 of 54 frames ahead, 20 back | Her walk is not even in speed; the converter spreads it evenly |
| 6 | Liu Kang | The same, lightly | 19 of 49 and 17 of 50 frames | The same |
| 7 | Ermac, Old Smoke, Kabal | Loops that do not close | 14.1 (his run), 4.3, 3.3 degrees | Last frame taken as it came |
| 8 | Sonya, Kung Lao, Cyrax | Fingers snap in one frame | Up to 143, 130 and 119 degrees | A hand's pose starts all at once on ducking (Cyrax, a move) |
| 9 | Most | Feet snap on the first frame of the spear clip | 57 degrees | The clip starts in its own pose; the blend may hide it |
| 10 | Stryker | Side of the neck and collar stretch | 1% of the sides, over three times | Weights around the collar |

Not certain yet:

- **Sindel** shows points under the floor by 18 to 20% of her height when ducking. The checker does not run the
  cloth, and the game does, so this may never be seen.
- **23 sheets** could not be told apart from numbers alone, and Liu Kang's fifth measures OpenGL. Look at them
  under a light before touching any.

## Textures

- A fighter takes up to **221 MB** on the card (Stryker), and most over 150: everything is kept
  uncompressed. All 27 at once would be 3.7 GB; a fight has two.
- Mortal Kombat X keeps them compressed; the converter opens them into PNG and the game sends them whole.
  Compressed again (BC7) they would take a **quarter**. Worth trying before lowering any size.
- The same picture is there twice or more in 15 fighters: 144 MB in all.
- Colour pictures' smaller levels are averaged as stored, not as light, so bright detail darkens far away. Small.

## Animation system: what can be better

| Idea | Gain | Risk |
|---|---|---|
| Walks spread by the ground covered, not by time | No sliding for any fighter, present or future | Low: only the converter |
| Close loops in the converter over the last few frames | No jolt in runs and walks | Low |
| Fingers eased over three frames | Hands stop snapping | Low |
| Hit reactions where the head and arms answer late | Livelier hits | Medium: must keep the original's length |
| Feet held on the floor in stance and hits | No drift in slow poses | Medium: near what was fixed for the stance |
| BC7 pictures | A quarter of the memory, shorter loads | Medium: the renderer, both graphics systems |
| AnimationTree for the fighters | None here | High. **Not advised** (RIGGING-ANIMATION.md, section 1) |

## Plan

Each step is checked with the two tools and in Blender beside the original; the game is tested once, at the end.

1. **Shang Tsung, Jax and both Sub-Zeros**: the fixed head and hands, the sizes, then their expressions and animations.
2. **Stryker**: his original victory with the pistol, by hand, and his face.
3. **In the converter, for all**: walks by distance, closed loops, eased fingers. Only fighters on the list are made again.
4. **Shao Kahn's** hips and Sindel's loose point.
5. **Reborn mode**: logo, red skulls, box.
6. **One test of everything**, a backup, and the install.
7. Afterwards, on their own: BC7 pictures, and the towers.

What stays as it is: every original model, each move's length, where it hits, the UVs, and the fighters with nothing on the list.
