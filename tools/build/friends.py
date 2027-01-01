#!/usr/bin/env python3
"""The objects of Rain's and Noob Saibot's friendships, as low-poly models.

    python tools/build/friends.py <textures folder> [<MUGEN folder> <sounds folder>]

Port, not in the binary, whose friendship for both does nothing. What they do
is the Mortal Kombat Project's (MUGEN): Rain makes it rain on the rival and
flowers come up; Noob bowls. The ball, the pin and the flower are modelled
here as the iOS game's own objects are, few triangles and one small picture,
and painted here too. Writes ball, pin (.mdl, .png), flower.mdl, flower0..2
.png and w0..w3.png (a drop, its splash, its puddle, a soft shadow); with the
other two folders, the four sounds too, which are the player's.

The .mdl is animals.py's.
"""
import io
import math
import os
import struct
import sys
import wave

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from animals import Model, light, tube, write

UP = 1.25                       # units in an arcade pixel


def turned(profile, n):
    """(radius, height, v): a shape on the lathe, its seam's picture whole."""
    m = Model()
    k = n + 1
    pts, tex = [], []
    for r, z, v in profile:
        for i in range(k):
            w = 2 * math.pi * i / n
            pts.append((r * math.cos(w), r * math.sin(w), z))
            tex.append((i / n, v))
    f = []
    for j in range(len(profile) - 1):
        for i in range(n):
            a, b = j * k + i, j * k + i + 1
            f += [(a, b, a + k), (b, b + k, a + k)]
    m.add(pts, tex, f)
    return m


def noise(w, h, cells, seed):
    """Cloudy, and the same at both sides."""
    rng = np.random.default_rng(seed)
    out = np.zeros((h, w))
    for i, c in enumerate(cells):
        g = rng.random((c, c * 2)) * 255
        g = np.concatenate([g, g, g], 1).astype(np.uint8)
        im = Image.fromarray(g).resize((w * 3, h), Image.BICUBIC)
        out += np.array(im)[:, w:2 * w] / 255.0 / (i + 1)
    return (out - out.min()) / (out.max() - out.min())


# ------------------------------------------------------------ the ball, the pin

def ball(out):
    R = 12.6 * UP
    m = turned([(R * math.sin(a), R * math.cos(a), a / math.pi)
                for a in (math.pi * j / 9 for j in range(10))], 16)
    pos = np.array(m.v)
    # grey and marbled; the holes near its front
    n = noise(256, 128, (4, 9, 20), 3)
    g = 150 + 70 * n
    vein = np.abs(noise(256, 128, (3, 7), 8) - 0.5) < 0.035
    g[vein] -= 34
    im = Image.fromarray(np.stack([g, g, g * 1.04], 2).clip(0, 255).astype(np.uint8))
    d = ImageDraw.Draw(im)
    for x, y in ((186, 42), (198, 42), (192, 56)):
        d.ellipse((x - 5, y - 4, x + 5, y + 4), fill=(22, 22, 26))
        d.arc((x - 5, y - 4, x + 5, y + 4), 20, 160, fill=(235, 235, 240))
    im.save(os.path.join(out, "ball.png"))
    write(os.path.join(out, "ball.mdl"), m, [pos], np.ones(len(pos)))
    return m


def pin(out):
    H = 51 * UP
    prof = [(0.0, 1.0), (1.9, .985), (3.2, .94), (3.5, .89), (3.0, .82), (2.5, .74),
            (2.9, .65), (4.6, .53), (6.7, .40), (7.6, .30), (7.0, .17), (5.0, .03), (4.6, 0.0), (0.0, 0.0)]
    m = turned([(r * UP, z * H, 1.0 - z) for r, z in prof], 10)
    pos = np.array(m.v)
    w, h = 64, 128
    a = np.zeros((h, w, 3)) + (236, 234, 226)
    a -= 16 * noise(w, h, (5, 11), 5)[..., None]
    for y0, y1 in ((.235, .285), (.315, .345)):
        a[int(y0 * h):int(y1 * h)] = (168, 58, 24)
    a[int(.96 * h):] *= 0.72
    im = Image.fromarray(a.clip(0, 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.5))
    im.save(os.path.join(out, "pin.png"))
    write(os.path.join(out, "pin.mdl"), m, [pos], light(m, pos))
    return m


# ------------------------------------------------------------------ the flower
#
# Seven shapes of the same corners: the sprout, the stem curled over (three),
# the bud, half open, and open toward the one who looks (y below 0).

