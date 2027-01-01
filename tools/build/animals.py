#!/usr/bin/env python3
"""The animals of Rain's and Noob's animalities, as low-poly models.

    python tools/build/animals.py "<UMK3 web game>" <textures folder>

Port, not in the binary. The iOS game's animals are still meshes of about
2000 triangles, one for each pose; these two are made the same way, after the
drawings the UMK3 web game has for the same animalities: Rain's elephant and
Noob's centipede. The shapes are written below, traced over the drawing so
that the drawing itself is the skin; the skins are the player's and are not in
this tree. Writes elephant.png, elephant.mdl, centipede.png, centipede.mdl.

.mdl: "PAN1", vertices, triangles, frames (uint32); u, v of each vertex; its
light; x, y, z of each vertex for each frame (x ahead, y to its side, z up, in
0.8 arcade pixels); three uint16 a triangle.
"""
import math
import os
import struct
import sys

import numpy as np
from PIL import Image, ImageFilter


class Model:
    def __init__(self):
        self.v, self.uv, self.f, self.part = [], [], [], []

    def add(self, pts, uvs, faces, part=0):
        n = len(self.v)
        self.v += [tuple(p) for p in pts]
        self.uv += [tuple(u) for u in uvs]
        self.part += [part] * len(pts)
        self.f += [tuple(i + n for i in f) for f in faces]

    def rings(self, rings, uvs, part=0, caps=True):
        """A skin over closed rings of as many points each."""
        m = len(rings[0])
        pts = [p for r in rings for p in r]
        tex = [u for r in uvs for u in r]
        faces = []
        for i in range(len(rings) - 1):
            for k in range(m):
                a, b = i * m + k, i * m + (k + 1) % m
                faces += [(a, b, a + m), (b, b + m, a + m)]
        if caps:
            for i in (0, len(rings) - 1):
                c = len(pts)
                pts.append(tuple(np.mean(rings[i], axis=0)))
                tex.append(tuple(np.mean(uvs[i], axis=0)))
                for k in range(m):
                    a, b = i * m + k, i * m + (k + 1) % m
                    faces.append((c, b, a) if i == 0 else (c, a, b))
        self.add(pts, tex, faces, part)

    def fin(self, outline, place, uv, part=0):
        """A thin sheet with two sides."""
        c = tuple(np.mean(outline, axis=0))
        pts = [place(*c)] + [place(*p) for p in outline]
        tex = [uv(*c)] + [uv(*p) for p in outline]
        m = len(outline)
        self.add(pts, tex, [(0, 1 + k, 1 + (k + 1) % m) for k in range(m)], part)


def tube(path, radius, n, side=1.0):
    """Rings about a path in space; `side` widens them sideways."""
    path = np.array(path, float)
    out = []
    for i, p in enumerate(path):
        t = path[min(i + 1, len(path) - 1)] - path[max(i - 1, 0)]
        t /= np.linalg.norm(t) + 1e-9
        a = np.cross(t, (0.0, 1.0, 0.0))
        if np.linalg.norm(a) < 0.2:
            a = np.cross(t, (1.0, 0.0, 0.0))
        a /= np.linalg.norm(a)
        b = np.cross(t, a)
        r = radius[i]
        out.append([tuple(p + r * (math.cos(w) * a + side * math.sin(w) * b))
                    for w in (2 * math.pi * k / n for k in range(n))])
    return out


def light(m, pos):
    """From ahead, above and the side that is seen, and dark underneath."""
    nrm = np.zeros_like(pos)
    for a, b, c in m.f:
        q = np.cross(pos[b] - pos[a], pos[c] - pos[a])
        for i in (a, b, c):
            nrm[i] += q
    nrm /= np.linalg.norm(nrm, axis=1)[:, None] + 1e-9
    top = nrm[:, 2] * 0.5 + 0.5
    return np.clip(0.55 + 0.45 * top + 0.12 * nrm[:, 0], 0.4, 1.0)


