# Online play: how it works

The iPhone game could only play over Bluetooth, through Apple's GameKit.
Everything here is port code (`Port, not in the binary`). The game's own
multiplayer packets (`src/decomp/gamecode/limeMPGameSpecific.c`, decompiled)
are kept. What changed is what carries them, how the fight stays in step,
and the screens around it.

State at 0.7.6 beta. This was the last online update before a hiatus.
Everything listed here is built and was checked with two or three copies of
the game on one PC. **A match between two different machines has not been
played yet.**

## The layers

| Layer | File | What it does |
|---|---|---|
| Session | `src/runtime/mp_net.c` | Replaces GameKit's `GKSession`. Same wire format as the original: a 4-byte big-endian type, then the payload. UDP has no delivery guarantee, so reliable packets carry a sequence number, are acknowledged, sent again until acknowledged and delivered in order. LAN discovery broadcasts on UDP ports 27560-27575, to `255.255.255.255` and to every adapter's broadcast address, so virtual LANs (Radmin VPN) work too. |
| Internet | `src/runtime/mp_eos.c` | Epic Online Services. The SDK is loaded when the game runs, so the game starts without it. Login is anonymous, with the device id EOS keeps for the computer, so no Epic account is needed. Lobbies are the directory; the packets travel as EOS P2P datagrams, which cross NATs (Epic's relays when needed), so there are no ports to open. Without the SDK at build time every call reports "off" and online works on the local network only. |
| Fight sync | `src/runtime/rollback.c` | Rollback netcode (below). |
| Rules | `src/runtime/online_rules.c` | A lobby's rules block: best of 1/3/5 rounds, a series of 1/3/5 fights, time (0/30/60/99), kodes, KOMBO SLIDE, host advantage, mode (1 VS 1, TAG TEAM, SIMUL). |
| Rooms | `src/runtime/lobby_queue.c` | The line of players in a room and how it turns: winner stays, rotation, streaks, how the stage is picked, auto-start, ready timers. |
| Profile | `src/runtime/profiles.c`, `launcher/app/lib/profiles.js` | One profile per installation in `profiles.ini`: a permanent id (60 random bits as twelve base-32 digits), name, icon and banner. Shared between the game and the launcher. |
| Account (optional) | `launcher/app/lib/account.js` | Cloud progress, friends and the game's leaderboards, through a server that is not public. Without an account the player is a GUEST and still plays online. |
| Screens | `src/decomp/gamecode/FrontEnd.c` (port sections), `src/runtime/online_ui.c` | The ONLINE screen and the badges during a match. |

## Rollback

The original network fight is host-authoritative: the host runs the engine
with both sticks and streams the sprite lists, and the guest only draws them,
feeling the whole round trip on every press. The port runs the fight on both
machines from the same inputs, and only the inputs travel:

- Each frame, the local input (the stick and seven buttons, 11 bits) is
  scheduled a few frames ahead (the input delay) and sent with every input
  the other side has not acknowledged yet.
- The delay follows the measured round trip, one frame at a time.
- If the remote input for a frame has not arrived, the last one received is
  used. When the real one arrives and differs, the game state goes back to
  the snapshot taken before that frame, and the frames since are run again,
  silently and without drawing.
- A side too far ahead waits, so both stay within the rollback window.
- A fight ends only on a frame where both inputs are confirmed.
- Once a second each side sends a hash of a confirmed frame (sprites,
  health, positions). A mismatch is a desync and is written to the log.

Snapshots come from `savestate.c`: the game's own sections and heap, minus
what belongs to the machine and the 60 MB of loaded characters.
`UMK3_NETCODE=classic` turns rollback off and falls back to the original
host-authoritative scheme.

Before an online fight both games exchange a hello: the netcode version, the
button layout, rollback or classic, and the rules as text. If anything
differs, both refuse the fight, go back to the ONLINE screen and show why.
Online fights always use the game's own data; mods supply only models and
textures.

**Spectators** ask the host and run the same fight from the inputs.

## The ONLINE screen

Its look follows Mary's concepts (MK Deception and Armageddon): stone, aged
gold, bronze and black steel. All of it is drawn in the game's own renderer
with materials made in memory; nothing is loaded from a file.

- **HOME** and **PROFILE**: the Player Banner (name, fighter, gradient, the
  banner's stage), MY RECORD (fights, wins, losses, draws, streaks, the most
  used fighter, KING OF THE HILL plaques), friends and friend requests.
- **LOBBIES**: search, filters (ALL, AVAILABLE, MY RULES, MY FRIENDS'), mode
  and order. CREATE LOBBY sets the name, visibility, player count, a key
  and the rules. A lobby opens its own room page: 1 VS 1 or ROTATION, a line
  the leader orders, the stage picked by the leader, a vote, the fighters or
  the loser, fights until the room is closed.
- **KING OF THE HILL**: the winner stays, with the crown and streak, NEW
  CHALLENGER, the scoreboard and respect votes from the spectators.
- **QUICK MATCH**: joins an open match with the same netcode version and
  rules, or opens one and waits; the fight starts by itself.
- **PARTY**: a private room for up to 8 friends, where the leader calls each
  fight.
- TAG TEAM and SIMUL can be a lobby's mode: each player picks two fighters.

## Testing aids

| Variable | Effect |
|---|---|
| `UMK3_NET_LAG`, `UMK3_NET_JITTER`, `UMK3_NET_LOSS` | Simulate a bad connection (used for the 120 ms / 10% loss checks) |
| `UMK3_RB_DELAY` | Fix the input delay |
| `UMK3_RB_MASH=<seed>` | Play one side's input automatically |
| `UMK3_RB_SYNCTEST=1` | Run every frame twice from the same snapshot and log, by name, every memory word that differs (Windows) |
| `UMK3_RB_DUMP=<frame>` | Two games on one PC stop at that frame, dump their state and compare it word by word |
| `UMK3_EOS_NEW_DEVICE=1` with its own `UMK3_SAVE_DIR` | Run a second copy on the same PC as a different player |
| `UMK3_LOBBY_TEST`, `UMK3_PARTY_TEST` | Script a lobby or a party end to end |

`tests/eos_lobby_probe.c` checks the EOS lobby calls alone;
`tests/online_rules_test.c` and `tests/lobby_queue_test.c` cover the rules
block and the room's line.

## Pending, after the hiatus

- A match between two different machines.
- KING OF THE HILL on one PC (several players taking turns).
- A friend's online state and statistics, and the banner's stage in friends'
  lists (both need fields the account server does not have yet).
- SIMUL with a human partner.
