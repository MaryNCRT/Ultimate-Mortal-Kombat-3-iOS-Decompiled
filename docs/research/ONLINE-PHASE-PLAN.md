# ONLINE: lobbies, Quick Match, party -- the design record

**Status (0.7.6 beta, 2026-12-04): every stage below is built.** The online
side is on hiatus; only the test between two machines (stage 7) is left.
For an overview of how online play works, read [ONLINE.md](../ONLINE.md)
first. This file keeps the detailed design of each stage, which the code's
comments refer to ("stage 3", "stage 4c"...).

Written 2026-11-12, after the audit of the old ONLINE screen (stages 1-2:
audit, HOME, PROFILE), which is no longer in the tree.

## Decisions (Mary)

| Question | Answer |
|---|---|
| Combo Slide | the port's KOMBO SLIDE (issue #114), a lobby rule (2026-11-06) |
| Lobbies, Quick Match, party | EOS Lobbies, no server work (2026-11-06) |
| The special modes' rules | the binary's VS kodes, in the lobby's rules (2026-11-06) |
| Host Advantage OFF | the side (who is player 1) and the stage are drawn (2026-11-12) |
| Time | 30 / 60 / 99 / infinite, the port's rule; 99 the default (2026-11-12) |
| Server (presence, invites to a lobby) | not now: EOS only; friends' presence waits (2026-11-12) |
| Best of N | both: ROUNDS a fight (1/3/5) and a SERIES of separate fights (1, best of 3, best of 5) (2026-11-12) |
| Local versus | the same rules, in a window SELECT opens on its select screen (2026-11-12) |
| Rounds past two wins | a coin each, side by side (2026-11-12) |
| Kodes | several at once, ticked in a checklist the rules window opens (2026-11-12) |
| The room | 1 VS 1 or ROTATION, one line, the leader's options; DISSOLVE, MAKE LEADER (2026-11-12) |
| The room's page | a page of its own, three columns: the two who fight, the stage and rules, those waiting (2026-11-13) |
| The stage in the room | its picture, arrows and all of them in a window; picked by the leader, a vote, the fighters, the loser, at random, or in the fight (2026-11-13) |
| Joining | free, or on request with ACCEPT / REJECT (2026-11-13) |
| ROUNDS 1 | the final round at once, FINISH HIM, then the room (2026-11-13) |
| Spectators | watch a fight live from the room, over the replays and rollback (2026-11-12; next, after the room) |

## Stages

1. **Rules block** -- done on `claude/online-lobbies`, see below.
2. **EOS lobby core** -- done, see below. (`mp_eos.c`): create with attributes (version, rules
   text, name, public/private), search with filters, join by id, members
   and member attributes (ready, name, look), leave, kick, promote,
   updates; the lobby owner hosts the `mp_net` session over P2P.
3. **LOBBIES in the ONLINE screen** -- done, see below: browser with filters, CREATE LOBBY
   (the rules window's rows, plus HOST ADVANTAGE), the room (members,
   READY, ping, START for the host).
4. **Rules checked in HELLO** -- done, see below (`rollback.c`): both blocks equal or the
   fight does not start, with a message; Host Advantage OFF draws the side
   and the stage from both hellos.
4b. **The room** -- done, see below: a page of its own, 1 VS 1 or
   ROTATION, one line the first two of which fight, the stage chosen in
   the room, joining on request, the leader's options, DISSOLVE, MAKE
   LEADER. The phases' checklist is at the end.
4c. **Spectators**: the others in the room watch the fight live (the
   fighters' inputs sent on, the replay player and rollback's resimulation
   playing them). In progress: rollback.c's "spectators" section (the
   host keeps the confirmed frames and sends them over EOS, mp_net.c
   K_SPEC; the spectator runs them as an online fight, never guessing),
   FrontEnd.c's WATCH THE FIGHT in the room, game_main.c's start and way
   back, GameCode.c's bar with LEAVE.
5. **QUICK MATCH**: search a quick-match bucket by version, join the first
   open lobby, else create one and wait.
6. **PARTY**: a private lobby of friends (invites by the friends' codes
   through EOS), the leader picks who fights.
7. **Tests**: two machines, every rule, the desync hash at 0.