STAGES = [  # height, how far the tip curls over, leaves, petal's length, how open
    (5, 20, 0.10, 0.6, 4),
    (15, 165, 0.30, 1.6, 4),
    (27, 160, 0.62, 2.2, 5),
    (38, 125, 1.0, 2.8, 6),
    (37, 32, 1.0, 6.0, 9),
    (36, 4, 1.0, 9.0, 42),
    (36, -6, 1.0, 12.5, 84),
]
GREEN, LEAF, SOIL = (0.06, 0.25), (0.2, 0.25), (0.4, 0.25)


def flower_shape(stage):
    H, curl, leaf, pet, open_ = stage
    H, pet = H * UP, pet * UP
    m = Model()
    # up, then over: the last half bends
    path, x, z, a = [], 0.0, 0.0, 0.0
    N = 8
    for i in range(N + 1):
        path.append((x, 0.0, z))
        a = math.radians(curl) * max(0.0, (i - 3) / (N - 4)) ** 1.3 if i > 3 else 0.0
        x += H / N * math.sin(a)
        z += H / N * math.cos(a)
    fat = 0.5 + 0.5 * min(1.0, H / 30.0)
    m.rings(tube(path, [1.7 * fat - 0.06 * i * fat for i in range(N + 1)], 5),
            [[GREEN] * 5] * (N + 1))
    # the leaves: out, then hanging
    for side, at, l in ((1, .30, 13), (-1, .36, 12), (1, .52, 7)):
        k = at * N
        i = int(k)
        b = np.array(path[i]) + (k - i) * (np.array(path[i + 1]) - np.array(path[i]))
        L = l * UP * leaf
        mid = [(0, 0), (.38, .24), (.75, .12), (1.0, -.38)]
        wid = [.05, .17, .15, .0]
        pts, tex = [], []
        for (u, v), w in zip(mid, wid):
            for s in (-1, 1):
                pts.append((b[0] + side * u * L, b[1] + .5 * s * w * L - 0.1 * L * u,
                            b[2] + v * L + 0.05 * L + .8 * s * w * L))
                tex.append((0.14 + 0.14 * u, 0.06 + 0.38 * (0.5 + 0.5 * s)))
        m.add(pts, tex, [f for q in range(3) for f in ((2 * q, 2 * q + 1, 2 * q + 2),
                                                       (2 * q + 1, 2 * q + 3, 2 * q + 2))])
    # the petals about the stem's end
    c = np.array(path[-1])
    ax = np.array([math.sin(a), 0.0, math.cos(a)])
    if open_ > 30:
        t = (open_ - 30) / 54.0
        ax = ax * (1 - 0.72 * t) + np.array([0.0, -1.0, 0.0]) * t
    ax /= np.linalg.norm(ax)
    e1 = np.cross(ax, (0.0, 1.0, 0.02) if abs(ax[1]) < 0.9 else (1.0, 0.0, 0.0))
    e1 /= np.linalg.norm(e1)
    e2 = np.cross(ax, e1)
    th = math.radians(open_)
    for j in range(5):
        w = 2 * math.pi * j / 5 + 0.314
        r = math.cos(w) * e1 + math.sin(w) * e2
        s = np.cross(ax, r)
        way = math.cos(th) * ax + math.sin(th) * r
        pts, tex = [], []
        for u, wd, lift in ((0.06, .10, 0), (.42, .30, .05), (.78, .34, .03), (1.0, .16, -.06)):
            for q in (-1, 1):
                pts.append(tuple(c + pet * (u * way + q * wd * s + lift * ax)))
                tex.append((0.5 + 0.22 * (0.5 + 0.5 * q), 0.95 - 0.9 * u))
        m.add(pts, tex, [f for q in range(3) for f in ((2 * q, 2 * q + 1, 2 * q + 2),
                                                       (2 * q + 1, 2 * q + 3, 2 * q + 2))])
    # its yellow heart, inside until it opens
    k = 6
    b = pet * 0.17
    top = tuple(c + ax * b * 1.1)
    m.add([top] + [tuple(c + 0.3 * b * ax + b * (math.cos(2 * math.pi * i / k) * e1
                   + math.sin(2 * math.pi * i / k) * e2)) for i in range(k)],
          [(0.87, 0.25)] + [(0.8, 0.1)] * k, [(0, 1 + i, 1 + (i + 1) % k) for i in range(k)])
    # the earth it broke
    k = 7
    r = 5.5 * min(1.0, 0.5 + H / 40.0)
    m.add([(0, 0, 2.2)] + [(r * math.cos(2 * math.pi * i / k) * (1 + .2 * (i % 2)),
                            .6 * r * math.sin(2 * math.pi * i / k), 0.2) for i in range(k)],
          [SOIL] + [(0.44, 0.4)] * k, [(0, 1 + i, 1 + (i + 1) % k) for i in range(k)])
    return m


