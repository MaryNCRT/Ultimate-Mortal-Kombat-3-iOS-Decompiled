#!/usr/bin/env python3
"""The Godot version's first screen (godot/choice.gd): its letters, stone and
metal, all drawn here. The covers are the original art: make_covers.py.

    python tools/godot_ui/make_art.py          writes godot/ui/*.png, font.json
"""
import json, math, os
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageChops

OUT = os.path.join(os.path.dirname(__file__), '..', '..', 'godot', 'ui')
R = np.random.default_rng(3)

# ------------------------------------------------------------------ letters
# Condensed capitals: heavy uprights, thin bars, cut corners, spur serifs.
# A cap is 100 high; y grows down. Lower case is drawn by the screen as small
# capitals.
S, B, C = 16.0, 9.0, 6.5               # upright, bar, corner
SS = 8                                  # pixels a unit when drawn (then halved)


class Glyph:
    def __init__(self, w):
        self.w = w
        self.im = Image.new('L', (int((w + 40) * SS), 160 * SS), 0)
        self.d = ImageDraw.Draw(self.im)

    def poly(self, pts, on=1):
        self.d.polygon([((x + 20) * SS, (y + 35) * SS) for x, y in pts], fill=255 * on)
        return self

    def bar(self, x0, y0, x1, y1, on=1):
        return self.poly([(x0, y0), (x1, y0), (x1, y1), (x0, y1)], on)

    def spur(self, x0, x1, y, up, left=1, right=1):
        """the serif at an upright's end: a flat foot with a slanted heel"""
        k = -1 if up else 1
        p = [(x0 - 4 * left, y), (x1 + 4 * right, y), (x1 + 3 * right, y - 3 * k),
             (x1, y - 9 * k), (x0, y - 9 * k), (x0 - 3 * left, y - 3 * k)]
        return self.poly(p)

    def stem(self, x, y0=0, y1=100, top=1, foot=1, w=S, l=1, r=1):
        self.bar(x, y0, x + w, y1)
        if top: self.spur(x, x + w, y0, True, l, r)
        if foot: self.spur(x, x + w, y1, False, l, r)
        return self

    def ring(self, x0, y0, x1, y1, cl=C, cr=C, w=S, b=B):
        def o(a, t, c, e, m, n):
            return [(a + m, t), (c - n, t), (c, t + n), (c, e - n), (c - n, e), (a + m, e), (a, e - m), (a, t + m)]
        self.poly(o(x0, y0, x1, y1, cl, cr))
        return self.poly(o(x0 + w, y0 + b, x1 - w, y1 - b, max(cl - 4, 0), max(cr - 4, 0)), 0)