## The rules block (stage 1)

`src/runtime/online_rules.c` (port): `online_rules` -- version, best_of
(rounds), series (fights), time, kodes (a bit each), kombo_slide, host_adv --
as text `r2;b3;m1;t99;k0;s1;h1` (version 1's `k-1`, one kode, still read) for lobby attributes and the hello. Two blocks: the
online one (`rules_set_active`, the lobby's) and the local versus's
(`rules_set_local`, umk3.ini `vs_rules=`); `rules_use_mode(GameMode)` at
Task_GameInit picks one (1 online, 6 local, none elsewhere).

Applied in the engine, both machines before frame 0, each line marked:

| Rule | Where | How |
|---|---|---|
| ROUNDS | GameCode.c Task_GameInit | `WinsNeeded = (best_of + 1) / 2` after the binary's |
| ROUND 5+ | GameCode.c, the round banner | the binary has "ROUND 1".."ROUND 4" only |
| Coins past two | GameCode.c DrawRoundWinCoins | 32 apart, up to five |
| TIME 30 / 60 | logic/other.c t_clock3 | a clock above the rule is a fresh 99 (round start, mercy): moved down by the difference; from the clock's own digits, so a rollback resimulates it the same |
| TIME infinite | logic/other.c t_clock4 | the frozen path training and the debug menu use |
| KODES | GameCode.c Task_GameInit, ResetFightData, DrawHUD | the lowest in `*theKode`; the others by `rules_kode_on` where the binary reads it: preprocessPostloadKode's three flags, blackout, the plates, both players' handicaps at once |
| KOMBO SLIDE | game_main.c | `PortNoKomboSlide` from the rule |
| SERIES | GameCode.c QuitAsWin / QuitAsLose; the HUD under the clock | counted once a fight (before its fade); SERIES a - b, then who has it |

The side and stage draw (Host Advantage OFF) came with stage 4, below. The stage kodes (3-12) act before the load and are left out;
STAGE SELECT picks the stage. The one-round kode (0x13) is handled by the
binary online only.

The rules window's first build drew without restoring the GL matrices
(`begin_2d` without `end_2d`): the select screen's frame rate fell (Mary saw
it), fixed. Its hint sat on player one's COLOR box; it is above it now.

Tests: `tests/online_rules_test.c` (ctest `online_rules`); a scripted fight
(`UMK3_TWOUP=1 UMK3_RULES=... --fight`) showed the clock from 30 and a fight
going on past two round wins.

## The lobby core (stage 2)

`mp_eos.c` / `mp_eos.h` (port), the `mplobby_*` calls: create, search,
join by id, leave, kick, promote, the lobby's attributes (`ver name host
rules priv key go`) and each member's (`code name look ready`), sent one
UpdateLobby at a time from `mpeos_tick`; the lobby notifications re-read
it. A private lobby is advertised but `priv=1`, found only by its `key`.
The owner calls a member (`go`), whose `mpnet_poll` connects to the owner
(`mpnet_find_eos`), and the owner hosts the mp_net session.

Tested with `tests/eos_lobby_probe.c`, two of them on one PC (the second
`UMK3_EOS_NEW_DEVICE=1`, its own `UMK3_SAVE_DIR`), public and private:
both `PROBE OK`. Build it with zig from the repository root:

    zig cc -target x86_64-windows-gnu -DUMK3_EOS -I <eos>/SDK/Include -I src/runtime
           tests/eos_lobby_probe.c src/runtime/mp_eos.c -o probe.exe

and run it beside the EOS DLL and eos.ini (`probe host [priv]`, then
`probe join [KEY]`). Not tried yet: kick, promote, host migration, the
private lobby kept out of a public search, the rules filter.

## LOBBIES in the ONLINE screen (stage 3)

`FrontEnd.c` (port), `PortOnlineLobbies` and around it, over `mplobby_*`:

- **Not in a lobby**: the open lobbies (`mplobby_search` every 5 s and
  REFRESH; ALL or MY RULES, the draft's rules text), rows with name, host,
  rules and n/m, a click joins. One box takes a lobby's name (filters the
  list as typed) or its key (JOIN BY KEY, `mplobby_search(NULL, key)`).
  Invites received sit at the top of the list (JOIN, X). CREATE LOBBY:
  name, PUBLIC / PRIVATE, 2..8 players, the rules through the rules window
  (`debug_menu.c lobby_rules_open`, the VS RULES window with HOST
  ADVANTAGE, ACCEPT hands the block back).
- **In a lobby**: the members' banners (`OnCard`, each look from the
  member's `look` attribute, `port_online_friend_look` reads it), HOST /
  READY; the key and COPY (every lobby has one; private ones are found by
  it alone); READY, LEAVE. The host: EDIT RULES (`mplobby_set_rules`),
  MAKE PUBLIC / PRIVATE (`mplobby_set_priv`), and for the member chosen
  FIGHT (`mplobby_call`, once ready), KICK, MAKE HOST.
- **Invites**: `mplobby_invite(code)` finds the player as FIND MATCH does
  (`mpeos_lookup`, their ONLINE screen open), then sends a packet of kind
  `MPLOBBY_INV_KIND` over P2P (mp_net's channel) with the lobby's id, the
  host's name and the lobby's; `mp_net.c` hands it to `mplobby_invite_got`.
  `EOS_Lobby_SendInvite` answered `EOS_AccessDenied` under this product's
  client policy, so it is not used (the received-invite notification is
  still registered).
- While in a lobby its rules are the online block (`rules_set_active`, set
  when they change); leaving clears it. BACK out of the screen leaves the
  lobby. The rules window keeps EOS ticking (`game_main.c`).

The key is the host's to choose (Mary): 4..12 letters and digits, in CREATE
LOBBY (empty: six made up) or changed in the room (`mplobby_set_key`). Two
lobbies may end up with one key; a key search joins the first found.

Test aid: `UMK3_LOBBY_TEST=host | join | invite:<code> | accept | key:<KEY>`
(the host's `UMK3_LOBBY_KEY` and `UMK3_LOBBY_PRIV=1`) drives the
section by itself (two games on one PC: the second with
`UMK3_EOS_NEW_DEVICE=1`, its own `UMK3_SAVE_DIR` and `UMK3_PROFILES`; start
the host first, so the two are different EOS users). Seen: create, join
from the list, ready, the call, the select screen and the online fight;
invite by code, accepted, the call. Frames from `UMK3_SHOTS` (the game's
own, no window capture). Not tried: kick, promote, the rules changed in a
room. No ping yet.

## Rules checked in HELLO (stage 4)

`rollback.c` `rb_online_gate`, called by Task_GameInit (GameCode.c) at
state 0 of an online fight, before STAGE SELECT and before anything loads:

- **The hello** (RB_VERSION 2, reliable): the netcode's version, the
  buttons, rollback or classic, a random number for the draw, and the
  rules block as text (`rules_online()`, the lobby's; empty for a fight not
  from a lobby). Both sides send theirs on entering the loading and wait
  for the other's (a minute). The fighters and the level went to a packet
  of their own, `RB_PKT_SETUP`, sent when the fight begins
  (`rb_online_begin`); the guest takes the host's level from it, as it took
  it from the old hello, and `rb_ready` waits for both.
- **Refused**: other rules text, another version (an old game's 24-byte
  hello counts), no hello in a minute, or the link gone. Both sides see the
  same two hellos, so both refuse; each waits 45 frames (for its hello to
  arrive over there), ends the session (`endMP`) and loads the front end
  again on the ONLINE screen (FrontEnd.c `PortOnlineRefused`: the stack
  unwound to it, LOBBIES when in a lobby, READY off, the reason in the
  notice for 8 s, ES and EN). `disconnected()` leaves a lost link during
  the gate to it (`rb_gate_busy`): its own way out (task 7) would free a
  fight never loaded.
- **HOST ADVANTAGE OFF** (rollback on both sides): a hash of the host's
  number and the guest's, in that order, so both machines get the same:
  its top bit is the side (1: the guest is player one), its low bits one of
  the binary's fourteen online stages (`mpLevelList`, getRandomLevel's
  list). Character1 / Character2 are swapped before the load, the rollback's
  `g_me` and the seed follow, and where the game asked `isParent()` for
  "this machine is player one" in a fight (the moves list, the flawless,
  the stats, the finisher stat, the play counter, the palettes, the wins)
  it asks `rb_local_p1()`. The host's STAGE SELECT does not open
  (debug_menu.c `eligible`). A series of fights counts by player, not side
  (`rules_series_swap`). The VS screen before the fight still shows the
  host on the left: the draw comes after it. With the classic netcode the
  host keeps its side and stage.
- **HOST ADVANTAGE ON**: as before -- the host is player one and its STAGE
  SELECT picks.

Test aids: `UMK3_HELLO_RULES=<text>` sends that rules text in this side's
hello instead of the lobby's (to make a mismatch); `UMK3_LOBBY_RULES=<text>`
gives `UMK3_LOBBY_TEST=host`'s lobby those rules.

Tested with two copies of the game on one PC (the second
`UMK3_EOS_NEW_DEVICE=1`, its own `UMK3_SAVE_DIR` and `UMK3_PROFILES`; the
select screen's OK tapped by `UMK3_TAPS`), 2026-11-12:

- equal rules, HOST ADVANTAGE ON: the fight started, the host player 1, the
  guest on the host's STAGE SELECT level, `desyncs 0`;
- different rules (`UMK3_HELLO_RULES` on the guest): both logged `NO FIGHT
  -- the rules differ` with both texts, both went back to LOBBIES in the
  lobby with LAS REGLAS NO COINCIDEN: NO HAY PELEA (screenshots);
- HOST ADVANTAGE OFF, four fights: both sides drew the same side and level
  every time (host P1 on 2; guest P1 on 1; guest P1 on 11; host P1 on 0),
  the swapped fights with Character1 / Character2 swapped on both,
  `desyncs 0` on all;
- the other game closed mid-fight: the one left went back to the ONLINE
  screen with CONEXION PERDIDA.

Not seen: an online fight ending by a win and coming back to the lobby
(scripted keys did not land hits; the code is the summary's same way out),
a series with drawn sides between real fights, the classic netcode, an old
game's hello, the gate's minute running out, kick / promote.

**Also in this stage (Mary, watching the test):**

- **One player's touch controls online.** `rb_apply_inputs` sets
  `P2Controls` so the engine reads both players, and DrawControls drew the
  two-players-on-one-device controls (two sticks and rows, this player's in
  the left half -- and hit-tested there). GameCode.c `DrawControls` now lays
  out and draws one player's in GameMode 1; the engine keeps P2Controls.
  Seen: one stick and one row in an online fight. It was so before stage 4.
- **Back to the lobby, not the binary's screens.** An online fight from the
  ONLINE screen ends back in it (FrontEnd.c `PortOnlineBackToLobby`, from
  the summary, FE task 0x28) instead of the summary whose QUIT led to the
  main menu; a lost link goes back to it with the notice CONEXION PERDIDA
  instead of the "connection lost" screen whose button led to the binary's
  searching lobby (FE task 3). The session ends; the host calls the next
  fight from the room.
- The fight's player names (gold plates) are PR #209's, not merged yet.

## The room: its own page, 1 VS 1, ROTATION, the line (stage 4b)

Mary asked for it (2026-11-12/13, watching three copies of the game play
it): a 1 VS 1 and a rotation, the players moving in the line, the leader
taking them out or putting them in, a setting for each of these, the
wins of each player, the stage chosen in the room (with its picture; a
vote, the two who fight, the loser, the leader), joining on request,
asking for a place, a READY clock, DISSOLVE and MAKE LEADER; a page of
its own once in a lobby, three columns.

**The page** (FrontEnd.c `PortRoomPage`): once in a lobby the ONLINE
screen gives way to it, over the whole screen (no sections' bar). Top:
the lobby's name, KEY and COPY, players n/m, PUBLIC / PRIVATE, the mode,
who picks the stage, the leader. Left, FIGHTING NEXT: the first two of
the line on their banners (their fighter, READY, wins "n WON", the
place), the state (fighting on which stage, the countdown, the READY
clock), the leader's FIGHT (both READY; FIGHTING while a call is on),
READY -- the first two's alone (Mary); one who goes back to wait is
not ready any more. Middle, STAGE: the picture (debug_menu.c
`stage_room_thumb`, STAGE SELECT's pictures -- the CS_BG sheets and the
launcher's `aditional textures/stages`), arrows to its sides, SEE ALL (a
window with the fourteen) and VOTE in a vote, CHOOSE STAGE for the leader;
the rules; OPTIONS (a window) and LEAVE. Right, WAITING: the rest of the
line, then those out of it (OUT), four banners and "AND n MORE"; under
them the leader's actions for the player chosen (TO FIGHT -- up to the
second place --, up, down, OUT OF / INTO LINE, KICK, MAKE LEADER) or a
player's own (JOIN / LEAVE LINE, UP / DOWN, ASK TO PASS). BACK leaves the
lobby, to LOBBIES. A window (OPTIONS, the stages, a request) hides the
columns under it: the banners' fighters are drawn last of all and came
out over it.

**The options** (lobby attribute `room`, `lobby_queue.h` `lq_opts`, text
`o1;a0;s0;l1;n0;e0;p0;j0;c1;t0`), the leader's; the others see them:

| Option | Values |
|---|---|
| MODE | 1 VS 1 (the same two again) / ROTATION |
| AFTER A FIGHT | WINNER STAYS (the loser to the back) / BOTH ROTATE |
| MAX STREAK | NO LIMIT / 2 / 3 / 5 wins in a row, then the winner to the back too |
| THE LINE | LEADER ONLY / IN AND OUT / FREE (also up and down) |
| NEXT FIGHT | BY HAND (the leader's FIGHT) / BY ITSELF (5 s once the first two are ready) |
| STAGE | IN THE FIGHT (the host's STAGE SELECT, or drawn) / THE LEADER / A VOTE / THE FIGHTERS / THE LOSER / AT RANDOM |
| ASK TO PASS | ALLOWED / NO |
| TIME TO BE READY | NO LIMIT / 10 / 20 / 30 s; one of the first two not ready in time goes to the back |
| JOINING | FREE / ON REQUEST |

With the KEY, PUBLIC / PRIVATE, INVITE, EDIT RULES and DISSOLVE (pressed
twice; EOS closes the lobby, everyone told THE LOBBY WAS CLOSED).

**The line** (lobby attribute `q`, `<streak>|<call counted>|ids|ids
out|<last loser>|ids asking`, `lq_line`): the first two fight, the first
hosting (player one with HOST ADVANTAGE ON). Who comes in goes to its
back -- or, JOINING ON REQUEST, waits: the leader sees a window with
ACCEPT / REJECT (REJECT kicks them), the one waiting a notice. A fight's
end turns it by the options; a draw sends both to the back in ROTATION.
A player's requests (member attribute `want`, `<n>:in|out|up|down|pass|cede:<id>`)
are done by the leader's game when the options allow them. ASK TO PASS:
one waiting asks; each of the two about to fight sees a window, GIVE IT
(their places swapped) or NO. Both of the two must be READY for a
fight, the leader too.

**The stage** (`lq_stage`): the leader's game picks it when it calls
(A VOTE: the most votes, a tie drawn; THE FIGHTERS: both the same, else
one of their two drawn; THE LOSER: the last loser's vote, the first fight
drawn; member attribute `vote`) and the call carries it (`go`,
`<n>:<A>:<B>:<stage>`). Both fighters set it for the fight
(`rules_set_room_level`), and it rides in rollback's hello too
(RB_VERSION 3) -- the one called to host could be connected before its
lobby told it the call, and opened STAGE SELECT for a stage the room had
chosen (Mary saw it). STAGE SELECT stays shut then.

**A fight's end**: GameCode.c tells FrontEnd.c `PortLobbyFightOver` who
took it; back in the room each fighter writes `res`
(`<call>:<W|L|D|X><series over>`) and its own `wins`. The leader turns the
line once both told it (or left) and keeps the call's number in the line,
so a new leader does not count it twice. A series (FIGHTS best of 3 / 5)
not over: the same two again by themselves (a rematch). A call that never
became a fight (45 s in the room, not connected) tells X, and one of the
two leaving the lobby ends the call at once, so the room does not show it
FIGHTING for good. The other side leaving first after a fight
that ended is not CONNECTION LOST.

**The engine's fixes found on the way** (each a port line, marked):

- **A tie on time** (GameCode.c, the HUD's clock): the binary started no
  summary when the clock ran out with both health bars equal, and the
  fight stood still on a 0 for good (Mary saw it: one round, 30 s, nobody
  hit). The round goes to nobody: the next one, or -- no round left -- a
  drawn fight, which ends as a lost one does but counted for nobody
  (online and in a local versus).
- **ROUNDS 1** is played as the binary's one-round kode (0x13) is:
  WinsNeeded stays 2 and both start a round up, in GameCode.c and in the
  engine's tallies (`H`), so round 1 is the final round with FINISH HIM,
  and the match ends there. With WinsNeeded 1 the engine, which ends a
  match at two round wins (other.c `t_play3`), stood still after it (Mary).
  The coins do not show the round given. ROUNDS 5: the engine ends at
  three (other.c `port_match_wins`), not two.

Test aids: `UMK3_LOBBY_TEST=host` with `UMK3_LOBBY_ROOM=<options text>`,
`UMK3_LOBBY_MAX=<players>` (makes the lobby, is ready, calls the first two
once that many are in), `UMK3_LOBBY_AUTOACCEPT=<s>` (lets one asking in
after that long); `UMK3_LOBBY_VOTE=<0..13>`; and in an online select screen
`UMK3_LOBBY_TEST` picks a fighter when nobody has in 15 s (counted again
each time; left alone once a player moves the choice). `tests/lobby_queue_test.c`
(ctest `lobby_queue`) covers the line, the options, the stage, asking.

Tested with three copies of the game on one PC (ANA the leader, BETO and
CARLA by the key; `UMK3_LOBBY_TEST`, no keys or taps sent), 2026-11-12/13,
Mary watching and playing in the windows:

- the page: the three columns, the top, the stage's picture, the windows
  (screenshots);
- 1 VS 1 / ROTATION, NEXT FIGHT BY ITSELF: ANA vs BETO called by itself,
  CARLA waiting; a draw on time sent both to the back; a fight won (Mary
  played it) turned the line -- the winner stayed, the loser to the back,
  the next call ANA vs CARLA;
- the stage: A VOTE (BETO and CARLA voted the same) -- THE GRAVEYARD,
  level 2, on both; THE LEADER -- THE STREET, level 5, on both, the host
  told it by the guest's hello and no STAGE SELECT;
- the leader's game closed: it left the lobby at once ("left on closing"),
  EOS made BETO the leader, the room went on.

Seen wrong and fixed on the way: READY never reached the others (the
member attributes' read reused one buffer); the select screen locked
after the first fight (pressedPlay left at 1, the summary skipped); the
winner of a one-round fight stood still (fixed as kode 0x13, above); a tie
on time stood still; the host opened STAGE SELECT for the room's stage;
the loser saw CONNECTION LOST after a fight that ended; a call whose
fighter left showed FIGHTING for good (the call is over at once now; CALL
IT OFF is gone); the test aid picked the fighter for a player.

**Known problem, first to look at:** in one test the second fight of a
session -- BETO, who had fought the first, against CARLA -- counted
desyncs (23 by its end). Every first fight of a session had none. Two
fights in one game's run had not been tried before this stage (each
earlier test started the games anew). Something of the first fight is
left in the state rollback hashes; not found yet.

**Closed (2026-12-04).** 23 desyncs is every hash of a 23-second fight
differing from the first second on: the mark of `FrameCompensation`
(GameCode.c), the engine's step accumulator, which the binary never resets
and which the 2026-11-19 fix sets to 0 at each online fight's first frame
(rollback.c `start()`). That fix had been checked with time-outs only. Now
in the case first seen, with inputs (`UMK3_RB_MASH`) and the select screen
picked by the test aid: three copies in a ROTATION room (`o1;a0;n1;e1;p4`),
B and C taking turns against the host, each coming in after waiting a
fight out -- 11 fights, 0 desyncs on all three, each fight ending on the
same frame on both sides; two copies in 1 VS 1, 7 fights in a row with
other fighters each time, rollbacks up to 7 deep, 0 desyncs. The fights
were time-outs or near (TIME 30); not yet between two machines.

Seen since (2026-12-04, two copies, scripted inputs): ROUNDS 1's FINISH HIM
on the same frame on both, a series' rematch by itself (and a series that
skipped a fight, fixed: rules_series_won counts once a fight, not by the
fade).

Not seen: ROUNDS 1's FINISH HIM since it is played as kode 0x13, a
series' rematch, the READY clock running out, ASK TO PASS answered,
JOINING ON REQUEST's window in play, MAX STREAK, more than three players.

## QUICK MATCH (stage 5, 2026-12-04)

A quick match is an ordinary lobby with the attribute `qm` (mp_eos.c
`mplobby_set_quick`, `mplobby_search_quick`): its value is `n<RB_VERSION>`,
so only games whose hellos would agree meet; it is private (`priv` 1, never
in LOBBIES' list); two players; the rules searched for and written are QUICK MATCH's own
(`PortQuickDraft`: the preset `rules_default`, or the player's through
EDIT RULES, the rules window; DEFAULT puts the preset back), and the search
filters on them, so only the same rules meet. Its
room: NEXT FIGHT BY ITSELF, the stage drawn, the line the leader's, no
passing (lobby_queue.h's options). FrontEnd.c's `PortQuick*`:

- FIND OPPONENT searches; the first quick lobby with a free place is
  joined (a full or gone one: search again, three times), else one is made
  and the game waits on QUICK MATCH's page (the clock, CANCEL).
- Waiting alone, it searches every 4 s: two games that opened theirs at the
  same moment would wait for ever, so the one whose lobby id sorts after the
  other's leaves it and joins the other's.
- Two in: both READY, the room's page; the room calls the fight 5 s later.
- After the fight (PortOnlineBackToLobby) READY is off in a quick lobby,
  so the rematch is READY again; if the opponent left, the game leaves the
  lobby and is back on QUICK MATCH ("YOUR OPPONENT LEFT").

Test aid: `UMK3_QUICK_TEST=1` presses FIND OPPONENT once (with
`UMK3_SCREEN=online`). Checked with two copies on one PC (the second with
`UMK3_EOS_NEW_DEVICE=1`, `UMK3_PROFILES=profiles_j.ini` and an absolute
`UMK3_SAVE_DIR` -- a relative one makes EOS_Platform_Create fail): A opened
one and waited, B joined it, the fight was called on THE GRAVEYARD and the
two connected; B closed, A went back to QUICK MATCH and opened another. Not
seen: a whole fight's end and the rematch, the two-at-once switch, two
machines.

## PARTY (stage 6, 2026-12-04)

A party is a private lobby made by CREATE PARTY (FrontEnd.c `PortParty*`;
no new EOS attribute): `priv` 1, MPLOBBY_MAX_MEMBERS players, the name
"PARTY OF <name>", the rules the PARTY page's (`PortPartyDraft`: the preset
or the leader's through EDIT / DEFAULT). Its room: ROTATION, the line moved
by the leader alone, NEXT FIGHT called by the leader, the stage the
leader's, no passing, nobody asking in (only those invited know it). The
PARTY page: the player as LEADER, up to two invites received (JOIN, X),
CREATE PARTY; right, the friends (PROFILE's list, six a page) with INVITE:
not in a lobby, the party is made first and the invites are queued, sent
one by one once in it (`PortPartyTick`, mplobby_invite's lookup: their
ONLINE screen must be open). The room's page does the rest, its INVITE
too.

Not done: a party that moves together into another lobby or QUICK MATCH
(EOS lobbies are one at a time here), the friends' presence (who is
online) -- both wait for the server the decisions put off.

Test aid: `UMK3_PARTY_TEST=<player code>` makes a party and invites that
code; `UMK3_PARTY_TEST=accept` joins the first invite received. Checked
with two copies on one PC (the one with the plain device first, `accept`;
the second with `UMK3_EOS_NEW_DEVICE=1`, `profiles_j.ini`, an absolute save
folder, inviting the first's code -- started the other way round both got
the same EOS user): the invite came, the guest joined, the room showed
PARTY OF PLAYER, private, 2/8, ROTATION, the leader's stage and call.
A fight called by the leader in the party (2026-12-04, the aid now readies
both and calls it): on the leader's stage, SCORPION'S LAIR, to its end, 0
desyncs, the same last frame on both.

## TAG TEAM and SIMUL online (2026-12-04)

The rules block has a MODE (online_rules.h `mode`, "g1" TAG TEAM, "g2"
SIMUL, nothing for 1 VS 1, so a 1 VS 1 block reads as before); the rules
window shows it in a lobby (debug_menu.c VR_MODE). On the online select
screen (FrontEnd.c FE_Task_Multiplayer_Character_Select) the first cell is
the binary's own pick, the next the partner (`PortNetPartner[0]`), sent as
packet 27 (`PORT_PKT_PARTNER`, limeMPGameSpecific.c) with every character
packet; PLAY waits for both partners. `PortOnlineTeams` sets PortTag,
PortSimul and the teams: the select screen's layout there, the fight's at
the VERSUS screen and after the gate (rb_local_p1, so a drawn side takes
its partner with it); a 1 VS 1 online fight turns TAG TEAM off. The fight
code's `PortTag && GameMode == 6` gates take GameMode 1 too. Spectators get
the partners after the rules in SP_SETUP (`rb_watch_partners`). Online,
tag_regen and tag_time_team are their defaults, and RoundParam's CPU
difficulty and ladder (0x0c, 0x14) mk3_init's -- they came from each
machine's Destiny, and SIMUL's CPU partners parted the fights at frame 120
(UMK3_RB_DUMP).

Found on the way, for every TAG TEAM fight: a time-out went to
t_player_N_won, a knock-out's way -- the loser fell with health, the fight
stood for good (Mary saw it, with the fallen fighter's textures garbled).
It is the engine's own time-out now, `tag_timeout_bars` setting the two
bars so its comparison names the team with more health.

Checked with two copies on one PC: TAG TEAM, best of 3 rounds of 30 s, a
series of 3, five fights with time-outs both ways, 0 desyncs, each fight
ending on the same frame; SIMUL, four fights, 0 desyncs. Not seen: two
machines, a human partner in SIMUL (the CPU's, as locally).

## The phases: the checklist (2026-11-13)

| Stage | What | State |
|---|---|---|
| 1 | Rules block (`online_rules.c`), local versus's VS RULES | done, played by Mary |
| 2 | EOS lobby core (`mp_eos.c` `mplobby_*`) | done, probes against the service |
| 3 | LOBBIES in the ONLINE screen: list, CREATE LOBBY, invites | done (0.4.6) |
| 4 | Rules checked in HELLO, HOST ADVANTAGE OFF's draw | done (#215) |
| 4b | The room: its page, 1 VS 1 / ROTATION, the line, the stage, joining, READY clock, DISSOLVE / MAKE LEADER | done; partly seen in play by Mary; the second fight's desyncs closed (2026-12-04, see "Known problem" below) |
| 4b | Engine: a tie on time, ROUNDS 1 as kode 0x13, ROUNDS 5 at three | done; ROUNDS 1's FINISH HIM to be seen in play |
| 4c | Spectators: the room watches the fight live (replays, rollback) | done: WATCH in the room, the host streams confirmed inputs, rollback.c runs them; tested with three copies on one PC |
| 5 | QUICK MATCH: FIND OPPONENT, join or open a quick lobby, the fight by itself | done (2026-12-04), see "QUICK MATCH" below; two copies on one PC |
| 6 | PARTY: a private room of friends, the leader's; INVITE from the friends list | done (2026-12-04), see "PARTY" below; two copies on one PC |
| 7 | Tests on two machines, every rule, desyncs 0 | partly: one PC, two and three copies |
| 8 | TAG TEAM and SIMUL online: the rules' MODE, two picks a player | done (2026-12-04), see "TAG TEAM and SIMUL online" below; two copies on one PC |

Within 4b, not seen yet in play: a ROUNDS 1 fight won by a KO (FINISH
HIM, then the room), a series' rematch, the READY clock running out, ASK
TO PASS answered, MAX STREAK reached, a leader promoted mid-room, the room
with more than three players.
