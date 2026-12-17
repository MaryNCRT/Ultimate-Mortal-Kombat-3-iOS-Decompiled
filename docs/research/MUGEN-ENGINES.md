# The two Mortal Kombat MUGEN games we use as references, and how to read them

Written 2026-12-17 from a full look at both installs and the official engine
documentation. Both are **behaviour and visual references only** (AGENTS.md):
nothing from them is copied into this repository, and the game's own
behaviour still comes from the iOS binary. Character reviews built on this:
[RAIN-MUGEN-CHAR.md](RAIN-MUGEN-CHAR.md), [NOOB-MUGEN-CHAR.md](NOOB-MUGEN-CHAR.md).

## 1. The two installs at a glance

| | `D:\MK3 PROJECT\mugen` | `D:\MK3 PROJECT\Mortal Kombat Trilogy HD` |
|---|---|---|
| Game | **Mortal Kombat Project** (MKP Team, "MKP" in the files) | **Mortal Kombat Trilogy HD** (author "interloko") |
| Engine | **MUGEN 1.1.0 Beta 1 P1** (2013), `Mortal Kombat project.exe`, per `mugen.log` | **Ikemen GO** (`Ikemen_GO.exe`, Go + Lua; chars say `ikemenversion = 1.0`) |
| Add-ons | MugenHook (`MugenHook.asi`, `mugenhook.ini`, `cfg/*.dat`: animated icons, variations, slide portraits, tag fix), `ddraw.dll`, `4gb_patch.exe`, `MKP_Configurator.exe`, Fighter Factory Portable | Lua scripts (`external/script`), shaders, ffmpeg libs for video (`video/*.webm`, `*.mkv`) |
| Screen | `GameWidth 1200 x 762`, motif `data/mkp/system.def`, OpenGL | `GameWidth 1920 x 1080`, motif `data/mkthd/system.def` |
| Fighters | 63 folders in `chars/` (MK1 to MK Deception era), roster in `data/MKP/SELECT.def` | 31 folders: the MKT roster plus `shared/` |
| Stages | `stages/MK1..MK7, MKMSZ, UMK3, Other` | 19 stage DEFs |
| Character coordinates | `localcoord = 400,254` | `localcoord = 1920,1080` (values written as `n*4.8`) |
| Life | 1660 | 168 (comment: "with 1 you lose, with 2 dizzy") |

**What each one is good for, for the port:**
- **MKP (MUGEN)** has a full, separate state file set per fighter, **with
  every finisher** (fatalities, friendship, animality, brutality) and the
  shared MKP states. Use it for **logic, timings, damage ratios and the order
  of events**.
- **Trilogy HD (Ikemen)** has **HD sprites, poses and sounds** for the MKT
  roster and the specials and kombos in MKT form. Its finishers are mostly
  not wired: only the pit stage fatality and generic states. Use it for
  **what moves look like**, as Noob's Teleport Slam poses already do.

## 2. How a character is built in each

### MKP (MUGEN 1.1)

Each fighter folder has its own `1.CMD`, `1.cns`, `Sp.st` (specials),
`Kombos.st`, `Finishers.st`, `brutality.st`, `1.air`, `1.sff`, `1.SND`, `.act`
palettes, `intro.def`. The DEF also loads the **shared MKP files** from
`data/MKP/`:

| Shared file | Holds |
|---|---|
| `COMMON1.CNS` (300 KB) | the common states (`stcommon`), MKP's overrides of get-hit states, the Disabler curse (1991), stagger 21238 |
| `Bmoves.st` | basic moves shared by all: popup cancel 259, combo cancel 269, ... |
| `Fatality.st` | the generic finisher machinery: babality 3600, mercy 3997, the taunt 499, bone and meat pieces 69xx/74xx, "Finish Him" bookkeeping |
| `Pit.st` | stage fatalities (4000), and state 27 |
| `FIGHT.DEF/.sff/.SND`, `fightfx.*`, `common.snd` (210 MB) | the HUD and the shared effects and sounds (`F` prefix) |

Conventions seen in every MKP fighter:
- `[Remap]` in the CMD: logical **a = LP, b = LK, x = HP, y = HK, c = Run,
  z = Block**.
- Every finisher has two commands: the real one, and a **test shortcut**
  (four of one direction or button). Do not copy the shortcuts.
- `var(50)` = the AI is driving; `var(57)` = the floor's y; `var(4)` = the kind
  of finisher being played (1 fatality, 2 babality, 3 friendship, 4 animality,
  5 brutality); `var(26) = 1` = draw this player invisible; `var(9)` / `var(19)`
  = shared finish flags (used by `kill =` and to open the brutality);
  `var(21)` on the victim counts juggles (the specials stop at 4).
- Opponent in "Finish Him" = `p2stateno = 9010`.
- Explod ID 1448 / 1444 = launch markers (one launcher per juggle); explod
  3800 = Mercy was done (animalities need it).

