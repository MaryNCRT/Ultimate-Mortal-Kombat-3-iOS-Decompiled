# Rain: the MUGEN character, reviewed in full

**No longer used (2027-01-01).** His moves come from other references:
[RAIN.md](RAIN.md), section 6.

What the MUGEN Rain character (`mugen/chars/rain`) does, read from its files
on 2026-12-17. It is a behaviour and visual reference only: none of its files
go in this repository, and the game's own behaviour still comes from the iOS
binary (AGENTS.md). Rain is not in the binary at all; how he was added to the
port is in [RAIN.md](RAIN.md). The same review for Noob Saibot is
[NOOB-MUGEN-CHAR.md](NOOB-MUGEN-CHAR.md).

## The files

| File | What it holds |
|---|---|
| `rain.DEF` | credits: base Rain by the MKP Team, UMK3 arcade sprites ripped by Fly, UMK3 sounds by Le@N, MK4 effects by ThaRealest, smoke by PhoboSS, animality by Lows, extra frames by Leandro, the lightning sprite and compilation by borg117. localcoord 400x254. 12 palettes (`rain_alter`, `default`, `lightp`, `pink`, `violet`, `dark`, each with an `_A` alternate) |
| `1.CMD` | inputs, and the AI, in `[Statedef -1]` |
| `1.cns` | body data, the throw (24..26, 32), always-on rules (`Statedef -2`), the VS screen (19100) |
| `Sp.st` | the specials: Lightning 1400..1403, Orb 1000/1411..1415/1430/1431, Super Roundhouse 1420, the shared reflect handler 1999, fake jumps 2111/2112 |
| `Kombos.st` | the kombo starters 2101, 2003 and the two dial-a-combo sets 2007, 2105 |
| `Finishers.st` | fatalities 3000/3100/3200, friendship 3700, animality 3800 |
| `brutality.st` | brutality 2200/2201/3300 |
| `intro.def` | the arcade intro storyboard: the story text and Rain's bio |
| `1.air`, `1.sff`, `1.SND` | animations, sprites, sounds |
| `../../data/MKP/*.st` | shared states he relies on: babality 3600, mercy 3997, stage 4000, popup / combo cancels 259 / 269, the taunt helper 499, the bone pieces 69xx / 74xx |
| `../../data/ending/rain_end.def` | his ending storyboard |

Buttons, after the CMD's `[Remap]` (the same as Noob's): **a = LP, b = LK,
x = HP, y = HK, c = Run, z = Block**.

## Body (`1.cns`)

Life 1660 (as Noob), attack and defence 100, juggle points 18. Walk forward
4.125 px/tick, back -2.5625 (Noob: 5 and -3). Run 8, hop back -4.5,-3.8,
jump -9.5 up and 4 sideways, gravity 0.5. Width 25 back, 23 front; height 125.

## Inputs (`1.CMD`) and where each one leads

Each finisher has two commands: the real one and a test shortcut (four of the
same direction or button), which the port should not copy.

| Move | MUGEN input | Shortcut | Distance (`p2bodydist x`) | State |
|---|---|---|---|---|
| Lightning | B,B,HP (25 ticks) | — | any | 1400 |
| Water Control Orb | D,F,HP (25 ticks) | — | any | 1000 |
| Super Roundhouse | B+HK (the roundhouse 240 turns into it) | — | any | 1420 |
| Fatality "thunderstorm" | D,D,B,F,HK | B x4 | 120..320 (far) | 3000 |
| Fatality "uppercut" | F,F,D, HP held ~21 ticks and released | D x4 | under 30 (close) | 3100 |
| Fatality "FAT-ality" (waters) | B,F,D,B,Run | F x4 | 60..200 | 3200 |
| Friendship (rain) | F,F,F,LP | Run x4 | 0..320 | 3700 |
| Babality | F,B,B,HP | hold LP 60 ticks | 0..300 | 3600 (shared) |
| Animality | BL,BL,Run,Run,BL | B,B,F,F | 100..280, and only after Mercy | 3800 |
| Mercy | D,D,D, release Run | — | 100 or more, round 3+ | 3997 (shared) |
| Stage | F,D,F,LP or D+HP | — | under 10, on a stage with a pit (helper 6969) | 4000 (shared) |
| Throw | LP touching | — | 1 or less | 24 |
| Brutality | HP,HP,BL,LK,HK,BL,LK,HK,BL,HP,LP | HP mashed | in a kombo | 2200 |

