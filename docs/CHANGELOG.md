# Changelog

Release history for the native PC port of *Ultimate Mortal Kombat 3* (iOS 1.2.59).

---

Newest first. Each release says what was added or fixed and whether the
tester (Mary) has played it yet. The technical detail of every change -- the
binary addresses, the checks run -- is in [PROGRESS.md](PROGRESS.md).

## Unreleased

Not played by Mary yet; checked in scripted runs.

- **EXTRAS** in GOLD's main menu: **KOMBATANTS**, every fighter with the story and the ending the game tells, before Kahn's Kave; and the fatality practice, moved from VERSUS.
- **Controls as an arcade panel**: a stick and round buttons with their keys. Always for the keyboard; for a pad, Y (or O) changes between it and the pad in 3D.
- **SCISLAC BUSOREZ** with HD models: relief, highlights, reflections and deeper shadows, as the main menu's stage.
- **HD models:** the feet stay on the floor in the basic punches and kicks.
- **Rain** reacts when he is grabbed or thrown, as by Jax (GOLD and iOS Legacy).

## 1.0.1 (2027-01-01)

Not played by Mary yet; checked in scripted runs.

- **Character select (GOLD):** the fighters no longer come in twisted. They stood in a wrong pose until the animation's history filled, and the two HD fighters shared one record of their movement.
- **White dot over the HD models:** a broken pixel that the bloom spread. The shader no longer lets one out.
- **SCISLAC BUSOREZ:** new light with the HD models: violet from the vortex on fighters and floor, blue rock, shadows at their feet. With the original models it is as it was.
- **Classic Sub-Zero HD:** stands where the original does, not far behind, and keeps his front hand up in his stance, walk and jumps.
- STAGE SELECT in GOLD and iOS Legacy shows every stage's picture; eleven of them were a card with the name.

## 1.0.0 (2027-01-01)

Out of beta. Built and checked in scripted runs; Mary has not played all of it yet.

- **GOLD**, the new version in Godot: its own START, main menu over The Rooftop, options, pause and moves list, towers, life bars and GAME OVER; VERSUS for two or against the CPU with its difficulty and rules; training and fatality practice; a new photo mode; the pads in 3D.
- **iOS Legacy** opens from the same first screen with no loading screen or fade, and loads faster.
- **Rain and Noob Saibot**, in both: specials, fatalities, animalities, babalities, friendships and win poses of their own.
- **In the Windows download**: PLAY GOLD / LEGACY in the launcher, with nothing else to install. Legacy is compiled from the player's .ipa the first time.
- **HD models from a file**: GOLD > HD MODELS > INSTALL FROM A FILE takes a .zip or .rar of the player's. None is included or linked, and a model of another game shows only with that game installed.
- Rain's and Noob Saibot's effects in the download are drawn by the project; Rain's colours and the arcade machine's pictures are made from the player's own copy.
- The SEGA Dreamcast pad's 3D model is not included.

## Godot version, 2026-12-25

- A first screen to choose the version: Ultimate Mortal Kombat 3, or iOS Legacy, a game of its own with the original select screen. Each keeps its settings.
- No loading screens; in Arcade the tower hides the next fight's load.
- HD skins no longer pile up in video memory over a long session.

- F4 changes between the HD and the original models in a fight.
- HD models: heads up for bearded Sub-Zero, Kabal and Nightwolf; no sliding walk
  for the last two; Shao Kahn, Kabal and Nightwolf as tall as the originals; the
  CPU's Stryker in Endurance; Shao Kahn's own model in his death.
- The original Shao Kahn has a second palette, no longer grey.
- MORE GAMES, in the main menu, goes back to the choice of version.
- All of this built, not played yet.

## The launcher and the Godot version, in 1.0.0

- **Godot version** (PLAY > PLAY IN GODOT): the game inside Godot Engine 4.8, a
  version apart with its own mods, saves and settings, copied from yours the
  first time. It asks for the `.ipa` once and compiles nothing. The HD menu and
  loading pictures, the portraits and Essentials are part of it. No RTX,
  displacement or DLSS 5 there yet. Mary's first run: it lagged badly.
- **Godot version, speed:** 60 frames a second with HD MODELS and every light on
  (about 41 before): the graphics card places the shadows and nothing waits for
  it. Fights load in half the time, without the half-second stops of the intro,
  and closing the game no longer crashes. Same picture. Not played yet.
- **HD MODELS** (GRAPHICS): models from another Mortal Kombat in place of the
  fighters' default look, and IMPORT FOLDER for a PS Vita copy. No model can be
  made from it yet, so the switch stays off (docs/mods/HD-MODELS.md). Not played yet.
- **REPLACE MODEL:** a `.bones.txt` beside a model maps a skeleton whose bone
  names are not recognised. PSK and PSKX files (UE Viewer) can be opened, with
  their skeleton and weights.

## 0.8.6 beta (2026-12-24)

- **Palettes:** each fighter keeps the one picked for him, by side, while the
  game is open: another fighter no longer starts in the last one's, and TAG
  TEAM's partner no longer goes back to his default (not played yet in TAG TEAM).
- **Custom palettes:** Kung Lao's whole trousers and all of Sonya's hair are
  recoloured (both seen in a fight).
- **Pause button:** a press during a fade or another tap is kept, and RESUME is
  reached on 16:9. Checked opening and closing it in training and a fight; a
  press during a fade was not.
- **Jade's Desert:** less bloom (`bloom=` in a stage's lighting file).
- **TAG TEAM's moves list:** with 5 buttons, PUNCH + KICK is the switch only;
  the partner is called with his own button.
- **Online:** 0.8.6 and 0.8.5 can fight each other.

## 0.8.5 beta (2026-12-24)

Built and checked in the code and against the binary; not played yet:

- **TAG TEAM:** a partner who came in for Shang Tsung turned into him, with
  the wrong textures or invisible; each side now always shows the fighter
  who is in. Shang Tsung's forms are drawn right on both sides.
- **A round lost on time by player one never ended**, in any mode: fixed. In
  TAG TEAM the round goes to the team with more health.
- **Shang Tsung as player one** wears the copied fighter's own textures, as in
  the original.
- **Online:** 0.8.5 does not fight 0.8.4; both players need the same version.

## 0.8.4 beta (2026-12-24)

- **Christmas hat** (xmas_hat.c, the model in ESSENTIALS 1.4): on or off and
  its cloth's colour in EXTRAS > PALETAS PERSONALIZADAS > GORRO; everybody
  wears it on December 24 and 25. SETTINGS > GAME > CHRISTMAS HAT: off, on, or
  only at Christmas (`xmas_hat=`). Fitted to the head bone, one place a
  fighter, 13 of them set by Mary in her own editor, the rest automatic.
  Worn in the intros too. Kung Lao takes it off and throws it in place of
  his own hat.
- **LAN MULTIPLAYER** (PLAY's second button; mp_lan.c, [LAN.md](LAN.md)): the
  ONLINE screen over the local network with no accounts -- the players on the
  network, CONNECT BY IP (Radmin VPN, Hamachi), lobbies, QUICK MATCH, PARTY,
  KING OF THE HILL. Two PCs on one network whose games took the same port now
  hear each other. Not yet played between two PCs.
- **TAG TEAM and SIMUL:** the OUTFIT and COLOR lists act on the partner once
  he is picked; select screen, VERSUS screen and fight draw him in it, a copy
  for each side when both teams have the same partner. Online too.
- **Online looks:** custom palettes, skins, the hat and the partners' looks
  sent to the other side and to spectators.
- **Select screen portraits:** the background after the fighter's main
  colour; a fighter not unlocked is his silhouette under a padlock.
- **Noob Saibot's skins:** up to four colour parts, SAME COLOUR ON ALL, custom
  palettes listed under the skin they were made on; the Teleport Slam face to
  face again; the new T-poses.
- **Online:** outfit and palette picks, the OK / BACK buttons, and the
  guest's keys when the two sides had a different button count (Stryker's
  punch and low kick).
- **VS and TAG TEAM select:** the CPU's level is smaller and in the middle,
  over OK and BACK, where it covers neither the outfits nor the colours.
- **Settings, in the game and in the launcher:** laid out again by blocks, a
  setting a row, its value in a column of its own; what the chosen one does in
  a line at the foot; BACK and QUIT always in sight; on / off settings are a
  switch. The launcher follows the game's categories and gains the Christmas
  hat.
- **Launcher:** the .ipa chosen once is remembered by the next version, in
  whatever folder it is unpacked.
- **Debug menu:** outfits and custom palettes for its fights, TAG TEAM and
  SIMUL as modes and rows of their own, the port's screens, the hidden
  fighters shown locked, the hat.
