"""The pad's buttons as the Godot version's menus show them: forged iron, a worn
gold bevel and the sign set in it. Drawn here from nothing, with the letters of
godot/ui/font.png; the names are those of the set the game has always had, so
every menu that shows a button takes these.

    python tools/godot/glyphs.py            -> godot/ui/glyphs/{ps,p4,xb}/*.png
"""
import json
import os
import re
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter



def gaussian_filter(a, sigma):
    for axis, g in zip((0, 1), sigma if isinstance(sigma, tuple) else (sigma, sigma)):
        n = int(g * 3) + 1
        k = np.exp(-0.5 * (np.arange(-n, n + 1) / g) ** 2)
        pad = [(0, 0), (0, 0)]
        pad[axis] = (n, n)
        b = np.pad(a.astype(float), pad, mode="edge")
        size = b.shape[axis]
        f = np.fft.irfft(np.fft.rfft(b, size + len(k), axis=axis) * np.fft.rfft(k / k.sum(), size + len(k)).reshape((-1, 1) if axis == 0 else (1, -1)), size + len(k), axis=axis)
        a = np.take(f, range(2 * n, size), axis=axis)
    return a


def distance_transform_edt(m, far=48):
    """how deep inside it each point is, as far as `far`"""
    h, w = m.shape
    x = np.arange(w)[None, :]
    left = np.maximum.accumulate(np.where(m, -far * 2, x), axis=1)
    right = np.minimum.accumulate(np.where(m, w + far * 2, x)[:, ::-1], axis=1)[:, ::-1]
    row = np.minimum(np.minimum(x - left, right - x), far).astype(np.float32) ** 2
    out = row.copy()
    for d in range(1, far):
        np.minimum(out[d:], row[:-d] + d * d, out=out[d:])
        np.minimum(out[:-d], row[d:] + d * d, out=out[:-d])
        out[:d] = np.minimum(out[:d], (np.arange(d)[:, None] + 1.0) ** 2)
        out[h - d:] = np.minimum(out[h - d:], (np.arange(d)[::-1][:, None] + 1.0) ** 2)
    return np.sqrt(out)


ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "godot", "ui")
NAMES = os.path.join(ROOT, "..", "..", "launcher", "aditional textures", "glyphs")
S = 2                                   # drawn this many times larger
FONT = json.load(open(os.path.join(ROOT, "font.json"), encoding="utf-8"))
SHEET = np.asarray(Image.open(os.path.join(ROOT, "font.png")).convert("LA"))[..., 1]
IVORY, BLOOD, STEEL, JADE, PLUM, AMBER = ((236, 222, 190), (232, 74, 52), (124, 160, 236),
                                          (66, 200, 160), (214, 118, 178), (244, 184, 52))
RNG = np.random.default_rng(3)
GRAIN = gaussian_filter(RNG.normal(size=(1400, 1400)), (1.2, 7))
GRAIN /= GRAIN.std()
WEAR = gaussian_filter(RNG.normal(size=(1400, 1400)), 9)
WEAR /= WEAR.std()