def letters():
    g = {}
    W = 46.0
    def n(ch, w=W): g[ch] = Glyph(w); return g[ch]
    a = n('A', 50); a.poly([(17, 0), (33, 0), (49, 100), (33, 100), (24.5, 24), (12, 100), (3, 100)])
    a.bar(12, 63, 36, 71); a.spur(3, 12, 100, False, 1, .7); a.spur(34, 48, 100, False, .7, 1)
    b = n('B'); b.ring(0, 0, W - 2, 54, 0, C); b.ring(0, 46, W, 100, 0, C); b.poly([(-5, 0), (3, 0), (3, 7)]); b.poly([(-5, 100), (3, 100), (3, 93)])
    c = n('C', 44); c.ring(0, 0, 44, 100); c.bar(28, 33, 46, 67, 0); c.poly([(29, 33), (49, 33), (44, 24), (29, 24)]); c.poly([(29, 67), (49, 67), (44, 76), (29, 76)])
    d = n('D', 47); d.ring(0, 0, 47, 100, 0, C + 3); d.poly([(-5, 0), (3, 0), (3, 7)]); d.poly([(-5, 100), (3, 100), (3, 93)])
    def ef(x, foot):
        x.stem(0, foot=1 if not foot else 0); x.bar(0, 0, 38, B); x.poly([(38, 0), (41, 0), (41, 22), (36, 14), (30, B)])
        x.bar(12, 45, 31, 53); x.poly([(27, 45), (32, 38), (34, 38), (34, 60), (32, 60), (27, 53)])
        if foot:
            x.bar(-5, 91, 40, 100); x.poly([(40, 100), (43, 78), (38, 86), (30, 91)])
    ef(n('E', 43), 1); ef(n('F', 41), 0)
    G = n('G', 47); G.ring(0, 0, 47, 100); G.bar(30, 33, 49, 54, 0); G.poly([(31, 33), (51, 33), (47, 24), (31, 24)]); G.bar(26, 52, 47, 60); G.spur(32, 47, 52, True, 1, 1)
    h = n('H', 49); h.stem(0, r=.6); h.stem(34, l=.6); h.bar(10, 45, 40, 54)
    n('I', 15).stem(0)
    j = n('J', 34); j.stem(19, 0, 88, foot=0); j.poly([(34, 80), (34, 89), (23, 100), (4, 100), (-4, 92), (-4, 78), (8, 78), (8, 88), (12, 91), (19, 91), (19, 80)])
    k = n('K', 50); k.stem(0, r=.6); k.poly([(15, 55), (36, 0), (46, 0), (24, 48), (50, 100), (33, 100), (16, 62)]); k.spur(36, 45, 0, True, .8, 1); k.spur(35, 49, 100, False, .6, .8)
    l = n('L', 42); l.stem(0, foot=0); l.bar(-5, 91, 38, 100); l.poly([(38, 100), (42, 74), (36, 84), (28, 91)])
    m = n('M', 64); m.stem(0, w=10, r=0); m.stem(49, l=0); m.poly([(0, 0), (16, 0), (32, 62), (28, 82)]); m.poly([(49, 0), (62, 0), (31, 88), (27, 76)])
    q = n('N', 52); q.stem(0, w=9, r=0); q.stem(43, w=9, foot=0); q.poly([(0, 0), (17, 0), (52, 100), (38, 100)])
    n('O', 47).ring(0, 0, 47, 100, C + 2, C + 2)
    p = n('P', 44); p.stem(0, r=1); p.ring(0, 0, 44, 58, 0, C)
    Q = n('Q', 47); Q.ring(0, 0, 47, 100, C + 2, C + 2); Q.poly([(22, 78), (32, 74), (52, 112), (40, 112)])
    r = n('R', 49); r.stem(0, r=.6); r.ring(0, 0, 45, 56, 0, C); r.poly([(18, 52), (32, 52), (49, 100), (34, 100)]); r.spur(35, 49, 100, False, .5, .9)
    s = n('S', 44); s.ring(0, 0, 44, 60); s.bar(20, 25, 50, 62, 0); s.bar(-2, 40, 50, 62, 0)
    s.ring(0, 40, 44, 100); s.bar(-6, 40, 24, 75, 0); s.bar(-6, 38, 50, 58, 0)
    s.poly([(0, 25), (16, 25), (16, 37), (44, 55), (44, 66), (28, 66), (28, 62), (0, 45)])
    s.poly([(28, 28), (47, 28), (44, 19), (28, 19)]); s.poly([(16, 72), (-3, 72), (0, 81), (16, 81)])
    t = n('T', 46); t.stem(15.5, top=0); t.bar(0, 0, 46, B); t.poly([(-3, 0), (4, 0), (12, B), (2, 14), (-3, 24)]); t.poly([(49, 0), (42, 0), (34, B), (44, 14), (49, 24)])
    u = n('U', 48); u.ring(0, 0, 48, 100, C, C); u.bar(15, -2, 33, 70, 0); u.bar(0, 0, 15, 20); u.bar(33, 0, 48, 20); u.spur(0, 15, 0, True, 1, .5); u.spur(33, 48, 0, True, .5, 1)
    v = n('V', 50); v.poly([(1, 0), (17, 0), (27, 74), (37, 0), (47, 0), (30, 100), (19, 100)]); v.spur(2, 16, 0, True, 1, .7); v.spur(37, 46, 0, True, .7, 1)
    w = n('W', 72); w.poly([(1, 0), (16, 0), (24, 72), (33, 14), (42, 14), (51, 72), (59, 0), (69, 0), (54, 100), (43, 100), (35, 44), (27, 100), (16, 100)]); w.spur(2, 15, 0, True, 1, .7); w.spur(59, 68, 0, True, .7, 1)
    x = n('X', 50); x.poly([(1, 0), (18, 0), (49, 100), (32, 100)]); x.poly([(36, 0), (46, 0), (13, 100), (3, 100)]); x.spur(3, 17, 0, True, 1, .5); x.spur(36, 45, 0, True, .5, 1); x.spur(4, 13, 100, False, 1, .5); x.spur(33, 47, 100, False, .5, 1)
    y = n('Y', 50); y.poly([(1, 0), (17, 0), (27, 44), (37, 0), (47, 0), (33, 60), (33, 100), (18, 100), (18, 60)]); y.spur(2, 16, 0, True, 1, .7); y.spur(37, 46, 0, True, .7, 1); y.spur(18, 33, 100, False)
    z = n('Z', 44); z.poly([(28, 0), (43, 0), (16, 100), (0, 100)]); z.bar(2, 0, 43, B); z.bar(0, 91, 41, 100); z.poly([(2, 0), (0, 24), (7, 14), (14, B)]); z.poly([(41, 100), (44, 76), (37, 86), (30, 91)])
    # figures
    n('0', 46).ring(0, 0, 46, 100, C + 2, C + 2)
    e = n('1', 24); e.stem(6, top=0); e.poly([(6, 0), (21, 0), (21, 12), (6, 20), (-3, 22), (-3, 16)])
    e = n('2', 44); e.ring(0, 0, 44, 60); e.bar(-2, 28, 29, 70, 0); e.poly([(0, 30), (15, 30), (15, 22), (0, 22)]); e.poly([(29, 40), (44, 40), (44, 48), (17, 91), (0, 100), (0, 92)]); e.bar(0, 91, 40, 100); e.poly([(40, 100), (44, 76), (37, 86), (30, 91)])
    e = n('3', 45); e.ring(0, 0, 43, 55); e.ring(0, 46, 45, 100); e.bar(-2, 27, 24, 73, 0); e.bar(17, 46, 32, 55); e.poly([(-4, 28), (15, 28), (15, 20), (0, 20)]); e.poly([(-4, 72), (15, 72), (15, 80), (0, 80)])
    e = n('4', 47); e.stem(26, top=0); e.poly([(24, 0), (41, 0), (41, 6), (12, 62), (0, 70), (0, 62)]); e.bar(0, 62, 47, 71)
    e = n('5', 44); e.ring(0, 40, 44, 100); e.bar(-2, 55, 24, 73, 0); e.poly([(-4, 72), (15, 72), (15, 80), (0, 80)]); e.bar(3, 0, 12, 52); e.bar(3, 0, 40, 10); e.poly([(40, 0), (43, 0), (40, 20), (30, 10)])
    e = n('6', 46); e.ring(0, 0, 46, 100); e.bar(31, 24, 48, 45, 0); e.ring(0, 41, 46, 100, 4, C); e.poly([(31, 24), (50, 24), (46, 17), (31, 17)])
    e = n('7', 43); e.poly([(27, 0), (43, 0), (43, 8), (22, 100), (6, 100)]); e.bar(0, 0, 43, 10); e.poly([(0, 0), (-2, 26), (6, 15), (14, 10)])
    e = n('8', 46); e.ring(1, 0, 45, 54); e.ring(0, 46, 46, 100)
    e = n('9', 46); e.ring(0, 0, 46, 100); e.bar(-2, 55, 15, 76, 0); e.ring(0, 0, 46, 59, C, 4); e.poly([(15, 76), (-4, 76), (0, 83), (15, 83)])
    # marks
    n('.', 13).poly([(6.5, 86), (13, 93), (6.5, 100), (0, 93)])
    e = n(',', 13); e.poly([(6.5, 86), (13, 93), (5, 113), (0, 113), (4, 98), (0, 93)])
    e = n(':', 13); e.poly([(6.5, 34), (13, 41), (6.5, 48), (0, 41)]); e.poly([(6.5, 80), (13, 87), (6.5, 94), (0, 87)])
    n('-', 26).bar(0, 46, 26, 55)
    arc = lambda e, s: e.poly([(8 + s * 8, -4), (8 + s * 1, 14), (8 - s * 3, 50), (8 + s * 1, 86), (8 + s * 8, 104), (8 - s * 1, 92), (8 - s * 10, 66), (8 - s * 10, 34), (8 - s * 1, 8)])
    arc(n('(', 17), 1); arc(n(')', 17), -1)
    n('/', 34).poly([(24, 0), (34, 0), (10, 100), (0, 100)])
    n('+', 30).bar(0, 46, 30, 55).bar(10.5, 34, 19.5, 67)
    n("'", 11).poly([(0, 0), (11, 0), (7, 26), (3, 26)])
    e = n('%', 62); e.ring(0, 0, 26, 48, 5, 5, 8, 7); e.ring(36, 52, 62, 100, 5, 5, 8, 7); e.poly([(41, 0), (50, 0), (21, 100), (12, 100)])
    n('°', 24).ring(0, 0, 24, 30, 5, 5, 7, 7)
    e = n('!', 13); e.poly([(0, 0), (13, 0), (9, 72), (4, 72)]); e.poly([(6.5, 84), (13, 92), (6.5, 100), (0, 92)])
    for plain, acc in zip('AEIOU', 'ÁÉÍÓÚ'):
        src = g[plain]; e = n(acc, src.w); e.im.paste(src.im); e.d = ImageDraw.Draw(e.im)
        m = src.w / 2; e.poly([(m - 4, -10), (m + 6, -27), (m + 17, -27), (m + 4, -10)])
    e = n('Ñ', 52); e.im.paste(g['N'].im); e.d = ImageDraw.Draw(e.im); e.poly([(10, -12), (15, -22), (24, -22), (33, -17), (38, -24), (42, -24), (37, -13), (28, -13), (19, -17), (14, -12)])
    e = n('?', 42); e.ring(0, 0, 42, 58); e.bar(-2, 28, 27, 62, 0); e.poly([(-4, 28), (15, 28), (15, 20), (0, 20)])
    e.poly([(27, 34), (42, 34), (42, 44), (28, 58), (28, 73), (15, 73), (15, 52), (27, 42)]); e.poly([(21.5, 84), (28, 92), (21.5, 100), (15, 92)])
    e = n('¿', 42); e.im = g['?'].im.crop((0, 15 * SS, int(82 * SS), 155 * SS)).rotate(180); q = Image.new('L', g['?'].im.size, 0); q.paste(e.im, (0, 15 * SS)); e.im = q
    return g