def write(path, m, frames, shade):
    with open(path, "wb") as f:
        f.write(b"PAN1" + struct.pack("<3I", len(m.v), len(m.f), len(frames)))
        f.write(np.array(m.uv, "<f4").tobytes())
        f.write(np.array(shade, "<f4").tobytes())
        for p in frames:
            f.write(np.array(p, "<f4").tobytes())
        f.write(np.array(m.f, "<u2").tobytes())


def skin(im, size, path):
    """The drawing with its colours carried past its edges, so that the edge
    of the model never shows what is not drawn."""
    im = im.convert("RGBA").resize(size, Image.LANCZOS)
    base = im.copy()
    a = np.array(base)
    a[..., 3] = np.where(a[..., 3] > 170, 255, 0)
    hard = Image.fromarray(a)
    out = Image.new("RGBA", size)
    for r in (64, 32, 16, 8, 4, 2):
        b = np.array(hard.convert("RGBa").filter(ImageFilter.GaussianBlur(r)).convert("RGBA"))
        b[..., 3] = np.where(b[..., 3] > 3, 255, 0)
        out.alpha_composite(Image.fromarray(b))
    out.alpha_composite(hard)
    out.convert("RGB").save(path)


# --------------------------------------------------------------- the elephant
#
# Traced on the drawing at 1100 x 733: the body and its legs on the left, the
# head on the right, the trunk under it.