All finishers need the opponent in "Finish Him" (`p2stateno = 9010`) and
Rain standing with control.

**Against the web (MK Warehouse, UMK3 / MKT).** The Lightning there is
B,B,B,HP; MUGEN has B,B,HP. Fatality 1 on the web is F,F,D,HP and fatality
2 D,D,B,F,HK: **MUGEN's state numbers run the other way** (3000 is D,D,B,F,HK,
3100 is F,F,D,HP). The friendship on the web is D,F,F,F,LP (MUGEN drops the
first D); the stage is F,D,F,LK (MUGEN: LP). The third fatality is MUGEN's own,
not on the web lists.

**Specials as cancels.** The Lightning and the Orb can be done from control
or cancelled out of the standing punches (200/201 HP, 220/221 LP), 229, the
crouch 111 and the block 157; the Orb also from a crouch (state 10).
**A juggle limit**: neither starts once the opponent has been put in Rain's
juggle states four times (`enemy,var(21) < 4`, counted by 1402, 1403, 1430
and the throw's 26). At most two lightning bolts at once; no Lightning or Orb
while a launch marker (explod 1448) is up; no second Orb while the opponent
is held by one.

## Lightning (B,B,HP) — Sp.st 1400..1403

- **Rain, 1400:** anim 1600 (sprites 1100 and 120, 7 frames, **32 ticks**),
  white screen flash for 2 ticks at frame 2, the bolt made at frame 4, then
  stand with control.
- **The bolt, helper 1401:** placed **at the opponent's x, wherever they are
  on the screen**. Flash 4 ticks, screen shake 24 ticks (ampl 7, freq 70) from
  tick 4; bolt explods 1602..1604 (one of three at random, 6 ticks) and the
  floor flash 1605 (23 ticks); thunder 12,0..2 at tick 0 and the crack 20,23;
  steam (anim 499) rising every 3 ticks.
- **Hit:** 180 damage (20 blocked); it hits standing, airborne and downed
  opponents (MAFD), blocked high or low; priority 7; the victim is darkened
  for 12 ticks (palfx -60) and goes to 1402. Blocked: pushed back 5 px/tick.
  The bolt ends 12 ticks after a hit once the victim is back in control, at
  tick 32 if it missed, or 24 ticks after a block.
- **Victim, 1402:** thrown **straight up at -12.25 px/tick, gravity 0.3125**
  (a juggle: Rain can hit them on the way down), half damage taken while up
  (`defencemulset 0.5`), anim 5070, a fall cry 3,0..2, lands in 5110.

## Water Control Orb (D,F,HP) — Sp.st 1000, 1411..1415, 1430, 1431

- **Rain, 1000:** anim 1200, the kneel with his hand forward (sprites 1004,
  **the same pose as Noob's Disabler**, 56 ticks). At frame 3 he becomes
  attacking and the orb is made **60 px in front**. If the orb catches, Rain
  goes to 1411.
- **The orb, 1412:** anim 1230 (sprites 10007, 12 frames, 36 ticks), sound
  20,24; at frame 5 it starts at +9 px/tick, at frame 6 sound 20,19. HitDef:
  **20 damage**, does not hit a crouching opponent (unless blocking), lowest
  priority, the victim goes to 1430 and is held 30 ticks. On contact: sound
  20,22, shake 15 ticks, the splash explod 1231 at 12,-78. Blocked: water
  blobs (1415), the orb gone after 12 ticks, the victim pushed back 2.
- **Caught, 1413:** the orb **holds the victim (targetbind) for up to 88
  ticks**, wobbling 3 px; bubbles 20,18 every 7 ticks. **Rain steers it with
  the joystick:** forward +3 px/tick, back -3, down +3 (to 6 below the floor
  line), up -3 (to 169 above the floor). Rain's pose (1411) follows the
  victim's height: anim 1201, one of six frames by `|p2dist y|`
  (<14, 14..26, 34..46, 54..66, 74..86, >94), for 72 ticks, then the
  recovery (1200 from frame 4). If Rain did not move the orb, it lets go as
  his pose ends.
- **Victim, 1430 / 1431:** half damage while held, anim 5035; on release
  they fall (5050) and Rain can juggle them (the AI uses the roundhouse,
  240 -> 1420, or a punch).
- **Reflected (1999 -> 1414):** if the opponent reflects it, the orb turns,
  flies back at +9 and can catch Rain himself.

## Super Roundhouse (B+HK) — Sp.st 1420

The roundhouse (240) turns into 1420 at its first tick, unless a launch
marker from an earlier one in the same juggle is still up (1444 / 1448, which
go when the opponent is back in control). That is, **one Super Roundhouse per
juggle**.

- Anim 240 (9 frames, 28 ticks), sped up (frames 1..3 cut short), or 244 if
  the opponent is already being hit; anim 2004 when it closes a kombo.
- HitDef: **140 damage (100 when it ends a kombo, 2001..2109)**, 40 blocked;
  hits standing and airborne; knocks the opponent **back and up at
  -8.75,-11, gravity 0.535** (state 1403, anim 5035 -> 5050), screen shake
  16 ticks, the "blood" helper 29, sound 5,21 (blocked 5,14).
- With the opponent against the wall (`backedgebodydist < 8`) it goes on to
  the shared popup cancel 259. A KO with it sends the victim to 21240.

## Kombos (`Kombos.st`)

Two starters, only within 60 px and against a standing opponent; each starts
its dial-a-combo set when the next button comes 3 ticks or more into it, on
contact. After a jump punch or kick that hits (601 / 611), the same buttons
start the starters on landing, with Rain snapped to the opponent.

| Kombo | Buttons | States / anims | Damage per hit |
|---|---|---|---|
| 1 | HP, HP, LP, HP | 2003 (anim 2201) -> 2007: 2210, 2211, 2212 | 160, 70, 70, 70 (the last launches -10,-8) |
| 2 | HK (or LK), HK, LK, HK, B+HK | 2101 -> 2105: 2109, 2112, 2113, 2004 -> **1420, Super Roundhouse** | 180, 30, 70, 30, 100 |
| 3 | HK (or LK), HK, LP, HP | 2101 -> 2105: 2109, 2114 -> 2007: 2212 | 180, 30, 70, 70 |

The starters do 180 (knee, 2101) and 160 (punch, 2003), blocked mid
(guardflag M). Kombo 1's starter does not hit a crouching opponent. A
blocked starter against the wall goes to the shared combo cancel 269. Every
hit counts towards the juggle limit above.

## Throw (LP touching) — `1.cns` 24..26, 32

Anim 27 (2 ticks). On a catch, state 25: anim 25 (14 frames, 64 ticks), the
victim bound 52 px ahead, then thrown over Rain (26: anim 5070, moved +157,
-42, then +9 px/tick with gravity 0.3125), **240 damage on landing**, sounds
f5,141, 4,13, f7,0 and a shake.

## Finishers (`Finishers.st`, `brutality.st`, shared files)

Every one starts with a 30-tick freeze in his current pose (60 for the
friendship) and sets `var(4)` (1 fatality, 2 babality, 3 friendship,
4 animality, 5 brutality), which the shared files read.

**3000 -> 3030..3034, the thunderstorm (D,D,B,F,HK, far).** Rain raises his
arm (anim 3100, sprites 1100, 70 ticks) and holds the last frame while the
opponent lives. A helper at the opponent's x strikes **bolts at ticks 30,
90, 120, 150, 180 and then every 12 ticks**, with random bolts around
(explods 1602..1604 spread over 240 px), flashes, thunder 12,x, sounds
30,8 at 100/130/160 and 30,9 at 186. The victim (3033) shakes electrocuted
(anim 5720 if it exists, otherwise 5000 with a blue-white palfx; from tick
60 a skeleton overlay 5721 where there is one) for **220 ticks**, then
(3034) vanishes with a shake (ampl 12, 40 ticks) and sound f5,35. At 260 the
helper (3032) flashes for 10 ticks and throws the bones and meat (shared
helpers 7442, 6901..6909).

**3100 -> 3130..3132, the uppercut (F,F,D,HP, close).** A crouch (anims
10, 11), then the uppercut pose (430) from tick 7 to 70, trembling from tick
30; sound 30,23 at 10 and 1,0 at 20. On hit (3131, anim 431): the explod
3115 above, flashes at 0, 10, 18, 26, shake 12 then 6, the burst
sounds 30,22 and 30,12, bones and meat from the victim. The victim (3132)
splits: the explod 6702 stays where they stood, their anim 6707 flies up
at -14 px/tick spinning 9° a tick, the explod 43051 flies off, and it bursts
on landing (f5,17). Without those anims it falls back to the shared 2203.

**3200 -> 3230..3233, "FAT-ality" (B,F,D,B,Run).** Rain's pose anim 3207
(sprites 1003/1004/200, 11 frames, 133 ticks), sound 30,39. Water (helper
3231, anims 3208/3209) pours into the opponent, who swells (3233: drawn
wider by 0.03 a tick and flatter, up to 1.8x, for 60 ticks, then trembles)
and **bursts** at the water's frame 6: shake ampl 12 for 50 ticks, flashes,
sounds 30,15, 30,5, 30,22, bones, meat and water blobs. The victim vanishes
at 90 and dies at 120.

**3700 -> 3705, Friendship (F,F,F,LP).** After a 60-tick pause Rain is drawn
as the explod 182 (30 ticks then held) and **it rains on the opponent**:
drops (projectile 3730) fall from 320 px above every 3 ticks for 180 ticks,
with splashes (3732..3734) on the floor; sounds 30,42 at 30 and f5,50 at 150. The opponent is frozen in their pose and removed at 90
(3701), as every MKP friendship ends; Rain back at 260.

**3800 -> 3830..3835, Animality (BL,BL,Run,Run,BL, after Mercy).** He
morphs (palfx turning him blue-green over 30 ticks, sound f5,51) into a
creature (anims 3830..3832, sprites 20044 by Lows), which moves forward at
3 px/tick (loop sound f5,52) and catches the opponent (3832): held for 120
ticks, squeezed (drawn 1 - 0.4·|sin| wide), with white flashes every 8
ticks, shake and sound 30,38. The victim (3834) is electrocuted as in the
thunderstorm and dies at 120 (5050). Steam rises from the body after 140;
Rain morphs back (3833, 60 ticks).

**3600, Babality (shared, Fatality.st).** The generic MKP babality: Rain
goes to his win pose, the opponent (3601) shrinks; nothing of his own.

**2200 / 2201 / 3300, Brutality.** Entered from kombo 1's second hit (2210)
with Block (or HP) when the shared finish flag `var(19)` is set. Then eight
presses in order, **LK, HK, BL, LK, HK, BL, HP, LP** (HP mashed also
counts), each a 0-damage hit with pause and shake, the pose taken from his
kombo anims (2211, 2212, 225, 2113, 2114, 2214, 2112, 2113). Eight hits ->
3300: anim 2400 (65 frames, 241 ticks), sound F5,10, the blood helper 7223,
the shared end 3301 at its frame 59. Music off throughout.

**3997, Mercy; 4000, Stage.** The shared MKP states; Mercy leaves the
explod 3800 that the animality checks for.

## Always-on rules (`1.cns`, `Statedef -2`)

- Rain **cannot block in the MUGEN way** (`nostandguard`, `nocrouchguard`,
  `noairguard`): he blocks only by holding Block (state 120), as in MK.
- Sounds: footsteps f20,11/12 on the walk, the hop back (40) f5,154, anims 42/43
  f5,157, the run f5,320/321; random grunts 2,13/2,16/2,17 and 4,15 on his attacks,
  hit cries 3,0..8.
- The launch markers 1444 / 1448 are cleared when the opponent recovers.
- `var(26) = 1` makes him invisible (used by the friendship and fatalities).

## Sound groups used

12,0..2 thunder; 20,18..24 water and lightning (orb bubbles 18, orb launch
19, hit 20, blocked 21, catch 22, bolt 23, orb made 24); 30,x his fatality
sounds; 2,x / 4,x his voice; f5 / f7 / f20 the shared fight sounds.

## Story text

`intro.def` carries the arcade story and his bio; `rain_end.def` his ending
(four pages). Those are Midway's text and are not copied here. The port
writes its own (RAIN.md).

## What this means for the port

| MUGEN | Port, today | To do |
|---|---|---|
| Lightning 1400..1403 | — (he has Scorpion's specials) | bolt at the opponent's x, straight-up launch, juggle limit |
| Orb 1000..1431 | — | the orb as a projectile; the hold steered by the joystick is new to the engine |
| Super Roundhouse 1420 | the binary's roundhouse | the launch, once per juggle |
| Kombos 2003/2101/2007/2105 | Scorpion's | three trees, as `noob_kombos` did |
| Fatalities 3000/3100/3200 | Scorpion's | two or three; the binary has the electrocution and bone pieces |
| Friendship, animality, babality | Scorpion's | his tables at index 26 are not grown for these: hook them in port code first |
| Brutality | Scorpion's | |
| Throw 24..26 | Scorpion's | |

## The other reference: Rain in Mortal Kombat Trilogy HD (Ikemen GO)

How the HD game is built is in [MUGEN-ENGINES.md](MUGEN-ENGINES.md). Rain
there is `chars/rain/` (`animations.air`, `sprites.sff` 16 MB, `sounds.snd`,
a DEF) with all his logic in `chars/shared/` under fighter id **53**. He is a
**swap of Scorpion (45)**: any animation he lacks is taken from Scorpion's
number. Values are MKP's x4.8 for distances and speeds; damage is out of 168.

| Move (HD input) | States / anims | What the HD does |
|---|---|---|
| Water orb, D,F,HP | 10530..10536; anims 53100..53105 | the orb flies at 9 (x4.8) px/tick, 19 damage, blocked mid; on hit it bursts into ten falling drops (10533/10534) and **Rain steers the caught opponent with his joystick** for 100 ticks (10535: 3 px/tick each way, up to 150 above the floor), then they drop (5020) |
| Lightning, B,B,HP | 11530..11533; anims 53110, 53111 | the bolt at the opponent's x, 10 ticks in; 18 damage, blocked mid; thrown straight up at -12.25, gravity 0.3125; shake 10 ticks; smoke (F28) on the victim for 25 ticks |
| Roundhouse, B+HK | 12530..12533; anim 39 + id | 14 damage, hits downed opponents too; -8.75,-11 with gravity 0.535; **an opponent knocked off the back of the screen reappears 400 px on the other side** (12532), as MKP's 1403 does |
| Kombos | generic 810..813 | HP, LP, HP after an HP opener; HK, LK, HK, B+HK in the kick branch (`commands.cmd` 3207) |
| Finishers | — | none of his own are wired in the HD game |

The HD's command conditions also stop his specials while a Disabler cloud
hangs over him, after "Finish Him", and in the air.

## Implementation notes for the port (2026-12-17)

What the two references together say, for when Rain's moves are built.
Nothing here is built yet.

1. **Where the code goes.** A `logic/port_rain.c` like `port_noob.c`: specials
   found by `secret_move_search` on his `ochar_*[26]` rows (grown to 27 for
   this), kombos added the way `noob_kombos` adds Noob's trees.
2. **Lightning.** Both references agree: no travel, the bolt lands where the
   opponent stands, launches straight up (MKP -12.25, gravity 0.3125), about
   11% damage, half damage while juggled. Noob's Storm Cloud fatality already
   draws a lightning column (Particles.c `port_noob_fx_storm`): the closest
   piece the port has.
3. **Water orb.** The catch-and-steer is the hard part and new to the engine:
   the victim held by a proc (as `t_noob_held` holds the Shadow Throw's
   victim) whose position follows Rain's joystick, ±3 px/tick, 88 (MKP) or 100
   (HD) ticks, clamped to the floor and to about 150..169 above it. Rain's
   kneel is the Disabler's pose (sprites 1004 in MKP, the same frames Noob's
   Disabler uses in the port).
4. **Super Roundhouse.** The binary's roundhouse with a stronger launch
   (-8.75,-11, gravity 0.535) and the wrap to the far side when the victim
   leaves the screen behind; one per juggle.
5. **Juggle limit.** MKP stops his specials after four juggle hits; HD halves
   damage after the first special lands. Pick one.
6. **Finishers come from MKP only** (state numbers 3000/3100/3200, 3700, 3800,
   2200). The thunderstorm and the animality both use an electrocuted victim
   with a skeleton overlay; the uppercut and FAT-ality burst the victim into
   pieces, like the bone helpers the port already uses for Noob. Animality
   and friendship need their tables hooked in port code first (RAIN.md).
7. **Sounds and poses.** Sound ids above (MKP 12,x thunder; 20,18..24 water)
   and the HD `sounds.snd` give his own voice; HD sprites give the poses, as
   Noob's Teleport Slam did. Assets go in the player's folders, never here.
