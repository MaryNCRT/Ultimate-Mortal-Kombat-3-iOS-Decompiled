"""Noob Saibot's colours 3 to 6 (Mary): his own sheet for the suit, with
bare arms whose skin comes from Scorpion's sheet -- the ninjas share one
layout -- tinted to each colour's skin tone.

    python tools/mods/noob_colors.py NOOBSAIBOT_DIFFUSE.png SCORPION_DIFFUSE3.png <out dir>

NOOBSAIBOT_DIFFUSE.png is the game's sheet as a picture; Scorpion's colour
file keeps his skin as it is (palettes.c changes only his yellow). Writes
NOOBSAIBOT_DIFFUSE3..6.png; the game takes <name><n>.png as it is, and a
fighter with no palettes.ini entry has as many colours as these files
(palettes.c pal_count). Existing files are not overwritten unless --force.

The colours were read by eye from Mary's reference pictures: a black suit
with dark brown skin, a black suit with brown skin, a slate-blue suit with
tan skin, a black suit with light tan skin. The face round the eyes is skin
too (Mary); the mask, yellow in Scorpion's sheet, stays Noob's."""
import os
import sys

import numpy as np
from PIL import Image, ImageFilter

# suit tint (r, g, b factors of the sheet's own greys), skin tone (rgb)
FACE = (100, 380, 360, 580)     # the face in a 1024 sheet, where the eyes are
COLOURS = {
    3: ((1.00, 1.00, 1.00), (100, 62, 45)),     # black, dark brown skin
    4: ((1.15, 1.15, 1.15), (128, 82, 56)),     # black, brown skin
    5: ((1.55, 1.65, 2.10), (140, 108, 88)),    # slate blue, tan skin
    6: ((1.10, 1.10, 1.10), (170, 120, 90)),    # black, light tan skin
}


def hsv(a):
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    mx, mn = a.max(-1), a.min(-1)
    d = mx - mn + 1e-6
    h = np.where(mx == r, ((g - b) / d) % 6, np.where(mx == g, (b - r) / d + 2, (r - g) / d + 4)) * 60
    s = np.where(mx > 0, (mx - mn) / (mx + 1e-6), 0)
    return h, s, mx


def skin_mask(scorp):
    """the skin, soft-edged, and the eyes: the holes the skin closes round
    in the face (the whites and the irises), taken from Scorpion's sheet as
    they are -- Noob's own are black (Mary: the eyes came out skin)"""
    from PIL import ImageDraw
    h, s, v = hsv(scorp)
    m = ((h > 330) | (h < 40)) & (s > 0.10) & (s < 0.62) & (v > 0.30)
    mi = Image.fromarray((m * 255).astype(np.uint8))
    mi = mi.filter(ImageFilter.MinFilter(3)).filter(ImageFilter.MaxFilter(3))    # opening
    m = np.asarray(mi) > 127
    W = scorp.shape[1] / 1024.0
    x0, y0, x1, y1 = (int(c * W) for c in FACE)
    box = mi.crop((x0, y0, x1, y1)).filter(ImageFilter.MaxFilter(5)).filter(ImageFilter.MinFilter(5))
    box = box.point(lambda q: 255 if q > 127 else 0).convert('L')
    bw, bh = box.size
    for x in range(bw):
        for y in (0, bh - 1):
            if box.getpixel((x, y)) == 0:
                ImageDraw.floodfill(box, (x, y), 128)
    for y in range(bh):
        for x in (0, bw - 1):
            if box.getpixel((x, y)) == 0:
                ImageDraw.floodfill(box, (x, y), 128)
    holes = (np.asarray(box) == 0) & ~m[y0:y1, x0:x1]
    # only the two largest holes are the eyes (the brows leave specks)
    seen = np.zeros_like(holes)
    comps = []
    for sy, sx in zip(*np.nonzero(holes)):
        if seen[sy, sx]:
            continue
        stack, comp = [(sy, sx)], []
        seen[sy, sx] = True
        while stack:
            cy, cx = stack.pop()
            comp.append((cy, cx))
            for ny, nx in ((cy + 1, cx), (cy - 1, cx), (cy, cx + 1), (cy, cx - 1)):
                if 0 <= ny < bh and 0 <= nx < bw and holes[ny, nx] and not seen[ny, nx]:
                    seen[ny, nx] = True
                    stack.append((ny, nx))
        comps.append(comp)
    eyes = np.zeros_like(m)
    for comp in sorted(comps, key=len, reverse=True)[:2]:
        for cy, cx in comp:
            eyes[y0 + cy, x0 + cx] = True
    im = Image.fromarray((m * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1.0))
    ie = Image.fromarray((eyes * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.8))
    return np.asarray(im, np.float32) / 255.0, np.asarray(ie, np.float32) / 255.0


def main(noob_path, scorp_path, out_dir, force=False):
    noob_im = Image.open(noob_path).convert('RGBA')
    noob = np.asarray(noob_im, np.float32) / 255.0
    scorp = np.asarray(Image.open(scorp_path).convert('RGB').resize(noob_im.size, Image.LANCZOS),
                       np.float32) / 255.0
    m, eyes = skin_mask(scorp)
    m, eyes = m[..., None], eyes[..., None]
    lum = scorp @ np.array([0.299, 0.587, 0.114], np.float32)
    sk = lum[m[..., 0] > 0.5]
    detail = (lum / max(1e-3, float(np.median(sk))))[..., None]
    print('skin: %.1f%% of the sheet, eyes %d pixels' % (100 * float((m > 0.5).mean()), int((eyes > 0.5).sum())))
    for n, (tint, tone) in COLOURS.items():
        out = os.path.join(out_dir, 'NOOBSAIBOT_DIFFUSE%d.png' % n)
        if os.path.exists(out) and not force:
            print('kept', out)
            continue
        suit = np.clip(noob[..., :3] * np.array(tint, np.float32), 0, 1)
        skin = np.clip(np.array(tone, np.float32) / 255.0 * detail, 0, 1)
        rgb = suit * (1 - m) + skin * m
        rgb = rgb * (1 - eyes) + scorp * eyes
        img = np.concatenate([rgb, noob[..., 3:]], -1)
        Image.fromarray((img * 255 + 0.5).astype(np.uint8), 'RGBA').save(out)
        print('wrote', out)


if __name__ == '__main__':
    a = [x for x in sys.argv[1:] if not x.startswith('--')]
    if len(a) != 3:
        sys.exit(__doc__)
    main(a[0], a[1], a[2], '--force' in sys.argv)