def elephant():
    m = Model()
    W, H = 1100.0, 733.0
    uv = lambda x, y: (x / W, y / H)
    S = 0.185
    X = lambda x: -65.0 + S * x
    Z = lambda y: S * (632.0 - y)

    def upright(rings, n=12):
        """(x, top, bottom, half width): a slice standing across the body."""
        pts, tex = [], []
        for x, top, bot, w in rings:
            c, h = (top + bot) / 2.0, (bot - top) / 2.0
            r = [(math.cos(2 * math.pi * k / n), math.sin(2 * math.pi * k / n))
                 for k in range(n)]
            pts.append([(x, w * b, c - h * a) for a, b in r])
            tex.append([uv(x, c - 0.94 * h * a) for a, b in r])
        return pts, tex

    def put(pts, f):
        return [[f(*p) for p in r] for r in pts]

    body = lambda x, y, z: (X(x), S * y, Z(z))
    p, t = upright([(66, 262, 322, 10), (82, 215, 372, 46), (118, 180, 398, 76),
                    (165, 157, 404, 94), (240, 152, 404, 104), (300, 137, 408, 104),
                    (350, 112, 405, 98), (400, 91, 400, 88), (450, 116, 388, 80),
                    (500, 142, 362, 68), (556, 162, 318, 50)])
    m.rings(put(p, body), t)

    def leg(rings, side, drop, n=8):
        pts, tex = [], []
        for x, y, w in rings:
            r = [(math.cos(2 * math.pi * k / n), math.sin(2 * math.pi * k / n))
                 for k in range(n)]
            pts.append([(X(x + w * a), S * (side + 0.8 * w * b), Z(y + drop)) for a, b in r])
            tex.append([uv(x + 0.9 * w * a, y - 4) for a, b in r])
        m.rings(pts, tex)

    leg([(135, 320, 66), (125, 390, 54), (106, 450, 42), (90, 520, 41), (82, 575, 47),
         (79, 612, 57), (79, 632, 59)], -50, 0)
    leg([(218, 370, 50), (214, 440, 43), (208, 500, 37), (214, 560, 43), (225, 602, 53),
         (228, 622, 55)], 50, 10)
    leg([(358, 370, 46), (350, 440, 40), (342, 500, 36), (348, 560, 41), (358, 602, 55),
         (361, 622, 57)], 46, 10)
    leg([(432, 290, 72), (442, 370, 62), (464, 440, 48), (478, 500, 43), (492, 560, 45),
         (510, 604, 60), (518, 632, 64)], -44, 0)

    path = [(70, 232), (45, 300), (34, 380), (31, 440), (29, 478), (24, 514)]
    rad = [9, 6, 5, 6, 13, 2]
    p = tube([(X(x), 0.0, Z(y)) for x, y in path], [S * r for r in rad], 5)
    m.rings(p, [[uv(x, y)] * 5 for x, y in path])

    # the head, about the neck: part 1
    K = 0.195
    head = lambda x, y, z: (K * (x - 726), K * y, K * (221 - z))
    p, t = upright([(742, 172, 300, 34), (772, 152, 330, 58), (810, 158, 336, 66),
                    (850, 180, 346, 60), (886, 215, 336, 48), (914, 246, 318, 36),
                    (934, 272, 306, 20)], 10)
    m.rings(put(p, head), t, 1)
    ear = [(748, 180), (700, 102), (660, 80), (620, 84), (640, 100), (602, 150),
           (590, 185), (606, 190), (598, 235), (610, 245), (593, 275), (636, 292),
           (660, 335), (676, 330), (692, 362), (708, 370), (728, 414), (742, 340),
           (752, 260)]
    for s in (-1, 1):
        m.fin(ear, lambda x, y: head(x, s * (44 + 0.55 * max(0, 752 - x)), y), uv, 1)
        crest = [(736, 92), (766, 102), (798, 100), (822, 118), (850, 128), (868, 160),
                 (893, 205), (850, 190), (800, 168), (762, 165)]
        m.fin(crest, lambda x, y: head(x, s * (14 + 0.12 * abs(y - 92)), y), uv, 1)
        tusk = [(856, 300), (876, 335), (908, 360), (950, 372), (995, 364), (1035, 338),
                (1060, 308), (1076, 280)]
        rad = [20, 21, 19, 16, 13, 10, 6, 1]
        pts = tube([head(x, s * (34 + 0.16 * (x - 856)), y) for x, y in tusk],
                   [K * r for r in rad], 6)
        m.rings(pts, [[uv(x, y + r * 0.7 * math.cos(2 * math.pi * k / 6)) for k in range(6)]
                      for (x, y), r in zip(tusk, rad)], 1)

    # the trunk, in rings placed by each pose: part 2
    N, R = 16, 8
    first = len(m.v)
    p = tube([(4.5 * i, 0.0, 0.0) for i in range(N + 1)],
             [8.4 - 4.2 * i / N for i in range(N + 1)], R)
    m.rings(p, [[uv(628 + 440.0 * i / N, 526 - (46 - 22.0 * i / N)
                    * math.cos(2 * math.pi * k / R)) for k in range(R)]
                for i in range(N + 1)], 2)
    rest = np.array(m.v)
    part = np.array(m.part)

    # the head's turn, and where the tip of the trunk is: hanging (0..3),
    # reaching (4..7), lifting (8..13), throwing up and back down (14..19)
    poses = [(0.03, 84, 2), (0.0, 90, 0), (-0.03, 94, -3), (0.0, 89, 0),
             (0.06, 104, -14), (0.12, 116, -28), (0.18, 126, -40), (0.21, 132, -46),
             (0.10, 130, -56), (-0.02, 126, -66), (-0.14, 121, -76),
             (-0.24, 116, -86), (-0.32, 112, -94), (-0.40, 108, -100),
             (-0.50, 104, -118), (-0.55, 98, -132), (-0.45, 104, -112),
             (-0.28, 112, -76), (-0.12, 106, -38), (0.0, 94, -8)]
    frames = []
    for n, (turn, tx, tz) in enumerate(poses):
        c, s = math.cos(turn), math.sin(turn)
        q = rest.copy()
        h = part == 1
        x, z = rest[h, 0], rest[h, 2]
        q[h, 0] = 26 + x * c + z * s
        q[h, 2] = 78 - x * s + z * c
        at = lambda x, z: np.array((26 + x * c + z * s, 0.0, 78 - x * s + z * c))
        p0, p1 = at(32, -13), at(56, -30)
        p3 = np.array((tx, 0.0, -tz + 2.0))
        p2 = p3 + np.array((-16.0, 0.0, -12.0)) if n > 3 else np.array((p0[0] + 18, 0.0, 26.0))
        curve = [(1 - t) ** 3 * p0 + 3 * (1 - t) ** 2 * t * p1 + 3 * (1 - t) * t * t * p2
                 + t ** 3 * p3 for t in (i / N for i in range(N + 1))]
        rings = tube(curve, [8.4 - 4.2 * i / N for i in range(N + 1)], R)
        v = [p for r in rings for p in r] + [tuple(np.mean(rings[0], axis=0)),
                                            tuple(np.mean(rings[-1], axis=0))]
        q[first:first + len(v)] = v
        frames.append(q)
    return m, frames


