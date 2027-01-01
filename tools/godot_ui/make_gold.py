"""GOLD's pictures: its box and spine for the first screen, and the logo and
the fire that the START screen carries.

    python tools/godot_ui/make_gold.py [Mary's logo .psd]

Everything is written to godot/base/ui, which git ignores. With the .psd the
logo is taken from it, as she drew it, into art/gold.png; without it, from
there. The fire is made here: cut facets of amber over a slow flame. The older
pictures (reborn.*, ultimate.*) stay where they are. """
import os, sys
import numpy as np
from PIL import Image, ImageFilter
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'godot', 'base', 'ui')
ART = os.path.join(OUT, 'art')


def fit(im, w): return im.resize((int(w), round(im.height * w / im.width)), Image.LANCZOS)


def from_psd(path):
    """the picture as it is seen whole; the .psd keeps it laid on white, which comes off"""
    a = np.asarray(Image.open(path).convert('RGBA'), np.float32) / 255
    al = a[..., 3:]; c = np.where(al > .004, (a[..., :3] - (1 - al)) / np.maximum(al, .004), 0)
    im = Image.fromarray((np.clip(np.concatenate([c, al], 2), 0, 1) * 255).round().astype(np.uint8), 'RGBA')
    im = im.crop(im.getchannel('A').point(lambda v: 255 if v > 6 else 0).getbbox())
    return fit(im, 2048)


