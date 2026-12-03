# TAG TEAM

A fight mode of the port, not in the binary: two fighters a side, one in the
fight at a time. The PLAY menu's **TAG TEAM**, under 2 PLAYER (Mary, 2026-12-03).

## Where the design comes from

The arcade mod **UMK3 TAG** (morphus56k.com, v0.4 preview), played in MAME
from Mary's own ROM set (`LABORATORIO MAME\roms_tag`). The design was taken by
watching it play. **None of its code is used.** It ships TMS34010 patches of
Midway's arcade program, and this project does not take from the arcade
program (AGENTS.md). The mod's page states no licence and publishes no source.

What is built on is the iOS binary's own **endurance** machinery. It brings
the next fighter into a slot during a round:

| Engine routine (iOS binary) | What TAG TEAM uses it for |
|---|---|
| `t_spawn_wingman` (other.c) | `t_tag_in`: clears the slot, puts the incoming fighter in it, and announces his name. |
| `t_is_endurance_possible` / `t_spawn_endurance_guy` | After a knock-out, the KO'd fighter's partner comes in and the round goes on. |
| event (3, 0xa) in Blood.c | Swaps the model drawn on the tagging side (`PortTagSetModel`). |
| `PreloadGameCharacters` | Loads both partners at the fight's start (`PortTagLoad`). |
| `mk3_clone` (`NewThread`) | Makes the assist and the fighter going out as clones in free object slots. Sub-Zero's decoy and every projectile are made this way. |
| `DoASpecial` | Supplies the assist's special: the engine's own routine, with its own damage. |
| `t_do_flip` | The entry flip (forward) and the exit flip (back). These are a player's own up-forward and up-back jumps. |

## Files

- `src/decomp/gamecode/logic/port_tag.c` and `.h`: the fight state. This is
  a logic state file, so save states and the rollback keep it.
  - which member of each team is in;
  - the health of whoever is on the bench, and the red part of it they can heal;
  - the cooldowns;
  - the KOMBO BREAKER and TEAM FATAL BLOW uses;
  - the CPU's choices;
  - the clones' gravity and x velocity;
  - the clock carried over a knock-out.
- `logic/other.c`: `t_tag_in`, `t_tag_assist`, `t_tag_exit`, plus hooks in
  `t_is_endurance_possible`, `t_spawn_endurance_guy`, `t_clock3` and
  `t_results_of_round`.
- `logic/mk3.c`: `tag_tick` (the input) and `tag_clone_gravity`.
- `logic/joy.c`: `t_local_reaction_exit` ends a clone (by its pid) instead of
  handing it to a driver.
- `logic/moves.c`: `port_special_peek` asks `DoASpecial` for a routine
  without running it.
- `FrontEnd.c`:
  - the PLAY menu entry;
  - the select screen, two picks a side (`tag_pick` / `tag_unpick`), with both
    fighters drawn on their side;
  - the VS screen, which shows both members of each team.
- `GameCode.c`:
  - the HUD in the mod's layout: portraits, the team meter, and the partner's
    name and health line;
  - the input bits;
  - the rollback bits;
  - the renderer fixes for clones (`rlp_scene_anim`, the model before the pose).
- `Players.c`: `PortTagLoad`, `PortTagSetModel`, `PortTagRoundStart`,
  `PortTagAnimFor`.
- `runtime/game_main.c`, `settings_menu.c`, `platform/*`:
  - the CHANGE and ASSIST keys and pad buttons;
  - the TAG TEAM settings;
  - the `UMK3_TAG` and `UMK3_TAG_SELECT` test aids.

## Controls

| Action | Input |
|---|---|
| Tag | HP+HK, or CHANGE: `Y`, `L3`; player two: keypad `3` |
| Assist | LP+LK, or ASSIST: `G`, `R3`; player two: keypad `2`. The stick picks the special: toward or none, away, up, down. |
| Kombo Breaker | Toward + Block while being hit, once a round |
| Team Fatal Blow | Block + LP+LK (or Block + ASSIST) at 30% health or less, once a match |

CHANGE and ASSIST travel as bits 0x2000 and 0x4000 of each player's word to
the fight. In an online fight they travel as bits 11 and 12 of the input it
sends.

## Rules

- A round is won when both fighters of a team are down, best of three.
- A tag is taken only while standing or walking, and at most every 45 frames.
  - The fighter going out backflips away and cannot be hit.
  - The partner flips in from off the stage, with the engine's jump kick at
    the top of the flip.
- After a knock-out the partner comes in the same way, and the clock goes on
  where it stopped.
- The bench heals half of what was lost (`tag_regen=`).
- A time-out goes to the team with more health between its two
  (`tag_time_team=`).
- The CPU tags when it is under 35% health and its partner is 40 points
  healthier. It also calls an assist every few seconds.

## Known and not done

- Not yet played by Mary. Online tag between two machines has not been tried.
- The CPU's tag was not reached in a scripted test, because its bar never
  fell under 35%.
- The exit flip goes high and leaves through the top of the screen.
- The entry kick connects only when the opponent is near.
- TEAM FATAL BLOW is the port's own reading of the mod's description. Its
  effect: a flash, the partner's assist, and a quarter of the opponent's bar
  (never his last point).
- The mod's other content is not part of TAG TEAM and was not taken: Rain's
  Trilogy kit, Babalities for the hidden fighters, and Modern controls.
- **SIMUL** (four fighters on screen at once, each with his own bar) is the
  next mode. The engine is wired to two fighters, but the clones above show
  that a third can be drawn and animated.
