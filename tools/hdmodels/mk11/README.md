# Mortal Kombat 11's Sheeva, read from the player's own copy

Only code: nothing of that game is in here, and nothing it writes may be committed.
Run in an empty working folder (it writes `out/`), with `MK11` the game's folder:

    python x1.py; python mesh.py        # the meshes, <piece>.npz (x1: the horns)
    python pal2.py                      # the palettes, pal.npz
    python ico.py UI_G_SKINICONS_ScriptAssets SHE_Skin   # that game's pictures of every colour
    python saca.py g; blender -b -P menos.py             # the figure, and thinned
    python saca.py f; python saca.py a; python saca.py p # faces, sequences, pictures
    python psk.py                       # out/SHEEVA.psk, out/face.bin
    node launcher/app/test/mk11try.mjs <res> <folder>/out <mods>
    python pose.py; blender -b -P ret.py; python retratos.py <portraits>   # the portraits

`mkxjpeg.mjs` takes a TextureJPEG out of Mortal Kombat X (Kitana's portrait).

- A weight entry: four 10-bit bones (30 bits of the first word, then 2 and 8 more), three 8-bit weights, the
  fourth what is left. Bones are the section's own list's.
- A colour: the ID's blue picks one of 16 ramps of the palette (0 is skin, left as it is), the tone's blue how far on.
- The cloth is Havok's newer TAG0 form, **not read**: her skirt is a net of ours over the same bones (mk11try.mjs).