def flower(out):
    shapes = [flower_shape(s) for s in STAGES]
    frames = [np.array(s.v) for s in shapes]
    m = shapes[-1]
    lit = light(m, frames[3])
    last = light(m, frames[6])
    lit = np.where(np.array(m.uv)[:, 0] > 0.48, 0.5 + 0.5 * last, lit)
    write(os.path.join(out, "flower.mdl"), m, frames, np.clip(lit, 0.55, 1.0))
    for i, (deep, pale) in enumerate((((26, 84, 214), (132, 190, 255)),
                                      ((214, 84, 190), (255, 176, 240)),
                                      ((176, 176, 188), (252, 252, 255)))):
        a = np.zeros((64, 128, 3))
        a[:, :16] = (20, 124, 22)
        for x in range(16, 46):
            for y in range(64):
                v = abs(y / 64 * 1.0 - 0.25) / 0.19
                a[y, x] = np.array((14, 104, 18)) + np.array((34, 62, 24)) * max(0, 1 - v) ** 0.6
        a[:, 46:62] = (74, 34, 22)
        for y in range(64):                    # the tip above, the heart below
            t = y / 63
            c = np.array(pale) * (1 - t) + np.array(deep) * t
            for x in range(62, 96):
                u = abs((x / 128 - .61) / .11)
                a[y, x] = c * (0.86 + 0.14 * min(1, u * 3)) if u < .12 else c
        a[:, 96:] = (236, 188, 22)
        a[:10, 96:] = (190, 120, 10)
        a += (np.random.default_rng(i).random((64, 128, 1)) - .5) * 14
        Image.fromarray(a.clip(0, 255).astype(np.uint8)).save(os.path.join(out, "flower%d.png" % i))
    return m


# ---------------------------------------------------------------- the water

def water(out):
    y, x = np.mgrid[0:64, 0:64] / 31.5 - 1.0

    def save(name, alpha, white):
        c = np.zeros((64, 64, 4))
        white = np.clip(white, 0, 1)[..., None]
        c[..., :3] = (70, 150, 200) * (1 - white) + np.array((226, 246, 255)) * white
        c[..., 3] = np.clip(alpha, 0, 1) * 255
        Image.fromarray(c.astype(np.uint8), "RGBA").save(os.path.join(out, name))

    t = (y + 1) / 2
    save("w0.png", np.exp(-(x / (0.10 + 0.22 * t)) ** 2) * (t ** 0.8) * (t < .97), .25 + .75 * t ** 4)
    a = np.zeros((64, 64))
    for w, l in ((-62, .8), (-28, .95), (0, 1.1), (30, .9), (60, .8)):
        w = math.radians(w)
        for s in np.linspace(0, 1, 30):
            px = math.sin(w) * l * s * .9
            py = .8 - math.cos(w) * l * s * 1.3 + .55 * s * s
            a = np.maximum(a, (1 - .6 * s) * np.exp(-((x - px) ** 2 + (y - py) ** 2) / .0022))
    save("w1.png", a, a * .8)
    r = np.hypot(x, y)
    save("w2.png", np.clip((.95 - r) * 6, 0, 1) * (.45 + .5 * np.exp(-((r - .78) / .1) ** 2)),
         np.exp(-((r - .78) / .08) ** 2) * .6)
    s = np.zeros((64, 64, 4))
    s[..., 3] = np.clip(1 - r, 0, 1) ** .8 * 190
    Image.fromarray(s.astype(np.uint8), "RGBA").save(os.path.join(out, "w3.png"))


# ---------------------------------------------------------------- the sounds

def sounds(mugen, out):
    for who, want in (("rain", {(30, 42): "rain_shower"}),
                      ("noob_saibot", {(30, 41): "noob_ball_up", (30, 44): "noob_ball_roll",
                                       (30, 43): "noob_strike"})):
        b = open(os.path.join(mugen, "chars", who, "1.SND"), "rb").read()
        n, o = struct.unpack_from("<2I", b, 16)
        while o and o + 16 < len(b) and n:
            nxt, size, g, s = struct.unpack_from("<IIii", b, o)
            if (g, s) in want:
                with wave.open(io.BytesIO(b[o + 16:o + 16 + size])) as w, \
                     wave.open(os.path.join(out, want[g, s] + ".wav"), "wb") as q:
                    q.setparams(w.getparams())
                    q.writeframes(w.readframes(w.getnframes()))
            o, n = nxt, n - 1


def main():
    if len(sys.argv) not in (2, 4):
        raise SystemExit(__doc__)
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    for name, make in (("ball", ball), ("pin", pin), ("flower", flower)):
        m = make(out)
        print("%s: %d vertices, %d triangles" % (name, len(m.v), len(m.f)))
    water(out)
    if len(sys.argv) == 4:
        sounds(sys.argv[2], sys.argv[3])


if __name__ == "__main__":
    main()
