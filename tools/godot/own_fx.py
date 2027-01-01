#!/usr/bin/env python3
"""Rain's and Noob Saibot's effects, drawn here from nothing, for the package
players download (launcher/make_release.py):

    python tools/godot/own_fx.py <out folder>     -> rain_fx/, noob_disabler/

The project's own copy uses pictures of other games (tools/build/rain_fx.py,
tools/build/animals.py), which are not ours to give. These have the same names
and the same axis, the picture's centre, so the code draws either."""
import os, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

OUT = sys.argv[1]
RAIN, NOOB = (os.path.join(OUT, d) for d in ("rain_fx", "noob_disabler"))
for d in (RAIN, NOOB):
    os.makedirs(d, exist_ok=True)


def save(rgb, a, folder, name):
    """rgb 0..1 (h, w, 3), a 0..1"""
    im = np.concatenate([np.clip(rgb, 0, 1), np.clip(a, 0, 1)[..., None]], 2)
    Image.fromarray((im * 255).round().astype(np.uint8), "RGBA").save(os.path.join(folder, name + ".png"), optimize=True)


def grid(n):
    y, x = np.mgrid[0:n, 0:n].astype(np.float32)
    return x + .5, y + .5


def noise(n, cell, seed, m=None):
    """smooth, 0..1, in four sizes"""
    m = m or n
    r, s, w = np.random.default_rng(seed), np.zeros((n, m), np.float32), 0
    for o in range(4):
        c = max(2, cell // 2 ** o)
        g = Image.fromarray(r.random((n // c + 2, m // c + 2)).astype(np.float32))
        s += np.asarray(g.resize((m, n), Image.BICUBIC)) * .55 ** o
        w += .55 ** o
    return np.clip((s / w - .5) * 1.9 + .5, 0, 1)


def soft(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def mix(t, *colours):
    """a ramp of colours along t, 0..1"""
    c = np.array(colours, np.float32)
    at = np.linspace(0, 1, len(c))
    return np.stack([np.interp(t, at, c[:, k]) for k in range(3)], -1)


def blur(im, r):
    return np.asarray(im.filter(ImageFilter.GaussianBlur(r)), np.float32) / 255


BLUE = ((.02, .08, .25), (.08, .38, .72), (.45, .82, .98), (.95, 1, 1))
TEAL = ((.0, .12, .12), (.08, .55, .48), (.55, 1, .9))


def glowing(im, colours, r, k=1.0):
    """white strokes on black, with their light around"""
    core, near = np.asarray(im, np.float32) / 255, blur(im, r)
    return mix(np.clip(core * .7 + near * .9, 0, 1), *colours), np.clip(core + near * 1.6, 0, 1) * k


# ---- lightning: from above to the axis, four pictures of one strike
def bolt(draw, r, a, b, wide, depth=0):
    pts = [np.array(a, float), np.array(b, float)]
    sway = np.hypot(*(pts[1] - pts[0])) * .17
    while len(pts) < 33:
        new = []
        for p, q in zip(pts, pts[1:]):
            new += [p, (p + q) / 2 + r.normal(0, sway, 2) * (1, .35)]
        pts, sway = new + [pts[-1]], sway * .52
    draw.line([tuple(p) for p in pts], fill=255, width=wide, joint="curve")
    if depth < 2:
        for i in r.choice(np.arange(6, 26), 2, False):
            bolt(draw, r, pts[i], pts[i] + np.array([r.uniform(-90, 90), r.uniform(40, 110)]) / (depth + 1), max(1, wide // 2), depth + 1)


for i, (top, end) in enumerate([(70, 240), (75, 365), (160, 520), (290, 520)]):
    im = Image.new("L", (1024, 1024)); d = ImageDraw.Draw(im)
    bolt(d, np.random.default_rng(40 + i), (512 + 40 * (i % 2), top), (512, end), 7 - i)
    if i > 1:
        d.ellipse((450, 512, 574, 530), fill=200)
    save(*glowing(im, ((.1, .1, .6), (.35, .45, 1), (.9, .95, 1)), 7), RAIN, "b%d" % i)

# ---- the orb of water: grows, then turns
x, y = grid(512)
for i in range(11):
    rx, ry = [(40, 40), (62, 58), (100, 62), (122, 70), (122, 82)][i] if i < 5 else (122 + 6 * np.sin(i * 2.1), 100 + 5 * np.cos(i * 1.7))
    cx, cy = 222 if i > 1 else 226, 260
    n = noise(512, 70, 100 + i)
    q = np.hypot((x - cx) / rx, (y - cy) / ry) + (n - .5) * .22
    shade = soft(1.05, .1, q) * .55 + soft(.55, .8, n) * .35 + np.exp(-(((x - cx + rx * .35) / (rx * .3)) ** 2 + ((y - cy + ry * .4) / (ry * .25)) ** 2)) * .6
    save(mix(shade, *BLUE), soft(1.08, .78, q) * .95, RAIN, "o%d" % i)

# ---- its splash on the rival (s), and the ring it leaves on the floor (r)
r = np.random.default_rng(7)
ang, far, big = r.uniform(0, 2 * np.pi, 90), r.uniform(.25, 1, 90), r.uniform(5, 16, 90)
for i in range(6):
    im = Image.new("L", (1024, 1024)); d = ImageDraw.Draw(im)
    for a, f, b in zip(ang, far, big):
        t = (i + 1) / 6
        px, py = 548 + np.cos(a) * f * 290 * t ** .7, 530 + np.sin(a) * f * 330 * t ** .6 + 430 * t * t
        s = b * (1.15 - t * .8)
        if py < 985 and s > 2:
            vx, vy = np.cos(a) * s * 1.6, np.sin(a) * s * 1.6 + s * 2 * t
            d.line((px - vx, py - vy, px + vx, py + vy), fill=255, width=int(s)); d.ellipse((px + vx - s / 2, py + vy - s / 2, px + vx + s / 2, py + vy + s / 2), fill=255)
    save(*glowing(im, BLUE, 5, 1 - i * .1), RAIN, "s%d" % i)
    im = Image.new("L", (1024, 1024)); d = ImageDraw.Draw(im)
    for k in range(3):
        w = (140 + 46 * i) * (1 - k * .27)
        for s in range(0, 360, 12):
            if r.random() > .12 + i * .07:
                d.arc((574 - w, 538 - w * .17, 574 + w, 538 + w * .17), s, s + 13, fill=255, width=max(2, 7 - i - k))
    save(*glowing(im, BLUE, 4, 1 - i * .09), RAIN, "r%d" % i)

# ---- the drops of his storm: fall (0-5), break (6-13)
for i in range(14):
    im = Image.new("L", (256, 256)); d = ImageDraw.Draw(im)
    if i < 6:
        a = [.5, -.25, -1.2, 1.1, .45, 0][i]
        c, s = np.cos(a), np.sin(a)
        p = [(0, -36), (7, -8), (12, 8), (9, 20), (0, 25), (-9, 20), (-12, 8), (-7, -8)]
        cy = 118 if i < 4 else 104
        d.polygon([(130 + u * c - v * s, cy + u * s + v * c) for u, v in p], fill=255)
    else:
        t = (i - 5) / 8
        w = 30 + 75 * t
        if i < 8:
            d.polygon([(130 - w, 130), (122, 95 + 12 * (i - 6)), (138, 95 + 12 * (i - 6)), (130 + w, 130)], fill=230)
        if i < 12:
            d.ellipse((130 - w, 132 - w * .18, 130 + w, 132 + w * .18), outline=255, width=max(2, 7 - i // 2))
        d.ellipse((100 - 80 * t, 80 + 75 * t * t + 10, 112 - 80 * t, 92 + 75 * t * t + 10), fill=255)
    save(*glowing(im, TEAL, 3), RAIN, "d%d" % i)

# ---- the fire of the change
x, y = grid(340)
for i in range(14):
    t = i / 13
    n = noise(340, 46, 300 + i)
    top, wide = 75 + 95 * min(1, t * 2.2), 52 + 14 * np.sin(t * 3)
    u = (x - 174) / wide; v = (180 - y) / top
    body = 1 - np.maximum(np.abs(u) * (1 + .5 * np.clip(v, 0, 1)), np.abs(v * 2 - 1) ** 1.6) + (n - .5) * 1.1 - soft(.45, 1, t) * .85
    save(mix(soft(0, .75, body) * (1 - t * .45), (.25, .02, 0), (.85, .2, .02), (1, .62, .1), (1, .97, .75)), soft(.0, .16, body) * (y < 182), RAIN, "f%d" % i)

# ---- the skull that comes back out, the crack in the floor
x, y = grid(96)
n = noise(96, 20, 9)
skull = np.minimum(np.hypot((x - 50) / 26, (y - 38) / 24), np.hypot((x - 50) / 16, (y - 62) / 19))
holes = np.minimum(np.minimum(np.hypot((x - 40) / 7, (y - 42) / 7), np.hypot((x - 60) / 7, (y - 42) / 7)), np.hypot((x - 50) / 4, (y - 54) / 5))
teeth = ((np.abs(x - 50) % 5 < 1.2) & (y > 66) & (y < 76)) * .6
save(mix(np.clip((1.1 - skull) * 1.1 + (n - .5) * .5, 0, 1) * soft(.75, 1.1, holes) * (1 - teeth), (.1, 0, 0), (.62, .05, .03), (.95, .55, .45)), soft(1.02, .94, skull), RAIN, "k0")
x, y = grid(360)
n = noise(360, 30, 12)
q = np.hypot((x - 180) / 148, (y - 180) / 24) + (n - .5) * .5
save(mix(soft(.9, 1, q) * .5, (.02, 0, .03), (.16, .06, .1)), soft(1, .93, q) * .97, RAIN, "t0")

# ---- the animals' skins: plain hides, lit from above
for name, low, high, cell in (("elephant", (.13, .07, .15), (.45, .30, .46), 60), ("centipede", (.07, .03, .03), (.42, .20, .11), 34)):
    a, b = noise(512, cell, 21, 1024), noise(512, 12, 22, 1024)
    yy = np.linspace(1, .55, 512, dtype=np.float32)[:, None]
    creases = 1 - .35 * soft(.06, 0, np.abs(a - .5))
    save(mix(np.clip(a * .6 + b * .35, 0, 1) * yy * creases, low, high), np.ones((512, 1024)), RAIN, name)

# ---- Noob's shadow: the cloud (a), its darkness (s), what it lights (l)
x, y = grid(160)
LONG = [(80, 80, 15), (66, 81, 30), (58, 82, 39), (57, 82, 41), (56, 82, 41), (56, 82, 42), (80, 81, 46), (80, 81, 48), (80, 81, 48), (80, 80, 43), (80, 80, 46), (80, 80, 47), (80, 85, 42)]
for i, (cx, cy, w) in enumerate(LONG):
    n, m = noise(160, 22, 500 + i), noise(160, 22, 530 + i)
    head = np.hypot((x - cx - w * .5) / (w * .5 + 2), (y - cy) / 16)
    tail = np.hypot((x - cx) / w, (y - cy) / (5 + 9 * (i > 5) + 3 * np.sin(x * .25 + i)))
    q = np.minimum(head, tail) + (n - .5) * .6
    save(mix(soft(1, .1, q) * .55 + n * .35, (.05, .04, .12), (.32, .28, .5), (.82, .78, .95)), soft(1, .72, q) * (1 - .3 * (i > 10)), NOOB, "a%d" % i)
    save(np.zeros((160, 160, 3)) + .01, soft(1.25, .6, q + (m - .5) * .2) * .9, NOOB, "s%d" % (i + 13))
x, y = grid(320)
for i in range(12):
    t = max(0, i - 5) / 6
    n = noise(320, 26, 600 + i)
    q = np.hypot((x - 161) / 32, (y - 96 - 48 * t) / (64 - 36 * t)) + (n - .5) * .6
    v = (y - 32 - 75 * t) / 125
    save(mix(soft(.75, .1, v) * (1 - t * .6) + n * .15, (.22, .22, .24), (.55, .42, .38), (1, .82, .68)), soft(1, .6, q) * (1 - .5 * soft(.4, 1, v)) * (1 - t * .5), NOOB, "l%d" % i)
print(len(os.listdir(RAIN)), len(os.listdir(NOOB)))

# ---- what is ours of the arcade machine's pictures (godot/cabinet.gd): each
# is laid over the game's skulls; the sums are tools/godot_ui/make_covers.py's
CAB = os.path.join(os.path.dirname(os.path.abspath(OUT)), "cabinet")
os.makedirs(CAB, exist_ok=True)


def over(mul, add, name):
    """`picture * mul + add` as something laid over it"""
    a = np.clip(1 - mul, .004, 1)
    save(add / a[..., None], a, CAB, name)


def square(w, h):
    y, x = np.mgrid[-1:1:h * 1j, -1:1:w * 1j]
    return (x * x + y * y) / 2


def mark(im, cx, cy, h):
    """the platform's name on its plate"""
    from PIL import ImageFont
    k = 4; f = ImageFont.truetype("segoeuisl.ttf", int(h * k * .74)); w = int(f.getlength("iOS")) + int(h * k * .62)
    p = Image.new("RGBA", (w, h * k)); d = ImageDraw.Draw(p)
    d.rounded_rectangle([0, 0, w - 1, h * k - 1], h * k * .24, fill=(245, 245, 247, 255)); d.text((w / 2, h * k * .49), "iOS", font=f, fill=(12, 12, 14, 255), anchor="mm")
    p = p.resize((w // k, h), Image.LANCZOS)
    im.alpha_composite(p, (int(cx if cx > 0 else im.width + cx - p.width) - (p.width // 2 if cx > 0 else 0), cy))


w, h = 768, 1824
y, x = np.mgrid[0:h, 0:w].astype(np.float32)
ang, far = np.arctan2(y - 40, x - w * .9), np.hypot(x - w * .9, y - 40) / 1100
ray = np.clip(1.15 - far, 0, 1) ** 1.6 * (.55 + .45 * np.sin(ang * 34) * np.sin(ang * 13 + 1))
low = np.clip((y / h - .45) * 1.8, 0, 1) * .34
over(.34 * (1 - .35 * square(w, h)), ray[..., None] * np.array([.42, .46, .95]) + low[..., None] * np.array([.55, .10, .06]), "side")
a = np.zeros((h, w, 4), np.uint8); a[..., :3] = (8, 5, 16); a[..., 3] = (255 * np.clip((y - h * .76) / (h * .10), 0, 1)).astype(np.uint8)
im = Image.fromarray(a, "RGBA"); mark(im, 312, h - 150, 84); im.save(os.path.join(CAB, "side_top.png"))
w, h = 1024, 264
over(.55 * (1 - .5 * square(w, h)), np.zeros((h, w, 3)), "marquee")
im = Image.new("RGBA", (w, h)); mark(im, -26, h - 72, 48); im.save(os.path.join(CAB, "marquee_top.png"))
w, h = 1024, 544
y, x = np.mgrid[0:1:h * 1j, -1:1:w * 1j]
R = np.random.default_rng(4); g = np.exp(-((x * 1.25) ** 2 + ((1.05 - y) * 1.5) ** 2))
ang = np.arctan2(y - 1.15, x); beam = sum(np.exp(-((ang + np.pi * R.uniform(.12, .88)) / R.uniform(.008, .03)) ** 2) * R.uniform(.1, .3) for _ in range(26))
dark = np.maximum(*(1 / (1 + np.exp(np.clip((np.maximum(np.abs(x - c) / .37, np.abs(y - .62) / .22 + (x - c) * .12) - 1) * 26, -60, 60))) for c in (-.44, .50)))
a = np.array([.015, .06, .24]) + g[..., None] * np.array([.10, .62, .78]) + (beam * (.3 + g))[..., None] * np.array([.35, .7, .9])
a = a * (1 - .86 * dark)[..., None] + dark[..., None] * np.array([.01, .02, .07])
a *= (np.clip((1 - np.abs(x)) * 14, 0, 1) * np.clip((1 - y) * 14, 0, 1) * np.clip(y * 14, 0, 1))[..., None] * .8 + .2
save(a, np.ones((h, w)), CAB, "desk")