def make_font():
    g = letters()
    k = SS // 4                         # 2 pixels a unit... then x1.6 below
    px = 2.0
    rows, x, y, at = [], 0, 0, {}
    cells = {}
    for ch, e in g.items():
        im = e.im.resize((int(e.im.width * px / SS), int(e.im.height * px / SS)), Image.LANCZOS)
        cells[ch] = im
    W = 2048
    H = 0
    for ch, im in cells.items():
        if x + im.width > W:
            x = 0; y += im.height
        at[ch] = (x, y); x += im.width; H = y + im.height
    sheet = Image.new('L', (W, H), 0)
    for ch, im in cells.items():
        sheet.paste(im, at[ch])
    out = Image.merge('LA', (Image.new('L', sheet.size, 255), sheet))
    out.save(os.path.join(OUT, 'font.png'), optimize=True)
    json.dump({'unit': px, 'pad': [20, 35], 'glyphs': {c: [at[c][0], at[c][1], cells[c].width, cells[c].height, g[c].w] for c in g}},
              open(os.path.join(OUT, 'font.json'), 'w', encoding='utf8'), ensure_ascii=False)
    return g


def write(g, text, h, gap=9.0, space=30.0):
    """`text` as a mask, capitals h pixels high"""
    f = h / 100.0
    cells, x = [], 0.0
    for ch in text:
        if ch == ' ': x += space; continue
        cells.append((ch, x)); x += g[ch].w + gap
    im = Image.new('L', (int((x + 40) * f) + 2, int(160 * f) + 2), 0)
    for ch, at in cells:
        e = g[ch].im
        c = e.resize((max(1, int(e.width * f / SS)), max(1, int(e.height * f / SS))), Image.LANCZOS)
        im.paste(255, (int(at * f), 0), c)
    return im.crop((0, int(20 * f), im.width, int(150 * f)))


