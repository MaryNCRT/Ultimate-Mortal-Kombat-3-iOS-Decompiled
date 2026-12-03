# SIMUL

A fight mode of the port, not in the binary. Its menu entry is PLAY > SIMUL,
under TAG TEAM (Mary, 2026-12-03). Two fighters a side are on the screen at
once, each with his own health. It is phase 1 of the plan, in which the
humans play the point fighters and the CPU plays the partners.

## How it works

SIMUL is a TAG TEAM variant: `PortTag` and `PortSimul` are both set. It
reuses TAG TEAM's select screen (two per side), its preload, its model swap
and its renderer support for extra fighters ([TAG-TEAM.md](TAG-TEAM.md)). The
state lives in `logic/port_simul.c`, a logic state file, so the rollback and
save states keep it.

- **The partners** are fighters in two more object slots (`t_simul_partner`
  in other.c). Each is a `NewThread` clone of his side's point fighter, made
  into the partner and handed to the engine's own drone AI (`t_drone_begin`).
- **Targets.** In the engine, each fighter reaches his opponent through his
  Pp's `him` and the Plyr beside it (201 + 112 uses), not through a fixed
  slot. Once a frame, `simul_tick` aims each fighter at the nearest enemy
  still standing.
- **Health per fighter.** The engine keeps a side's bars at G+0x368 / 0x36c
  and their copies at 0x370 / 0x374. Around each thread that runs,
  `simul_enter` / `simul_leave` (mk3_update's loop) load the running
  partner's health and his target's into those words, and store them back
  afterwards. The engine's own damage, reactions and death code then work
  unchanged.
- **The round.** The referee (`t_one_on_one`, the TList's front thread) sees
  each team's best health, so a round ends only when both of a team are down.
  A partner knocked out leaves with TAG TEAM's exit flip.
- **Physics.** The engine gives gravity (`gravity_n_bounds`) and an x
  velocity (G's fighter blocks; `set_x_vel_player` drops a third object's)
  only to its two fighters. The partners get both from `simul_gravity` /
  `simul_set_x_vel`.
- **The bodies** (phase 2). `repell_func` (mkrepell.c) pushes apart only
  fighters 0 and 1: closer than 0x3c and overlapping in height, each is
  driven away at 3.0 a frame. `simul_repell`, called right after it in
  DisplayUpdate, runs the same rule (the same bounding-box test) for every
  pair with a partner in it, and is off while G+0x456 holds the repel off
  (fatalities, slams, thrown props), as `repell_func` is.
- **The camera** (phase 2) still follows the point fighters, whom
  `repell_func`'s leash keeps within 304 units. Each partner standing is
  kept inside the camera's box (G+0x468 / 0x470, less 0x20), so the four
  stay on the screen. Pit falls (GrObj 0x30 bit 10) are left alone.
- **The HUD.** Each partner has a full bar of his own under the plate
  (phase 2; `tag_health` asks `simul_health`), with his portrait and name
  and no team meter. A partner's hit sends the side's HUD bar his value, so
  `simul_leave` sends the point fighter's back.

## Test aid

Use `UMK3_TAG="p1b,p2b" UMK3_SIMUL=1` with `--fight p1 p2`, and
`UMK3_LOG_TAG=1` for the log.

## Checked (scripted, 2026-12-03)

A match of Sub-Zero + Scorpion against Kano + Sonya, with the CPU as player
two:

- the four fight at once, and the partners fight each other and the points;
- a partner is knocked out and leaves;
- the round ends only when the second fighter of the team falls;
- the partners come in again for round 2;
- the match ends and the game returns to the menu;
- no tick abandoned.

Phase 2 (the same match, 2026-12-03): the four are held apart and stay in
the camera's view, the partners' full bars drain and their portraits dim
when they fall, two rounds play with the partners going down, leaving and
coming in again, and no tick is abandoned. Not played by Mary yet.

## Not done

- **Finishers.** FINISH HIM with two still standing, and throws and grabs
  aimed at a partner, are untested per fighter.
- **The camera** does not zoom out for a partner; he is held at its edge.
- **More players.** A third and fourth human, then online.
