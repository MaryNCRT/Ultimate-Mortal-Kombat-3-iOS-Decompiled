# How the ONLINE screen is made

The ONLINE screen of 0.7.6 (header, sections, FRIENDS, MY PROFILE, MY RECORD,
LOBBIES, KING OF THE HILL) is **port code, not code from the binary**. This
page says what it is built with, so nobody has to guess.

## The code: no framework

- **Language:** C. All of it is in `src/decomp/gamecode/FrontEnd.c`, with small
  parts in `src/runtime/profiles.c` (the banner's stage), `src/runtime/mp_eos.c`
  (the lobby attribute `hl`, the host's look) and `src/runtime/debug_menu.c`
  (`stage_room_thumb_cover`, the stage picture cut to shape).
- **UI style:** *immediate mode*. Every frame the screen is drawn again from
  the state, and each control checks its own input as it is drawn
  (`OnArea`, `OnButton`, `OnTabPlate`, `OnSearchBox`...). There is no widget
  tree, no layout engine, no markup.
- **Renderer:** the game's own 2D renderer (lime: `limeFillRect`,
  `limeFillRectGrad`, `limeDrawSprite`, `limeDrawFONT` with the game's font),
  over OpenGL. Coordinates are the menu's own (320 high, the width from the
  window's shape).
- **Pictures:** none are image files of ours. The materials (stone, steel,
  moon, banners, torches, the icons) are generated in memory with
  `limeTextureFromRGBA`. The dragon medallion is cut round from the game's own
  `Textures/FELOGO.pvr`, read with the port's PVR decoder (`lime_pvr_load`).
  The stage pictures behind the banners are the rooms' stage captures.
- **Input:** the port's own navigation (`PortNavTarget`, `PortNavDraw`):
  mouse, keyboard and pad, with the key glyphs of the layout in use.

No web framework (React, Vue...), no game-UI library (Dear ImGui, Nuklear,
RmlUi...), no engine (Unity, Godot...) is used. Nothing is added to the build.

## The design: the concepts and four design skills

- **Art direction:** Mary's concept images, in the style of *Mortal Kombat:
  Deception*, *Armageddon* and *MK9*. Each section was checked against them
  on screenshots of the game at 1920 x 1080 and corrected on Mary's notes.
- **Design guidance for the AI agent (Claude Code):** four *skills*, sets of
  written design rules installed in the agent, not code:
  - [frontend-design](https://github.com/anthropics/skills) (Anthropic)
  - [ui-ux-pro-max](https://github.com/nextlevelbuilder/ui-ux-pro-max-skill)
    (Next Level Builder)
  - [web-design-guidelines](https://github.com/vercel-labs/agent-skills)
    (Vercel)
  - [impeccable](https://github.com/pbakaus/impeccable) (Paul Bakaus)

  They are written for the web; what was taken from them is their principles
  (hierarchy, spacing, contrast, states, a distinct look instead of a generic
  one), applied by hand in C. None of their code or scripts is in this
  repository or in the game.

The code was written by Claude Code (Anthropic) under Mary's direction; see
[AI-DISCLOSURE.md](AI-DISCLOSURE.md).