# -------------------------------------------------------------------- stone

def fbm(w, h, beta, seed, lo=1.0):
    """tiling noise, -1..1: its spectrum falls as f^-beta from `lo` cycles"""
    r = np.random.default_rng(seed)
    fy = np.fft.fftfreq(h)[:, None] * h; fx = np.fft.rfftfreq(w)[None, :] * w
    f = np.sqrt(fx ** 2 + fy ** 2); f[0, 0] = 1
    a = np.where(f < lo, 0, f ** (-beta / 1.0))
    n = np.fft.irfft2(a * np.exp(2j * np.pi * r.random(f.shape)), s=(h, w))
    n -= n.mean(); return np.clip(n / (3 * n.std()), -1, 1)


def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)


def scratches(w, h, n, seed, long):
    r = np.random.default_rng(seed)
    im = Image.new('L', (w, h), 0); d = ImageDraw.Draw(im)
    for _ in range(n):
        x, y = r.random() * w, r.random() * h
        a = r.normal(-0.9, 0.5) if r.random() < .7 else r.random() * 6.28
        pts = [(x, y)]
        for _ in range(int(r.integers(3, 12))):
            a += r.normal(0, .22); s = r.random() * long
            x += math.cos(a) * s; y += math.sin(a) * s; pts.append((x, y))
        for ox in (-w, 0, w):
            for oy in (-h, 0, h):
                d.line([(p[0] + ox, p[1] + oy) for p in pts], fill=int(r.integers(60, 255)), width=int(r.choice([1, 1, 1, 2, 3])))
    return np.asarray(im.filter(ImageFilter.GaussianBlur(.6)), np.float32) / 255