class Plate:
    """A picture w x h: metal shapes one over another, then what is set in them."""

    def __init__(self, w, h):
        self.w, self.h = w * S, h * S
        self.rgb = np.zeros((self.h, self.w, 3))
        self.a = np.zeros((self.h, self.w))

    def mask(self, draw):
        im = Image.new("L", (self.w, self.h))
        draw(ImageDraw.Draw(im))
        return np.asarray(im) > 127

    def over(self, rgb, a):
        a = np.clip(a, 0, 1)
        out = a + self.a * (1 - a)
        self.rgb = (rgb * a[..., None] + self.rgb * (self.a * (1 - a))[..., None]) / np.maximum(out, 1e-6)[..., None]
        self.a = out

    def metal(self, m, rim, lit=False):
        """iron with a gold edge `rim` wide; lit: the one that is meant"""
        d = distance_transform_edt(m)
        soft = gaussian_filter(np.minimum(d, rim * S * 1.9), 1.3 * S)
        gy, gx = np.gradient(soft)
        light = np.clip(-(gx * 0.55 + gy * 0.83) * 1.1, -1, 1) * -1
        y = np.linspace(0, 1, self.h)[:, None]
        grain, wear = GRAIN[:self.h, :self.w], WEAR[:self.h, :self.w]
        iron = (np.array([54, 47, 44]) if not lit else np.array([206, 146, 54]))[None, None] * (1.25 - 0.62 * y + 0.055 * grain)[..., None]
        gold = np.array([198, 142, 62])[None, None] * (0.80 + 0.075 * grain + 0.72 * light - 0.13 * np.maximum(wear, 0))[..., None]
        gold = np.where((light > 0.45)[..., None], gold * 1.12 + 16, gold)
        edge = np.clip((rim * S - d) / 1.5 + 0.5, 0, 1)
        dark = np.clip(1 - np.abs(d - rim * S - 1.4 * S) / (1.5 * S), 0, 1) * (d > rim * S * 0.8)
        rgb = iron * (1 - 0.72 * dark)[..., None] * (1 - edge)[..., None] + gold * edge[..., None]
        rgb *= (0.30 + 0.70 * np.clip(d / (0.9 * S), 0, 1))[..., None]
        self.over(np.clip(rgb, 0, 255), gaussian_filter(m.astype(float), 0.7))

    def inlay(self, m, colour, glow=0.55):
        """the sign, cut in and filled"""
        m = m.astype(float)
        cut = gaussian_filter(m, 1.6 * S)
        on = self.a > 0.5
        self.over(np.zeros((self.h, self.w, 3)), np.clip(np.roll(cut, -int(1.1 * S), 0) * 1.5, 0, 0.88) * on)
        self.over(np.ones((self.h, self.w, 3)) * colour, gaussian_filter(m, 4.0 * S) * glow * 0.5 * on)
        y = np.linspace(0, 1, self.h)[:, None]
        d = distance_transform_edt(m > 0.5)
        rgb = np.array(colour)[None, None] * (1.18 - 0.40 * y)[..., None]
        rgb = rgb + 42 * np.clip(1 - d / (1.6 * S), 0, 1)[..., None]
        self.over(np.clip(rgb, 0, 255), gaussian_filter(m, 0.7))

    def letters(self, text, cx, cy, high, gap=0.10):
        """`text` in the menus' letters, `high` tall about cx, cy"""
        k = high * S / 100
        cells = [FONT["glyphs"][c] for c in text]
        wide = sum(c[4] * k for c in cells) + gap * high * S * (len(cells) - 1)
        x, out = cx * S - wide / 2, Image.new("L", (self.w, self.h))
        for c in cells:
            u = FONT["unit"]
            im = Image.fromarray(SHEET[c[1]:c[1] + c[3], c[0]:c[0] + c[2]])
            im = im.resize((max(1, round(c[2] / u * k)), max(1, round(c[3] / u * k))), Image.LANCZOS)
            at = (round(x - FONT["pad"][0] * k), round(cy * S - high * S / 2 - FONT["pad"][1] * k))
            whole = Image.new("L", out.size)
            whole.paste(im, at)
            out = Image.fromarray(np.maximum(np.asarray(out), np.asarray(whole)))
            x += c[4] * k + gap * high * S
        return np.asarray(out.filter(ImageFilter.MaxFilter(2 * int(0.55 * S) + 1))) > 110

    def save(self, path):
        im = np.dstack([self.rgb, self.a * 255]).clip(0, 255).astype("uint8")
        pre = Image.fromarray(im).convert("RGBa").resize((self.w * 5 // 8 // S, self.h * 5 // 8 // S), Image.LANCZOS).convert("RGBA")
        os.makedirs(os.path.dirname(path), exist_ok=True)
        pre.save(path, optimize=True)


def disc(cx, cy, r):
    return lambda d: d.ellipse([(cx - r) * S, (cy - r) * S, (cx + r) * S, (cy + r) * S], fill=255)


def poly(*p):
    return lambda d: d.polygon([(x * S, y * S) for x, y in p], fill=255)


def arrow(cx, cy, way, r):
    p = {"up": [(-1, .7), (0, -.8), (1, .7)], "down": [(-1, -.7), (0, .8), (1, -.7)],
         "left": [(.7, -1), (-.8, 0), (.7, 1)], "right": [(-.7, -1), (.8, 0), (-.7, 1)]}[way]
    return poly(*[(cx + x * r, cy + y * r) for x, y in p])


def face(sign, colour):
    p = Plate(256, 256)
    p.metal(p.mask(disc(128, 128, 122)), 15)
    w = 23 * S

    def draw(d):
        c = 128 * S
        if sign == "cross":
            r = 49 * S
            for a, b in ((-1, -1), (-1, 1)):
                d.line([c + a * r, c + b * r, c - a * r, c - b * r], fill=255, width=w)
        elif sign == "circle":
            r = 60 * S
            d.ellipse([c - r, c - r, c + r, c + r], outline=255, width=w)
        elif sign == "square":
            r = 54 * S
            d.rectangle([c - r, c - r, c + r, c + r], outline=255, width=w)
        elif sign == "triangle":
            for r, f in ((76, 255), (29, 0)):
                d.polygon([(c + r * S * x, c + 11 * S + r * S * y) for x, y in ((0, -1), (.9, .56), (-.9, .56))], fill=f)
    p.inlay(p.letters(sign, 128, 128, 136) if len(sign) == 1 else p.mask(draw), colour)
    return p


def cross(lit):
    p = Plate(256, 256)
    a, b = 42, 124
    p.metal(p.mask(poly(*[(128 + x, 128 + y) for x, y in ((-a, -b), (a, -b), (a, -a), (b, -a), (b, a), (a, a), (a, b), (-a, b), (-a, a), (-b, a), (-b, -a), (-a, -a))])), 12)
    for w, x, y in (("up", 0, -1), ("down", 0, 1), ("left", -1, 0), ("right", 1, 0)):
        q = p.mask(arrow(128 + x * 82, 128 + y * 82, w, 27 if w in lit else 19))
        p.inlay(q, AMBER if w in lit else (112, 96, 74), 1.6 if w in lit else 0)
    return p


def stick(text, ways, ring):
    p = Plate(256, 256)
    r = 84 if ways else 116
    if ring:
        p.metal(p.mask(disc(128, 128, 104)), 8)
    p.metal(p.mask(disc(128, 128, r)), 13)
    p.metal(p.mask(disc(128, 128, r * 0.72)), 4)
    p.inlay(p.letters(text, 128, 128, r * (1.02 if len(text) == 1 else 0.86)), IVORY)
    for w, x, y in (("up", 0, -1), ("down", 0, 1), ("left", -1, 0), ("right", 1, 0)):
        if w in ways:
            q = p.mask(arrow(128 + x * 108, 128 + y * 108, w, 18))
            p.over(np.zeros((p.h, p.w, 3)), gaussian_filter(q.astype(float), 1.6 * S) * 1.5)
            p.over(np.ones((p.h, p.w, 3)) * AMBER, gaussian_filter(q.astype(float), 0.8))
    return p


def click(text):
    p = Plate(256, 256)
    p.metal(p.mask(disc(128, 104, 100)), 13)
    p.inlay(p.letters(text, 128, 98, 100 if len(text) == 1 else 82), IVORY)
    q = p.mask(arrow(128, 222, "down", 30))
    p.over(np.zeros((p.h, p.w, 3)), gaussian_filter(q.astype(float), 2 * S) * 1.6)
    p.over(np.ones((p.h, p.w, 3)) * AMBER, gaussian_filter(q.astype(float), 0.8))
    return p


def shoulder(text):
    p, left = Plate(288, 208), text[0] == "L"
    s = [(40, 14), (276, 14), (282, 60), (262, 196), (12, 196), (8, 84)]
    p.metal(p.mask(poly(*(s if left else [(288 - x, y) for x, y in s]))), 14)
    p.inlay(p.letters(text, 144, 106, 118), IVORY)
    return p


def trigger(text):
    p, left = Plate(256, 256), text[0] == "L"
    s = [(92, 6), (232, 6), (244, 20), (244, 206), (214, 250), (18, 250), (10, 232), (46, 170), (62, 44)]
    p.metal(p.mask(poly(*(s if left else [(256 - x, y) for x, y in s]))), 14)
    p.inlay(p.letters(text, 150 if left else 106, 132, 116), IVORY)
    return p


def small(kind):
    p = Plate(256, 256)
    if kind == "pad":
        p.metal(p.mask(poly((22, 48), (234, 48), (248, 66), (232, 208), (24, 208), (8, 66))), 14)
        p.inlay(p.mask(lambda d: [d.ellipse([(x - 8) * S, (y - 8) * S, (x + 8) * S, (y + 8) * S], fill=255) for x in range(56, 210, 36) for y in (96, 128, 160)]), IVORY)
        return p
    p.metal(p.mask(disc(128, 128, 122)), 15)

    def bars(d):
        for y in (84, 128, 172):
            d.rectangle([66 * S, (y - 10) * S, 190 * S, (y + 10) * S], fill=255)

    def share(d):
        d.rectangle([56 * S, 72 * S, 150 * S, 136 * S], outline=255, width=16 * S)
        d.rectangle([106 * S, 112 * S, 200 * S, 184 * S], fill=0)
        d.rectangle([112 * S, 118 * S, 200 * S, 184 * S], outline=255, width=16 * S)

    def rays(d):
        d.rectangle([116 * S, 110 * S, 140 * S, 194 * S], fill=255)
        d.polygon([(76 * S, 122 * S), (128 * S, 56 * S), (180 * S, 122 * S)], fill=255)
    p.inlay(p.mask({"bars": bars, "share": share, "send": rays}[kind]), IVORY)
    return p


def made(name):
    """what a file of the old set shows, by its name"""
    n = re.sub(r"^T_(P5|P4|X)_|_(Retro|Stylized)$", "", name)
    colour = n.endswith("_Color")
    base = re.sub(r"_(Color|White)$", "", n)
    ways = {"UP": ["up"], "Up": ["up"], "Down": ["down"], "Left": ["left"], "Right": ["right"], "X": ["left", "right"], "Y": ["up", "down"], "2D": ["up", "down", "left", "right"]}
    signs = {"Cross": STEEL, "Circle": BLOOD, "Square": PLUM, "Triangle": JADE}
    if base in signs:
        return face(base.lower(), signs[base] if colour else IVORY)
    if name.startswith("T_X_"):
        if name == "T_X_X_Retro":       # the set's odd one: MENU
            return small("bars")
        if base in "ABXY":
            return face(base, {"A": JADE, "B": BLOOD, "X": STEEL, "Y": AMBER}[base] if colour else IVORY)
    if m := re.match(r"Dpad(?:_(\w+))?$", base):
        return cross(ways.get(m[1], []))
    if m := re.match(r"(Left|Right)_Stick(_3)?_Click(_Alt)?$", base):
        return click(m[1][0] + ("3" if m[2] else ""))
    if base in ("L1", "R1", "LB", "RB"):
        return shoulder(base)
    if base in ("L2", "R2", "LT", "RT"):
        return trigger(base)
    if m := re.match(r"([LRl]3?)(?:_(\w+))?$", base):
        return stick(m[1].upper(), ways.get(m[2], []), m[2] == "2D")
    return {"Options": lambda: small("bars"), "Share": lambda: small("share" if name.startswith("T_X_") else "send"), "Touch_Pad": lambda: small("pad")}[base]()


if __name__ == "__main__":
    for kind in sys.argv[1:] or ("ps", "p4", "xb"):
        for f in sorted(os.listdir(os.path.join(NAMES, kind))):
            if f.endswith(".png"):
                made(f[:-4]).save(os.path.join(ROOT, "glyphs", kind, f))