### Trilogy HD (Ikemen GO)

A fighter folder has only **data**: `<name>.def`, `animations.air`,
`sprites.sff`, `sounds.snd`, and a `cns.cns` that is the same for all
(constants only). Every DEF points at the **same shared logic** in
`chars/shared/`:

| Shared file | Size | Holds |
|---|---|---|
| `commands.cmd` | 143 KB | every command of every fighter, and the `[Statedef -1]` that picks the move by fighter id |
| `poderes.cns` | 504 KB | every special move ("poderes" = powers), one section per fighter |
| `motor.cns` | 252 KB | the engine layer: ids, menus, training, modes |
| `cns-comun.cns` | 29 KB | common rules: swap animations, blood colour, training bars |
| `finishers.cns`, `recibir-fatales.cns`, `sangre.cns` | | the few finishers, the victim side of fatalities, blood |
| `sprites.sff` | 32 MB | sprites shared by all fighters |

**Fighter ids.** At round start `motor.cns` sets `var(53) = 1000 x id` from
the fighter's `Name`, and `cns-comun.cns` copies it to `var(52)`. Ids:
cage 12, baraka 13, raiden 17, kano 27, sonya 28, jax 29, nightwolf 30,
subzero 31, stryker 32, sindel 33, sektor 34, cyrax 35, kunglao 36, kabal 37,
sheeva 38, shangtsung 39, liukang 40, smoke 41, kitana 42, jade 43,
mileena 44, scorpion 45, reptile 46, ermac 47, classicsubzero 48,
humansmoke 49, **rain 53, noobsaibot 54**; 51/52/55/59 are the bosses
(Motaro, Shao Kahn, Kintaro...), 56..58 the random ninja / female / cyborg.

**Swaps.** Fighters that are palette or partial swaps get a base id in
`var(51)` and every animation is looked up as `N + var(52)`, falling back to
`N + var(51)` when missing. The male ninjas (46..49) **and Rain and Noob
(53, 54) fall back to Scorpion (45)**; the female ninjas to Kitana (42); the
cyborgs to Sektor (34). That is the same idea as the port giving Rain
Scorpion's frames.

**Move numbers.** Specials are `10000 x slot + 500 + id` in states and
`id x 1000 + 100..` in animations: Rain's three are states 10530, 11530,
12530 (anims 53100.., 53110.., 53039); Noob's 10540, 11540, 12540 (anims
54100.., 54110..). Kombos are generic chain states 810..813 whose per-step
buttons are read per fighter (`fvar(2)` step, `var(52)` fighter).

**Global rules worth knowing:**
- **Noob's Disabler cloud is a helper with ID 10540 put on the victim.**
  156 command entries in `commands.cmd` require `numhelper(10540) = 0`: while
  the cloud hangs over a fighter (150 ticks) **that fighter cannot do
  specials or finishers**. That is the MKT Disabler, and differs from MKP's
  (MKP: Noob cannot be hit and his attacks are unblockable).
- A hit that would leave the defender at 2 life or less is unguardable
  (`HitDefVar(guarddamage) >= p2life - 2`).
- Damage is scaled by `fvar(21)` (set to 0.5 after a special lands: damage
  protection in juggles).
- `var(19)` is the round phase (2 = fighting, 5 = "Finish Him").

Units: HD values are MKP's (or the arcade's) times 4.8 for distances and
speeds, and damage is out of 168 rather than 1660, so **ratios carry over**:
Rain's Lightning is 180/1660 in MKP and 18/168 in HD, both about 11%.

## 3. Reading MUGEN / Ikemen code: the engine facts we rely on

From the official MUGEN 1.1 documentation and the Ikemen GO wiki (sources at
the end). Items marked *(not verified)* were not found stated on the pages.

**Time.** 60 ticks a second. `time` counts ticks since the state was
entered, from 0. `animelem = n` is true on the first tick of element n
(elements count from 1). `animelemtime(n)` is ticks since element n began
(negative before). `animtime` is 0 when a finite animation ends, negative
before. AIR element times are in ticks; `-1` holds forever (last element).

**Space.** x grows forward (toward the way the player faces) for velocities
and offsets; y grows downward; y = 0 is the floor. Positions are in the
character's `localcoord` units. Velocities are added once a tick *(the unit
is not stated on the pages; every character treats it as px/tick)*.

**Each tick** the engine runs states -3, -2, -1 (commands), then the current
state top to bottom; a ChangeState stops that pass. Helpers run their own
state only. `[Statedef]` sets `type` (S, C, A, L), `movetype` (I, A, H),
`physics` (S/C: friction; A: gravity, and landing; N: none), `anim`, `ctrl`,
`velset`, `juggle`, `facep2`, `sprpriority`. Within a controller, lines
`triggerN` with the same N are ANDed, different Ns are ORed, `triggerall`
applies to all; `persistent = 0` fires once per state visit.

