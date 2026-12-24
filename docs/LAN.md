# LAN MULTIPLAYER

PLAY > LAN MULTIPLAYER is the ONLINE screen over the local network, with no
accounts. It is **port code, not code from the binary**: the iPhone game's
MULTIPLAYER was a Bluetooth lobby (`FE_Task_Multiplayer`, still in
`FrontEnd.c`, no longer reached from the PLAY menu).

## What it has

Everything ONLINE has that does not need an account:

| ONLINE | LAN |
|---|---|
| HOME: find a player by their code | HOME: the players on the network, FIGHT each; CONNECT BY IP |
| PROFILE: MY PROFILE, MY RECORD, FRIENDS, requests | MY PROFILE, MY RECORD (the profile is local; no friends, no requests) |
| LOBBIES (public, private by key, the room, the line, votes, kick, promote) | the same |
| QUICK MATCH | the same, among the games on the network |
| PARTY (invite friends) | the same, inviting the players on the network |
| KING OF THE HILL | the same |
| rules, TAG TEAM, SIMUL, rollback, spectators | the same |

A player is their profile (`profiles.c`): its name, code and look. Nobody
logs in. The fights count in MY RECORD as online ones do.

## How it works

- `src/runtime/mp_lan.c` answers every `mpeos_*` and `mplobby_*` call of
  `mp_eos.h` while LAN is on (`mponline_set_lan`); `mp_eos.c`'s own functions
  are renamed `eos_*` (`mp_eos_rename.h`) and answer otherwise. So
  `FrontEnd.c`'s ONLINE screen, `mp_net.c`'s link and `rollback.c` run
  unchanged; the screen only hides what needs an account (`PortLan`).
- A game's "user" (what EOS's product user id was) is a random id made at
  start, eight hex digits.
- UDP ports **27580-27595** (`mp_net.c`'s own stay 27560-27575): the first
  free one, so several games run on one PC.
- Each game sends a BEACON once a second (code, name, look, lobby) to
  127.0.0.1 on all sixteen ports, to 255.255.255.255 and to **every network
  adapter's own broadcast address** -- Windows sends 255.255.255.255 down one
  adapter only, so Radmin VPN's 26.255.255.255 needs its own.
- **CONNECT BY IP**: an address typed on HOME gets every beacon too (all
  sixteen ports), for networks that drop broadcasts (Hamachi often does). A
  game heard from an address outside its own networks answers there as well,
  so one side typing is enough. The typed ones are kept in `lan_hosts.txt`
  beside the game.
- Lobbies live in their owner's game: it advertises them once a second,
  takes the joins (a JOIN goes to everyone; only the owner answers), and sends
  each member the lobby's attributes (INFO) and every member's (MEMBER) on
  each change and once a second. A member sends its own to the owner. Not
  heard for 10 s: a member is dropped, an owner ends the lobby
  (`MPLOBBY_EV_CLOSED`). An owner who leaves with others in it hands the
  lobby to the next member (PROMOTE), as EOS's host migration did.
- The fight itself is `mp_net.c`'s link: its datagrams travel as LAN
  datagrams (kind P2P) to the other game's id, exactly as they travel over
  EOS P2P online.

## Testing on one PC

Two games from one folder, the second with its own profile and save:

```
UMK3_SKIP_INTRO=1 UMK3_LAN_OPEN=1 UMK3_LOBBY_TEST=host  umk3-game64.exe
UMK3_SKIP_INTRO=1 UMK3_LAN_OPEN=1 UMK3_LOBBY_TEST=join  UMK3_PROFILES=profiles_j.ini UMK3_SAVE_DIR=save_j  umk3-game64.exe
```

`UMK3_LAN_OPEN=1` opens the LAN screen from the main menu by itself. The
other test aids of ONLINE (`UMK3_QUICK_TEST`, `UMK3_PARTY_TEST`,
`UMK3_KOTH_TEST`, `UMK3_ONLINE_FIND`, `UMK3_RB_MASH`, `UMK3_NET_LOSS`...)
work the same over LAN. The log's lines start with `lan:`.

The code was written by Claude Code (Anthropic) under Mary's direction; see
[AI-DISCLOSURE.md](AI-DISCLOSURE.md).
