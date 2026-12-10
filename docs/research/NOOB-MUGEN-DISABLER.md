# Noob Saibot's Disabler: the MUGEN character's data and how the port uses it

Reference: the MUGEN Noob Saibot character (`mugen/chars/noob_saibot`), used
with its author's permission, as the user asked. Its sprites and sounds are
NOT in this repository: the player's copy goes in the test folder's
`aditional textures/noob_disabler/` and `res/audio/`.

## The move in the character (Sp.st, 1.air)

| Item | MUGEN | Port |
|---|---|---|
| Input | D,F,LP (`sp1`), Statedef 1000 | `sm_noob_lpc`, `t_do_noob_zap` (logic/port_noob.c) |
| Throw anim | Action 1200: 1004-0 3t, 1004-1 3t, 1004-2 42t, 1004-1 4t, 1004-0 4t | frames 338..340 written at load (Players.c `port_noob_lunge`), SKPRO pointed at them. **Not seen yet:** the throw shows Scorpion's spear frames, so Ermac's wind-up plays other frames (to find) |
| Cloud | helper at animelem 3, pos 63,-77, state 1601, vel x 10/tick | Ermac's projectile (launch, flight, collision) with its body hidden; cloud drawn at its place, 77 MUGEN px up (Particles.c `port_noob_fx_*`) |
| Cloud anim | 1250 (A): 10009-0,1,2 3t, loop 3,4,5 4t; plus explod 1251 (S): 10009-13,14,15 3t, loop 16,17,18 4t | `aN.png` additive, `sN.png` as black at the sprite's brightness |
| Launch sound | 20,34 | `res/audio/noob_disabler.wav` (8-bit 16 kHz) |
| Hit | damage 10, hitsound 20,33, p2 to 1603, palfx white sinadd 210 ticks | sound `noob_disabler_hit.wav`; damage and reaction still Ermac's; white pulse not done |
| Curse | 1602: explods 1253 (A, 10009-6..9 5t) + 1254 (S, 10009-19..22 5t) at p2 pos 0,-77 for 210 ticks; then 1255 (A, 10009-10..12) + 1256 (S, 10009-23..25) | drawn on the victim's chest for 210 ticks, then the end |
| Cursed p2 | 1603: state 21238 (stagger); 1604 releases | not done |
| Second cloud while cursed | 1605: cloud flies back | not done |

Sprites are padded to a 160-square canvas with the .air axis at the centre.