# -------------------------------------------------------------- the centipede
#
# Traced on two of its drawings at four times their size, one over the other:
# the body from the one that crawls, the head from the one that bites. x is how
# far along it a point is, 0 at its mouth; the game bends it along its way.

def centipede():
    m = Model()
    W, H = 1344.0, 672.0
    uv = lambda x, y: (x / W, y / H)
    S = 112.0 / 1344.0 * 1.15
    X = lambda x: S * (x - 1325.0)
    spine = [(130, 157), (200, 152), (255, 148), (330, 122), (440, 110), (540, 126),
             (630, 148), (720, 166), (810, 168), (900, 154), (990, 128), (1050, 130)]
    size = [(130, 9), (165, 19), (210, 30), (260, 36), (330, 33), (1000, 38), (1050, 46)]
    cen = lambda x: float(np.interp(x, [p[0] for p in spine], [p[1] for p in spine]))
    hal = lambda x: float(np.interp(x, [p[0] for p in size], [p[1] for p in size]))

    def ring(x, y, h, w, n, lo=1.0):
        a = [(math.cos(2 * math.pi * k / n), math.sin(2 * math.pi * k / n)) for k in range(n)]
        return ([(X(x), S * w * b, S * h * c * (1.0 if c > 0 else lo)) for c, b in a],
                [uv(x, y - 0.9 * h * c) for c, b in a])

    pts, tex = [], []
    plates = [130, 165, 210, 300, 392, 505, 592, 672, 762, 858, 944, 1040]
    for a, b in zip(plates, plates[1:]):
        for k, (at, r) in enumerate(((0.02, 1.16), (0.35, 1.02), (0.97, 0.84))):
            x = a + (b - a) * at
            p, t = ring(x, cen(x), hal(x) * r, 1.25 * hal(x) * r, 8, 0.8)
            pts.append(p)
            tex.append(t)
    m.rings(pts, tex)

    # the head (bite drawing, 336 down) and its two hooks: parts 1 and 2
    pts, tex = [], []
    for x, top, bot, w in ((1036, 480, 592, 58), (1060, 470, 594, 64), (1092, 438, 578, 66),
                           (1140, 430, 556, 62), (1190, 434, 530, 54), (1235, 446, 506, 42),
                           (1275, 462, 492, 30), (1305, 482, 508, 18), (1322, 504, 540, 6)):
        c, h = (top + bot) / 2.0, (bot - top) / 2.0
        p, t = ring(x, c, h, w, 8)
        pts.append([(a, b, z + S * (512 - c)) for a, b, z in p])
        tex.append(t)
    m.rings(pts, tex, 1)
    hook = [(1138, 512), (1170, 528), (1200, 558), (1228, 588), (1262, 600), (1290, 592),
            (1306, 570)]
    rad = [20, 20, 17, 14, 11, 7, 1]
    for s in (-1, 1):
        out = [18, 24, 26, 24, 18, 12, 8]
        p = tube([(X(x), s * S * o, S * (512 - y)) for (x, y), o in zip(hook, out)],
                 [S * r for r in rad], 6)
        m.rings(p, [[uv(x, y)] * 6 for x, y in hook], 2)
        # its horns, and the two points of its tail
        horn = [(1222, 440), (1240, 420), (1272, 410)]
        p = tube([(X(x), s * S * (14 + i * 14), S * (512 - y) + i * 1.5)
                  for i, (x, y) in enumerate(horn)], [0.5, 0.4, 0.1], 4)
        m.rings(p, [[uv(x, y)] * 4 for x, y in horn], 1)
        end = [(136, 157), (95, 141), (20, 130)]
        p = tube([(X(x), s * S * (4 + i * 22), S * (157 - y)) for i, (x, y) in enumerate(end)],
                 [0.7, 0.5, 0.1], 4)
        m.rings(p, [[uv(x, y)] * 4 for x, y in end])

    # ten pairs of legs: part 10 on, each about its own root
    roots = [232, 318, 425, 522, 618, 708, 800, 896, 985, 1015]
    skinleg = [(702, 188), (676, 206), (662, 234), (655, 266)]
    for i, x in enumerate(roots):
        for s in (-1, 1):
            h = S * hal(x)
            path = [(X(x), s * h * 0.9, -h * 0.3), (X(x) - 1.5, s * (h + 4.5), -h * 0.2),
                    (X(x) - 2.5, s * (h + 8.0), -h - 2.5), (X(x) - 3.0, s * (h + 8.5), -h - 7.5)]
            p = tube(path, [1.1, 1.0, 0.7, 0.1], 4)
            m.rings(p, [[uv(*q)] * 4 for q in skinleg], 10 + 2 * i + (s > 0))
    rest = np.array(m.v)
    part = np.array(m.part)

    # eight steps, with its hooks closed and then open
    frames = []
    for bite in (0, 1):
        for k in range(8):
            q = rest.copy()
            j = part == 2
            a = -0.05 if bite else -0.52
            px, pz = X(1140), 0.0
            c, s = math.cos(a), math.sin(a)
            x, z = rest[j, 0] - px, rest[j, 2] - pz
            q[j, 0] = px + x * c + z * s
            q[j, 2] = pz - x * s + z * c
            for i in range(len(roots)):
                for s in (0, 1):
                    g = part == 10 + 2 * i + s
                    w = 2 * math.pi * (k / 8.0 - i * 0.3 + 0.5 * s)
                    down = np.clip(-rest[g, 2] / 9.0 + 0.1, 0, 1)
                    q[g, 0] += 4.0 * math.sin(w) * down
                    q[g, 2] += 2.2 * max(0.0, math.cos(w)) * down
            frames.append(q)
    return m, frames


def main():
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    art = os.path.join(sys.argv[1], "game", "rom-assets", "hd", "animality", "arcade")
    out = sys.argv[2]
    os.makedirs(out, exist_ok=True)
    skin(Image.open(os.path.join(art, "storm-elephant.webp")), (1024, 512),
         os.path.join(out, "elephant.png"))
    sheet = Image.open(os.path.join(art, "centipede.webp")).convert("RGBA")
    both = Image.new("RGBA", (336, 168))
    both.paste(sheet.crop((0, 0, 336, 84)), (0, 0))
    both.paste(sheet.crop((1020, 352, 1356, 436)), (0, 84))
    skin(both, (1024, 512), os.path.join(out, "centipede.png"))
    for name, make in (("elephant", elephant), ("centipede", centipede)):
        m, frames = make()
        write(os.path.join(out, name + ".mdl"), m, frames, light(m, frames[0]))
        print("%s: %d vertices, %d triangles, %d frames"
              % (name, len(m.v), len(m.f), len(frames)))


if __name__ == "__main__":
    main()
