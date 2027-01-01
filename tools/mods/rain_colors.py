"""Rain's sheets (Mary, 2026-12-17): Scorpion's sheet with his yellow turned
into each of Rain's six purples. Rain is drawn on Scorpion's model
(docs/research/RAIN.md), so his sheets keep Scorpion's layout.

    python tools/mods/rain_colors.py <SCORPION_DIFFUSE.png> <out dir> [--versus <Rain's VS picture>]
    python tools/mods/rain_colors.py <OLDSUBZERO_DIFFUSE.png> <out dir> --subzero [--stem RAIN_HD_DIFFUSE] [--ice <ice sheet>]

--subzero (Mary, 2026-12-18): classic Sub-Zero's sheet instead, his blue
(hue 185..235) turned into the purples, so Rain has Sub-Zero's human eyes
(Scorpion's are white). Sub-Zero's model is Scorpion's, the same UVs, so the
sheet fits Rain as it is. Without the HD pack the game's OLDSUBZERO_DIFFUSE
(decoded from its .pvr) gives RAIN_DIFFUSE*; the HD pack's gives
RAIN_HD_DIFFUSE*, which the game takes first when a mod has them
(runtime/mods.c mods_find_texture).

    python tools/mods/rain_colors.py <OLDSUBZEROBABY.png> <out dir> --subzero --baby --stem RAINBABY

is his babality's sheet: classic Sub-Zero's baby, whose UVs every ninja's
baby shares, in the same purples.

Writes RAIN_DIFFUSE.png (colour 1), RAIN_DIFFUSE2.png (colour 2) and
RAIN_DIFFUSE3..6.png, each with its _LITE and _LOW copies (the game asks for
those names on its low and lite paths), and RAIN_DIFFUSE_ICE.png from
Scorpion's ice sheet when it lies beside the input. With --versus, Rain's
own VS picture (Mary's, from Mortal Kombat Trilogy; never Scorpion's) is
placed on the 256x256 card the way the game's are (bottom-left, 198 high)
and written as RAIN_VERSUS[n][_LOW].png: colour 1 as it is, colours 2..6
with its magenta (hue 280..355) turned into each colour. Pictures only: none of this goes in the repository.

The six colours were measured from Mary's reference pictures (the darkest,
middle and brightest tenth of each costume's purple pixels). Colour 1 is
her main one, the dark magenta of her second picture. Scorpion's yellow
(hue 38..75, saturation over 0.25: skin is redder, under 38) is matched by hue, with a soft edge; skin, black and grey
stay as they are. Each yellow pixel's brightness, measured against the
sheet's own yellow range, picks a point on the colour's dark-mid-bright
ramp."""
import os
import sys

import numpy as np
from PIL import Image

# (dark, middle, bright) of each colour, rgb, from Mary's pictures
COLOURS = {
    1: ((71, 12, 40), (116, 47, 79), (152, 81, 115)),    # main: dark magenta
    2: ((80, 29, 74), (133, 68, 125), (194, 122, 185)),   # orchid
    3: ((57, 35, 88), (112, 78, 156), (164, 125, 216)),   # violet
    4: ((70, 31, 57), (94, 54, 94), (113, 77, 100)),      # dusky mauve
    5: ((87, 47, 67), (159, 86, 123), (236, 122, 176)),   # pink
    6: ((53, 27, 72), (79, 48, 100), (115, 88, 133)),     # dark indigo
}
HUE_LO, HUE_HI, FEATHER = 38.0, 75.0, 6.0
SAT_MIN = 0.25


def hsv(a):
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    mx, mn = a.max(-1), a.min(-1)
    d = mx - mn + 1e-6
    h = np.where(mx == r, ((g - b) / d) % 6,
                 np.where(mx == g, (b - r) / d + 2, (r - g) / d + 4)) * 60
    s = np.where(mx > 0, (mx - mn) / (mx + 1e-6), 0)
    return h, s, mx


def smooth(e0, e1, x):
    t = np.clip((x - e0) / (e1 - e0), 0, 1)
    return t * t * (3 - 2 * t)


def recolour(img, n, hue_lo=HUE_LO, hue_hi=HUE_HI):
    a = np.asarray(img.convert("RGBA")).astype(np.float32)
    rgb = a[..., :3] / 255.0
    h, s, v = hsv(rgb)
    w = (smooth(hue_lo - FEATHER, hue_lo, h) * (1 - smooth(hue_hi, hue_hi + FEATHER, h))
         * smooth(SAT_MIN - 0.08, SAT_MIN + 0.04, s))
    sel = w > 0.5
    if not sel.any():
        return img.convert("RGBA")
    lo, hi = np.percentile(v[sel], 8), np.percentile(v[sel], 92)
    t = np.clip((v - lo) / max(hi - lo, 1e-3), 0, 1)[..., None]
    dark, mid, bright = (np.array(c, np.float32) / 255.0 for c in COLOURS[n])
    ramp = np.where(t < 0.5, dark + (mid - dark) * (t / 0.5),
                    mid + (bright - mid) * ((t - 0.5) / 0.5))
    out = rgb * (1 - w[..., None]) + ramp * w[..., None]
    a[..., :3] = np.clip(out * 255.0 + 0.5, 0, 255)
    return Image.fromarray(a.astype(np.uint8), "RGBA")


def save(img, path):
    img.save(path)
    print("wrote", path)


def main(argv):
    if len(argv) < 3:
        raise SystemExit(__doc__)
    src, out = argv[1], argv[2]
    versus = argv[argv.index("--versus") + 1:] if "--versus" in argv else []
    sub = "--subzero" in argv
    hue = (185.0, 235.0) if sub else (HUE_LO, HUE_HI)
    root = argv[argv.index("--stem") + 1] if "--stem" in argv else "RAIN_DIFFUSE"
    os.makedirs(out, exist_ok=True)
    base = Image.open(src)
    for n in COLOURS:
        img = recolour(base, n, *hue)
        stem = root + ("" if n == 1 else str(n))
        save(img, os.path.join(out, stem + ".png"))
        for suf in () if "--baby" in argv else ("_LITE", "_LOW"):
            save(img, os.path.join(out, stem + suf + ".png"))
    if "--baby" in argv:        # a babality's sheet: no smaller copies, no ice
        return
    ice = (argv[argv.index("--ice") + 1] if "--ice" in argv
           else os.path.join(os.path.dirname(src), "SCORPION_DIFFUSE_ICE.png"))
    if os.path.exists(ice):
        save(Image.open(ice).convert("RGBA"), os.path.join(out, root + "_ICE.png"))
    for v in versus[:1]:
        own = Image.open(v).convert("RGBA")
        own = own.crop(own.getbbox())
        k = 198.0 / own.height
        own = own.resize((round(own.width * k), 198), Image.LANCZOS)
        art = Image.new("RGBA", (256, 256), (0, 0, 0, 0))
        art.paste(own, (0, 256 - own.height), own)
        for n in COLOURS:
            img = art if n == 1 else recolour(art, n, 280.0, 355.0)
            stem = "RAIN_VERSUS" + ("" if n == 1 else str(n))
            save(img, os.path.join(out, stem + ".png"))
            save(img, os.path.join(out, stem + "_LOW.png"))


if __name__ == "__main__":
    main(sys.argv)
