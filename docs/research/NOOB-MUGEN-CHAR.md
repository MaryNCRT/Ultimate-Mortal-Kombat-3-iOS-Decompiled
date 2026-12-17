# Noob Saibot: the MUGEN character, reviewed in full, and the move lists on the web

What the MUGEN Noob Saibot character (`mugen/chars/noob_saibot`, used with its
author's permission) does, read from its files, and what the public move lists
say. It is a behaviour and visual reference only: none of its files go in this
repository. The game's own behaviour still comes from the iOS binary
(AGENTS.md). The Disabler's port mapping is in
[NOOB-MUGEN-DISABLER.md](NOOB-MUGEN-DISABLER.md).

## The files

| File | What it holds |
|---|---|
| `noob_saibot.DEF` | credits: base Cyrax by the MKP Team, UMK3 arcade sprites ripped by Fly, UMK3 sounds by Le@N, smoke effects by PhoboSS, extra frames by Leandro, compiled by borg117. localcoord 400x254. 12 palettes |
| `1.CMD` | inputs and the state each one starts |
| `1.cns` | basics; `Sp.st` the specials; `Kombos.st` the chains; `Finishers.st`, `brutality.st` the finishers |
| `1.air` | animations (action -> sprite group,index / ticks) |
| `1.sff`, `1.SND` | sprites, sounds (group 20 = his own, 5 = shared hits, 3 = falls) |
| `../../data/MKP/COMMON1.CNS` | the shared states his moves send the opponent to (21238 stagger, 1991 curse) |

Buttons in this character: **a = LP, b = LK, x = HP, y = HK, c = Run, z = Block**
(`down_x` is the uppercut, state 430).

## Inputs: the character against the web

| Move | MUGEN (`1.CMD`) | StrategyWiki MKT | MK Warehouse UMK3/MKT | State |
|---|---|---|---|---|
| Disabler | D,F,LP | D,F,LP | D,F,LP ("Fireball") | 1000 |
| Shadow Throw | F,F,HP | F,F,HP | F,F,HP ("Shadow Toss") | 1610 |
| Teleport Slam | D,U | D,U | D,U | 1630 |
| Chain combos | generic MKP chains (HP starter 2003, kick starter 2101) | LK,LK,LK,LK; HP,HP,LP,HK | those two and HP,HP,D+LP,LK | 2003, 2101, 2009, 2107 |

| Fatality "Teleport Slams" | D,D,U,Run or D x5 | D,D,U,Run | hold Block, D,U,Run (close) | 3000 |
| Fatality "Shadow Spin" (storm cloud) | B,B,F,F,HK or B x4 | B,B,F,F,HK (sweep) | B,B,F,F,HK (sweep) | 3100 |
| Fatality "clone kills" | B,F,B,D,LK or F x4 | — | — | 3200 (the character's own) |
| Animality (anteater) | B,F,B,F,HK or D,D,D,U,HK or F,F,B,B | B,F,B,F,HK | B,F,B,F,HK (close) | 3800, needs Mercy |
| Babality | F,F,F,LP | F,F,F,LP | F,F,F,LP | 3600 |
| Friendship (bowling) | F,F,B,HP or Run x4 | F,F,B,HP (full screen) | F,F,B,HP | 3700 |
| Stage | F,D,F,Block (or D+HP) | F,D,F,Block | F,D,F,Block | 4000 |
| Brutality | HP, then LK,LP,BL,LK,HK,HP,LP,BL,LK,HK (HP mashed also counts) | HP,LK,LP,BL,LK,HK,HP,LP,BL,LK,HK | same | 2003 -> 2200 |
| Mercy | D,D,D, release Run | — | — | 3997 |
In the port (`noob_kombos`, logic/port_noob.c), from Kombos.st: HP,HP,LP,HK (2201, 2006, 2210, 2211), HP,HP,HK,HK,B+HK (2201, 2006, 2007, 2215, 2004), HK,LK,LK,LK (2101, 2106..2108). The engine starts a kombo only on a landed HP or HK, so MUGEN's LK opener becomes HK. Seen in training (4, 5 and 4 hits).

The web lists agree with each other and with the character on every special.
MK Warehouse notes that in the UMK3 arcade Noob was only reachable with
cheats, and that his finishers are from MK Trilogy; the Fandom wiki says the
Disabler "disables the opponent's special moves and blocks" (MKT).

## Reviewed in full (2026-12-17)

The rest of the character, read state by state when Rain's was reviewed
([RAIN-MUGEN-CHAR.md](RAIN-MUGEN-CHAR.md)); the two share the MKP base.

**Body (`1.cns`).** Life 1660, attack and defence 100, juggle points 18.
Walk forward 5 px/tick, back -3 (Rain: 4.125 / -2.5625). Run 8, hop back
-4.5,-3.8, jump -9.5 up and 4 sideways, gravity 0.5. Width 25 back, 21 front,
height 125.

**Distances and test shortcuts (`1.CMD`).** Every finisher needs the
opponent in "Finish Him" (9010) and Noob standing with control. Each also has
a test shortcut that the port should not copy.

| Finisher | `p2bodydist x` | Shortcut |
|---|---|---|
| Fatality 3000, Teleport Slams | 60..320 | D x5 |
| Fatality 3100, Storm Cloud | 100..320 | B x4 |
| Fatality 3200, clone kills | under 50 | F x4 |
| Babality 3600 | 0..300 | hold LP 60 ticks |
| Friendship 3700 | 90..320 | Run x4 |
| Animality 3800 (after Mercy) | 90..240 | F,F,B,B; also D,D,D,U,HK |
| Mercy 3997 | 100 or more, round 3+ | — |
| Stage 4000 | under 10, on a pit stage | D+HP |

Specials as cancels: the Disabler and the Shadow Throw from control or out
of the standing punches (200/201, 220/221), 229, 111 and 157. The Teleport
Slam's D,U is ignored while a fatality or animality input is under way.

**Throw.** LP touching (state 24, `backedgebodydist > 30`), as Rain's.

**Kombos (`Kombos.st`).** Two starters within reach, against a standing
opponent; the next button 3 ticks or more in, on contact:
- HP starter 2003 (anim 2201, 160 damage) -> set 1, 2009: **HP, HP, LP, HK**
  (2006 70, 2210 30, 2211 100, the launcher) or **HP, HP, HK, HK, B+HK**
  (2006 70, 2007 30, 2215 70, 2004 70, the launcher).
- Kick starter 2101 (anim 2101, 180 damage, opened by LK or HK) -> set 2,
  2107: **LK, LK, LK, LK** (2106, 2107, then 2108, 70, the launcher).
- From the HP starter, **LK or HP** goes to the brutality (2200) instead,
  when the shared finish flag `var(19)` is set.

**Brutality (`brutality.st`).** After HP and LK, nine presses in order: LP,
BL, LK, HK, HP, LP, BL, LK, HK (HP mashed also counts), each a 0-damage hit
in one of his kombo poses (2201, 2210, 2214, 2004, 2106, 2108...). Then 3300:
anim 2400 (59 frames, 233 ticks), the blood helper 7223, the shared end 3301.
It matches the web's eleven buttons exactly.

**Fatality 3, clone kills (3200 -> 3250..3257).** Noob in his win pose
(anim 180); a dark clone (3251) jumps in from twice the opponent's distance
behind them (anim 41, -9 up) and lands ready (3252, anim 47 -> 3213). Both
grab the opponent from each side (3212 / 3213, bound 50 and 100 px) and, with
three blackouts (3253, 3254, 3257, sounds 30,37 and 30,40), **pull them
apart**: the victim stretched (3255, anim 5821, blood helpers 7460 at 130,
150, 170) then torn (3256: two halves 5822 / 5831 drawn moving apart 4 px
every 3 ticks, bones 7442, 7450, 7480; f7,1, shakes); dead at 31.

**Friendship, bowling (3700 -> 3707, 3720..3723).** After 60 ticks frozen,
Noob is drawn as the explod 3740 (his Shadow Throw pose, sprites 1001) and a
ball (3720, anim 3741, sprites 20036) is made with **five pins** (3721,
anim 3742) at the opponent. At 60 the ball rolls (+4 px/tick, turning 12° a
tick; sounds 30,41, 30,44); each pin it reaches flies (3722: -7..-13 up,
gravity 0.5, spinning) and lies (3723); a strike plays 30,43 and f5,50. The
opponent is frozen and removed at 90 (3701), as every MKP friendship ends;
Noob back at 210.

**Animality, ape (3800 -> 3850..3853).** Morph with palfx over 30 ticks
(sound f5,51), anim 3850 (sprites 20041, 42 ticks), then the ape (3851,
98-tick anim) walks forward at 5 px/tick with grunts f5,320/321 every 33
ticks and a roar 30,46 at 60; it catches from tick 20. The victim (3852)
shakes (anim 5720 if it exists, else 5010), pushed back 2 px/tick for 64
ticks, then (3853) is knocked away at -5 px/tick and dies at 16. Noob back
at 300. The web lists an anteater for MKT.

**Babality 3600, Mercy 3997, Stage 4000** are the shared MKP states (the
generic shrink, the Mercy marker 3800 the animality checks for, the pit).

## Disabler (D,F,LP) — Sp.st 1000..1608

**Noob, state 1000.** Anim 1200: 1004-0 3t, 1004-1 3t, 1004-2 42t, 1004-1 4t,
1004-0 4t = **56 ticks**, then back to stand with control. Usable standing or
crouching, also cancelling out of 200/201, 220/221 (punches), 229, 111, 157.
Not while his own curse marker is up.

**The cloud, helper 1601**, made at animelem 3 (tick 6, the start of the
42-tick kneel) at **63 forward, 77 up** from Noob:
- anim 1250 (additive) and explod 1251 (subtractive) on top, 3,3,3 ticks then a
  loop of 4,4,4;
- velocity +10 px/tick from tick 2; launch sound 20,34 at tick 0;
- hit: 10 damage, sound 20,33, unblockable-low priority ("Miss"), the
  opponent turns white with a pulse (palfx add 255, sinadd 5500 period 12) for
  210 ticks, and goes to state 1603;
- blocked: state 1607, the end anims 1255/1256 at -30,-2 and gone after 3 ticks;
- gone past 100 px off screen, or if Noob is hit in its first 9 ticks.

**On hit, helper 1602:** the curse explods 1253 (A) + 1254 (S) at the victim,
0,-77, loop of 5-tick frames for **210 ticks**; at 210 the end anims 1255 (A) +
1256 (S), 3 frames x 5 ticks; gone at 211, or earlier if the curse ends.

**The victim, 1603:** gets the marker explod **1991** (anim 888, invisible,
endless), then **state 21238** (COMMON1.CNS): the stagger — anim 21238, sprites
1238-0..4, 8, 5..7, ticks 3,4,3,3,3,3,3,3,3 = **28 ticks**, pushed back 3 px
a tick, then stand with control. (In the air: 21240, anim 5030, falls.)

**What the curse does (COMMON1.CNS 2395..2416).** While the victim carries
1991, **Noob cannot be hit by them** (nothitby SCA) and **Noob's attacks are
unguardable**. That is the Disabler. It ends at round end, when either one is
dead (9010), on state 333, or when var(4)/var(19) are set (meaning not
established). The 210-tick aura is only the visual.

**Second Disabler while the opponent is cursed:** the cloud's second HitDef
fires instead — no damage; the victim goes to 1604 (curse removed, state 12002)
and the cloud turns round (1605: anim 1250 from elem 4, explod 1252) and flies
back at Noob. If it hits him: 10 damage, sound 20,33, white pulse 150 ticks,
**Noob is cursed himself** (1606 aura on him 200 ticks, 1608, stagger).

## Shadow Throw (F,F,HP) — Sp.st 1610..1621

- **Noob, 1610:** anim 1000: 1001-0,1,2 at 3t, 1001-3 60t, 1001-2 7t, 200-0 3t.
  Sound 20,36 at tick 3. The clone is made at animelem 3 (tick 6). **Noob is
  back in control at tick 21**, while the clone runs.
- **Clone, 1611:** anim 1005 (run, 21-0..11 at 3t), 10 px/tick, no shadow,
  drawn dark (palfx add -200). Unblockable while the opponent is cursed. Lives
  180 ticks.
- **Hit:** the clone goes to 1612 and throws (anim 25: 1-0..7, ticks
  4,4,4,4,4,3,3,14 then back down 1-6..1-1 at 4t; sounds f5,141 and f5,155;
  the victim bound at 52,0 then 0,0), then runs back (anim 100) and fades.
- **The victim, 1620 -> 1621:** 8 ticks of the hit pose, then the throw anim 26
  (5070-0,0,10,20,20,30,40), moved +157,-72, then thrown up (4,-9.5, gravity
  0.5), takes half damage while up, lands 5050. Fall damage 90.
- **Blocked:** explod 1006 (10009-26..30 at 4t) at 17,-80, shake 12 ticks,
  sound 20,17, the victim pushed back, the clone vanishes.

## Teleport Slam (D,U) — Sp.st 1630..1643

- **1630:** anim 1700 (182-0..5 at 2t), up at -16 px/tick, accelerating 1 a
  tick, sound 20,35; a shadow helper (1633) leaves trail explods 1703 every 3
  ticks. At 240 px above the floor -> 1631.
- **1631:** appears 80 px above the floor at the opponent's x, 60 px on the far
  side of them (the near side if they are at the wall), turned to face them;
  anim 1701 at tick 3; falls with gravity 0.9375. HitDef: 20 damage, sound
  5,141, blocked 5,140 (Noob goes to 1102, bounced back). Below 30 px -> 1632,
  falls to land (52).
- **Caught, 1640 / 1641:** anim 1702; both rise, then drop (1642: -240 px,
  sound f5,15, falling +4 a tick); **1643** on the floor: **160 damage**, the
  opponent dropped, sound f5,21, screen shake ampl 6 for 16 ticks, Noob back
  in control.

## Finishers (Finishers.st, brutality.st)

| State | What |
|---|---|
| 3000/3050..3057 | Teleport Slams: the slam repeated (anims 1700, 1701, 1702) |
| 3100/3150..3155 | Storm cloud: the Disabler cloud (3120) descends (3116+), the curse anims 1253+ round the opponent, who shakes (5002) and dies |
| 3200/3250..3257 | Clone kills: clone jumps out (41), stretches the opponent (5822/5831) with blackouts |
| 3600 | Babality |
| 3700/3707..3723 | Friendship: bowling (3740..3742) |
| 3800/3850..3853 | Animality: ape (3851/3852) — the web lists an anteater for MKT |
| 2200/2201/3300 | Brutality: hit counter then the finish (2400) |
| 3997 | Mercy |

## How the port uses this (status)

| MUGEN data | Port | State |
|---|---|---|
| 1250/1251 cloud, 20,34 | Particles.c `port_noob_fx_cloud`, `noob_disabler.wav` | done, seen |
| 20,33, 1253/1254, 1255/1256 | `noob_disabler_hit.wav`, `port_noob_fx_curse` | done, seen |
| 1200 throw: 1004-0, 1004-1 3t each, the kneel 42t | SZICEPRO1..3 (Ermac's throw) point at frames 338..340; 3 ticks a frame, the kneel held 39 more (port_noob.c); the 4+4-tick rise back is not played | done, seen |
| cloud at 63,-77 from Noob | drawn 63 px toward the opponent from Noob at launch, the offset kept for the flight | done, seen |
| idle loop | the seam frame (216) blended between 224 and 217: its jump was 12.6 units against under 7.8 | done (measured) |
| palfx white pulse 210 ticks | the game's white tint (_WhiteTexture) two ticks in three, period 12, for 210 ticks (Particles.c `port_noob_fx_white`) | done, seen |
| 21238 stagger, 28 ticks | Noob's own copy of the ninjas' zap strike (0x169c94) with reaction 0x18, `t_r_noob_disabler` (`_t_r_hi_punch` without its blood): pushed back standing, no knockdown (other.c `get_char_stk` -> `port_noob_strike`, `react_xfer_him` -> `port_noob_reaction`) | done, seen |
| 1991: Noob unhittable by the victim, his attacks unblockable; a second cloud curses Noob | other.c `strike_check_regs`, Particles.c | done (log) |
| 1200's rise, 4+4 ticks | `t_backwards_ani2` on the throw, 56 ticks in all | done, seen |
| Shadow Throw 1610: anim 1000, clone made at tick 6, Noob free at 21 | `tl_do_noob_shadow`: 338, 339 at 3 ticks, the shadow made, 12 held, back at 3 a frame (24) | done, seen |
| clone 1611: run at 10 px/tick, drawn dark | `t_noob_clone_proc`: a projectile (create_proj_proc, tl_projectile_flight) playing Noob's run (0x46) at 0xa0000, drawn with his body, black (GameCode.c, brightness 0, `port_noob_shadow_out`) | done, seen |
| 1612 throw (anim 25, Noob's throw), 1620/1621 thrown; Trilogy HD 11544/11547 | the shadow walks t_njsl3's states (grab 0x23, double step with the victim placed from the shadow, xfer_to_thrown); victim held by `t_noob_held`, flies on `t_noob_thrown` (4.5 toward Noob, -10, 0.375), t_slam_damage; the shadow let go of as Noob's slave, so Noob is free at 24 | done, seen |
| Shadow Throw blocked (explod 1006, pushback) | the binary's block of the strike; no explod | partly |
| Teleport Slam 1630..1643 | his own, `t_do_noob_tele` (D,U): 1630's rise, 1631's return from under the floor 60 behind, the catch and both dropped (1640..1643) state by state; damage 27 (160 of 1000); the victim `t_r_noob_tele`, held the grab's reach ahead. Rise and catch on nine poses fitted to Trilogy HD's sprites (24-4500..4505, 57-4501..4503; frames 341..346, 187, 267, 268, HD timing) with a black trail on his pose of the moment (`t_noob_ghost_proc`). Blocked catch (1102) not done | done, seen |
| finishers | FATALITY 1 (Teleport Slams) and 2 (Storm Cloud) in port_noob.c, seen; 3200 not used; animality, babality, friendship and stage have none of his own (EMPTY); no brutality | partly |

## Port status: FATALITY 1

Teleport Slams (3000/3050..3057) are in logic/port_noob.c: D,D,U,RUN at
60..320, six slams with flash and blood, then the burst. FATALITY 2, the
Storm Cloud (3100/3150..3155): B,B,F,F,HK at 100..320, the cloud and the
lightning column drawn by Particles.c `port_noob_fx_storm`. 3200 (clone
kills) is not used: Noob has two fatalities, and his stage fatality is the
stage's own, already in the game.

Where Mortal Kombat Trilogy's look differs, Mary chose Trilogy's (2026-12-11):
FATALITY 1's slams are ten short hops on the floor with the victim held
(Trilogy's D,D,U+RUN), not MUGEN's drops from 320 over the screen; no white
flashes in either fatality. The rest -- timings, sounds, the storm -- stays
MUGEN's (Finishers.st, Sp.st 1641, MKP's data/MKP common files).

Both follow Finishers.st state by state (2026-12-11): 3050's 60-tick rise,
3051's return from 120 under the floor, 3052's catch (6 up, 3 down, 1
forward), 3054's 30,12, 3056's crouch, 3057's second flash and scream;
3150's 30-tick gesture, 3154's shake from 21 and scream at 30, 3155's
vanishing at T 50, 6907..6909 out of the cloud at T 150..180. Not matched:
the common fight.snd sounds f5,15 and f5,35, and the 1100 arm-up gesture.
Both matched since (same day): the two sounds from MKP's common.snd, and the
gesture as five fitted poses in his unnamed frames 93, 173, 203, 329, 333.

## Sources

- MUGEN character files listed above (read locally).
- StrategyWiki, Mortal Kombat Trilogy/Moves, Noob Saibot section:
  https://strategywiki.org/wiki/Mortal_Kombat_Trilogy/Moves
- Mortal Kombat Warehouse, UMK3/MKT Noob Saibot:
  https://www.mortalkombatwarehouse.com/mko_/umk3/noobsaibot/
- Mortal Kombat Wiki (Fandom), Bi-Han / Noob Saibot:
  https://mortalkombat.fandom.com/wiki/Noob_Saibot
- Sega Retro's MKT page refused automated reading.

## 2026-12-11: remains and FATALITY 1's start

Trilogy over MUGEN again: FATALITY 1 opens with Noob on his feet, arm raised
to the sky, not MUGEN 3050's rise out of sight; the hops carry the victim
across the stage; the bones of both fatalities stay on the floor (a port
hold on the burst's effects -- PROGRESS.md, same date).

## The other reference: Noob in Mortal Kombat Trilogy HD (Ikemen GO), 2026-12-17

How the HD game is built is in [MUGEN-ENGINES.md](MUGEN-ENGINES.md). Noob
there is `chars/noobsaibot/` (data only) with his logic in `chars/shared/`
under fighter id **54**, a swap of Scorpion (45). Values are MKP's x4.8;
damage is out of 168.

| Move (HD input) | States / anims | What the HD does |
|---|---|---|
| Disabler, D,F,LP | 10540..10546; anims 54100, 54101, F10540/F10541 | a cloud projectile at 8 (x4.8) px/tick, 5 damage. On hit the victim (10545) gets a **cloud helper, ID 10540, over their head for 150 ticks**; every special and finisher command in the game requires `numhelper(10540) = 0`, so **the cursed fighter cannot do specials**. A second cloud on a cursed victim backfires onto Noob (10546). Blocked: the cloud bounces up and away (10542) |
| Shadow Throw, F,F,HP | 11540..11548; anims 54110..54114, 45056 | the shadow runs at 10 (x4.8), drawn half transparent in palette 54,3 (`RemapPal`); on hit, 0 damage and the victim is carried along seven bound positions over 25 ticks (11544) and thrown, then the shadow runs off at 12 (x4.8) |
| Teleport Slam, D,U | 12540..12547 | not reviewed here; the port's version already follows these sprites (table above) |
| Kombos | generic 810..813 | HP, LP, HK after an HP opener; LK, LK, LK in the kick branch (`commands.cmd` 3207), as MKP's |
| Finishers | — | none of his own wired in the HD game |

**The two Disablers differ.** MKP: while cursed, the victim cannot hit Noob
and Noob's attacks are unblockable (COMMON1.CNS 1991). HD (and the MKT
description on the Fandom wiki): the victim cannot do special moves for 150
ticks. The port follows MKP (`strike_check_regs`); the HD behaviour would be
a check on the victim's special-move search.