def normal(hm, k):
    dx = (np.roll(hm, -1, 1) - np.roll(hm, 1, 1)) * k; dy = (np.roll(hm, -1, 0) - np.roll(hm, 1, 0)) * k
    l = np.sqrt(dx * dx + dy * dy + 1)
    return np.stack([-dx / l, dy / l, 1 / l], -1) * .5 + .5


def save(name, a, **k):
    Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype(np.uint8)).save(os.path.join(OUT, name), **k)


def mix(a, b, t):
    return np.asarray(a, np.float32) + (np.asarray(b, np.float32) - np.asarray(a, np.float32)) * t[..., None]


def stone():
    n = 1024
    big, mid, fine = fbm(n, n, 1.7, 1), fbm(n, n, 1.25, 2, 4), fbm(n, n, .7, 3, 30)
    ridge = 1 - np.abs(fbm(n, n, 1.45, 4, 3)) * 6            # trowel ridges and cracks
    ridge = np.clip(ridge, 0, 1) ** 3
    s = scratches(n, n, 150, 5, 34)
    hm = big * .35 + mid * .5 + fine * .10 + ridge * .22 * smooth(-.2, .5, big) - s * .35
    t = np.clip(.5 + big * .35 + mid * .4 + fine * .08, 0, 1)
    wall = mix((.115, .135, .15), (.33, .355, .36), t)
    wall = wall + (s * .16 + ridge * .05)[..., None]
    save('wall.jpg', wall, quality=88); save('wall_n.jpg', normal(hm, 7), quality=90)
    big, mid, fine = fbm(n, n, 1.6, 11, 2), fbm(n, n, 1.1, 12, 6), fbm(n, n, .35, 13, 60)
    worn = smooth(.05, .22, mid * .8 + big * .5 + fine * .25)
    hm = mid * .35 + fine * .28 - worn * .35
    fl = mix((.30, .305, .30), (.10, .10, .105), worn) * (1 + fine * .5 + big * .25)[..., None]
    save('floor.jpg', fl, quality=88); save('floor_n.jpg', normal(hm, 6), quality=90)
    save('floor_r.jpg', np.clip(.55 + worn * -.18 + fine * .2 + big * .2, .25, 1), quality=85)


# -------------------------------------------------------------------- header