**HitDef** (one hit each): `attr` (stance S/C/A + N/S/H with A/T/P: normal,
special, hyper; attack, throw, projectile); `hitflag` (H high, L low, A air,
M = HL, F falling/juggle, D downed); `guardflag` (empty = unblockable);
`damage = hit, guard`; `pausetime = attacker, defender`; `priority` 1..7 with
Hit/Miss/Dodge; `ground.type` High/Low/Trip; `animtype` Light/Medium/Hard/
Back/Up/DiagUp; `ground.velocity`, `air.velocity`, `yaccel`; `ground.hittime`,
`slidetime`; `fall` and `fall.*`; `p1stateno` / `p2stateno` (throws and
custom reactions; the defender runs the attacker's state code unless
`p2getp1state = 0`); `p2facing`; `forcestand`; `hitonce`; `kill`,
`guard.kill`, `fall.kill`; `envshake.*`; `palfx.*`; `guard.dist`.

**The defender's common states:** 5000/5001 standing hit, 5010/5011
crouching, 5020 air hit, 5030 knocked away, 5035 air transition, 5040 air
recover, 5050 falling, 5070/5071 tripped, 5080/5081 downed hit, 5100 hits
the floor, 5101 bounce, 5110 lying, 5120 getting up, 5150 lying defeated,
5200/5201/5210 fall recoveries.

**Controllers used all over these characters:** Helper (an independent
entity with its own states: bolts, orbs, clones), Explod (an effect: `postype`
p1/p2/front/back/left/right, `bindtime`, `removetime` -1 forever / -2 at the
anim's end, `ownpal`, `ontop`, `sprpriority`, `scale`, `vel`/`accel`,
`random`, `removeongethit`), Projectile, TargetBind / TargetState /
TargetLifeAdd / TargetVelSet / TargetDrop, BindToRoot, ParentVarSet,
DestroySelf, AngleDraw (rotate or scale the draw for one tick), EnvShake,
EnvColor (screen flash), PalFX (tint), AssertSpecial (per-tick flags such as
`invisible`, `nostandguard`, `noshadow`, `nomusic`, `unguardable`),
PlayerPush, ScreenBound, StateTypeSet, SelfState (go back to one's own state
data), VarRandom, DefenceMulSet, MoveHitReset, RemoveExplod, StopSnd.

**Triggers:** `command = "name"` (the CMD's names); `p2dist` (axis to axis)
vs `p2bodydist` (edge to edge, 0 touching); `backedgebodydist`,
`frontedgedist`; `movecontact` / `movehit` / `moveguarded` (0 until contact,
then counting up each tick); `numhelper(ID)`, `numexplod(ID)`; redirections
`enemy,`, `root,`, `parent,`, `target,`, `helper(ID),`; `gethitvar(...)`;
`roundstate` (2 = fighting); `AILevel` (0 = human); `var(0..59)`,
`fvar(0..39)`.

**CMD:** `~` release (`~21x` = release HP after holding it 21 ticks), `/`
hold, `$` a direction ignoring diagonals, `+` buttons together, `>` nothing
in between; `time` is the window, `buffer.time` keeps a recognised command
alive. *(MUGEN's own CMD page was not fetched; these meanings are from the
Ikemen wiki and agree with how the characters use them.)*

**Sounds:** `PlaySnd value = group, item`; an `F` prefix plays from the
shared `common.snd`, an `S` prefix (in hitsound) from the character's own;
`channel` (0 is voice), `volumescale`.

**Ikemen GO additions** used or likely to be met: ZSS state scripts (`.zss`,
used by the HD's `data/*.zss`), Lua for menus and modes (`external/script`,
`external/mods`), new controllers such as `ModifyHitDef` (used by Rain's HD
roundhouse), `RemapPal` (Noob's shadow), `Trans`/`alpha`, `RedirectID`,
`DisplayToClipboard` for debug, new triggers such as `HitDefVar`,
`PlayerID(n),` redirection, `StageBackEdgeDist`, `animexist`. HD characters
depend on these, so they do not run in plain MUGEN.

## 4. Sources

- MUGEN 1.1 docs: https://network.mugenguild.com/justnopoint/1.1docs/mugen.html
  (cns, sctrls, trigger, air, coordspace, storyboard pages); MUGEN 1.0:
  https://network.mugenguild.com/justnopoint/1.0docs/mugen.html
- Ikemen GO wiki: https://github.com/ikemen-engine/Ikemen-GO/wiki (Lua,
  State controllers (new/changed), Triggers (new), Character features, ZSS,
  Updating to 1.1); modules: https://github.com/ikemen-engine/modules
- Merged MUGEN + Ikemen reference: https://potsmugen.github.io/ikemen-merged-docs/
  (the site's root answers 404).
- Not fetched: MUGEN's CMD and DEF format pages and its common1.cns notes
  (not linked from the 1.1 index).
- The installs themselves, read locally; nothing from them is in the repo.