def light(im, reach, pad, k=1.0):
    """the shape blurred in two sizes, a quarter as large, white with alpha"""
    a = Image.new('L', (im.width + 2 * pad, im.height + 2 * pad), 0); a.paste(im.getchannel('A'), (pad, pad))
    a = a.resize((a.width // 4, a.height // 4), Image.BOX)
    n = np.asarray(a.filter(ImageFilter.GaussianBlur(reach / 4)), np.float32) * .75 + np.asarray(a.filter(ImageFilter.GaussianBlur(reach / 14)), np.float32) * .6
    out = Image.new('RGBA', a.size, (255, 255, 255, 0)); out.putalpha(Image.fromarray(np.clip(n * k, 0, 255).astype(np.uint8))); return out


def waves(x, y, n, rng, around):
    """smooth noise that comes back to itself every `around` (w, h)"""
    s = np.zeros(np.shape(x), np.float32); t = 0
    for o in range(n):
        for _ in range(5):
            k = rng.integers(-2 ** o - 1, 2 ** o + 2, 2); a = .6 ** o
            s += a * np.sin(2 * np.pi * (x / around[0] * k[0] + y / around[1] * k[1]) + rng.uniform(0, 6.283)); t += a * .5
    return s / t


def fire(w, h, cell=30, seed=7):
    """facets: the nearest of scattered points, each with one tone of the flame
    under it and a light of its own; it repeats at its edges"""
    rng = np.random.default_rng(seed)
    nx, ny = w // cell, h // cell
    gx, gy = np.meshgrid(np.arange(nx), np.arange(ny))
    px, py = (gx + rng.uniform(0, 1, gx.shape)) * w / nx, (gy + rng.uniform(0, 1, gx.shape)) * h / ny
    tone = (waves(px, py * .6, 3, rng, (w, h * .6)) * .34 + .52 + rng.normal(0, .085, px.shape)).astype(np.float32)
    lx, ly = rng.normal(0, 1, (2,) + px.shape).astype(np.float32)
    Y, X = np.mgrid[0:h, 0:w].astype(np.float32)
    cx, cy = (X * nx / w).astype(int), (Y * ny / h).astype(int)
    d1 = np.full((h, w), 1e9, np.float32); d2 = d1.copy(); v = np.zeros((h, w), np.float32); v2 = v.copy()
    for a in (-2, -1, 0, 1, 2):
        for b in (-2, -1, 0, 1, 2):
            i, j = cx + a, cy + b; im, jm = i % nx, j % ny
            dx = (X - px[jm, im] - (i - im) * w / nx).astype(np.float32); dy = ((Y - py[jm, im] - (j - jm) * h / ny) * .8).astype(np.float32)
            d = np.sqrt(dx * dx + dy * dy); t = tone[jm, im]
            first = d < d1; second = ~first & (d < d2)
            v2 = np.where(first, v2 * 0 + np.where(d1 < 1e8, v, t), np.where(second, t, v2)); d2 = np.where(first, d1, np.where(second, d, d2))
            # each face leans its own way
            v = np.where(first, t + (dx * lx[jm, im] + dy * ly[jm, im]) / cell * .07, v); d1 = np.minimum(d, d1)
    v = .72 * v + .28 * v2                                 # the next one shows through
    v += .05 * np.exp(-((d2 - d1) / 1.6) ** 2)             # a lit edge
    v = np.clip(v, 0, 1)
    at = [0, .22, .42, .60, .78, 1]
    c = np.array([(120, 34, 2), (196, 72, 4), (236, 122, 8), (252, 172, 16), (255, 208, 44), (255, 240, 140)], np.float32) / 255
    return np.stack([np.interp(v, at, c[:, k]) for k in range(3)], -1).astype(np.float32)


def laid(a, im, cx, cy, reach, shade):
    """`im` over it, darkness behind it first"""
    h, w = a.shape[:2]
    m = Image.new('RGBA', (w, h), (0, 0, 0, 0)); m.paste(im, (round(cx - im.width / 2), round(cy - im.height / 2)))
    dark = np.asarray(m.getchannel('A').filter(ImageFilter.GaussianBlur(reach)), np.float32)[..., None] / 255
    a = a * (1 - np.clip(dark * 1.5, 0, 1) * shade)
    o = np.asarray(m, np.float32) / 255
    return a * (1 - o[..., 3:]) + o[..., :3] * o[..., 3:]


def plate(w, h, x0, y0, x1, y1, r, lw):
    """the cover's black plate: an arch over a box with round corners, a thread of gold along it"""
    k = 3; im = Image.new('L', (w * k, h * k), 0); inner = im.copy()
    from PIL import ImageDraw
    for o, g in ((im, 0), (inner, lw)):
        d = ImageDraw.Draw(o); X0, Y0, X1, Y1 = (x0 + g) * k, (y0 + g) * k, (x1 - g) * k, (y1 - g) * k
        m = Y0 + (X1 - X0) / 2
        d.pieslice((X0, Y0, X1, Y0 + X1 - X0), 180, 360, fill=255); d.rectangle((X0, m - k, X1, m + (Y1 - m) / 2), fill=255); d.rounded_rectangle((X0, m, X1, Y1), (r - g) * k, fill=255)
    A, B = (np.asarray(m.resize((w, h), Image.LANCZOS), np.float32) / 255 for m in (im, inner))
    y, x = np.mgrid[0:1:h * 1j, 0:1:w * 1j]
    rim = np.array([.86, .62, .16]) * (.55 + .45 * np.sin(x * 7 + y * 5))[..., None]
    c = rim * (1 - B[..., None]) + np.array([.018, .013, .008]) * B[..., None]
    return Image.fromarray((np.clip(np.dstack([c, A]), 0, 1) * 255).astype(np.uint8), 'RGBA')


def edge(a, k):
    h, w = a.shape[:2]; y, x = np.mgrid[-1:1:h * 1j, -1:1:w * 1j]
    return a * (1 - k * np.clip((x * x + y * y) / 2, 0, 1) ** 1.5)[..., None]


def save(a, name): Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8)).save(os.path.join(OUT, name), quality=94); print(name, a.shape)


def main():
    if len(sys.argv) > 1:
        from_psd(sys.argv[1]).save(os.path.join(ART, 'gold.png'))
    logo = Image.open(os.path.join(ART, 'gold.png')).convert('RGBA')
    logo.save(os.path.join(OUT, 'start_gold.png')); print('start_gold', logo.size)
    light(logo, 70, 240).save(os.path.join(OUT, 'start_gold_glow.png'))
    f = fire(2048, 2048, 52); save(f, 'start_fire.jpg')
    back = laid(edge(fire(1024, 1280, 34, 11), .45), plate(1024, 1280, 52, 150, 972, 1050, 46, 7), 512, 640, 30, .75)
    save(laid(back, fit(logo, 830), 512, 708, 4, 0), 'gold.jpg')
    row = laid(np.rot90(fire(220, 1280, 24, 5), -1), fit(logo, 330), 600, 110, 18, .82)
    save(np.rot90(row, 1), 'gold_spine.jpg')


main()