def header():
    w, h = 2560, 256                    # the strip: 200 of plate, then its torn edge
    big, fine, mid = fbm(w, 512, 1.5, 21, 2)[:h], fbm(w, 512, .6, 22, 60)[:h], fbm(w, 512, 1.15, 23, 6)[:h]
    y = np.arange(h)[:, None] / h; x = np.arange(w)[None, :] / w
    t = np.clip(.45 + big * .4 + mid * .35 + fine * .1, 0, 1)
    c = mix((.055, .035, .028), (.20, .135, .10), t) * (.55 + .75 * smooth(0, .75, y))[..., None]
    glow = np.exp(-((x - .035) / .085) ** 2 - ((y - .32) / .5) ** 2)
    c = c + glow[..., None] * np.array([.50, .17, .045]) * (.45 + .55 * t)[..., None]
    edge = .80 + mid[-1:, :] * .035 + fine[-1:, :] * .012       # torn
    a = 1 - smooth(edge - .006, edge + .004, y)
    lip = np.exp(-((y - edge + .012) / .008) ** 2); c = c + lip[..., None] * np.array([.30, .22, .16])
    shade = smooth(1.0, .80, y) * .55 * (y > edge)              # the shadow it drops
    gold = np.array([.93, .62, .20])
    for ly, th, k in ((.615, .010, 1.0), (.675, .007, .75)):    # two worn gold lines
        wear = smooth(-.28, .12, fbm(w, 512, .9, int(ly * 1000), 12)[:h] + .25 - np.abs(x - .5) * .5)
        line = np.exp(-((y - ly) / th) ** 4) * wear * k
        c = c * (1 - line[..., None]) + line[..., None] * gold * (.55 + .6 * np.exp(-((x - .5) / .22) ** 2))[..., None]
    out = np.concatenate([c * a[..., None], np.maximum(a, shade)[..., None]], -1)
    save('header.png', out, optimize=True)

    # the knot on the line: three interlaced lozenges and a small one each side
    n, k = 512, 4
    im = Image.new('L', (n * k // 2, n * k // 2), 0); d = ImageDraw.Draw(im); m = n * k // 4
    def loz(cx, cy, r, th, on):
        for q, f in ((r + th, 255 * on), (r - th, 0)):
            pass
        pts = [(cx, cy - r), (cx + r, cy), (cx, cy + r), (cx - r, cy), (cx, cy - r), (cx + r, cy)]
        d.line(pts, fill=255 * on, width=th, joint='curve')
    u = m * .30
    for dx, dy in ((0, -1), (0, 1), (-.52, 0), (.52, 0)):
        loz(m + dx * u, m + dy * u * .95, u * 1.02, int(m * .115), 0); loz(m + dx * u, m + dy * u * .95, u * 1.02, int(m * .062), 1)
    mask = im.resize((256, 256), Image.LANCZOS)
    a = np.asarray(mask, np.float32) / 255; hm = np.asarray(mask.filter(ImageFilter.GaussianBlur(2)), np.float32) / 255
    li = np.clip(.62 + (np.roll(hm, 2, 0) - np.roll(hm, -2, 0)) * -1.1, .2, 1.3)
    halo = np.asarray(mask.filter(ImageFilter.GaussianBlur(9)), np.float32) / 255
    al = np.clip(a + halo * .75, 0, 1)
    save('knot.png', np.concatenate([(gold * li[..., None]) * (a / np.maximum(al, .001))[..., None], al[..., None]], -1), optimize=True)

    # a hint's plate: rust under a frayed edge
    w, h = 512, 128
    b1, f1 = fbm(w, 256, 1.3, 31, 2)[:h], fbm(w, 256, .6, 32, 20)[:h]
    c = mix((.17, .075, .03), (.36, .17, .06), np.clip(.4 + b1 * .5 + f1 * .15, 0, 1))
    X = np.abs(np.arange(w)[None, :] / (w - 1) - .5) * 2; Y = np.abs(np.arange(h)[:, None] / (h - 1) - .5) * 2
    a = smooth(1, .965, X + f1 * .02) * smooth(1, .90, Y + f1 * .05)
    c = c * (.75 + .4 * smooth(.2, .95, Y))[..., None]
    save('plate.png', np.concatenate([c, (a * .9)[..., None]], -1), optimize=True)


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    g = make_font()
    stone(); header()
    print({f: os.path.getsize(os.path.join(OUT, f)) // 1024 for f in sorted(os.listdir(OUT))})
