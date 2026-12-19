---
name: add-character
description: Add or restore a fighter in the UMK3 port (Noob Saibot was the first; Rain, Shao Kahn, Motaro next). Use when asked to put a character on the roster, give one moves, fatalities, voices, a biography or an ending, or make one playable online.
---

# Adding a fighter to the UMK3 port

The full reasoning, with Noob Saibot as the worked example, is in
`docs/research/ADDING-A-CHARACTER.md`. Read it first. This is the checklist.

## Rules (from AGENTS.md and Mary's memory)

- Code comes from the iOS binary's own routines and tables only. Mark port
  code "not in the binary".
- Use MUGEN, the arcade or MK Trilogy HD for behaviour, timings, poses and
  sound ids only. Never copy their code.
- Never commit assets: sounds, sprites, models or HD pictures. They go to
  `D:\MK3 PROJECT\WORK\release-0.1.12\Test\res\...` or `Test\mods`.
- Never delete or move Mary's files without asking. Respond in Spanish.
  Merge only on her yes.
- Test muted, then restore her volumes (music 30, sfx 50).

## Checklist

Let `N` be the character index (Noob = 23, Rain = 26). A fighter past 25
has no slot in the binary: grow the engine's tables with `chartab` lines in
tools/build/logic_tables.map (both generators read them) and the front
end's to N + 1, as docs/research/RAIN.md did.

1. **Research.** List what the binary has at index `N` in every
   per-character table: input tables, `DoASpecial`, the frame list, victim
   scenes, `CharacterAvailable`, `CS_Layout`, BioText, EndingsText,
   triple_sndtab and the fatality pointers. Write
   `docs/research/<NAME>-*.md`.
2. **Roster.** Give `N` a cell in `CS_Layout` and `CS_Layout2` (FrontEnd.c),
   and load his own select model and idle list. His portrait goes in
   `res/Textures/IPAD<NAME>PORTRAIT.PNG`.
3. **Online.** Bump `MPLOBBY_PROTO` (src/runtime/mp_eos.h). Keep all gameplay
   state in a `logic/port_<name>.c` state file, so rollback carries it.
4. **Frames.** Substitute every frame a borrowed routine asks for (Players.c,
   as in `port_noob_frames`). Run with `UMK3_LOG_NOOB=1`-style logging until
   nothing is reported missing.
5. **Poses.** Write rotations at load into his own animation, in memory
   only. Fit each arm from its shoulder in the camera view.
6. **Specials and kombos.** Install them from `fight_runtime_init` through
   `secret_move_search` entries on `ochar_*[N]`. Add moves page rows, and an
   `ft_row` case for the FATALITY trainer.
7. **Fatalities.** Hook them into the empty `ochar_hk_close[N]` /
   `ochar_fatalities2[N]` slots. Copy MUGEN's timings exactly:
   - sound loops and the tick each one stops;
   - how often each sound repeats;
   - how long each explod outlives its helper.
8. **Sounds.** Use 8-bit mono 16 kHz WAV only (`wav_load_u8`).
   - Name voice: `Sk<name>.wav` for the select click and `vs_announce`.
   - Wins: `<Name>wins.wav` = `Sk<name>.wav` + `Skwins1.wav`, byte
     concatenation with no gap. This is how the binary's own clips are
     built.
   - Put an entry in triple_sndtab. Put any comment above the table, never
     inside a row.
9. **Text.** Bio and ending ids go through `port_game_text` (text.c) to
   `res/text/<name>_{bio,ending}.<LANG>.txt`, in capitals. Use original
   writing only.
10. **Ending unlock.** `EndingsGained` must cover `N` in every declaration.
    Keep a side save file when the binary's save is too short. Load it
    before `Load_SaveData`'s early return.
11. **Launcher.** Update rows and i18n (ES and EN). Rebuild with
    `electron-builder --win dir` and copy into `Test\launcher\bin`.
12. **Verify in captures.** Use these tools:
    - `--fight N 0` / `--fight 0 N`;
    - `UMK3_FT`, `UMK3_LOG_SOUND=1` and `UMK3_SHOTS`;
    - `UMK3_SCREEN=bios|endings|character_select`.

    Read Mary's `Test\logs\umk3-*.log` for the sounds she heard.
12b. **Assets in ESSENTIALS.** The fighter's sounds, texts, colours, effect
    sprites and outfits go in the ESSENTIALS mod (`<Fighter>/audio`, `text`,
    `Textures`, `<effect>/`, `skins/<outfit>/`), not res/. Raise its version
    and publish it to the MOD HUB. Recipes for moves and outfits:
    docs/research/SKINS-AND-MOVES-GUIDE.md.
12c. **Outfits made of separate pieces never part.** A rip with one object
    per bone (MK Gold) shares no vertices: build it with
    `tools/mods/gold_skin.py`, whose last pass seals every joint (both
    pieces' touching vertices get the same weights from one field; rigid
    head, hands and feet keep theirs). Equal weights cannot part in any pose.
    Check with `tools/mods/preview/joint_gaps.py` over every frame: each
    joint under ~1.5 units except the crotch's middle. Never ship a skin
    whose neck or shoulder reads several units: Mary sees it at once.
13. **Docs and commit.** Add a PROGRESS.md entry and update README's status
    and HANDOFF. Commit as MaryNCRT with
    `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`. Open a PR whose
    body ends with the Claude Code line.

## Known traps

- A 16-bit WAV is silently not loaded.
- The font has no lowercase letters: lowercase text is invisible.
- A comment inside a gamecode_globals table row breaks the 64-bit build.
- Building while the game runs fails at link time. Don't kill Mary's game.
  Wait for her to close it.
- Captures taken while a replay is seeking are not reliable.
- A frame the fighter asks for and lacks draws him invisible (0.8.0's win
  pose): check `UMK3_LOG_NOOB=1` after every move.