- **Linux:** the link error `undefined symbol: glGetTexLevelParameteriv`
  ([#318](https://github.com/MaryNCRT/Ultimate-Mortal-Kombat-3-iOS-Decompiled/issues/318)).

## 0.8.3 beta (2026-12-18)

- **EXTRAS > PALETAS PERSONALIZADAS** (Mary, after MK4's CUSTOMIZE): a
  studio of its own -- the fighter in his stance on a stage, the hue,
  INTENSITY and ADVANCED (light, saturation) for each part, a photo; the
  palettes listed with their photos; picked under COLOR > PERSONALIZADA.
  Two parts for Kabal, Kung Lao, Liu Kang, Kitana, Mileena, Jade, Sindel
  (her hair's own sheet) and Sonya (palettes.ini masks). A SKIN list and the
  palette to start from (his colours, a skin's). Noob Saibot and his skins.
  Recolouring kept light while the colour moves. Not sent online yet.
- **Rain (26)** on the roster, not finished: a note says so on the select
  screen. Every per-fighter table grown to 27; lobby protocol 4.
- **Select screen**: MKX-style rows with the launcher's portraits.
- **Noob Saibot**: the Teleport Slam takes the opponent from behind; his
  kombos' middle hits without push.

## 0.8.2 beta (2026-12-17)

Fixes from Mary's tests and the online logs on the server. Mary has not
played this package yet.

- **Noob Saibot's strikes and kombos sometimes missing**: the DISABLER's
  curse (whoever carries it misses every strike) could fall on Noob himself
  -- the thrower's side was read from the cloud's draw, and MUGEN's second
  cloud sent it back to him -- and could last into later rounds and fights.
  The thrower's side now comes from the projectile; a second cloud renews it
  on the victim; every round starts with no curse (logic/port_noob.c,
  Particles.c, mk3.c `mk3_init`).
- **Compiled from zero**: the launcher's `CLEAN_EPOCH` (lib/build.js) empties
  build/ once, so this update compiles the whole game again on every machine.
- **A crash as a watched online fight ended** (crash report on the server):
  game_main.c printed `CharacterNames[-1 % 26]`; `char_name()` now.
- **Friends' fights in the PROFILE record**: fights from a friend's invite
  (no lobby) were not recorded or logged; now kind `PM_FRIEND`, a FRIENDS
  plaque in MY RECORD, and counted in the online logs.

## 0.8.1 beta (2026-12-12)

- **ESSENTIALS updates itself** (Mary): the launcher, at every start once the
  game is compiled and ESSENTIAL MODS is on, brings each essential mod of the
  MOD HUB up to its version (main.js `autoEssentials`, hub.js `essentials`).
  The first start after an update is one of them, so a new game version gets
  the ESSENTIALS it needs without a COMPILE.
- **The patrons list** (Mary: bigger and visible, covering nothing): a tall
  column down the menu's free left side, larger names, a long name on two
  lines instead of cut (components/PatronsCorner.svelte). Seen in a launcher
  capture at 1920x1080.
- **Noob Saibot LIGHT BLACK** (ESSENTIALS 1.3.1, Mary: pieces parting, an
  awful front foot): the arms' tops go further with the torso and the
  shoulder and hip seams meet half-way in weights; the boots take MK4's shape
  (the same mesh) under LIGHT BLACK's own picture (tools/mods/gold_skin.py
  `top_blend`, `seam_weld`, `mesh_like`). Checked offline and in a muted
  fight; Mary has not seen it yet.

## 0.8.0 beta (2026-12-12)

A large update: **Noob Saibot**, the port's first added fighter, is part of
the game. Mary has played his moves, fatalities and skins in her test build
as they were made; this package itself has not been played yet.

- **Noob Saibot on the roster**, always, online too (lobby protocol 3, so
  builds without him never meet builds with him); the switch is gone from
  the settings and the launcher's PLAY page.
- **His own moves**, after the MUGEN character and Mortal Kombat Trilogy
  HD: DISABLER, SHADOW THROW, TELEPORT SLAM; his kombos; FATALITY 1 (the
  Teleport Slams) and FATALITY 2 (the Storm Cloud). The trainer and the
  launcher's CHARACTER EDITOR list them.
- **His biography and ending**, the announcer saying his name and his
  "wins", colours 3 to 6, his idle, and his crouch on the floor (he floated:
  Scorpion's crouch frames on his skeleton).
- **Three MK Gold outfits** in the SKIN box: MK4, LIGHT BLACK and WHITE
  HOOD (tools/mods/gold_skin.py, docs/mods/MULTI-TEXTURE-SKINS.md).
- **ESSENTIALS 1.3 is required**: Noob's sounds, texts, colours, the
  Disabler's sprites and the three outfits are in it, not in res/. Mods can
  now hold skins in sub-folders, essential mods' sounds and texts are used
  online, and pictures under "aditional textures" can come from a mod.
- Known: the launcher's MOD MANAGER shows ESSENTIALS as one mod; the three
  outfits inside it are not listed as skins there (the game's SKIN box has
  them). Noob online is not yet played between two PCs.

## 0.7.10 beta (2026-12-10)

- **The patrons showed "be the first patron"** although SPONSORS.md lists
  two (Mary). The account server answered `/v1/patreon` with HTTP 200 and an
  empty list when it has no Patreon token, and the launcher took that as the
  live list. The server now answers 503 (deployed 2026-12-10) and the
  launcher ignores a list with no names (`lib/patrons.js`).
- **The patrons panel covered the menu** in a small window: it was held
  under the title bar by a minimum and slid onto the menu. It is now as tall
  as its names and always ends above the menu.
- **THANKS, the credits' last page** (ABOUT): the patrons, by tier
  (FrontEnd.c `PortAboutThanks`).
- **Running checked** (Mary): in a scripted fight Scorpion ran 9 times and
  his run voice (`Vprun`, the binary's group_table row 7 read by
  run_setup's group_sound) played every time, the footsteps too; the empty
  turbo bar refused the other presses, as the binary's is_run_pressed does.
  `UMK3_LOG_SOUND=1` now logs every sound played. Note for scripts: with
  5 buttons (umk3.ini buttons=5) run is `r` in UMK3_KEYS, not `run`.

## 0.7.9 beta (2026-12-10)

- **The patrons on the launcher's start screen.** A small stone tablet in
  the top-left corner of the main menu: Patreon's mark, PATRONS and every
  patron of a paid tier, a gem of the tier's colour before each name; a long
  list scrolls by itself, a click opens the Patreon page. Empty, it invites
  the first patron. (Built and seen in screenshots; not yet played by Mary.)
- **MY PROFILE showed Kano** whatever fighter the profile had (Mary,
  2026-12-10): the view drew the editor's draft, which is empty until EDIT
  PROFILE opens -- fighter 0, Kano. It now draws the saved profile; checked
  in the game, Mary's Scorpion shows.
- **Online fights' and crashes' logs to the server, kept a week.** When the
  game closes, the launcher sends the log of a session that connected to
  another player (only its online lines; paths and IP addresses cut out) and
  **every crash report**, online or not, with the last lines of its session.
  A crash report's addresses are named from the player's own build
  (`lib/crashmap.js`: the build's objects, in link order), so it says which
  function crashed. The account server keeps them seven days (deployed
  2026-12-10). A box on PLAY turns it off.
- **The patrons listed:** Javlonbeck Rustamoff (Fighter) and CryoSting520 (Supporter),
  in SPONSORS.md, which the launcher, its start screen and the game's ABOUT >
  PC PORT read while the account server has no Patreon token (the live server
  never got the Patreon update: `/v1/patreon` answers `not_found`).

## 0.7.8 beta (2026-12-06)

- **Patreon, live.** The patrons list in the launcher (PLAY) and in the
  game (ABOUT > PC PORT) now comes from Patreon itself, through the account
  server: every active paid member under their tier, renewed every few
  minutes while the launcher or the game is open. SPONSORS.md stays as the
  fallback. Needs the server's update deployed and the Patreon token set on
  it (Mary).
- **The Patreon's newest posts.** PLAY shows the five newest public posts as
  cards, each with its picture, date, title and the start of its text; a
  click opens the post in a small browser inside the launcher (it stays on
  patreon.com, other links open in the system's browser). The game's PC
  PORT page lists them beside the patrons, and a click opens the post in
  the browser.
- The game's PC PORT page: the patrons' names break into lines instead of
  running off the screen.

## 0.7.7 beta (2026-12-05)

- **DLSS 5: NEURAL RENDERING shows again.** Since 22 November the
  interface was kept apart from DLSS 5 (the HUD and menus drawn on top,
  untouched), and with that layer on the neural rendering did not show at
  all. The layer is off by default now, under a new key
  (`dlss5_hud_layer=1` in umk3.ini, experimental): the old `dlss5_layers=`
  key, saved at 1 in every umk3.ini, is no longer read. With it off the HUD
  is processed too, like the scene. Why the layer hides the effect is not
  known yet. NVIDIA's own UI correction is off unless asked for
  (`Umk3NvUiCorrection=1` in ReShade.ini).
- **DLSS 5's start held for 2.5 seconds**, timed in milliseconds (1 s after
  each scene cut, then 0.5 s of fade): it was counted in frames, which at
  180 Hz lasted 0.67 s, and the bright start still showed.
- **MY PROFILE is a page now** (ONLINE > PROFILE): your banner, your
  message as its description, your online record (fights, wins, losses,
  draws, the won bar, best streak, KING OF THE HILL's crowns, longest reign
  and respect) and the players online now. EDIT PROFILE opens the editor
  as it was (VIEW PROFILE goes back); MESSAGE opens MY RECORD's message
  window. OPTIONS > EDIT PROFILE still opens the editor.
- **Other players' profiles.** A friend's card and panel say ONLINE or
  OFFLINE and their record in one line; VIEW opens their whole profile, the
  same page as yours with BACK. A request's profile is asked of the
  launcher when it is opened.
- **The account's server keeps the record and who is on** (logged in only):
  the launcher sends the game's record when it changes and asks every 15
  seconds, which marks the player online for a minute. This needs the
  server's update deployed; until then the pages say NO RECORD YET.
- **The Pit:** a lighting file for ENHANCED LIGHTING -- each of the four
  green lamps a soft spot under its shade and a small halo behind it; the
  back wall and the statues take the lights (`lit=` key).
- **Wide backgrounds:** the menu and loading pictures fill 16:9 and 21:9
  screens.
- **Launcher:** PLAY in two columns, the settings and PLAY beside the
  Patreon box; ABOUT has a PC PORT page with the port's credits, the
  Patreon link and the live patrons list; MY RECORD has SCORES and MATCHES
  views.
- **The ONLINE screen:** the torches' light no longer cuts a straight line
  across the wall, and the banner's shade no longer leaves an edge beside
  the fighter.
- **ABOUT > PC PORT in the game** shows every Patreon tier the launcher
  reads (a tier with no names yet says so) and the repository's whole
  address, github.com/MaryNCRT/Ultimate-Mortal-Kombat-3-iOS-Decompiled.
- **The settings menu (OPTIONS)** is opaque: the screen behind it no longer
  shows through, and the profile banner in its left column is drawn whole,
  no longer in two pieces over the menu.

Tested: Mary saw the neural rendering again with the interface layer off.
The profile pages were checked here with screenshots and test data at
1920 x 1080 (MY PROFILE, a friend's panel, a friend's profile); Mary has not
played them yet, and no two accounts have tried them against the deployed
server. Whether the bright flash at DLSS 5's start is gone has not been
confirmed yet.

## 0.7.6 beta (2026-12-04) -- the last online update for now

**A hiatus on the online side starts with this release.** It is the last
update about the online modes for a while; what is here stays and keeps
working, and the work picks up again later.

- **The ONLINE screen redesigned** (Mary's concepts: MK Deception and
  Armageddon). A stone header with EN LINEA cut in gold between two dragon
  medallions -- the dragon cut round from the game's own logo, gold on dark
  bronze --; the moon, red banners and torches at the edges; every section
  and sub-section a plate of black steel, the open one blood red in gold;
  every panel's heading with its medallion; the dragon pressed faintly into
  the panels. Nothing of it is a file: it is drawn in the game's own
  renderer, the materials made in memory.
- **The bar at the foot.** BACK (the old BACK button is gone: the bar says
  it, and a click on it, Esc or the pad's B go back), SELECT and the mouse,
  with the keys of the layout in use; the connection at the right:
  CONNECTED green, CONNECTING amber, OFFLINE or CONNECTION ERROR red.
  Notices (a friend request, an invite, a lobby's invite, the connection
  changing) hang top right.
- **FRIENDS and the requests.** A search over the list (a name or a player
  ID, as it is typed, with an X to empty it; the pad types in it on its own
  keys); NO PLAYERS FOUND when nothing matches. The cards end in a block
  with CHALLENGE; the profile at the right has COPY for the ID and icon
  buttons (INVITE TO FIGHT, REMOVE FRIEND, which asks a second press). The
  requests have the same list and the chosen one's profile at the right
  (ACCEPT / DECLINE, or CANCEL REQUEST, which asks again). The server gives
  neither a friend's state nor their statistics: none are shown.
- **MY PROFILE.** The banner across the screen with a PREVIEW of the card
  the lists show and the favourite; IDENTITY (the name with a pencil, the
  fighter and GALLERY, the banner's STAGE) and APPEARANCE (each background
  shown as it would look, the colours as framed swatches, the direction).
  **The banner's stage is new**: one of the rooms' stage pictures behind
  the player's gradient, cut to the banner's shape, saved with SAVE and
  shown to the lobby's members. Friends' lists do not show it yet (their
  looks come from the account's server, which has no such field).
- **MY RECORD** as a stats screen: plaques (fights, wins, losses, draws),
  the bar of won against lost, the streaks, the fighter used most in the
  last matches, KING OF THE HILL's plaques; the message in a window of its
  own (MESSAGE).
- **LOBBIES.** Normal lobbies and the hills apart (LOBBIES / KING OF THE
  HILL); a search by the lobby's name, the host or a key; filters ALL,
  AVAILABLE, MY RULES and MY FRIENDS'; MODE (1 VS 1, ROTATION, TAG, SIMUL)
  and ORDER (newest, most or fewest players, name). Each lobby a card with
  the host's fighter, the players, the mode, the rules, OPEN or FULL and
  JOIN; the chosen one's facts at the right. CREATE LOBBY opens a window:
  FIGHT or KING OF THE HILL, name, visibility, players, a key typed, made
  up (NEW) or copied, the rules. No ping is shown: the lobbies give none.
- **KING OF THE HILL** (its own section) and **PROFILE > MY RECORD**:
  hills with the winner staying, the crown and streak in the room and the
  fight, NEW CHALLENGER, the scoreboard and respect from the spectators;
  the record keeps every online fight. Checked with three copies on one
  PC: a streak of 3, respect votes, 0 desyncs. The hill on one PC (several
  players taking turns) is not done: it waits for after the hiatus.
- A fix: the draw's notice in a lobby (THE FIGHT WAS A DRAW) showed a
  garbled letter in Spanish.

Checked here with screenshots of every section at 1920 x 1080 (DLSS off,
muted). Not yet played by Mary.


## 0.7.5 beta (2026-12-04)

- **TAG TEAM and SIMUL online.** A lobby's rules have a MODE: 1 VS 1, TAG
  TEAM or SIMUL (EDIT RULES; QUICK MATCH and PARTY too). In a team lobby
  each player picks two on the online select screen -- the fighter, then
  the partner (another cell changes the partner until PLAY) -- and the
  VERSUS screen shows both of each team. Spectators see the partners too.
  The bench healing and the time-out by team health play by their defaults
  online, whatever each machine's umk3.ini says. Checked with two copies on
  one PC: TAG TEAM, 5 fights with time-outs, a series of 3, 0 desyncs;
  SIMUL, 4 fights, 0 desyncs. Not yet between two machines.
- **TAG TEAM: no more frozen fight on a time-out.** A round that ran out of
  time was sent the way of a knock-out: the loser fell with health left,
  the fight waited for a KO that never came and stood for good, the
  fighters walking off and the fallen one's textures garbled (Mary). The
  round now ends as the original's time-out, the team with more health
  winning it.
- **Online: a series of fights counts every fight.** A fight could go
  uncounted when the other game's end came a moment earlier, so a 2-0
  series went on to a third fight; each fight now counts once.
- **Online: the CPU's difficulty is the same on both machines** (each read
  its own last Arcade ladder); SIMUL's CPU partners parted the two fights
  from the first seconds.
- Seen online with two copies: ROUNDS 1's FINISH HIM, the same frame on
  both; a series' rematch by itself; a fight called by a PARTY's leader,
  to its end.
- Test aids: `UMK3_PARTY_TEST` now also readies both and has the leader
  call each fight; online fights log FINISH HIM.

- **Online: the second fight's desyncs are closed.** The known problem of
  0.5.x (a second fight in one session counting desyncs) was the engine's
  step accumulator, reset since the 2026-11-19 fix; it is now checked in
  the case first seen: three copies in a ROTATION room, the one who waited
  a fight out coming in against one who had fought -- 11 fights in a row,
  0 desyncs on all three; and two copies, 7 fights in a row with inputs,
  0 desyncs. Not yet between two machines.
- Test aids: `UMK3_RB_MASH=<seed>` plays a side's input by itself in an
  online fight; with `UMK3_LOBBY_TEST` the online select screen picks a
  fighter (another each fight) and presses PLAY.

## 0.7.4 beta (2026-12-04)

- **PARTY (ONLINE)** -- CREATE PARTY makes a private room for up to 8,
  "PARTY OF <you>", where you are the leader: you order the line, pick the
  stage and call each fight; the others wait and can WATCH. Its rules are
  the default preset or yours (EDIT, DEFAULT). The PARTY page lists your
  friends with one INVITE each (the party is made first if there is none)
  and shows the invites you received, JOIN or X. Checked with two copies on
  one PC (made, invited, joined); not played by Mary yet, not tried between
  two machines.

- **QUICK MATCH (ONLINE)** -- FIND OPPONENT joins an open quick match on
  the same netcode version, or opens one and waits (the clock and CANCEL
  on screen). Once the opponent is in, the fight starts by itself five
  seconds later on a random stage. The rules are the default preset (best of
  3 rounds, one fight, time 99) or your own (EDIT RULES, DEFAULT to go
  back); you only meet players with the same rules. After the fight both are back in the room:
  READY is a rematch, LEAVE the way out; an opponent who leaves sends you
  back to QUICK MATCH. Checked with two copies on one PC; not played by
  Mary yet, not tried between two machines.

## 0.7.3 beta (2026-12-04)

- **TAG TEAM / SIMUL: the teams start again after a fight** -- back on the
  select screen the partners were still picked (Mary).
- **HUMAN SMOKE: a cell of his own, or the secret** (settings > GAME, the
  launcher's PLAY page, umk3.ini `human_smoke_cell=0`): secret, he is
  picked as in the original, by holding Smoke's cell.
- **The HD pack's Sindel, colour 5** (HD CHARACTERS 1.2 on the MOD HUB):
  the yellow is made from her purple instead of her cyan, whose mottled
  shading left skin-toned patches on the suit's front; matte, less shine.

- **KOMBO SLIDE off no longer allows endless juggles** (issue #252): after
  a kombo's hit count, the engine separates the fighters (`t_ccp3` ->
  `t_separate_us`); with the option off that was skipped everywhere. Now it
  is skipped only on the ground, as the push already was (`away_x_vel`).
  Not yet checked in a fight.
- **The launcher's REPLAYS has the game's three pages:** 1 VS 1, TAG TEAM
  and SIMUL, each with its count, and a TAG TEAM / SIMUL replay is named
  with both of each team (`lib/replays.js` reads setup word 17).
- **Steam Deck / Linux** (issue #282): 0.7.2's fix checked by a full Linux
  link of the game: no OpenGL function is left unresolved.

## 0.7.2 beta (2026-12-03)

TAG TEAM and SIMUL are **experimental**: the game says so on their select
screen and in their moves list. Mary played TAG TEAM's first fights; her
replays found the bugs fixed below, but neither mode is finished.

- **TAG TEAM fixes from Mary's replays:** no clone is left floating or
  standing on the stage (every clone gets gravity; no tag or assist while
  one of that side's is still on; an assist still on after 2.5 s leaves
  with the backflip -- Sindel's levitation hung in the air); the moves list
  has four pages (both of each team) and names the switch and the assist
  with the list's own icons (the key or the pad button bound).
- **REPLAYS** keep TAG TEAM / SIMUL and the partners, play back in their
  own mode, and EXTRAS > REPLAYS has a page for each: 1 VS 1, TAG TEAM,
  SIMUL. Replays from before this version are 1 VS 1.
- **A crash at FINISH HIM** in SIMUL (an event asking for a scene never
  loaded) is fixed.
- **The Linux build links again** (it stopped at `glCopyTexSubImage2D`).
- **SIMUL** (a new fight mode; PLAY > SIMUL, under TAG TEAM): two fighters
  a side on the screen at once, each with his own health bar; the humans
  play the first pick, the CPU the partners, and a round ends when both of
  a team are down. The four push each other apart like the two fighters
  do, and the partners are kept in the camera's view. Every fighter can
  hit both enemies; one out of health falls and stays down while his
  partner fights on. [research/SIMUL.md](research/SIMUL.md)
- **DLSS 5 no longer flashes bright as it starts:** its first frames show
  the game's picture and fade into the neural result, as after a cut
  (tools/neural/patch_aio.py; the add-on is rebuilt).
- **TAG TEAM** (a new fight mode; PLAY > TAG TEAM, under 2 PLAYER). The
  design follows the arcade mod UMK3 TAG, watched in MAME; none of its code
  is used. It is built on the game's own endurance mechanism.
  [research/TAG-TEAM.md](research/TAG-TEAM.md). Not yet played by Mary.
  - **Teams:** each side picks two. The select screen shows both of each
    team, and so does the VS screen.
  - **Tag:** HP+HK, or the CHANGE key (`Y`, `L3`). The fighter going out
    backflips away; the partner flips in from off the stage with a jump
    kick.
  - **Assist:** LP+LK, or the ASSIST key (`G`, `R3`). The partner flips in,
    does his own special (the stick picks which), and flips out.
  - **Kombo Breaker:** Toward + Block while being hit, once a round.
  - **Team Fatal Blow:** Block + LP+LK at low health, once a match.
  - **Rounds:** a round ends when both fighters of a team are down. After a
    knock-out the partner comes in and the clock goes on.
  - **Bench and time-out:** the bench heals red life. A time-out goes to the
    healthier team.
  - **CPU:** it tags and calls assists.
  - **HUD:** laid out as the mod's, with the point fighter's portrait, the
    team meter, and the partner's portrait, name and health. HD packs'
    portraits are used and are cropped, not stretched.
  - **Settings:** two rows in SETTINGS > GAME (`tag_regen=`,
    `tag_time_team=`). The CHANGE and ASSIST keys are in CONTROLS, for both
    players.
- **The select grid:**
  - **Human Smoke** has a cell of his own, under Kitana, so Smoke's cell no
    longer needs holding.
  - **Noob Saibot** (`noob_saibot=1`) sits under Scorpion, and now shows on
    the select screen when picked.
  - **Human Smoke's portrait:** an HD pack's, else the ESSENTIALS mod's
    (1.1, on the Mod Hub), else the player's own
    `aditional textures/smoke.png`.

## 0.7.1 beta (2026-11-26)

- **The light no longer changes as a fight starts** (seen fixed by Mary):
  the stage's sky tint and brightness are measured once over a stage's
  first frames instead of following the camera, and DLSS 5 shows the
  picture as the game drew it for a second after a cut while it rebuilds
  its history, then fades the neural result in (no ghosted fighters, no
  light easing).
- **Bloom without an outline round the fighters:** a soft Gaussian glow
  (every renderer) instead of a few taps with a hard threshold.
- **RTX:** the glow round lights is softer and capped (the Temple's torches,
  the lava); the review of every stage found nothing else to change.
- Real displacement with tessellation (Direct3D 12 with RTX) is in, off by
  default: `tess=1` (with `rt=1`) to try it. Parked: in a side-view fighting
  game it shows little for its cost.

## 0.7.0 beta (2026-11-26)

**Graphics.** Played by Mary in her test folder (HD textures, x8 antialiasing,
DLSS 5, an RTX 5070) through the work; the final build is measured there at
56-58 fps.

- **RTX** (GRAPHICS > RTX, `rt=1`; Direct3D 12 on a card with DXR 1.1): the
  scene's triangles in an acceleration structure each frame, traced from
  the pixel shader (DXR inline ray queries, no NVIDIA SDK in the game):
  - the sun's and every ENHANCED LIGHTING light's shadows, soft (a light is
    a small sphere; a lamp no longer shadows itself);
  - ambient occlusion and one bounce of the lights' colour (the Pit's pool
    lights the fighters green);
  - planar reflections on the floor: a faint polished floor, not wet, no
    shine (Mary);
  - street lamps light downward as spots, from the lamp;
  - a glow in the air around each light (the Pit's pool, torches, lamps);
  - parallax relief made from each texture, near the fighters only; the
    sky and the far backdrops are drawn as the game drew them.
- **DLSS 5** built in (GRAPHICS > DLSS 5; Direct3D 12, NVIDIA RTX 50): our
  builds of ReShade 6.8.0 and DLSS5 ReShade AIO 2.2.4 come with the game;
  the player adds NVIDIA's two DLLs with the launcher's ADD NVIDIA FILES
  (only NVIDIA-signed ones). The HUD, texts and every menu are kept out of
  the neural pass and drawn on top as the game drew them. NEURAL RENDERING
  on/off (`dlss5_neural=`), PRESET (REALISTIC, CINEMATIC, VIVID, SUBTLE),
  SCALING (DLAA, QUALITY, BALANCED, PERFORMANCE: the neural pass at a
  smaller size, DLSS taking it back up; `dlss5_scale=`). NVIDIA's model is
  made once a session while the game starts (4-6 s, said on screen);
  closing the game no longer freezes; a new round no longer carries the
  last picture's light.
- **GRAPHICS QUALITY** (GRAPHICS, and the launcher's GRAPHICS page):
  ORIGINAL or ENHANCED sets the graphics switches together; CONTACT
  SHADOWS, BLOOM and TONEMAPPING of their own, never on the HUD.
- **Smoother frames:** the frame pacer counted only the CPU's part of a
  frame, so with RTX or DLSS 5 it slept too long and showed a frame twice
  every second or so; it now counts the GPU's too. On Direct3D 12 the CPU
  makes the next frame while the GPU finishes the last.
- **Seams:** the Waterfront's water (a line at every join of its quads)
  and relief stepping where a quad's triangles stretch a texture
  differently.

**Play.**
- **TRAINING's input column** shows left, right and the diagonals as
  pressed (with five buttons they were lost).
- **PHOTO MODE:** save your own presets (EFFECTS > SAVE PRESET, MINE 1-4),
  CAMERA > HEIGHT (the pad had no way up or down), and a fighter behind
  the other is no longer drawn over him. Not yet played by Mary.
- PHOTO MODE's HIDE MENU button shows the key's or the pad's picture.

## 0.6.0 beta (2026-11-22)

PHOTO MODE complete, its four phases. Checked by scripted runs in the test
folder (muted) in the three renderers; Mary tried it as it was built.

- **PHOTO MODE, phase 3: CHARACTER and SCENE.** Each fighter turned, moved
  (sideways, in depth, up) or hidden for the picture, his state as it was;
  the stage and the effects and blood hidden (a fighter alone on black for a
  portrait); the fight stepped a frame at a time, and the frame it froze on
  put back when the mode leaves (a save state).
- **PHOTO MODE, phase 4:** photos at 1440p, 4K or supersampled (drawn twice
  the size and brought down), the photo's frame alone drawn at that size;
  eight cinematic presets (cinema, noir, blood, Outworld, retro, dramatic,
  cold); the settings kept in `photo_mode.ini` beside the game.
- **The panel:** larger words, comfortable with the mouse (the row under it
  chosen, arrows each side of a value, the wheel turns it, the categories'
  arrows), a HIDE MENU button and a MENU tab to bring it back.
- **The keys' and the pad's pictures** in PHOTO MODE's, the FREE CAMERA's
  and the replay player's hints (Mary: the buttons' icons).
- **PHOTO MODE, phase 2: IMAGE and EFFECTS.** Two new pages in its panel
  (the categories now shown one at a time between arrows): exposure,
  brightness, contrast, saturation, temperature, tint, gamma, sharpness,
  highlights, shadows; depth of field (focus distance, aperture), bloom,
  vignette, chromatic aberration, film grain and nine filters (black and
  white, sepia, cold, warm, blood, Outworld, noir, vintage). One pass over
  the picture in shaders -- GLSL of its own with OpenGL, the backends' own
  with Vulkan and Direct3D 12 -- the same result in the three (checked side
  by side), in the photos too, and nothing drawn while every setting is at
  rest. The depth of field needs the scene's distance: OpenGL always,
  Vulkan and Direct3D 12 with ENHANCED LIGHTING (its depth pass); the row
  says so where it cannot. The effects stay on in a replay's FREE CAMERA.

## 0.5.9 beta (2026-11-21)

Spectators, PHOTO MODE, REPLAYS and MODS inside the game, and the replay
player redone. Checked by scripted runs in the test folder (muted); Mary
tried the photo mode, the EXTRAS pages and the replays as they were built.

- **PHOTO MODE (phase 1):** F3 or both sticks (L3+R3), or PHOTO MODE in
  the pause menu, freezes the fight (the game's own pause, one value more)
  and gives a camera of its own: orbit, tilt, distance, zoom, roll, the
  point moved or put on a fighter, a reset. The HUD hidden, a grid of
  thirds, and PNG photos into `photos/` beside the game (written by a
  thread of their own). Works in fights, training, the FATALITY TRAINER,
  finishers and replays; not online. Leaving it, the fight goes on from the
  very frame. Its panel is compact (Mary: the first one covered too much).
  The effects (exposure, contrast, depth of field...) are the next phase,
  as shaders in each renderer.
- **The pause menu:** smaller words, one line each, in reading order --
  RESUME, the moves list, training's rows, PHOTO MODE, the settings, EXIT
  last; one row a press.
- **EXTRAS > REPLAYS:** the launcher's list inside the game; a replay plays
  without leaving it, and its X (or B) comes back to the page.
- **EXTRAS > MODS:** two pages, MODS and TEXTURE PACKS, each mod a card as
  the launcher's (its picture, name, version, author, kind, description)
  with its switch; it applies on the next start. **Essentials** is always
  on and cannot be touched, in the game and in the launcher.
- **The launcher's MOD MANAGER:** the same two pages; a mod of category
  textures is a texture pack (the HD characters are one). Essentials
  locked. VS Sounds was the same file Essentials already has (byte for
  byte): it goes, Essentials keeps the VS sound.
- **REPLAYS, the player redone** (the same player and its files): the
  fighters, the clock and the state over a finer timeline with marks and a
  gold knob; the speed with five pips; the transport, and the tools in
  groups -- FREE CAMERA, the moves panel shown or hidden, CINEMA (the panel
  fades while the fight plays and comes back at a touch), the settings;
  the keys' hints for the keyboard or the pad. The launcher's replays are
  the same player.
- **FREE CAMERA in replays:** its button, F or the pad's Y; the fight plays
  on with its panel while the camera moves (right mouse turns, middle
  moves, the wheel the distance, the arrows and Q/E, the sticks, LT/RT).
- **Replays with a pad:** A or START play/pause, the d-pad seeks, LB/RB the
  speed, SELECT the start, the d-pad's up the moves panel, down CINEMA, B
  out.
- **Spectators (ONLINE):** in a lobby's room, those not fighting can WATCH
  THE FIGHT live, joining at any moment; LEAVE (or B / Esc) goes back to
  the room, as the fight's end does.
- **No STAGE SELECT in a room:** the stage is the room's; IN THE FIGHT is
  drawn when the fight is called.

- **Finishers that did not happen, now and then:** a press of the special
  button (S) on a frame where the engine took no step (one in fifteen) was
  lost. It is now kept for the next step (38 of 40 presses before, 40 of 40
  after).

## 0.5.8 beta (2026-11-20)

Fixes after 0.5.7, from Mary and from players. Checked by scripted runs in
the test folder (muted), not yet played by Mary.

- **KOMBO SLIDE off** (players: "too aggressive", infinite juggles in the
  air): the push of a kombo's hits is no longer dropped -- in the air it is
  the original's, on the ground half of it. The slide apart at the kombo's
  threshold (`t_ccp3`) is still what the option takes away.
- **ENHANCED LIGHTING** went off during finishers that draw the fighters by
  another way (no fighter among the shadow casters, the map dropped): the
  map now stays where it last was, for up to ten seconds.
- **FATALITY TRAINER:** no announcer on the way to FINISH HIM (no "round
  one, fight"); the finisher's sign (FATALITY, ANIMALITY...), which comes at
  the end of "X WINS", is shown before leaving (it left 120 frames after the
  finisher, before the sign); and it goes straight back to the trainer's
  screen, not by the main menu.

## 0.5.7 beta (2026-11-20)

The FATALITY TRAINER, the DualSense's triggers, the online code search, and
the online and trainer menus with a pad. Mary played the trainer through its
builds (the last one -- MERCY as the animality's first step, the checklist
through DoASpecial, the pad's keyboard -- checked by scripts and captures, not
yet by her).

- **FATALITY TRAINER** (EXTRAS): a fight that starts at FINISH HIM (no
  intros, no health bars or clock), unlimited finishing time, the chosen
  finisher's name and command (in the pad's or the keys' glyphs) on top, the
  distance and the exact range on a panel, and a frame on the floor where it
  works -- each range asked of the game's own predicate at every distance and
  checked against the decompiled constants (84 of 84;
  `tools/check_finisher_ranges.py`). Fighter, opponent (with colour and
  outfit), stage, finisher and the switches in windows of their own; RESTART
  (R / L3), NEXT FINISHER (T / R3), ONE-BUTTON (C / SELECT, when on); DISPLAY
  INPUT shows what is physically pressed; only the chosen finisher counts
  (another one, or a failed try, puts the window back); at the end, back to
  the trainer's screen. A checklist per fighter (`save/fatality_trainer.txt`),
  "N/M" under each portrait.
- **ANIMALITY in two steps:** MERCY is off the list; the animality shows the
  MERCY's command first (no floor frame: it only needs some distance), then
  the second FINISH HIM and the animality. The MERCY needed both round
  tallies set (the deciding round), which the trainer now sets.
- **DualSense:** L2 and R2 were swapped through WinMM (Sony's triggers arrive
  on V and U); pads Steam Input hides from games
  (`SDL_GAMECONTROLLER_IGNORE_DEVICES`) are skipped.
- **Online, FIND BY CODE:** the search asked EOS once; a lobby EOS had not
  listed yet (it takes seconds) meant NOT FOUND after ten. It now asks again
  every 2.5 s for 20 s; a code with spaces, dashes or "umk3:" in front works,
  pasted too.
- **Pad:** an on-screen keyboard for a player ID, opened only when the box
  is chosen with the pad (a click types on the keyboard), drawn over every
  layer; B closes it before leaving the screen. In the trainer a window opens
  on its current choice and closing it goes back to its row.

## 0.5.6 beta (2026-11-20)

A fix for 0.5.5's compile, VERIFY, and a REPAIR that repairs only what is
damaged. The hint line was built into Mary's test folder; the launcher's
changes were checked by scripts and its screen by a capture, not yet by Mary
as a package.

- **Fixed: "icon: error: FileNotFound"** (a player's REPAIR on 0.5.5): 0.5.5
  removes another version's build files, so the exe's icon was made again,
  and `zig rc` -- which builds its resource compiler into zig's own cache on
  first use -- failed on that PC and stopped the whole compile. Its folder is
  made first, and when the icon still cannot be made the game is linked
  without it (Windows' plain icon), the log saying why.
- **VERIFY** (COMPILE YOUR .IPA, Mary): the game folder checked, nothing
  changed. The sources a compile reads (`src/`, the extraction's scripts,
  the launcher's aditional textures and lighting) against the repository at
  the launcher's own tag, by their git hashes from GitHub's file list (kept in
  `build/manifest-<version>.json`); broken build files; another version's;
  the tables made from the .ipa; the exe. It ends saying whether REPAIR is
  needed.
- **REPAIR repairs only what is damaged**: what VERIFY finds -- missing or
  damaged sources downloaded again from the repository and checked against
  their hash, broken build files removed, textures and lighting copied only
  where missing -- and with nothing damaged it changes nothing.
- The hint line of the screens of pages (the moves list, the bios, the
  endings) with the on-screen controls off shows only the page buttons and
  PAGE; the way out (SELECT, circle, EXIT) is no longer named, the window's X
  and each screen's BACK say it (Mary).

## 0.5.5 beta (2026-11-20)

Built into Mary's test folder first. She saw the dynamic music in the game and
said Scorpion's fatality lag was gone there; the rest (the loads, the launcher's
REPAIR and two columns, the window kept, the Dreamcast icons) was checked by
scripts and not yet by her as a package.

- **Fatality lag** (Scorpion's fatality 2 and every finisher that fills the
  screen with bodies): ~150 frames of 70-90 ms became one 69 ms frame as the
  copies appear (Direct3D 12). A fighter's mesh now goes to the GPU as its
  vertices once and its triangles' indices, not three copies of every vertex
  sent by the CPU for each shadow, the occlusion and the scene (Direct3D 12
  and Vulkan, `draw_indexed`); the shadows', occlusion's and lights' work runs
  on every core. On Vulkan the frames still wait on the GPU in that fatality
  (open).
- **Shorter loads**: the boot to the menus 3.6 -> 1.55 s and a fight 1.07 ->
  0.82 s with Mary's HD packs. The textures go to the GPU through one buffer
  kept for the session instead of one made and freed per texture, their mip
  levels are made on every core, and a PNG is no longer read twice to find it
  is not a PVR.
- **SEGA DREAMCAST button icons** (BUTTON ICONS, game and launcher,
  `pad_icons=dreamcast`): StrategyWiki's Dreamcast buttons (CC BY-SA), A B X Y,
  L / R on the triggers, C / Z on L1 / R1 (the arcade stick's pair), Start.
- **Launcher, compiling**: a failed file no longer disappears among the
  others' lines (a player on another PC saw only "EXIT CODE: -1"): every file
  finishes, a failure is compiled again on its own, and one that stays is
  named after EXIT CODE with its errors; the whole log is kept in
  `build\last-build.log`. Objects another launcher version compiled are
  removed first. Compiles at once follow the PC's memory too. **REPAIR**
  removes broken build files and compiles only what is needed, without
  extracting the .ipa again. COMPILE YOUR .IPA is in two columns (the
  compile, the updates).
- **Launcher**: the window comes back as it was closed (size, place,
  maximized, fullscreen), and starts faster (its pictures read in parallel).

- **Dynamic stage music** (`dynamic_music=1` in umk3.ini, on by default; 0
  is the iOS game's music unchanged). At FINISH HIM/HER the stage tune jumps
  to a "critical" stretch and repeats it; when the winner is named it plays
  an "ending" stretch once and falls silent; a finisher's own tune still cuts
  in and the ending follows it; the next round starts the tune from its
  beginning. The stretches are the iOS tunes' own, counted from each file's
  end (critical 13 s to 6 s before it, ending the last 6 s) and can be
  changed per tune in `music.ini` beside the game
  ([music.ini.example](music.ini.example)).
- **A stage change mid-fight changes the music**: an uppercut through the
  ceiling on the Subway (to the Street), the Soul Chamber (to the Balcony)
  or Scorpion's Lair (to Kahn's Kave) switches to the tune of the stage
  above (Old.mp3, Pit.mp3, Slow.mp3: the tunes those stages have on their
  own).

## 0.5.4 beta (2026-11-19)

Not yet played by Mary as a package. The online fixes were played by scripts
with two games on one PC over a bad line made on purpose; not yet between two
machines, on a Steam Deck, or with a non-Xbox pad.

- **More pads understood**: the community's pad database (SDL_GameControllerDB,
  some 870 pads on Windows and 750 on Linux) now decides the buttons of pads
  that are not Xbox-type on Windows (PlayStation, Switch, 8BitDo, arcade
  sticks, generic USB pads) and is given to SDL on Linux. A
  `gamecontrollerdb.txt` of your own beside the game (made with the SDL2
  Gamepad Tool) is read first.
- **Linux / Steam Deck**: player two's pad works on Linux; a chosen pad is
  found among all those connected; Steam's virtual pad is preferred, and the
  pad you press becomes player one's when the other is idle.

- **Online: both players on the same stage.** The host loaded a random
  stage over the one the room, STAGE SELECT or the draw had chosen, and the
  guest followed only if the host's message came in time: with lag, two
  fights on two stages. The chosen stage now holds on both.
- **Online: no more softlock at the end of a round.** A click or a tap on
  the round's summary skipped its wait on that machine only, so it began the
  next round before the other. Online the summary now runs its own time on
  both. Checked: best of 3 with 120 ms of ping and 10% of the packets lost,
  no desync, both ending on the same frame.
- **Steam Deck / Linux: the 6-button layout works in fights** (issues #171,
  #253). On 64-bit Linux the port read some of the game's numbers as 8 bytes
  instead of 4, so the fight always used the 5-button table (X and Y high
  punch, A and B high kick) and START / SELECT could do nothing. Not yet
  tried on a Deck.
- Test aids for online: a bad line on purpose (`UMK3_NET_LOSS`,
  `UMK3_NET_LAG`, `UMK3_NET_JITTER`), a sync test and a memory dump that
  name what differs between two games.

- **Online: softlocks after a fight or a round.** The second fight of a
  session started each machine's engine on a different step phase (the
  55.93 Hz step's accumulator was never reset between fights), so the two
  games drifted apart from the first second: one ended its fight and the
  other waited for inputs that never came. Each fight now starts it from
  0, and the generators are seeded again at the fight's first frame.
  Checked with two games on one PC: two fights in a row, 0 desyncs, both
  ending on the same frame.
- **Online: a gap of lost inputs could freeze both games for good.** Once
  more than 32 inputs were unacknowledged, the oldest were never sent
  again; now the oldest go first.
- **Online: no more frozen fight.** When the other side sends nothing for
  15 s mid-fight, the fight ends as a lost link and goes back to the lobby.
- **Online: stutter.** A side ahead of the other held a frame on the raw,
  noisy numbers every 10 frames, and the two took turns: 75 held frames in
  600 in an old test. Now on a half-second average, at most one every 30
  frames: 4 and 13 in the test's two fights (~1,400 frames each). FIGHT SPEED from the debug
  menu never applies online.
- **KOMBO SLIDE OFF** (issue #252): the kicks of a kombo no longer push
  the opponent away either (only punches counted before); VS RULES'
  KOMBO SLIDE ON no longer hides the settings menu's OFF in versus and
  training.
- **Buttons layout** (issue #253, Steam Deck): only the launcher's choice
  and the game's own menus set the 5 / 6 layout; anything else that
  changes it (a replay's settings, for one, which used to be written into
  umk3.ini as the player's) is put back and named in the log.
- Replays: every fight starts the engine's step phase from 0, so a replay
  of a run's second fight plays as recorded.

## 0.5.3 beta (2026-11-14)

Not yet played by Mary as a package.

- **The MOD HUB that never connected on other players' PCs** (no error,
  nothing listed): `raw.githubusercontent.com` is blocked or silent on
  some networks and providers, and the HUB's reads had no time limit. Each
  read now gives up after 8 s, and the index and pictures come from the
  first source that answers: GitHub's raw files, jsDelivr's copy of the
  repository, GitHub's API (the same files of the hub's main branch); the
  one that answered is tried first next time. Measured with raw blocked:
  the list in 8 s. Downloads (the HUB's and UPDATES') stop with an error
  after 30 s with no answer or 45 s stalled instead of waiting forever,
  and the HUB says why it could not connect.

- **Sounds asked for again start over, as on the device** (Mary: Reptile's
  orb did not sound right): the iOS game gives each sound one voice and
  `-[Sound play]` stops it before playing it again; the port mixed a new
  copy over the old one. The orb's flight asks for its sound every three
  frames, so six copies piled up. Checked against the binary
  (limePlaySound 0x65344, -[Sound play] 0xada08, t_orb_calla 0x76534: the
  orb's sound is the character's 0x12, `Reptproj`, not `Reptspit`).

## 0.5.2 beta (2026-11-14)

Urgent patch. Built and played from a clean 0.5.1 release folder (the "other
PC" case); not yet played by Mary as a package.

- **The black second after the VS screen**: the fight's loading steps ran
  back to back in one frame (1.5-2 s with nothing shown); a tick that loads
  is now shown before the next, so LOADING and its percentage are seen.
  The stage's music is decoded on a thread of its own (it held the game
  1.1-1.4 s in the fight's first frame).
- **Loading times**: a fight's load 2.9 s -> 1.1 s on a clean install; the
  textures read ahead at boot are no longer capped at 160 (1024, with a
  memory budget), and the mip levels of even-sized textures are made about
  three times faster.
- **Jade over and over in the tower**: with no ladder saved yet (a new
  install) the tower showed the binary's default table, Jade on every rung
  of the first ladder; a ladder is now built as a new Arcade game builds it.
- **Key and button pictures that vanished** (the OUTFIT / COLOR keys on the
  select screen, the hints): the game kept at most 128 pictures, misses
  included, and after the CONTROLS page had shown a few pads' sets every
  later one came back as none; room for every picture in the folder.
- **ENHANCED preset**: 16:9 widescreen (21:9 on a 21:9 monitor), the pad's
  or the keys' pictures following what is plugged in, and ENHANCED LIGHTING.
- **Online: a MERCY no longer leaves the fight stuck**: with the two players
  on different button layouts the machines read player one's RUN
  differently; a MERCY happened on one and not on the other (Mary confirmed
  the fix).
- `UMK3_LOG_LOADS=<ms>` logs every load slower than that, and each texture
  upload's split (levels, backend, relief).

## 0.5.1 beta (2026-11-14)

Not yet played by Mary as a package.

- **Pads that walk or jump by themselves (issue #222, 8BitDo Ultimate 2)**:
  on Windows a pad read through WinMM (not XInput) has an axis or its hat
  counted only once it has been seen at its middle since the pad was
  opened; one resting at an end (a trigger read as a stick, an axis its
  driver maps elsewhere) is left out instead of holding a direction. The
  log names each pad, its axes' ranges and its values at rest. Not yet
  confirmed on an 8BitDo.

## 0.5.0 beta (2026-11-14)

Not yet played by Mary as a package (she played each build in the test folder).

- **Shao Kahn's death as the arcade plays it** (Mary; measured in MAME,
  docs/research/ARCADE-KAHN-DEATH.md): the black and white strobe with the
  fighters as silhouettes and Roldbig1 at each cycle; then at once his
  death (the iOS's beams, a second earlier than its own event), his scream
  twice without the stage's music, the picture shaking harder and faster to
  the end, the empty city, then every stage of the game flashing behind him (pictures of them), a black
  frame, three white flashes with three blasts and the lava stage with its
  sky lit, the burn, a mod's `Nomore.mp3` / `Nomore.wav`, and KITANA WINS /
  SHAO KAHN IS NO MORE / YOU ARE THE ULTIMATE MK3 CHAMPION one by one at the
  arcade's times; no HUD and no announcer through it, and the fight waits
  for the music to end. The music player reads 16-bit `.wav` tunes too.
- **A mod's sound may be .mp3**: with no `.wav` of a sound's name the game
  reads the `.mp3` (Windows' ACM codec; Linux's libmpg123 build), as 8-bit
  mono. Mary's own `Skversus.mp3` in a local mod plays on the VS screen.
- **VS screen**: the announcer no longer says the fighters' names (Mary); only
  a mod's `Vsfx.wav` and `Skversus.wav` play there.
- **VS screen sounds a mod can add**: `res/audio/Vsfx.wav`, the effect as
  the screen comes up, and `res/audio/Skversus.wav`, "versus" between the
  names. The game ships neither (and the arcade's VS screen has no voice);
  a mod's files play, silence without them.
- **VS screen without the select screen's music** (Mary): the tune stops
  as the stage is picked; the VS screen comes up in silence but for its
  own sounds. (The tune used to play on under it and fade.)
- **ESSENTIAL MODS** (Mary): COMPILE has a box, ticked by default
  (`essentials=1` in umk3.ini), that installs the MOD HUB's essential mods
  with the game -- the modpack of the project's improvements. A hub entry is
  essential with `"essential": true` (`publish.js --essential`, or
  `essential=1` in its mod.ini). The first is ESSENTIALS: the music of Shao
  Kahn's end ("No More") and the VS screen's "versus". A mod can add a
  sound the game does not have (`res/audio/Skversus.wav`, the VS screen's
  "versus") without replacing any.

## 0.4.10 beta (2026-11-13)

Mary checked the online MY PROFILE gallery and the VS screen's place and
colours in the test folder; the controller fix was not tried on an 8BitDo
pad here.

- **VS screen in local versus and training** (Mary, issue #224): after STAGE
  SELECT and before the fight loads, the game's VERSUS screen
  (`FE_Task_VS_Screen`'s picture) with each fighter in the colour and outfit
  he fights in. START, or a few seconds, goes on. The announcer says the two
  names with the select screen's voices; neither VS screen in the binary
  plays a sound (checked: their calls hold no sound function) and the game
  has no "versus" voice -- a `res/audio/Skversus.wav` added by a mod plays
  between the names.
- The thin line at the edge of the mirrored fighter on the VS screens (the
  online one too) is gone: the portraits are sampled two texels in from
  their sides.
- **Random fights**: the CPU's look is drawn once per opponent from every
  colour of the original and every colour of each added outfit, all equally
  likely (before: one in two an added outfit).
- **Profile**: the fighter and his colour 1..6 are chosen in one place, the
  gallery -- the launcher's PROFILE lost its separate colour row (it ran
  under the background editor), and online MY PROFILE lost its FIGHTER and
  COLOR steppers, which did what FAVOURITE's gallery did. The gallery shows
  every fighter in the chosen colour and stays open for it.
- **Fades over everything**: the front end's fade is drawn last, over the
  port's fighter pictures, banners, pad frames and hints.
- **Pads** (issue #222): WinMM axes are read in the range each pad reports
  (an 8BitDo Ultimate 2 in D-input reported 0..255, read as a stick held
  up and back: the fighter walked back and jumped). 8BitDo's D-input button
  layout is mapped (vendor 0x2dc8).

## 0.4.9 beta (2026-11-13)

Not played by Mary in this build yet: the colours were checked by her in
the test folder; the profile pictures and the HD pack's update were not.

- **Profile pictures in colours 1 to 6** (Mary): the profile's fighter can
  wear any of his six colours -- PROFILE in the launcher (COLOR 1..6 under
  the fighter and in the gallery), MY PROFILE in the game's ONLINE screen
  and the game's settings. After a build the game writes each fighter's
  colours 3..6 as `res/Textures/<NAME>_PROFILE<n>.png` (92 pictures), which
  the launcher shows; others online see your colour too. Sonya's are made
  from her first VERSUS art (`[SONYA_ART]` in palettes.ini). Noob Saibot
  has only his two.
- A texture pack with the full-size colour but not its `_LITE` / `_LOW`
  copy now shows its own full-size one, not the game's small one.
- **Scorpion's colour 5 is golden yellow** (Mary: it looked red; it was
  orange, hue 20 -- now 50).
- **Colours 3 to 6 further apart** (Mary): Sektor's and Cyrax's were the
  wrong way round -- Sektor now has only reds and pinks (wine, bright red,
  pale pink, crimson magenta), Cyrax yellows (bright yellow, olive, bronze,
  khaki). Every fighter's colours were measured against each other and 15
  fighters changed so no two of one fighter look alike, without borrowing
  another fighter's colour: Kitana stays teal / blue / white (no purple),
  Mileena's 5 is pale pink (not blue), Ermac's 5 and 6 brick and blood red
  (not brown and orange), Classic Sub-Zero's 4 a darker ice blue (not white
  like Smoke). The HD CHARACTERS pack gets every corrected colour too.
- **Reptile's colours 3 to 6 are green now** (Mary: they were too yellow
  and looked like Scorpion's): dark green, bright green, teal green, pale
  green, all near his own green (hue 105 to 150 where olive was 70 to 80).
- **Colours 3 to 6** (Mary), with no new textures: the game recolours a
  fighter's own sheet when it loads it, turning the hue of his clothes as
  a paint program's Hue / Saturation / Value does (EA made colour 2 the same
  way: Kung Lao's trousers are 49 degrees in colour 1, 196 in colour 2).
  `aditional textures/palettes.ini` says which hues change and each colour's
  hue, saturation and value. First fighter: **Kung Lao** -- 3 green, 4 red,
  5 purple, 6 grey, from the arcade's colours. Then the whole roster but
  the bosses and Noob Saibot (23 fighters), each from Mary's arcade
  references; Human Smoke's grey clothes are tinted (`grey =` in the ini).
- After a build the launcher runs `umk3-game --make-colors`: colours 3..6
  are written as PNG beside their sheets -- `res/Textures` (vanilla) and the
  texture mod's folder that has the sheet (the HD CHARACTERS pack) -- for
  whoever wants to paint them; the game takes such a file as it is, and a
  fighter with no palettes.ini entry gets as many colours as files
  `<NAME>_DIFFUSE3..6` exist. Files already there are kept.
- CHARACTER VIEWER: six COLOR slots for every fighter; an empty one shows
  colour 2 until a texture is put in it with REPLACE TEXTURE.
- Select screen: player two's OUTFIT / COLOR buttons show the pad's buttons
  with no second pad (they showed none).
- **Outfits that add: 1 to 6 colours** (Mary). An outfit has the colours it
  has sheets for -- `color1`..`color6` in mod.ini or `<NAME>_DIFFUSE<n>`
  files -- not six by force: Sonya MKX keeps her 2. A NEW OUTFIT starts with
  one; the CHARACTER VIEWER's "+ COLOR" adds the next, up to six (pick it,
  then REPLACE TEXTURE). The COLOR list shows the outfit's own count; a
  colour it lacks falls back to its colour 1. The fight, the select screen's
  model, the babality and the VERSUS art (the endings') follow; the select
  screen's portrait does not. The COLOR list shows as many as the fighter
  has; the CPU wears any of them. Added outfits keep their 2.
- **Tried by script**: Kung Lao against himself in 3/4 and 5/6, COLOR 4 on
  the select screen, the VERSUS art recoloured offline with the same sums.

- **Select screen: OUTFIT and COLOR lists** (Mary, as in the newer games):
  in the top corner of each player (player one's left, under RULES in VS;
  player two's right) two small buttons, one above the other -- a gi for the
  outfit, a palette for the colour, each with its button beside it (the
  pad's triangle / Y and square / X, or the keys T and C). Pressing one
  drops its list beside it (ORIGINAL and the added outfits, or COLOR 1 and
  COLOR 2) in slanted bars; up / down, ACCEPT takes, BACK closes, the mouse
  clicks a row. Both buttons stay while a list is open. They replace the
  SKIN and COLOR boxes at the bottom. The right stick still turns the colour.
  T and C can be changed in Esc > CONTROLS (key_outfit=, key_color=).
- **Tried**: by script in Arcade and VS (the pad's triangle opened the
  outfit list, down + cross put on MKX; square opened the colours; a click
  opened player two's list). **Not tried by Mary yet.**

## 0.4.8 beta (2026-11-13)

- **Outfits that add** (Mary): a mod whose mod.ini says `type=skin`
  replaces nothing -- it is another outfit for one fighter, with its own
  model and its own COLOR 1, COLOR 2 and frozen sheets, beside the
  original; the two can fight each other. Its files can have any names
  (`skin=` its name, `model=`, `color1=`, `color2=`, `ice=`, or found by
  their names); a model with several parts can have its own set of sheets
  for each colour. The select screen's **SKIN** box above COLOR picks it,
  the preview shows it; the CPU wears one as often as it wears colour 2.
  Online each side sees the other's outfit only with the same mod, else the
  original; the fight is the same.
- **CHARACTER VIEWER**: OUTFIT slots (1 the original, the added outfits,
  NEW OUTFIT as a copy of the original) and COLOR 1 / 2 / FROZEN with the
  chosen sheet and REPLACE TEXTURE under it; changes go to the outfit shown.
  The roster page (a fighter by his portrait), SPECIAL MODELS. Inside a
  fighter the headers give their room: MODELS / TEXTURES above, then the
  chosen model with the whole window; BACK above goes to the list (and
  from the list to the roster); PANEL moves the panel shown to the other
  side, remembered.
- Fixed: the launcher dropped mod.ini lines whose names have digits
  (`color1=`) when it saved a mod.
- MOD HUB: **Sonya Blade MKX 2.0** is now an outfit that adds (UPDATE from
  the MOD HUB).
- **Tried by Mary**: the MKX outfit beside the original in fights, both
  colours, the SKIN box, the CPU wearing it. **Not tried**: online between
  two PCs.

## 0.4.7 beta (2026-11-13)

- **ONLINE, the room** (Mary): once in a lobby it opens a page of its own,
  in three columns -- the two who fight next (their fighters, their wins),
  the stage with its picture and the rules, and the line of those
  waiting. 1 VS 1 or ROTATION (WINNER STAYS or BOTH ROTATE, a MAX
  STREAK); the line, which the leader orders (TO FIGHT, up, down, out,
  KICK, MAKE LEADER) and, if the room allows, each player too (join,
  leave, up, down, ASK TO PASS -- one of the two may give their place);
  the stage picked by the leader, a VOTE, the two who fight, the loser,
  at random or in the fight as before; JOINING free or ON REQUEST
  (ACCEPT / REJECT); a TIME TO BE READY of up to 30 s; NEXT FIGHT by hand
  or by itself; a series' rematch by itself; DISSOLVE. Fights go on until
  the room is closed; a game that closes leaves the lobby at once.
- **A tie on time no longer freezes the fight**: the binary did nothing
  when the clock ran out with both health bars equal. The round goes to
  nobody; with no round left the fight is drawn and ends.
- **ROUNDS 1** is the final round at once, with FINISH HIM, as the
  original's one-round kode plays it; the winner no longer stands still.
  ROUNDS 5 no longer ends at two round wins.
- Known problem: in one test a second fight in the same session counted
  desyncs; first fights had none. Being looked at.
- **ONLINE: the rules checked before a fight** (stage 4 of the ONLINE
  plan): each game's hello now carries the rules of the lobby it is in.
  If the two games do not have the same rules (or are different versions),
  the fight does not start: both players go back to the ONLINE screen
  (LOBBIES, in the lobby) with a notice saying why -- instead of a fight
  that would come apart. Same rules: the fight goes on as before.
- **HOST ADVANTAGE OFF** now does what it says: who is player one (the
  left side) and the stage are drawn, the same on both machines; the
  host's STAGE SELECT does not open. ON keeps the host as player one and
  its STAGE SELECT.
- **Online, one player's touch controls**: the fight showed the
  on-screen controls of two players on one device (Mary); now this
  player's alone, where they belong.
- **Online, back to the lobby**: when an online fight ends, or the other
  player's game is lost, both go back to the ONLINE screen (LOBBIES, still
  in the lobby; CONNECTION LOST in a notice when the link went) instead of
  the original's screens, which led to the main menu or its old
  "searching for players" lobby (Mary).
- Checked with two copies of the game on one PC: same rules, the fight;
  different rules, refused on both with the notice; HOST ADVANTAGE OFF,
  the same side and stage on both in four fights, no desyncs; a game
  closed mid-fight, the other back in the lobby. Not seen yet: a fight won
  and then back in the lobby. Mary has not played these yet.

## 0.4.6 beta (2026-11-12)

- **Discord Rich Presence** (Mary): while the game runs, the player's
  Discord profile shows "Playing UMK3 iOS Decomp" with the HD dragon icon
  of the Steam artwork, the mode (main menu, arcade, survival, karnage,
  treasures, local versus, training, online), the fighters and the time
  played, in the game's language. It talks to the Discord app already open
  on the PC: no account to link, no SDK. In an online lobby the profile
  shows the lobby and a **Join** button that takes a friend's open game into
  it. PLAY > SHOW ON DISCORD WHAT YOU PLAY turns it off (`umk3.ini
  discord=0`). **Mary saw it on her profile** (2026-11-12). Join between
  two accounts not tried yet. See [DISCORD-PRESENCE.md](DISCORD-PRESENCE.md).

- **STEAM** in the launcher: ADD TO STEAM puts the launcher in the Steam
  library as "Ultimate Mortal Kombat 3 IOS Decomp" (a non-Steam game, like
  any other you add by hand). It comes with its portrait and wide covers,
  hero banner, logo and icon from SteamGridDB's page for the game, chosen
  by itself, and no key is needed. Steam is closed and reopened by itself
  for it. Other images can be chosen in STEAMGRIDDB and DOWNLOADED. Only
  your Steam name is shown, never ids. *Mary confirmed the game added to
  her Steam library.*

- **The CHARACTER VIEWER reorganised** (Mary, 2026-11-12):
  - FIGHTERS opens on a page of its own with the whole roster, each by its
    select-screen portrait; a click opens the fighter in the viewer, and
    BACK TO THE ROSTER returns to the page. Beside the fighter: his
    model, FROZEN, his special models, the derived models (headless,
    babality ...) and all his textures, each opening in place.
  - **SPECIAL MODELS**: Raiden (Nightwolf's Friendship, hidden in
    `NIGHTWOLF_STANDARD.meshset`, eleven frames of the change, FRAME
    picks one) first; then the other models hidden in the fighters' own
    files (the animalities' animals, the arcade cabinets, the snowman ...)
    and the ANIMALITY_ / FRIENDSHIP_ files. They export from EXPORT too.
  - **ONLY WHAT THE MOD REPLACES**: with a mod chosen in SHOW WITH, a
    checkbox cuts the roster, the special and other models, the textures
    and a model's TEXTURES tab to what the mod has; TEXTURES (the page)
    has the same checkbox, its fighters and stages cut too.
  - **EXPORT ONLY THE LAYERS SHOWN**: the EXPORT tab writes the model with
    only the meshes LAYERS has on (FBX, GLB, USD, OBJ).
  - The MODS pages take the whole window: no command bar (its keys still
    work) and narrower margins.
  Tried in the UI harness with the test folder's files (the roster page,
  Nightwolf's page, Raiden's frames, the filter with Sonya Blade MKX, the
  layers export of Sindel without her hair and of one Raiden frame). In the
  test folder's launcher; **Mary has not looked at it yet.**

- **LOBBIES in the ONLINE screen** (Mary): the open lobbies, refreshed
  every 5 seconds and with REFRESH, ALL or only those with MY RULES, a box
  that finds a lobby by its name as you type or joins one by its key;
  CREATE LOBBY with its name, PUBLIC / PRIVATE, 2 to 8 players and the
  rules (the rules window, with HOST ADVANTAGE). In a lobby: the players'
  banners with HOST and READY, the key with COPY, READY and LEAVE; the
  host changes the rules, makes it public or private, and for the player
  chosen FIGHT, KICK or MAKE HOST. Anyone invites a player by their code
  or a friend's (their ONLINE screen open); the invite shows at the top of
  the list with JOIN. FIGHT connects both and goes to the select screen.
  Tested with two copies of the game on one PC: create, join, invite,
  ready, the call, the select screen, the online fight. **Mary has not
  played it yet.** Mary tried the key (2026-11-12): it works. Then (Mary)
  the key is the host's to choose, 4 to 12 letters or digits, in CREATE
  LOBBY (empty: one made up) or changed in the room; checked: a private
  lobby keyed MARY2026, joined by typing that key.
- **The players' banners online** (Mary): the online select screen and the
  versus screen show both players in the banner of the ONLINE screen, not
  the old badge. Seen on the select screen. (The fight's names are PR #209's
  gold plates.)
- **A second monitor** (Mary): on a 60 Hz monitor beside a 180 Hz main the
  game ran at 20 frames a second; it now reads the refresh of the monitor
  the window is on, again when it moves. Checked 60 -> 180 -> 60 Hz.
- **Online lobbies, the core**: creating, finding (public, or private by a
  six-letter key), joining and leaving EOS lobbies, with the rules, the
  members' names, looks and READY, kick and promote; the lobby's owner
  calls a member and hosts the fight. A promoted host no longer blanks the
  lobby's name, rules and key.

## 0.4.5 beta (2026-11-12)

- **TRAINING has its own screen** (Mary): player one's fighter's moves
  in a small window in the left corner (SPECIAL MOVES, FINISHING MOVES or
  KOMBOS, the moves list's own tables), and in the right corner every
  input pressed, newest on top, with the ticks it was held. With the touch
  controls hidden the buttons are the player's pad's (or keys'). The pause
  menu has two rows more: MOVES (OFF / SPECIALS / FINISHERS / KOMBOS) and
  INPUTS ON SCREEN. Training uses one player's touch controls, and the VS
  RULES are not applied to it. **Mary played it.**

- **VS RULES in the local versus** (Mary): SELECT on the select screen
  opens the rules in the ONLINE look -- ROUNDS (1/3/5), a SERIES of fights
  (one, best of 3, best of 5), TIME (30/60/99/infinite), KODES, KOMBO
  SLIDE. Kodes are ticked in their own window, as many as wanted. A coin
  each past two round wins. The same rules block will travel with the
  online lobbies. **Mary played it** (the window, the kodes, the frame
  rate).
- **A RULES button in the select screen's top left corner** (Mary), with
  the rules under it; a click opens them. Its own key in CONTROLS
  (VERSUS RULES, R unless changed) and its own pad button (SELECT unless
  changed); the moves list's key no longer opens them. **Mary played it.**
- **DUELO against the CPU** (Mary): a box beside OK says who player two
  is -- PLAYER 2, or CPU and its level (1 to 10). A click changes it, the
  arrows change the level, and player two's START joins. Against the CPU,
  player one picks both fighters. **Mary played it.**

## 0.4.4 beta (2026-11-12)

- **Shao Kahn's Lost Treasures fight their own opponents again** (a GitHub
  report): every treasure was a fight against Shao Kahn, because a block of
  the game's fight setup was missing from the transcription. Now as on the
  device: Motaro, Noob Saibot, random ladder line-ups, a CPU-against-CPU
  fight, and the three endurance treasures with their queues.
- **With the touch controls hidden, a click no longer moves the fighter**.
- **First start: ORIGINAL or ENHANCED** (Mary): the iPhone's game as it
  was, or the screen's largest resolution, no touch controls and ENHANCED
  LIGHTING. A folder that already had settings can keep them.
- **New folders start at the screen's largest resolution**, borderless,
  with the touch controls hidden.
- **WHAT'S NEW**: the launcher shows each version's news once, and again
  from UPDATES.
- **First start without an account** (Mary): a window to make one or log
  in, or play without; shown once.
- **The launcher's FRIENDS look like the game's**: FRIENDS (n) and + ADD
  FRIEND on a black steel bar, each friend on their own banner with their
  fighter and gradient, and CHALLENGE (RETAR).
- **Debug menu (F2) > MENUS > UNLOCK EVERYTHING**: the hidden fighters,
  every treasure and every ending, saved -- to try the Lost Treasures.
- Mary tried it in the test folder and asked for the release: the Lost
  Treasures (each with its own opponents, after UNLOCK EVERYTHING), ENHANCED
  at the first start, WHAT'S NEW, the friends in the game.

## 0.4.3 beta (2026-11-07)

- **The replay player in the ONLINE screen's look** (Mary): a stone panel
  under a gold bar, the steel plates with bone-white pictures, PLAY / PAUSE
  the red plate, the fight played in blood with a gold knob, the game's
  font; the top corners, the replay list, the loading screen and the
  hidden player's hint too. The mouse's boxes are where they were.
- **STAGE SELECT's list shows every stage, nothing to scroll**: up to five
  rows, the pictures sized to the rows filled (the game's 16 in four rows
  of four), each name on a dark band across its picture's foot.
- **Esc's settings menu**: the black box beside the categories is gone --
  0.4.2 framed the icon in the engine's pixels instead of the menu's space;
  under the categories now the player's banner as the game shows it (the
  gradient on steel, the fighter out of it, the name and id).

## 0.4.2 beta (2026-11-07)

- **STAGE SELECT in the ONLINE screen's look and life** (Mary): the chosen
  stage large behind everything, dimmed; a stone panel in gold and bronze
  rising in; the heading's steel plate; the picture in a gold frame with
  gold chevrons, sliding in from the side it was turned to; in the list,
  the pictures lit under the mouse and the chosen one pulsing red; the
  buttons the ONLINE plates, SELECT the red one. The ONLINE pieces are lent
  by FrontEnd.c (`PortSkin*`, `OnButtonLook` split from `OnButton`).
  `UMK3_STAGE_PREVIEW=<tick>[:list]` opens it for a screenshot.
- The launcher's player badge is the game's ONLINE top badge -- a small
  Player Banner, the fighter out of its end, the name and EDIT PROFILE --
  docked in the command bar's left end, the gradient to its slanted tip.
- PROFILE: IDENTITY and the background's editor side by side; the banner's
  steel grain laid in overlay, so the gradient keeps its colour; the ONLINE
  banner's grain only in shade, with the launcher's slow moving light.

- **The launcher renewed** (Mary's brief): UMK3 Xbox 360's menu kept in
  its places -- the rings, the menu down the curve, the description box, the
  command bar -- and re-cast in dark blued steel, slate and smoke, with gold
  for the details and deep red for what is chosen: the same family as the
  ONLINE screen. Stone and brushed steel are SVG noise and the corner
  brackets, separators and sigils SVG shapes (`ui/gen_materials.py` writes
  `theme/materials.css`; no image files, no dependency). Every page is a
  stone panel in a steel frame with a gold bar on top; buttons are iron
  plates, the important one the red plate; headings heavy capitals with a
  sigil; MODS' seven pages fit one row.
- **PROFILE rebuilt**: the **Player Banner** on top -- the player's own
  gradient on brushed steel, a slow sheen, the fighter standing out of it
  with no box, the name, the account's state, the id and the favourite --
  stays in sight while the page scrolls. Under it IDENTITY (the name; the
  fighter, chosen in a window over a darkened screen with every fighter's
  icon and name; the outfit) and LOOK (the gradient editor, unchanged in
  how it works).
- **The icon and the favourite fighter are one**, everywhere: profiles.ini
  keeps writing its ninth field, now always the icon (launcher
  `lib/profiles.js`, game `runtime/profiles.c`); the ONLINE editor's
  favourite row shows the fighter and opens the gallery, which picks both.
- **ACCOUNT** keeps every function and every call; the page is grouped in
  boxes -- the session and e-mail, the recovery (gold), deleting (red) -- and
  a recovery code shown stands in a gold-framed plate. **FRIENDS**, **REPLAYS**
  and the **MOD MANAGER** (its how-to now a strip above the list) are plates
  of black steel; the editors' pink and lavender are gold, steel and red.
- **The game**: Esc's settings menu has no PROFILE page any more (the
  launcher edits the profile); the player's icon under the categories stays,
  in a bronze frame with a gold lip. The ONLINE screen's banners are drawn
  as the launcher's: the gradient whole on steel, a gold bar on top, the red
  line under, dark steel uprights.

## 0.4.1 beta (2026-11-07)

- **The ONLINE screen's new skin** (Mary's references: MK Deception's and
  MK Armageddon's ONLINE KOMBAT, MK9's Gearworks, MK11's menus, MK3's
  stages): black panels in a frame of antique gold with flared corners,
  dark header pills edged in gold, buttons edged in gold (the main one
  oxblood), a gold-framed title bar with end caps, gold, bone and silver
  words, a grey-green mist. Nothing moved: every position and size is the
  same.
- **A stage behind each section**, darkened: HOME the Graveyard, PROFILE
  the Soul Chamber, LOBBIES the Subway, QUICK MATCH the Bell Tower, PARTY
  the Temple; crossfaded when the section changes.
- **AUDIO > MENU CLICK SOUND**: the menus' press sound can be muted
  (umk3.ini `menu_clicks=`), asked by players.
- **The ONLINE screen's materials** (Mary's "final visual polish" brief):
  the panels are dark stone, a little see-through, with an inner shadow,
  dark bronze uprights, a beam of aged gold and gold corner brackets; the
  metals are textured (brushed, tarnished, scratched, bevelled); headings
  are black steel plates with a red edge; buttons are black steel framed in
  bronze, gold under the mouse, deep red with gold chevrons when chosen with
  the pad, sunk when pressed; the chosen section is deep red with a gold
  bar; every word has a shadow; each section has a faint air of its own
  over its stage. Positions and sizes unchanged.
- **Player Banners are metal**: the player's own gradient stays, a
  brushed metal sheen over it (light, shade, scratches), in a bronze mount.
  The editor's windows are stone, not flat navy; the gold has more relief
  (a lit lip, a cast shadow); a button chosen with the pad is a lit metal
  plate; separators are engraved, with a sigil and a stud; secondary words
  are brighter. COMING SOON lists the new fight modes: TAG TEAM, SIMUL,
  KING OF THE HILL.
- **Player Banners, worn steel** (Mary's reference, a weathered steel tag):
  a 512 x 128 steel plate (brushed, grimed, pitted, scratched) under the
  player's gradient, its grain through the colour, a finer sheen, a bevelled
  rim, ends in shade. The text boxes (MY PROFILE's name) are wells in black
  steel framed in bronze, gold while typing; the last navy leftovers are gone.

## 0.4.0 beta (2026-11-06) — the new ONLINE screen

Published 2026-11-06 as the GitHub pre-release `v0.4.0-beta`. Tried by
Mary in her test folder while it was made (the ONLINE screen, MY PROFILE,
the gradient window); not yet played online between two machines.

- **MY PROFILE's background, PERSONAL**: a window over the editor, the
  rest darkened -- the banner previewed on top, a dial (dragged, or by 5
  degrees), FROM and TO with the chosen one's hex, presets in UMK3's
  colours, the CSS (typed, copied, cleared), SAVE and CANCEL. A click on
  FROM or TO opens a small colour window: saturation and brightness, the
  hue, R G B typed, DONE and BACK. The editor's controls are smaller and
  no longer overlap.

### The ONLINE screen

- **MY PROFILE's gradient editor, detailed** (Mary): the same panel, with
  the launcher picker's abilities -- FROM and TO each with the palette's
  arrows, a swatch and its hex typed (#RRGGBB, applied as it is typed), the
  direction 0 to 359 degrees (arrows of 5, the number typed, a dial),
  ten presets of UMK3's colours (Midnight, Ice Storm, Blood, Spectral,
  Venom, Inferno, Ancient Gold, Silver, Crimson Night, Electric Blue; no
  pink), and ADVANCED: the gradient as CSS, copied, typed and applied when
  valid (one colour, or linear-gradient with deg or to top / right /
  bottom / left and two colours), taken again from the controls, cleared.
  DEFAULT now puts back only the background. The banner above is the
  preview; nothing is kept until SAVE. The launcher's editor is untouched.
- The OPTIONS entries are centred again with EDIT PROFILE among them, and
  the main menu's banner is smaller (Mary).

- **PROFILE** takes FRIENDS' and INVITATIONS' place (Mary): the sections are
  HOME, PROFILE, LOBBIES, QUICK MATCH and PARTY. PROFILE has MY PROFILE --
  name, avatar, outfit, favourite fighter (a gallery of the 24) and the
  gradient (light, dark or custom, two colours, the direction), with the
  banner previewed as it changes and SAVE, CANCEL and DEFAULTS; a new name
  is checked by the account's server and refused when another player has
  it -- FRIENDS (challenge, join or decline a fight, remove a friend, add
  one by player ID), REQUESTS RECEIVED (accept, decline) and REQUESTS SENT
  (cancel). A count on PROFILE says what waits, red while some of it is
  new; a new request or invite shows a notice once.
- **Players online**: HOME and the top of the screen say how many players
  have the ONLINE screen open (games from this version on).
- **The main menu's badge** is a small player banner; a click opens MY
  PROFILE, and OPTIONS has EDIT PROFILE.
- **Esc, AUDIO and VIDEO SETTINGS stopped working after visiting ONLINE**
  (Mary): leaving the screen left the network session open. Fixed. The
  debug menu (F2) is now off on the ONLINE screen too, like the settings
  menu.
- HOME's statistics say WINS and LOSSES (Mary).

- **The ONLINE screen's new look** (Mary's visual brief, 2026-11-06): panels
  with depth (a diagonal gradient from navy to black that lets the cemetery
  through, a light along the top edge, a darker bottom, a soft shadow),
  buttons in gradients whose states are told apart (normal, under the
  mouse, chosen with the keys or the pad in red, pressed, off), tabs with
  separators, a glow over the red bar and a count of the invites waiting.
- **Player Banners**: every player is a horizontal banner in their own
  profile gradient -- exactly the one they chose, over the whole banner --
  with their fighter (the VERSUS art, transparent) standing out of its left
  end. HOME's banner carries the name, the state, the player ID with COPY,
  and the game's own statistics (human wins and losses, best win streak,
  fatalities, flawless, favourite character). FRIENDS: a list of banners
  and the chosen friend's banner, big, with INVITE TO FIGHT.
  INVITATIONS: received (ACCEPT, DECLINE) and sent. LOBBIES, QUICK MATCH
  and PARTY show what exists (you, as the party's leader) with their
  actions off until their stages come.
- **Statistics were lost at every start** (a decomp bug): the save was
  loaded into a second copy of the stats nobody read, so the STATS screen
  and now the profile showed only the session's numbers. Fixed: they load
  into the one block the binary has. Each fighter's play count (the
  favourite character) only starts counting from this build.

- **ONLINE has sections**: HOME, FRIENDS, INVITATIONS, LOBBIES, QUICK
  MATCH and PARTY along the top, over the same night cemetery and moon,
  in translucent panels with the MK red along their top; a red bar slides
  to the section and each one fades in. HOME has the profile, your code and
  COPY, FIND BY CODE and the state of the connection; FRIENDS and
  INVITATIONS have what the launcher's account gives (up to six rows).
  LOBBIES, QUICK MATCH and PARTY say they are coming (the next stages).
  The mouse lights the button under it; the keyboard and the pad move
  between every button. The code box takes the keys only once it is
  clicked (Esc gives them back); Ctrl+V pastes anywhere on HOME. Checked by
  Claude in the test folder (with Mary's permission to open the game):
  clicks, the sections, typing a code, the keyboard; not yet played online
  between two machines.
### Updates always reach the player

- **An update from the launcher now always gives the new game.** Mary:
  players who updated from the launcher kept the old game. The update now
  closes the game and the launcher by force (whatever still runs from the
  folder is stopped, not waited for), throws away the compiled objects and
  marks the folder; until the game has been compiled again, PLAY, a replay
  and a friend's JOIN compile first, also when the launcher is opened by
  hand. Checked on the test folder: with the mark there, the launcher
  compiled on opening and the mark went. The forced close in apply.ps1
  was checked by generating the script (it parses), not by a real update.
### The intros' ambient occlusion

Built in Mary's test folder; she played it on Direct3D 12 and confirmed the fix.

- **AMBIENT OCCLUSION in the intros, again**: the stage's occlusion was
  still painted over the fighters in some intros (Mary: Motaro on the
  balcony). In those intros the fighters are drawn blended, and the
  occlusion's depth pass skips blended draws, so the fighters' pixels read
  the occlusion of the wall behind them (the diagnostic log said
  `fighters' draws 1 (blended 1, ...)`). The fighters are now a layer of
  their own: the depth pass marks them in the alpha channel, the occlusion
  pass and the blur only mix samples of the same layer, and a fighter's
  pixel only takes the fighters' occlusion -- none at all when the fighter
  is not in the depth (`rgl_ff.c` `ao_passes`, `shaders/ff.frag`,
  `shaders/ff.hlsl`). `tests/rgl_test.c`: OpenGL passes; Vulkan and
  Direct3D 12 fail the same 5 shadow checks as before this change (checked
  against a build of main).

## 0.3.1b beta (2026-11-06) — frame time and LOW LATENCY

Published 2026-11-06 as the GitHub pre-release `v0.3.1-beta.b`: the fix
below and the two entries after it (no plain 0.3.1 was published). Played
by Mary in her test folder (Direct3D 12).

- **AMBIENT OCCLUSION in the intros**: the occlusion of the stage was
  painted over the fighter (Mary: Ermac in the graveyard). The intros clear
  the depth before drawing the fighters, so they stand in front of the
  stage whatever is nearer; the occlusion's depth pass skipped that clear,
  so where a piece of the stage was nearer than the fighter, the depth was
  the stage's and so was the occlusion. The pass now keeps the clear
  (`rgl_ff.c`, `ao_passes`; the log says `ambient occlusion: a depth clear
  between the scene's draws, kept`, seen in Mary's run). Also guarded, not
  seen: a fighter with a projection or viewport of his own goes into the
  depth from his own draws, each placed by its viewport.

## Since 0.3.0: LOW LATENCY, Sindel's smooth idle, the moves list's mod portrait (2026-11-06)

Played by Mary in her test folder (Direct3D 12): Sindel's idle smooth, the
moves list's portrait from her texture pack with no FPS drop.

- **LOW LATENCY** (on by default; `low_latency=` in `umk3.ini`, the VIDEO
  page, the launcher): at most one frame waits between a tick and the
  screen. Direct3D 12 uses a waitable swap chain at frame latency 1 and,
  with VSYNC, waits for the display after each present; Vulkan waits for
  each present with `VK_KHR_present_wait` where the driver has it (the log
  says `vulkan: present wait on`); OpenGL on SDL calls `glFinish` after the
  swap, as Windows already did. The keys were already read right before
  each tick; what queued was the present. Off, frames may queue as before.
  Ticks, rollback and replays are unchanged. The plan and the measurements:
  [research/INPUT-LATENCY.md](research/INPUT-LATENCY.md).
- **Sindel's idle was not smoothed** (SMOOTH ANIMATIONS). The game's
  `IsLiaProblem` refuses blends on five of her frames, two of them her
  stance (LIASTANCE1 and 5, frames 257 and 261), so the idle stepped on
  four of its nine changes. SMOOTH ANIMATIONS no longer asks it; in the
  binary it only refuses blends in a fight, where nothing is blended.
- **The moves list's portrait** is the select screen's, texture pack
  included: it now looks in the mods first. A mod's HD portrait (1080x1080)
  took 40-100 ms to decode when the list first opened, an FPS drop; both
  fighters' are now loaded while the fight loads.

## After 0.3.0: frames back under 16.7 ms (2026-11-06)

Mary saw stutters in SMOOTH ANIMATIONS (Sindel) and drops in fps: fights
ran 17-19 ms a frame, and every frame past 16.7 ms runs two ticks, which
the frame blending shows. Two costs of ENHANCED LIGHTING cut
(`rgl_ff.c`): smooth normals are no longer summed every frame for a mesh
past 20,000 triangles (SMOOTH MODELS' level 2: Sindel 60,000) -- the
shaders take each face's from the derivatives, the same on so dense a
mesh; and the point lights' shadows send each cube face only the
triangles it sees, not the fighters six times a light.

## 0.3.0 beta (2026-11-06) — ENHANCED LIGHTING

Published 2026-11-06 as the GitHub pre-release `v0.3.0-beta`. Played by
Mary in her test folder through every step below (Direct3D 12); Vulkan
built and run by the same code, OpenGL without any of it.

**ENHANCED LIGHTING** (Vulkan and DirectX 12; `rt_shadows=1`, the GRAPHICS
page and the launcher), everything in the entries below since 0.2.1:
real-time shadows; relief and specular on every texture, the game's and a
pack's; mipmaps; every glow a coloured light, the two strongest casting
the fighters' shadows; each stage lit by its sky; per-stage lighting files
(`lighting/<scene>.ini`); emissive materials; AMBIENT OCCLUSION (on/off).
Also: PVRTC's block grid smoothed (every renderer); every fighter's
KOMBOS in the moves list; the launcher no longer drops the game's own
settings.

Lighting files ship for Kahn's Kave, The Rooftop, The Bridge, The Bell
Tower, Jade's Desert, The Graveyard, The Balcony and The Temple; the rest
are lit as measured.

## Since the last entry: AO over everything, emissive materials, The Temple and The Balcony (2026-11-06)

- **AMBIENT OCCLUSION** fixed and made visible. Mary's debug views (the
  debug menu's AMBIENT OCCLUSION VIEW: the occlusion after and before the
  blur, the depth, the normals, the final contribution) showed the depth
  and normals right and the occlusion all but empty: the radius was given
  in world units, but the occlusion works in the camera's, which the
  game's view scales about 5x -- it was a fifth of what it meant. Now
  converted by the view's own scale (`ao_radius` 0.6 world units); HBAO
  takes at least four directions (two left most pixels blind); the
  result is squared; it is applied last, over the dynamic lights and the
  fighters' light, a fighter as much as the stage. One on/off option in
  the menu and the launcher (`ao=` still picks Crytek/Alchemy by hand).
- **Emissive materials**: the game's fullbright meshes and a stage file's
  `emissive=` ones are drawn self-lit (no shadow, occlusion or tint) and
  each lights its surroundings in its texture's colour (`rgl_ff.c`, the
  `lime_port_mesh_fullbright` hook). Kahn's Kave's lava and fires.
- **Specular maps** were already there, made from each texture as the
  relief is.
- **The Temple**: `relief=1.6` (a new key), its four braziers warm on the
  fighters (the middle two with shadows), the openings behind its arches a
  cool green. **The Balcony**: its torches stronger.
- **The startup stall** (the GPU seconds on the first frame: the driver
  finishing the shader): the HLSL loops are no longer unrolled, the DXBC
  38% smaller. Shorter; may not be gone.
- Jade's Desert (warm daylight) and The Graveyard (night, moonlight)
  lighting files; The Bell Tower's windows are the night sky.

## AMBIENT OCCLUSION; The Bridge's and The Bell Tower's lighting (2026-11-06, after 0.2.1)

Part of ENHANCED LIGHTING (Vulkan, Direct3D 12). Mary played it: no lag
once made cheaper.

- **AMBIENT OCCLUSION** (`umk3.ini ao=0..3`, the settings menu's AMBIENT
  OCCLUSION row: off, Crytek SSAO, HBAO, Alchemy AO; HBAO by default),
  after `research/AMBIENT-OCCLUSION.md`, written from the papers. Each
  flush (`rgl_ff.c` `ao_passes`): the scene's distance into a target at
  half the 3D resolution -- the stage's held opaque draws, and the
  fighters from their base meshes (the triangles held for the key light's
  map; sending the smoothed ones again cost ~3 ms a frame, Mary saw the
  drop) -- then a full-screen occlusion pass and a 5x5 blur that keeps to
  its own depth. Every lit draw darkens its own colour by it (never the
  dynamic lights'), a fighter by 70%, less where the map's shadow already
  is, never below 0.40. Keys: `ao_radius` (1.0), `ao_intensity` (1.8),
  `ao_bias`, `ao_samples` (8), `ao_blur`, `ao_scale` (0.5), `ao_floor`.
  The backends got a fourth texture, the screen map (`screen_map`: Vulkan
  binding 4, D3D12 t3); the light block carries the projection, the
  viewport and the settings.
- **The Bridge**: its sky (`skyplane`) and far skyline (`4`) without
  relief: on the painted clouds it looked lumpy.
- **The Bell Tower**: light the colour of its picture, not its sky (warm
  amber), the night sky's cool blue through its three windows, and a warm
  light on the wooden floor from above.
- **The startup freeze** came back (3.6 s in one present before the main
  menu, all in running the frame's commands, no pipeline made). The D3D12
  diagnostic now splits it into the texture uploads since the last
  present (count, lists, MB, time run and waited for, time releasing).
  Not fixed yet.

## Each stage's sky, lighting files, smoother PVRTC (2026-11-06, after 0.2.1)

Part of ENHANCED LIGHTING unless said. Mary played each step: The Rooftop
reddish, Kahn's Kave toned down, the select screen back to normal, the
sky's grid gone.

- **Each stage's light from its own sky** (Mary: The Rooftop's red sky).
  The stage's far draws give its sky's colour, each weighed by its size
  times its saturation squared, so the dominant hue wins over a grey
  skyline (`rgl_ff.c` `sky_note`, `sky_build`). It tints everything the
  lights reach (stage and fighters alike), the hue at white's brightness
  mixed in at 0.80 from above and 85% of that from below; a grey sky adds
  nothing. Only while a stage's `_LEVEL_SCENE` is loaded
  (`lime_port_meshset_event`): the select screen's fighters came back red.
- **A dark stage lights its fighters slightly** (Mary: 0.1-0.2): up to
  0.15 of their texture's colour as the stage's mean brightness falls
  from 0.08 to 0.04 (linear).
- **Lighting files per stage**: `lighting/<scene>.ini` beside the game
  (shipped in `launcher/lighting/`, copied at extraction and in the
  release; `README.txt` has the keys): `sky_strength`, `sky_color`,
  `fighter_lift`, `glow_power`, `no_relief=<meshes>`, and up to 8
  `[light]`s (point, spot, directional) placed in the world or anchored to
  a stage mesh by name -- RenderMesh.c names each mesh as it is drawn
  (`lime_port_mesh_name`), and the log lists them with their places as a
  stage loads. `shadows=1` gives a file's point light the fighters'
  shadows ahead of the glows. Kahn's Kave: sky at 0.45, fighters' light
  0.15, a warm light at the lava, a spot on the throne. The Rooftop: sky
  at 1.5, its backdrop and swirl without relief.
- **The fighters react more to the glows' colours** as they near them:
  their response 90% (was 60%), and the falloff softer (1 + 4x^2).
- **PVRTC's block grid smoothed** (all renderers, with or without
  ENHANCED LIGHTING): Mary saw a grid of lines in The Rooftop's sky; it is
  `ROOFTOP_BACKDROP.pvr`'s own 4x4 compression blocks. At decode,
  `lime/pvr.c` `pvr_deblock` blurs (binomial 5x5) where a 5x5 window's
  colour range is under 10/255, fading out by 26: gradients only, never an
  edge.
- **The startup freeze** Mary saw (a 2.5-5 s present before the main
  menu, three runs) did not come back; `rgl_d3d12.c` prints a
  `d3d12 slow present:` breakdown and any pipeline compiled in play,
  should it.

## Every fighter's kombos in the moves list (2026-11-06, after 0.2.1)

Mary played it: works.

- **The KOMBOS column showed "-" for 11 fighters** (Kano, Sindel, Sektor,
  Kung Lao, Kabal, Shang Tsung, Smoke, Mileena, Reptile, classic Sub-Zero
  and Smoke). Their kombos now come from the fight engine's kombo trees,
  as Cyrax's do. Each row is the buttons in order (B+HK for the
  roundhouse); a row repeated in a tree, such as Mileena's, is shown once.

## Cyrax's kombos in the moves list (2026-11-06, after 0.2.1)

Mary played it: works.

- **The moves list's KOMBOS column showed "-" for Cyrax.** The binary's
  moves tables (`MovesListTab`) have no kombo section for him. His kombos
  are in the fight engine's own kombo trees, and the column now reads them
  from there: HP, HP, LP; HP, HP, HK, HP, HK, HK; HK, HK, B+HK (P and K with
  5 buttons). Kano, Sindel, Sektor, Kung Lao, Kabal, Shang Tsung, Smoke,
  Mileena, Reptile and the two classic fighters still show "-": some of
  their trees hold entry kinds not decoded yet.

## DYNAMIC LIGHTS' shadows, phase 5 (2026-11-06, after 0.2.1)

Mary played it: everything looks right, though the change is subtle.

- The two strongest point lights (power times reach) cast the fighters'
  shadows all round, as a cube map: six views a little over 90 degrees
  (tan 1.05, so a filter does not run off a face) into 512-texel tiles of
  one target, three across and two rows a light (`rgl_ff.c`
  `point_shadows`). Only the fighters cast, on the stage and the other
  fighter; a fighter skips his own texels. The texel is the key light's
  (packed depth + caster id), so the same shader mode writes it.
- The shaders (`point_shadow`) pick the face the point lies most along,
  turn its depth back into a distance, and take nine taps kept inside the
  tile.
- Backends: a third texture (`shadow_map2`: Vulkan binding 3, D3D12 t2).
- The log says `dynamic lights: point shadows on` the first time.

## DYNAMIC LIGHTS, phases 1-2 (2026-11-06, after 0.2.1)

Part of ENHANCED LIGHTING (Vulkan and Direct3D 12). Mary played it: "se ve
bien".

- **Every glow is a light.** Each additive draw of the scene (a fireball, a
  glow, sparks, a teleport) becomes a point light of its own colour where it
  is: the texture's mean colour (`tex_avg`, measured at upload) times the
  draw's vertex colour. Draws close together are merged, up to 16
  (`rgl_ff.c` `emit_note`, `lights_build`). Radius 6x the draw's size,
  2.5-12 units; power 2.5. The log prints a `dynamic lights:` line every
  600 flushes with the count, the first light's place, radius and colour.
- **Per pixel, on the stage and the fighters**, added over the game's own
  light (Blinn-Phong in linear light, a smooth window to 0 at the radius,
  spot cones by smoothstep); a stage with no glows looks as before. Spot
  and directional lights are in the shader and the block but nothing places
  them yet (a stage's lighting file, phase 4).
- **Normals.** The stage's are the `.meshset`'s own: the 12 bytes the loader
  skipped after u, v are unit normals matching the faces (checked over the
  stage and fighter files). Kept outside the engine heap, keyed by the
  mesh's vertex block (`RenderMesh.c` `pn_keep`), sent with
  `glNormalPointer` only while ENHANCED LIGHTING is on
  (`lime_port_dyn_normals`), so the GL-trace tests see the original calls.
  The fighters' light is baked per frame, so their smooth normals are made
  from their triangles in `rgl_ff.c` `tris_indexed` (a mirrored fighter's
  winding flipped by the matrix's determinant).
- **Renderer**: `rgl_vtx` gained the world normal and position (68 bytes);
  `rgl_frag` gained `lit`; the light block (`rgl_light_block`, 1088 bytes)
  is a dynamic uniform buffer in a ring in Vulkan and a root CBV in the
  upload buffer in Direct3D 12 (`lights` backend call).

Not yet: shadows from these lights (phase 5), each stage's sky colour,
lighting files per stage and fighter, OpenGL
([research/DYNAMIC-LIGHTING.md](research/DYNAMIC-LIGHTING.md)).

## ENHANCED LIGHTING (2026-11-06, after 0.2.1)

REAL-TIME SHADOWS became **ENHANCED LIGHTING** (the same `rt_shadows=1`
in umk3.ini, so a setting already on stays on), Vulkan and Direct3D 12.
Mary saw it in her test folder: the stage relief, the far textures without
moire, and the backdrop with no seams. Not yet played as a whole.

- **Relief on every texture** (Mary, after NormalmapGenerator and DK's GTA
  SA normal map plugin): the shader takes each texture as its own normal
  map as it draws -- its brightness a height, its Sobel slopes the tilt,
  plus the slopes two mip levels down for the large shapes -- the game's
  textures and a pack's alike, with nothing to prepare. Each texture's mean
  slope is measured once at upload (`rgl_ff.c` `tex_bump`) so a flat iPhone
  texture and a busy HD one come out at the same depth; a flat colour gets
  none. The stage at 1.5, a fighter's skin at 0.15 (their light is painted
  in). Not on what adds light (glows, sparks).
- **Specular** (Blinn-Phong, after the stackgl lighting walkthrough): a
  glint where a bump turns to the light, its specular map the texture's own
  (bright and grey shines; dark or strongly coloured does not); and the
  relief and the glint worked in linear light (gamma 2.2).
- Both in **the texture's own space**, lit from a light fixed there: a
  first version took the normal from each triangle's flat face and shaded
  every face on its own, a seam at each edge (Mary saw them in a backdrop).
- **Mipmaps on every 3D texture** (Mary: a far building broke into moire):
  the levels are made for every texture, and the 3D scene samples them
  trilinear and 16x anisotropic though the game asked for none. Not a
  texture changed in place (its levels would be stale).
- **The launcher kept losing the game's own settings** (Mary: "the
  launcher's settings are not saved"): every change there rewrote
  umk3.ini from the keys it knows, dropping the ones only the game writes
  (`p2key_pause`, `p2key_moves`, `p2key_ok`, `replay_scale`). `lib/ini.js`
  `save` now keeps every line it does not write.
- `rgl_frag` gained `bump` (20 bytes of push / root constants); the
  shaders were rebuilt with `shaders/build.py`.

Next: real-time dynamic lighting (point and spot lights, their shadows, on
the stage and the fighters), planned in
[research/DYNAMIC-LIGHTING.md](research/DYNAMIC-LIGHTING.md).

## 0.2.1 beta (2026-11-05) — online fixes, the moves list, settings in one order

Published 2026-11-05 as the GitHub pre-release `v0.2.1-beta`. Checked in
scripted runs on Mary's PC (two games online over the LAN on one machine)
and by Mary in the menus; **not yet played online between two machines**.
Both players need 0.2.1, built fresh.

- **Settings in one order everywhere** (Mary): VIDEO, GRAPHICS, TEXTURES,
  AUDIO, INTERFACE, then CONTROLS. The launcher's GRAPHICS is SETTINGS, with
  CONTROLS as its last page. In the game, the SETTINGS screen has one
  AUDIO SETTINGS tile in place of MUSIC VOL. and EFFECTS VOL. (off / low /
  medium / high): the two bars and the sound output. VIDEO SETTINGS and
  AUDIO SETTINGS are two pages of one panel (L1 / R1, Q / E); its columns
  start at a category, with a scroll bar when they do not all fit.
- **Bars** under their label, across the row, in every menu (the debug
  menu's FIGHT SPEED ran under a long label) and in the game's own panel.
- **Pause menu** with a pad or the keys (the on-screen controls hidden):
  MOVES LIST, BUTTON SETUP, AUDIO SETTINGS and VIDEO SETTINGS, in place of
  the layout and the two volume lines.
- **INFO AND PAUSE BUTTONS** (INTERFACE, `corner_buttons=`): hidden, a
  click on their corners does nothing; the pad and the keys still open
  them.
- **The moves list:** the fighter's portrait, name and side at the top;
  NEXT / BACK go to the other fighter's list; every column fits its width
  and height, in 4:3, 16:9 and 21:9.
- **Invites:** SENT until the launcher has sent the invite, then INVITE
  again, so it can be sent once more.
- **STAGE SELECT**'s list has a scroll bar.

- **Online rollback was off one boot in two since 0.2.0** ("arena full ...
  save states off" in the log, then "NO SNAPSHOTS"): the textures read ahead
  at boot went into the save-state arena with the game's memory. They take
  the normal heap now. Six boots in a row: none full.
- **An update could leave old compiled code behind**: the launcher kept an
  object when its source was not newer, and an update's sources keep the
  release's dates. A player's build then failed ("undefined symbol:
  rb_sound_ok"), or mixed two versions' code, which makes an online fight
  drift apart. An object is now kept only when its sources have the very
  date and size they had; a failed link rebuilds everything next time.
- **Online desyncs:** every machine now compiles the same floating point
  (no fused multiply-add; Linux no longer builds for its own CPU), so a
  Windows and a Linux player compute the same fight.
- **The settings menu does not open online** (Esc, the pad's combination,
  the replay player's button), as Mary asked.
- **An invite opens ONLINE again:** the launcher starts the game with
  `--screen 51`, which the game read as no screen.
- **The moves list in three columns on one page** (Mary's reference):
  SPECIAL MOVES, FINISHING MOVES and KOMBOS -- the fighter's kombos, a part
  of the game's tables the original never showed. The basic moves follow on
  the next three pages.
- The update check asks the repository by its current name.
- The settings menu fits a 16:9 screen again: with AUDIO it has seven
  categories, and the box ran off the bottom (Mary). The categories are
  closer together from seven on.

## 0.2.0 beta (2026-11-05) — performance, audio, devices, kombos

Published 2026-11-05 as the GitHub pre-release `v0.2.0-beta`
(`UMK3-PC-0.2.0-beta.zip`, `UMK3-PC-0.2.0-beta-linux-x64.tar.gz`).
Checked in scripted runs on Mary's PC (RTX 5070, Direct3D 12); the KOMBO
SLIDE option **tried by Mary**: works.

- **KOMBO SLIDE** (issue #114), the settings menu's GAME and the launcher's
  PLAY: off, a kombo no longer pushes the opponent away (neither the chain
  rule nor the hits' push from the second hit on). The original's by
  default; offline only (online and replays keep the original's).
- **AUDIO**: a page of its own in the game's settings menu and the
  launcher's GRAPHICS: MUSIC and EFFECTS AND VOICES, 0-100 %, as bars that
  take the mouse (a click or a drag), the arrows and the pad; and SOUND
  OUTPUT. The game's settings menu has GRAPHICS CARD too. The bars replace
  the debug menu's FIGHT SPEED text bar and the sharp-edge values.

- **Hits and fatalities no longer drop frames.** The session log was
  unbuffered: every line a write to the disk (~4 ms), and a hit prints
  several. It is now written once a frame (and before a crash report).
- **SMOOTH MODELS costs a fraction:** each model's subdivision becomes a
  table of weights, made once on a thread and checked against the full
  subdivision (largest difference 3e-7); a pose is then one multiply. 6-11 ms
  a frame became 3-4, and a new pose no longer stalls (36-57 ms before). A
  fight's fighters are all smoothed from its first frames (one short wait
  as it starts), never drawn plain first.
- A late frame no longer smooths the catch-up ticks nobody sees.
- **The boot is faster:** 7.7 s to the menus became 3.2 s. The sheets a boot
  took long over are listed in `umk3-preload.txt` and decoded on threads
  from the next boot's first moment.
- The game asks Windows 11 not to slow it in the background (EcoQoS).
- **5 / 6 buttons**: a layout chosen in OPTIONS or the pause menu stays
  (each loading screen put the launcher's back) and is saved in umk3.ini;
  the settings menu's LAYOUT takes at once in a fight too. Likely the Steam
  Deck report (#171): the fight played the 5-button layout.
- **The babality's baby stands on the floor** (Jax, Sindel, Sonya... floated
  by how much taller their arcade sprite was than Sub-Zero's).
- **GRAPHICS CARD and SOUND OUTPUT** in the launcher's GRAPHICS > VIDEO:
  automatic (the most powerful card; the system's output) or one by name.
  Direct3D 12 now picks the card with the most video memory, not the first
  the system lists; OpenGL asks laptop drivers for the discrete one.
- Debug menu: MODE (the menu's, ARCADE, TRAINING) and CPU DIFFICULTY (0-9)
  for START FIGHT.
- The slow-frame line in the log says where a frame went (the game's ticks,
  smoothing, sounds, loading).

## 0.1.23 beta (2026-10-31) — FRIENDS in the game's ONLINE menu

Published 2026-10-31 as the GitHub pre-release `v0.1.23-beta`
(`UMK3-PC-0.1.23-beta.zip`, `UMK3-PC-0.1.23-beta-linux-x64.tar.gz`).
**Tried by Mary** in her test folder: works.

- The game's ONLINE screen has FRIENDS (under COPY): the friends with their
  icon and name, INVITE beside each (the launcher sends it; the screen
  already waits), and JOIN for an invite (found at once). FIND BY CODE goes
  back. Needs a logged-in account.

## 0.1.22 beta (2026-10-31) — invites, friend requests, online fixes

Published 2026-10-31 as the GitHub pre-release `v0.1.22-beta`
(`UMK3-PC-0.1.22-beta.zip`, `UMK3-PC-0.1.22-beta-linux-x64.tar.gz`).
**Tried by Mary** in her test folder; not yet online with two players (her
friend was away), published at her request.

**Online**
- INVITE beside each friend (PROFILE > FRIENDS): your game opens on ONLINE
  and waits; the friend gets a notification and JOIN, and their game opens
  on ONLINE and finds you, no code typed. A game already open finds you
  once ONLINE is opened. Friends only; an invite lasts three minutes.
- The guest sees the host's STAGE SELECT (the stage it shows, as it moves)
  instead of a black screen, and waits as long as it is open.

**Launcher**
- A friend request gets a Windows notification (a click opens PROFILE >
  FRIENDS) and a red dot on PROFILE and FRIENDS while it waits.
- A player with an older launcher is found too: the server takes the
  profile's code and name from the synced progress.
- ACCOUNT: REMOVE EMAIL; SEE RECOVERY CODE opens it in a window of its own
  (an account made before asks the password once and gets a new code).

**Game**
- Online: the other player's attack voices were never heard (the frames
  that brought the late press ran again in silence). A frame run again now
  plays the sounds it did not play the first time.
- Online: a model mod's bone lengths and height (KEEP PROPORTIONS) made the
  two machines run different fights (78 desyncs in one fight). They are
  left out of an online fight, also on a fighter the menu had loaded; the
  model itself still shows.
- SMOOTH MODELS no longer freezes the fight's first frames (0.25 to 0.9 s):
  the sharp edges are set on the build's thread.
- A mod's model has its lighting baked once a session, not at every load.
- The launcher asks for its pictures and icons all at once at start.

## 0.1.21 beta (2026-10-31) — friends, live leaderboards

Published 2026-10-31 as the GitHub pre-release `v0.1.21-beta` (`UMK3-PC-0.1.21-beta.zip`, `UMK3-PC-0.1.21-beta-linux-x64.tar.gz`). **Played by Mary** in her test folder: works.

**Launcher**
- **FRIENDS**: find a player by the profile name (not the login) or by the
  profile code, send a request, accept or decline one, remove a friend.
  Accounts only.
- **PROFILE has three pages now**: PROFILE, ACCOUNT and FRIENDS. ACCOUNT is
  no longer in the main menu.
- The profile code belongs to the account: the same on every PC.
- **No two accounts share a profile name**, whatever the case. A name
  another player has is refused, in the launcher and when it was changed
  in the game.
- **Leaderboards in real time**: while the game runs the launcher sends its
  new scores and fetches everyone's every ten seconds, and the game reads
  the boards again when they change. A new profile name shows on every
  board at once.

**Game**
- A Survival or Shao Kahn run that used the debug menu's help (infinite
  health, frozen clock, another fight speed, win / lose a round, the direct
  fight keys, loading a state, jumping to a fight, screen or boss, forcing a
  finisher) is not posted to the leaderboards. Having the debug menu on, or
  its display options, is fine.

## 0.1.20 beta (2026-10-31) — the game's leaderboards

Published 2026-10-31 as the GitHub pre-release `v0.1.20-beta` (`UMK3-PC-0.1.20-beta.zip`, `UMK3-PC-0.1.20-beta-linux-x64.tar.gz`). **Played by Mary** in her test folder: works, gamepad included.

**Game**
- **LEADERBOARDS work again**, for accounts. Survival and the Shao Kahn
  mode post their scores when the results screen is left; the board shows
  the best of every account, under each player's profile name. A GUEST gets
  the game's own "no internet" instead.
- The board's frame spans the whole width on wide screens (as ACHIEVEMENTS),
  so the scores sit inside it, and with the on-screen controls off it pages
  with L1 / R1 and closes with circle, as ACHIEVEMENTS does.

**Launcher**
- Brings the boards down when PLAY is pressed and takes the game's new
  scores up when it closes (the game has no HTTPS of its own). Offline, the
  last boards stay and the scores wait for the next time.

## 0.1.19 beta (2026-10-30) — accounts, MULTIPLAYER over LAN and Radmin VPN

Published 2026-10-30 as the GitHub pre-release `v0.1.19-beta` (`UMK3-PC-0.1.19-beta.zip`, `UMK3-PC-0.1.19-beta-linux-x64.tar.gz`). **Played by Mary** in her test folder: works.

**Game**
- **PLAY > MULTIPLAYER works again**, on the local network alone (no Epic
  Online Services): the games with that screen open are listed by profile
  name, and choosing one starts the same fight as ONLINE. It reaches
  virtual LANs too (Radmin VPN, Hamachi, ZeroTier). ONLINE is unchanged.
  Port: the original listed players over Bluetooth.

**Launcher**
- **ACCOUNT.** Username and password; email optional. Making an account
  gives a recovery code, shown once (a new one each time it is used). The
  log-in screen warns not to use a personal email or a password used
  anywhere else. Without an account the player is a GUEST: the profile code
  for online play, and no leaderboards.
- **Progress in the cloud.** The profile (and its code) and the game's
  progress (save, tower, survival, achievements, stats, treasures) come
  down when PLAY is pressed and go up when the game closes; the controls and
  settings stay on each PC. Changed on both sides: the player chooses which
  stays, and the other is copied to `save\backup`.
- The server (accounts, progress, leaderboards) is a Cloudflare Worker kept
  in a private repository; only the client (`launcher/app/lib/account.js`)
  is here. Passwords and recovery codes are stored as salted PBKDF2 hashes,
  sealed with AES-GCM; emails are sealed too; each account reads only its
  own data. Leaderboards in the game are not hooked up yet.
- **The menu's nine lines** (ACCOUNT made the ninth) on a symmetric curve,
  QUIT in line again.

## 0.1.18 beta (2026-10-30) — Noob Saibot on the roster, EXPORT ALL textures, settings by category

Published 2026-10-30 as the GitHub pre-release `v0.1.18-beta` (`UMK3-PC-0.1.18-beta.zip`, `UMK3-PC-0.1.18-beta-linux-x64.tar.gz`). **Played by Mary** in her test folder: works.

**Game**
- **Noob Saibot can be chosen** (umk3.ini `noob_saibot=1`: the launcher's
  PLAY page, or GAME in the Esc menu). The game already marks him
  available but its grid has no cell for him; he takes the empty one right
  of Smoke. Offline only: never in an online fight, whatever is set. Port,
  not in the original.
- **The Esc menu's categories:** VIDEO, GRAPHICS, TEXTURES and GAME are now
  separate (they were all under GRAPHICS); GAME holds the interface and
  what changes the game.
- **Resolutions from smallest to largest** in the Esc menu and the
  launcher (umk3.ini keeps width and height, so nothing saved changes).

**Launcher**
- **MODS → TEXTURES: EXPORT ALL** exports every texture of the fighter or
  stage shown, and **EXPORT EVERY FIGHTER / STAGE** the whole group, each
  to its place in `exports\`.
- **GRAPHICS** has a page of its own beside VIDEO, TEXTURES and INTERFACE.
- **CHARACTER EDITOR:** the note now says it as it is: character changes
  (attacks, hitboxes, kombos, data) never apply online; online only models
  and textures count (runtime/mods.c already worked that way).

**Known problems closed** (Mary no longer sees them): the dropped fight
intro frame, the repeated death scream, the Motaro softlock, SCULPT's
"500 Internal Error"; duplicating a fighter is off the list.

## 0.1.17 beta (2026-10-30) — Kombos that share a start, KOMBOS in the CHARACTER EDITOR

Published 2026-10-30 as the GitHub pre-release `v0.1.17-beta` (`UMK3-PC-0.1.17-beta.zip`, `UMK3-PC-0.1.17-beta-linux-x64.tar.gz`). Both changes were **played by Mary** in her test folder: work.

**Game**
- **Kombos that start alike can now be finished either way.** Mileena's
  HK, HK, LK, HK and HK, HK, U+LK, HK share their first hits, and the game
  always took the first: the third hit's list holds LK twice and the
  original picks the first entry for the button pressed, without looking at
  the stick. Holding **up** on that hit now takes the second. The same in
  the five other lists of the game built that way (Kabal, Sonya twice,
  Stryker, Kano). Port, not in the original.

**Launcher**
- **CHARACTER EDITOR → KOMBOS** (new page): every kombo of the fighter, hit
  by hit, as the game's tables have it; each hit's button and strike can be
  changed into the mod.

## 0.1.16 beta (2026-10-30) — MOD HUB

Published 2026-10-30 as the GitHub pre-release `v0.1.16-beta` (`UMK3-PC-0.1.16-beta.zip`, `UMK3-PC-0.1.16-beta-linux-x64.tar.gz`). The MOD HUB was **played by Mary** in her test folder: works.

**Launcher**
- **MOD HUB** (new tab in MODS): lists the mods published in the companion
  repository [MaryNCRT/UMK3-IOS-Mod-Hub](https://github.com/MaryNCRT/UMK3-IOS-Mod-Hub)
  with their pictures, downloads one into `mods\<mod>\` (checked against
  its SHA-256, turned on at the top of the MOD MANAGER) and offers UPDATE
  when a newer version is published. A mod already in `mods\` (copied by
  hand) is recognised by its folder and compared file by file with the
  published zip; UPDATE then downloads only the files that differ, not the
  whole mod. The MODS tab row wraps in a small window instead of pushing
  the page past it (Mary's report). Only the repository's owner and
  collaborators can publish there. First mods: HD NINJAS, Sonya Blade MKX,
  Rain.

## 0.1.15 beta (2026-10-30) — STAGE VIEWER with Blender-style editing, shape keys, stage textures, select-screen music, 4:3 menus

Published 2026-10-30 as the GitHub pre-release `v0.1.15-beta` (`UMK3-PC-0.1.15-beta.zip`, `UMK3-PC-0.1.15-beta-linux-x64.tar.gz`). **Not yet played by Mary** as a whole; the items she reported are marked.

**Game**
- **STAGE SELECT** keeps the select screen's music playing without a break
  (no fade, no stop on the way), and its CANCEL goes back to the select
  screen instead of starting the fight (Mary's report). Online, the host's
  CANCEL still takes the game's own stage, since the guest waits on it.
  STAGE SELECT names and pictures all 16 stages apart (the Subway, Soul
  Chamber and Lair were named Street, Balcony and Kave).
- **4:3:** the ONLINE code box no longer runs off the screen, and the
  settings / Esc menu is sized to the 4:3 picture instead of the 16:9
  window around it (Mary's reports).
- **`repell_func`**, the rule that pushes two close fighters apart, now
  follows the binary when one is above the other (a juggle); checked
  against the binary's own code on 200,000 states. The slight slide in a
  kombo (issue #114) was checked too: it is the original game's rule.

**Launcher**
- **STAGE VIEWER** (new): a stage played as the engine plays it, with the
  effects its events fire, the game's blending, element picking,
  properties and isolate; exported with its animation and effects.
  Elements are edited as in Blender: G / R / S with handles, axis locks and
  typed values, I / Alt+I keyframes, REC, linear or bezier, a dope-sheet
  timeline, and a model editor with shape keys and proportional sculpting.
  Edits are kept per stage (`stage edits\`) and exported as GLB morph
  targets, FBX blend shapes and USD BlendShapes. A **TEXTURES** tab shows
  the stage's textures and replaces them into a mod.
- **REPLACE / EDIT MODEL:** shape keys for fighters (Basis plus keys,
  values keyed per animation frame, sculpting); the T-pose shown too.
- **The timeline** under both editors is Blender-like: transport buttons,
  frame field, a tick a frame, a Summary row, the playhead's frame.
- **CHARACTER VIEWER** can put a playing stage behind the fighter.
- **TARGET MOD** lists every installed mod (it showed only the one typed).
- Editor windows are no longer covered by the launcher's bar or the
  player card; the menu's description text shrinks to fit its box.

**Known problems:** see the [README](../README.md#known-problems-0115-beta).

## 0.1.14b beta (2026-10-30) — Liu Kang's endless scream, SMOOTH WEIGHTS, imported models lit

Not yet played by Mary. 0.1.14 plus:
- **Liu Kang's death scream no longer plays forever.** The Windows mixer
  kept a sound's place as 16.16 in 32 bits, which wraps past 65,536 frames
  (4.1 s); Lkdeath, Skdiemix and Vpdeath are longer. Now 64-bit.
- **Linux sound:** a sound played again starts over instead of doubling.
- **REPLACE MODEL:** SMOOTH WEIGHTS (Blender's Smooth Vertex Weights); GLB
  bone names read from the file (dots kept); kept-proportion models bound
  to bones along their own limbs; Blender's gizmo and G / R keys; FBX read
  as Blender reads it.
- **Imported models are shaded in the fight:** their `.lighting` bake is
  made at load, byte-exact with the game's own.

## 0.1.14 beta (2026-10-30) — REPLACE MODEL like Blender, corrective animation layers

Not yet played by Mary.
- **REPLACE MODEL:** bones moved and rotated with the mouse or G / R and
  X / Y / Z, LOCATION / ROTATION fields mirrored left / right, WEIGHT PAINT,
  Ctrl+Z / Ctrl+Y, reset to a clean T or A pose, Blender's camera (axis
  gizmo, numpad views, orthographic), the file's own rig by default, EDIT
  MODEL on the fighter's current model, a model put over an earlier one
  fitted to the game's rig, the mod's own animations in the preview,
  Mixamo / AccuRig / ValveBiped rigs, KEEP PROPORTIONS, a texture per
  material.
- **Model viewer:** tabs, derived models, layers, thumbnails, floor, solid
  and weight views, CORRECTIVE ANIMATION LAYERS, GLB export, a
  `mod.meta.xml` in every mod.
- **Replays** record and load the rival actually fought; the player can be
  hidden and resized.
- **STAGE SELECT** after the fighters, with a picture for every stage;
  VSYNC option.
- **Custom models:** no black fighters with a large model, no SMOOTH
  MODELS on them, no frames lost to their material parts.

## After 0.1.13: an update stopped by a leftover update\new (2026-10-29, released in 0.1.14)

Mary's update failed with "ENOTEMPTY: directory not empty, rmdir
...\update\new\UMK3-PC-0.1.11-beta\launcher\bin\resources". `unpack`
(`launcher/app/lib/update.js`) cleared `update\new` with one `fs.rmSync`.
An earlier update's copy was still there: apply.ps1 removes it with
`-ErrorAction SilentlyContinue`, and Windows would not let a file in it go
(the usual holder is an antivirus still reading what was just unpacked).
So the update threw before it began.

Now:
- `unpack` retries the removal for two seconds (`maxRetries`).
- What still will not go is left, and the update unpacks into
  `update\new-<time>` beside it.
- Every leftover `new*` is tried again at the next update.
- apply.ps1 / apply.sh remove the folder that update used.

Checks: a test case in `test/update.test.js` (a removal that throws
ENOTEMPTY, then the next update clearing both); launcher tests 14 pass.

The fix runs in the launcher doing the update, so it helps from the next
release on: a launcher of 0.1.13 or older still stops on a leftover. Until
then, close the launcher, delete the `update` folder by hand and update
again (or download the release zip).

## Release 0.1.13 beta (2026-10-29): replays, online delay by ping, Vulkan / Direct3D 12 stutters, 4 GB

Published as the GitHub pre-release `v0.1.13-beta`, packaged as 0.1.12 was:
`UMK3-PC-0.1.13-beta.zip` (`launcher/make_release.py` over `electron-builder
--win dir`) and `UMK3-PC-0.1.13-beta-linux-x64.tar.gz` (`electron-builder
--linux dir`, then `launcher/make_release_linux.py`). It carries the five
"After 0.1.12" sections below. Before publishing, the game was built from
the 1.2.59 .ipa in the unpacked Windows package. Known problems taken off at
Mary's word: Reptile's fatalities (it was not Reptile's alone) and the
Vulkan / Direct3D 12 stutters (fixed below). **Mary has not played this
build yet.**

## After 0.1.12: REPLAYS (2026-10-29, in 0.1.13)

Not yet played by Mary. Asked for so that a fight can be watched again to
find bugs and take logs of them (Melee Unlocked's replays as the model).

**Recording** (`rollback_probe.c`, `GameCode.c`). The probe's recorder
(`UMK3_REPLAY_RECORD`, which replayed a fight identically over 3038 ticks)
now records every fight but an online one, by default, to
`replays/recent/<date>_<p1>_vs_<p2>.umkr` beside the exe; only the newest 5
stay, and one shorter than a second is not kept. umk3.ini `replays=0` turns
it off. The file is the setup -- the fighters, the level, the mode, the ten
`Settings` words and training (`PortPractice`), 18 words now -- the two
seeds, then each tick's two engine words and its result's hashes. A replay
takes the recorded settings back for its one fight, since the buttons and
the difficulty change how it plays. While recording the frame step is pinned
to 1, as online: below 60 FPS the game slows instead of skipping ticks.
Online fights are not recorded yet (their ticks go through `rollback.c`).

**Playing** (`umk3-game --replay replays/<folder>/<file>`, a path inside the
exe's folder). The game goes straight into the fight, as `--fight` does, and
`rp_frame` steps it in `GameCodeMain`'s place. A panel along the bottom
(`debug_menu.c`, drawn like the launcher: violet glass, light rules, buttons
with a rim, play lit) holds the status line, a bar to click or drag, and
buttons: to the start, back 5 s, back a frame, play / pause, on a frame, on
5 s, slower / faster (x1/4 .. x4), and the settings menu; each names itself
when the mouse is over it. Keys: Enter or P play / pause, left / right 5 s
(paused, a frame; held, they repeat), up / down speed, M the start, Esc the
settings. Going back loads the nearest keyframe (a rollback snapshot,
`st_rb_*`, every 120 ticks or more, 47 at most) and runs the ticks between
silent and undrawn, 20 ms of them a frame. Pausing draws the next frame and
puts the state back. At the last tick the player stops. Each tick's result is
compared with the recorded one: a difference shows on the panel and goes to
the log (`replay: tick N DIFFERS`, then `replay: the end ... the same as the
recording` or `DIFFERS`). Windows only for going back and pausing: the
snapshots are Windows only.

**Launcher.** A REPLAYS line on the menu (the eight lines re-centred on the
ring) opens the page (`SecReplays.svelte`, `lib/replays.js`): the keep-the-
last-5 switch, the last fights and the kept ones, each with WATCH, KEEP FOR
GOOD (recent to `replays/saved/`), EXPORT… and DELETE, and IMPORT… and OPEN
FOLDER for the kept ones. `play` passes `--replay` to the game.

**The player's top corners** (asked after the first look at the plan). A
REPLAYS button at the top left opens a list of the last fights and the kept
ones (the newest 8), the one playing marked; picking another switches to it
in the same game: this replay ends (logged as `switched to another
replay`), the game leaves the fight as the debug menu's FIGHT does and the
`--fight` path starts the new one's fighters and level, behind a LOADING
screen with its name; the sticks rest and the keys and mouse do nothing on
the way (`rp_switching`). (The first version started a second copy of the
exe instead; Mary asked for no restart.) An X at
the top right closes the game. Nothing else is drawn across the top, so the
health bars stay in sight; the replay's name moved into the status line.

Checks: Windows build without warnings in the new code, Linux compile 84/84,
launcher tests pass, the page and the menu seen in launcher captures. The
panel and playback have not been seen in the game yet.

## After 0.1.12: online lag over the internet (2026-10-29, in 0.1.13)

Not yet played by Mary. She saw lag in an online fight against another PC.
No 0.1.12 online log was on hand; the last one (0.1.11, over EOS) showed, per
600 frames, 75 to 128 holds (a frame shown again while waiting for the other
side), rollbacks always at the deepest the window allowed (7), and the other
side 6 to 9 frames behind. The input delay was fixed at 2 frames, enough on a
local network, not over the internet. Changes (`rollback.c`, `mp_net.c`):

- Inputs go on the wire when they are taken (`mpnet_flush` ticks EOS), not at
  the next frame's poll: about a frame less each way.
- The input delay follows the round trip, measured from the other side's
  acknowledgements: once a second, one frame toward the delay that keeps
  rollbacks near 3 frames, between 2 and 6. Each side's delay is its own (the
  other only receives inputs by frame), so it can move mid-fight: frames it
  skips take the same input, a frame it overlaps drops the newer one.
  `UMK3_RB_DELAY` still fixes it.
- Rollback window 8 -> 12 frames (4 more snapshots, ~25 MB).
- The log's `rollback: frame ...` line and NET STATS show the ping, the delay
  and the longest rollback in ms.

Also seen in that 0.1.11 log, not touched: the second fight (this side player
2) logged a DESYNC every second. Built into Mary's 0.1.12 test folder; not
yet tried between two PCs.

## After 0.1.12: REAL-TIME SHADOWS' note on a row of its own (2026-10-29, in 0.1.13)

Mary saw the note beside REAL-TIME SHADOWS' value ("WITH VULKAN OR DIRECT3D
12") drawn over the label: the row shrinks its text to fit, down to a floor,
and this one was still too long. The note is now a dimmed row of its own under
the option, shown, not chosen (`settings_menu.c`): ONLY WITH VULKAN OR
DIRECT3D 12 on OpenGL, EXPERIMENTAL on the others. Seen right by Mary.

## After 0.1.12: the game's memory below 4 GB, limeMalloc's heap 2 GB (2026-10-29, in 0.1.13)

Not yet played by Mary.

The 64-bit build kept the game's heaps below 2 GB, because a `long` holding an
address was feared to sign-extend. That fear was checked two ways.

**The compiler.** Clang's `-Wint-to-pointer-cast` was run over every source
of the 64-bit build. It found 320 integer-to-pointer casts, and all of them
are from `uint32_t`, which zero-extends: `P32` is `__ptr32 __uptr`, and the
game's `uintptr_t` is `uint32_t`. None are from a signed type, and
`-Wint-conversion` found no implicit ones.

**Running it.** With `UMK3_HIGH_MEM=1`, a test switch in `savestate.c`'s
`reserve_low`, every region starts at 2 GB: the arena at 0x81000000 and the
heap at 0xC1000000. With all of the game's memory above 2 GB, the game:
- booted;
- fought;
- went through FINISH HIM, the continue screen, character select and the main
  menu (8,000 ticks);
- ran a 6,000-tick fight with a finisher request, with no fault.

What changed:
- `reserve_low` now searches below 4 GB, still first fit from the bottom. The
  game's memory sits where it was; only what it never used before can go past
  2 GB.
- limeMalloc's region (`lime_platform.c`) now tries 2048 MB first (was 768) and
  gets it: `lime_heap: 2048 MB`. It is a reservation, and pages are committed
  as they are used. A fight with SMOOTH MODELS uses about 386 MB in all.
- The save-state arena stays at 1024 MB.

Linux keeps `MAP_32BIT`, so it stays below 2 GB. It falls back through the
size list to what fits. Linux compile: 84/84.

## After 0.1.12: Vulkan / Direct3D 12 stutters, compiled shaders, Sub-Zero's strap (2026-10-29, in 0.1.13)

Not yet played by Mary.

**The stutters on Vulkan and Direct3D 12 (Mary's 180 Hz screen).** Each 60 Hz
tick was presented with a swap interval of one refresh (5.6 ms at 180 Hz).
The frame's work (10-12 ms) varies by a few ms, and a frame that ended just
past a refresh was shown one refresh later. The result was 22 ms, then 11 ms,
several times a second. That is what was measured on 0.1.12: 150-330 of
~2,400 frames late. Changing vsync made no difference, because the late
refresh came from where the frame ended, not from vsync.

Now, on a 120/180/240 Hz screen, each frame stays up 2/3/4 refreshes
(`rgl_swap_interval`, set in `game_main.c`'s `pace_frame`):
- Direct3D 12 presents with that sync interval.
- Vulkan's FIFO has no interval, so `rgl_vk.c` keeps a copy of the frame and
  presents it again once for each extra refresh.
- The loop is paced as on a 60 Hz screen.

Measured on Direct3D 12 and Vulkan at 180 Hz:
- Swaps hold at 16.66 ms with 0 late frames a second through a fight.
- A few frames are still late when the frame's work goes past 16.7 ms.
  `UMK3_LOG_PACE=1` now prints the late frames a second.

OpenGL is unchanged.

**Where a fight's frame time goes (measured, D3D12, SMOOTH MODELS 2).**
- `rgl_ff` (transform, index gather, hand-off): ~3 ms.
- Catmull-Clark of the two fighters: ~7 ms.
- With 1 / 4 / 8 threads, the intro had 64 / 38 / 23 frames over 13 ms, with
  smoothing averaging 12.4 / 9.9 / 9.7 ms. The pool stays at 4.
- Open: a fight intro still has frames of 15-19 ms of CPU work. The next
  step is to make the smoothing cheaper.

**COMPILE SHADERS (Khronos' pipeline_cache sample, Microsoft's
D3D12PipelineStateCache).**
- Every pipeline a backend makes is a line in `umk3-pipelines-vk.txt` /
  `umk3-pipelines-d3d12.txt` beside the game, and the driver's compiled
  pipelines are kept in `umk3-pipelines-vk.bin` (`VkPipelineCache`) /
  `umk3-pipelines-d3d12.bin` (`ID3D12PipelineLibrary`, names carrying the
  shaders' hash).
- When the backend opens, it makes them all again, from its own seed list
  (`render/rgl_pipes_*.h`: menus and two fights, 18 / 17 pipelines) and the
  file. This takes 1-7 ms, and no pipeline is compiled in the middle of a
  fight.
- `umk3-game --compile-shaders` does only that and exits.
- The launcher's PLAY has COMPILAR SHADERS ANTES DE JUGAR
  (`compile_shaders=1`), which runs it before the game.

**Sub-Zero's strap stretched to his fist (Mary, his intro, player two, with
SMOOTH MODELS).** The weld was measured on the first pose a skin is drawn in.
In Sub-Zero's intro his hand touches the strap there, and the two were welded
for good. `DrawSkinnedMesh2` (armv7 0x608d8) unwelds the skin by UV: each
record vertex is a copy of the skin vertex its corner names (SKININFO +0x18).
The weld now joins two vertices only when, besides being close, their skin
vertices have the same four bone bytes and weights (+0x20, +0x24):
`umk_subsurf_new_keyed`. For his mesh, 3 of 670 welds were refused, and the
strap stays on his back (captures at ticks 105, 108 and 159). With SMOOTH
MODELS off the strap was always right.

Checks:
- rgl_test: 0 failed on OpenGL, Vulkan and Direct3D 12.
- Linux compile: 84/84.
- Launcher tests: pass.

## Release 0.1.12 beta (2026-10-29): fatality lag, several cores, no vertex-buffer ceiling, shadows, flawless

**Scorpion's fatality lag (Mary: lag in that fatality only).** Measured
with a per-second log of the draws (Scorpion vs Sonya, practice, finisher 2):
in the late phase ~150 draws of 180,216 vertices a frame (the copies of
Scorpion, each a smoothed body expanded to one vertex per triangle corner),
~1 GB sent to the GPU, frames of 889-968 ms (651-679 ms in the scene's
draws). Two causes:
- SMOOTH MODELS' budget of smoothed triangles read `limeRenderedPolyCount`,
  which the game's tick clears; a slow frame runs several ticks between its
  draws, so the budget never filled (logged: 0 draws over it). Now its own
  count, cleared before each present (`port_smooth_frame`, game_main.c),
  250,000 triangles: the two fighters and a third body; copies past it are
  drawn as the model is.
- Direct3D 12 and Vulkan grew their vertex buffer up to 256 MB; past that,
  every overflow waited for the GPU and made a new 256 MB buffer, 3-4 times a
  frame. Now the buffer grows to what the frame needs with no ceiling, and the
  old one is kept until the next flush instead of waiting partway.
After: one 52 ms frame in the whole fatality, the rest under the slow-frame
threshold. rgl_test 0 failed on OpenGL, Vulkan and Direct3D 12; Linux
compile 84/84. Not yet played by Mary.

**Open: random stutters on Vulkan and Direct3D 12 (Mary, RTX 4060: OpenGL
smooth).** Measured on Direct3D 12 (Liu Kang vs Sonya, practice, 40 s, a
180 Hz screen): ~150-330 of ~2,400 frames take 20-23 ms instead of 16.7,
then one ~11 ms frame (the next tick is already due); they come about every
100 ms. Ruled out: vsync (`Present(0)` changed nothing, 289 vs 318), GPU
waits (2 a frame, 0.6 ms), textures rewritten mid-frame or read back (0).
The frame work before the present is ~10-11 ms on Direct3D 12 against
~5.5 ms on OpenGL (the `pace:` log), so the CPU side of rgl_ff (transforming
and expanding every vertex) is the next place to look. Not fixed.

**Several cores.** zig cc ships no OpenMP runtime, so Blender's subdivision
ran on one core: `src/thirdparty/blender/omp_lite.c` implements the
`__kmpc_*` calls (a pool of at most 4 threads, measured fastest; `UMK3_THREADS`
overrides), `CCG_OMP_LIMIT` lowered to 20000, rgl_ff's indexed expansion in
parallel, a ring of 8 recent poses per smoothed mesh.

**Engine memory (Mary asked for more).** The game keeps pointers in 32-bit
words and longs that sign-extend, as on iOS, so its two heaps must sit below
2 GB: the save states' arena reserves 1024 MB and limeMalloc's heap 768 MB
(read at start). A 1024 or 896 MB heap was tried and does not fit beside the
exe; that space is full. Going past 2 GB would mean every pointer read in the
decompiled code zero-extended instead, a change across the whole game.
Measured use is ~386 MB for the whole process, so the heap is not what
limits the frame rate. Everything else (textures, vertex buffers, smoothed
meshes, shadows) is ordinary 64-bit memory with no limit of the engine's.

**Also since 0.1.11:** REAL-TIME SHADOWS drawn the same frame with a steady
light box; Kung Lao's hat in the fight, not only the intro; round end as the
binary's two blocks (FLAWLESS VICTORY on match point, DrawHUD 0x2902c /
0x290a6); Linux keys mapped by scancode (not tested on Linux);
`UMK3_PRACTICE=1` runs a `--fight` as TRAINING.

---

## 0.1.11-beta (2026-10-23) — updates that finish, window resize, loads, profile picker, sharp edges

Built for Windows (64 and 32 bits) and Linux. Not yet played by Mary.

- Launcher updates: every Windows update since 0.1.6 ended as "could not be
  copied" (robocopy on folders no release has) and deleted `tools\eos\`;
  now only `src\`, `launcher\` and `toolsuild\` are mirrored, the rest
  copied, the downloaded archives removed.
- Window resize and move: Direct3D 12 and Vulkan keep working through resizes
  that fail or change the buffers; the render buffer is remade once the size
  settles, not every frame.
- Online over the internet: the EOS SDK's headers and libraries are in the
  repository (`tools/eos`), and the release scripts refuse to package without
  them and `eos.ini` (0.1.10b went out without them).
- The home screen ring's picture (`image.png`) comes with the launcher.
- Load times: texture uploads batched on Direct3D 12 and Vulkan; load screens
  draw half as often; the launcher's compile is incremental (13.9 s to 1.2 s
  with nothing changed).
- Long sessions: textures found by a hash, not a list walk that grew all
  session; a memory line in the log every five minutes.
- Character editor: Motaro's page no longer fails (a strike named three times).
- PROFILE: a gradient picker (two colours, an angle, presets) and the
  fighter's second outfit as the player's picture, in the launcher and the game.
- SMOOTH MODELS: automatic sharp edges, with two sliders (which edges, how
  much) in GRAPHICS and the model viewer, and in the game's own GRAPHICS.
- SMOOTH MODELS: Kung Lao's hat is no longer pierced by his head -- the skin
  under a piece on its bones gets no correction pass (game and viewer).
- The game's Esc menu: PROFILE's background is the launcher's gradient picker,
  drawn the same, with the mouse, the keys and the pad; OUTFIT 1 / 2.
- Launcher version 0.1.11-beta.

## 0.1.10b-beta (2026-10-23) — video settings, settings in two columns

Built for Windows (64 and 32 bits) and Linux. Mary tried the two-column
menus and the new box before the last two changes below; those are untested.
Mary has now run the Linux package on a Linux machine, and played the
Vulkan and Direct3D 12 renderers: all three work.

- **VIDEO SETTINGS** on the settings screen, in the empty top-right box above
  SOUND VOLUME: it opens the settings menu's GRAPHICS page in the game's own
  panel, as BUTTON SETUP does, with the on-screen controls on or off.
- The settings in **two columns** side by side: the Esc menu, the debug menu
  (F2) and the game's own panels. The columns break only at a section's
  heading, so a section never runs into the other column; a row whose label
  and value would overlap is drawn smaller.
- CONTROLS: the keys and the pad's buttons split into FIGHT and MENU, each
  in its own column.
- Launcher: its own version `0.1.10-beta.b` reads as 0.1.10b, so it no
  longer offers the 0.1.10b release as an update to itself (`lib/update.js`).

## 0.1.10-beta (2026-10-23) — Kombos, SMOOTH MODELS, GPL

Built for Windows (64 and 32 bits) and Linux. Not yet played by Mary at release; the Linux package is untested on a Linux machine.

- Kombos (issue #114): when a player's button matched any entry of a combo
  table but the first, the port went on with the FIRST entry's next move.
  `combo_scan_a11` put the list back at its start on a match; the binary
  keeps the entry that matched, and `t_comb2` takes the next move from it
  (armv7 0x32776..0x3278e). Likely the cause of Liu Kang's 7-hit kombo
  breaking with the opponent sliding away; not yet tried in the game.
- Fixed: `t_r_combo0` called `set_no_block` on a path where the binary skips
  it (armv7 0x45da8).
- **SMOOTH MODELS** (off, level 1 or 2): the fighters drawn through Blender's
  Weld and Subdivision Surface (Catmull-Clark), in the game (GRAPHICS > VIDEO,
  `smooth_models=` in `umk3.ini`) and the model viewer, which can also play
  animations smoothed. The code is Blender's (`src/thirdparty/blender`).
- **The project is now GPL-2.0-or-later**, because it contains Blender's code.
  Releases up to 0.1.9-beta stay MIT.
- Crash reports and the session log name the version, the system, the
  renderer, the GPU and the settings in use.
- Linux: sound and music (the Linux game was silent); music needs libmpg123.
- SMOOTH ANIMATIONS also on the select screen and in the intro.
- Faster drawing of large models with Vulkan and DirectX 12.
- Fixed: SMOOTH MODELS drew dark wedges and black spots on some fighters
  (Jax, Sektor, Cyrax, Kano, Kitana, Mileena, Jade, Liu Kang).
- MODS > EXPORT: stages with their animation (FBX, USD); every export in its
  own folder: Characters, Stages, Models, and textures in their fighter's or
  stage's folder, Interface or Effects.
- MODS > TEXTURES: replace or export any texture of a fighter, a stage, the
  interface and menus, or the effects; a mod keeps each in that place's
  folder.

- **SMOOTH ANIMATIONS** (off by default): the launcher's GRAPHICS > VIDEO, or
  Esc > GRAPHICS > VIDEO in the game (applied at once), `smooth_anims=1` in
  `umk3.ini`. A fighter's frames are held for several ticks and drawn as hard
  cuts; with this on, each new frame is reached by blending from the one
  before. Drawing only: the game logic, hit boxes and events are unchanged.
  It applies to every fighter: fights, the select screen and the intro.
- Fixed: the game crashed when a fighter took Kabal's projectile (the
  reaction asked for a sound before setting its number; armv7 0x46396).
- Fixed: `tools/decomp/progress.py` looked one folder above the repository
  and counted every module as 0%.

## 0.1.9-beta (2026-10-22) — Vulkan and Direct3D 12, Linux Fixes

Built for Windows (64 and 32 bits) and Linux. Not yet played by Mary at release; the Linux package is untested on a Linux machine.

- **Vulkan and Direct3D 12 renderers** beside OpenGL (`src/runtime/render/`): every GL call goes through `rgl_front.c`; with Vulkan or Direct3D 12 a fixed-function layer (`rgl_ff.c`) keeps OpenGL 1.1's state and hands transformed vertices to `rgl_vk.c` or `rgl_d3d12.c`. Chosen in GRAPHICS > VIDEO or the in-game menu (`renderer=` in umk3.ini); a renderer that cannot start falls back to OpenGL. `tests/rgl_test.c` checks all three against the same calls (22 checks, 64 and 32 bits).
- **Move list:** the fatality page drew the special moves' buttons (section 2 starts after section 1's rows in the shared table, as the binary reads it).
- **Linux:** the game reads `umk3.ini` and `res/` beside its executable; it no longer links against libGL (loaded at run time); `text.c` includes `<stdarg.h>`; `build-game.sh`, `install-shortcut.sh`, `README-linux.md`, a CI job compiling every source with the bundled headers only.
- **Build from a terminal:** `launcher/app/cli.js`, run by `build-game.sh` / `build-game.cmd` with the launcher's own Electron.
- **eos.ini.example** for internet play.

- **Language in the in-game settings menu**, changed at once (texts and menus).
- **Mod textures reach the game's smaller copies** (`_LITE`, `_LOW`): a replaced fighter skin now shows at IPHONE texture quality.
- **Launcher:** smaller text everywhere; MODS fills the window; the model viewer has its options beside the model, a full screen button, REFRESH FOLDERS, textures by fighter, REPLACE TEXTURE from any picture (PNG, JPEG, WebP, GIF, BMP, ICO, AVIF, SVG, TGA) with the LOW and LITE copies made automatically; covers from any picture.
- **Linux:** the link no longer takes a 32-bit `libGL.so.1` from `/usr/lib` (Fedora and its kin): 64-bit directories first, each library checked for its width.
- **Viewer:** Kung Lao's hat (and anything else riding a fighter's bones), with ACCESSORIES to hide it; Reptile and Noob Saibot no longer show Scorpion's texture; texture quality NORMAL / LOW / LITE; playback speed.
- **[GOALS.md](GOALS.md):** what works and what comes next.

---

## 0.1.8-beta (2026-10-22) — Mods, Character Editor, Blender Round Trip

Built for Windows (64 and 32 bits) and Linux; not yet played by Mary at release. The Linux package is untested.

- **MODS in the launcher:** a mod manager (`mods/<mod>/`, files named like the game's replace them; priority, on/off, categories, covers), a model viewer that shows the game with or without mods, a character editor (each fighter's strikes with damage, chip and a visual hitbox editor, specials and finishers with the missing ones marked, per-fighter data, the game's texts, the fighter's textures), and export to FBX, USD (USDA/USDC/USDZ) and OBJ with a corrected T-pose.
- **From Blender back to the game:** an FBX animation replaces one of a fighter's clips, an FBX model on the same rig becomes a new `.skin`, both written into a mod.
- **The game reads mods:** `src/runtime/mods.c` lays `mods/` over `res/` and applies each mod's `data.ini` over the fight tables (`umk3_logic_names`, a new registry at the end of `logic_tables.c`).
- **Motaro and Shao Kahn** picked as FIGHTER 1/2 in the debug menu no longer crash the game (button rows, animation tables and strike rows stop before the bosses).
- **Linux:** bundled GL/KHR/SDL2 headers (`GL/gl.h` not found), soname link fallback, and a self-update that takes the Linux `.tar.gz`.

---

## 0.1.6-beta (2026-10-22) — Internet Play, Debug Menu, Linux Package

Tested by Mary on Windows (64 and 32 bits). The Linux package is built but untested.

- **ONLINE over the internet:** Epic Online Services (`src/runtime/mp_eos.c`), loaded at run time from the SDK beside the exe; 64-bit only. The release ships the SDK in `tools/eos` and the launcher copies it next to the game. LAN play works without it.
- **Rollback netcode** for online fights (`src/runtime/rollback.c`); each player picks their fighter's colour online.
- **Debug menu (F2)** reorganised like the settings menu: FIGHT, MENUS, TOOLS; new infinite health, freeze clock, FPS and online numbers (all off in an online fight).
- **Mouse wheel** in the debug and settings menus; **alerts answer the pad**.
- **iPhone-style boxes on Linux:** `src/runtime/platform/ui_alert.c` is shared by both backends (GDI on Windows, stb_truetype on Linux).
- **64-bit white textures:** the texture cache's entries come from below 2 GB (`umk3_alloc_low`); the C heap sometimes sat above 4 GB.
- **Linux package:** `UMK3-PC-0.1.6-beta-linux-x64.tar.gz`, the Electron launcher for Linux; needs SDL2 and OpenGL. Untested.
- **Release tooling:** `launcher/make_release.py` copies all of `src/` and the EOS SDK, and builds the stub with zig when llvm-mingw is missing.

### Also in 0.1.6 — Mileena's Fatalities

- **Nail fatality:** `RenderAnimatedCharacter` (0x5c2f4) now poses the skeleton on frames that draw no skinned body, as the binary does. Mileena's frames 310..334 are baked meshes, so her BIG CUP (bone 24) was riding the opponent's skeleton instead of her hand.
- **Suck-kiss fatality:** the port's "hold the last pose" for frames missing from a fighter's frame list now applies only to Classic Sub-Zero, the case it was written for. Held for everyone, it kept the victim on frame 327 after `set_inviso`, and the `MILEENA_SUK_<victim>` absorption replayed every eleven frames until the round ended.
- **Debug finisher on x64:** `opponent_dizzy` reads the engine's 32-bit words instead of 8-byte pointers (it crashed the scripted finisher test).

## 2026-10-18 — Repository Reorganization & Unified `.ipa` Build

- **Directory layout:** Separated source into `src/decomp/` (1:1 decompiled C) and `src/runtime/` (PC port layer), and tools into `tools/build/` (build-time `.ipa` & table extractors) and `tools/decomp/` (reverse engineering, Ghidra, `armrecomp`, `difftest`).
- **Single-command `.ipa` build (`build.py`):** Added `build.py` and `tools/build/unpack_ipa.py` + `CMakeLists.txt` (`-DUMK3_IPA=<path.ipa>`) to validate the 1.2.59 `.ipa`, unpack `res/`, extract the 229 data tables, and compile `umk3-game` and `umk3-fight-headless`.
- **Removed dead code:** Removed unused legacy prototype executables (`umk3-menu`, `umk3-fight`, `umk3-test`), old Win32 `launcher.c`, experimental `web/` wrapper, and one-off scaffolding scripts.

## 0.1.5-alpha (2026-10-16) — Online Update

- **PLAY > ONLINE:** Transcribed `limeMPGameSpecific.c` (48 functions, 14 packet types, 120-entry sprite-list queue) and added `src/runtime/mp_net.c` (UDP + LAN discovery) and `FE_Task_Online` (FE task 51).
- **Fixes:** Fixed `UpdateArcadeCode` guest/host `GameObjects` pointer, `Task_GameInit` online task transition (`Task_MultiplayerSync`), `dummyObjects` head pointer relink, and 64-bit `DrawAnimAsSprite` texture table width.

## 0.1.4-beta (2026-10-16) — 64-Bit Build & Arcade Crash Fix

- **64-bit build (`UMK3_LOW32`):** Added 32-bit pointer support (`__ptr32`) keeping game heaps and static data below 2 GB.
- **Fixes:** Fixed crash on winning Arcade / leaving stage 14 caused by non-NULL initial scene handles in `gamecode_globals.c`; added fallback animation frames for Classic Sub-Zero's elbow combo (`RPCOMBO6..9`).

## 0.1.3-beta (2026-10-16) — Controller Menu Navigation & Console Launcher

- **Menu navigation (`src/runtime/pad_nav.c`):** Full gamepad and keyboard navigation across all 51 front-end screens, two-player simultaneous character select, right-stick palette switching, and input prompt icons.
- **Settings & Launcher:** Added monitor selection (`monitor=`), player 2 pause/moves-list keys, and redesigned Electron launcher.

## 0.1.2-alpha (2026-10-15) — In-Game Settings & Player Profiles

- **In-game settings menu (`Esc`, `src/runtime/settings_menu.c`):** Live graphics reconfiguration (resolution, aspect ratio, texture quality) and live keyboard/gamepad rebinding without restarting.
- **Player profiles (`src/runtime/profiles.c`):** Persistent player ID, name, and customizable fighter badge (`profiles.ini`).

## 0.1.1-alpha (2026-10-15) — Player 2 Controls for Local Versus

- **Two-player controls:** Added Player 2 keyboard and gamepad bindings (`p2key_*`, `p2pad_*`) and dual-controller polling (`plat_pad2_read`).

## 0.1.0 / 0.1.0b-alpha (2026-10-15) — Widescreen, iPad Layout, HD Textures & Auto-Updater

- **Aspect ratios:** Added `3:2`, `4:3` (iPad camera projection), `16:9`, and `21:9` support.
- **iPad UI & DUELO mode:** Added `ui_size=ipad` (960×640 virtual layout) and local 2-player `DUELO` mode (`GameMode 6`).
- **Texture quality & fast loading:** Added `IPHONE`, `IPAD`, and `MAX` (4× Catmull-Rom upscale) texture modes, parallel PVRTC decoding (`src/runtime/lime/par.c`), and fast table-driven PNG inflate (`src/runtime/lime/png.c`).
- **Auto-updater:** Added GitHub release checker and in-place updater to the launcher.

## 0.0.8 / 0.0.9-alpha (2026-10-10 – 2026-10-15) — Gamepads, Save States, Hitboxes & All Finishers

- **Controls & zero input lag:** Added XInput/WinMM gamepad support, fixed hold-and-release special moves (`QueueAndJump`), and removed frame smoothing lag during fights.
- **Debug tools (`F2`):** Added hitbox viewer, fight speed control (10%–400%), and 4 in-memory save-state slots (`src/runtime/savestate.c`).
- **Finishers:** Fixed `MERCY` banner timing and verified all Fatalities, Animalities, Babalities, and Friendships.

## 0.0.1 – 0.0.7b-alpha (2026-10-08 – 2026-10-09) — Initial Playable Native Port

- **Full decompilation & integration:** Connected all 2,572 decompiled functions (`lime/`, `gamecode/`, `gamecode/logic/`) with the cooperative coroutine scheduler (`src/runtime/fight_runtime.c`) and the 229 extracted binary data tables (`tools/build/logic_tables.py`).
