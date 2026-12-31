#!/usr/bin/env python3
"""The clock's figures and the coin of a round won, for the fight's bars
(src/runtime/hud_bars.c): hud_art.py <font.ttf> <emblem.png> <out folder>

hud_digits.png: 0 to 9, a cell of 96x128 each, in gold cut like metal.
hud_coin.png: 256x256, the dragon struck in it. Both are lit from above and
from the left, as the bars' frames are."""
import os, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

BIG = 4


def blur(a, r):
    k = np.exp(-0.5 * (np.arange(-int(3 * r), int(3 * r) + 1) / r) ** 2)
    k /= k.sum()
    for ax in (0, 1):
        a = np.apply_along_axis(np.convolve, ax, np.asarray(a, float), k, 'same')
    return a


def inside(mask, steps):
    """How deep each point is in the shape, 0 at its edge, 1 from `steps` in."""
    d = np.zeros_like(mask)
    m = Image.fromarray((mask * 255).astype('u1'))
    for _ in range(steps):
        d += np.asarray(m, float) / 255
        m = m.filter(ImageFilter.MinFilter(3))
    return d / steps


def metal(height, deep, light=(-0.45, -0.72, 0.53)):
    """Gold under a light, from a relief."""
    gy, gx = np.gradient(blur(height, 1.6) * deep)
    n = np.stack([-gx, -gy, np.ones_like(gx)], -1)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    lit = (n @ np.array(light)).clip(-1, 1)
    ramp_t = [0.0, 0.18, 0.40, 0.56, 0.74, 0.92, 1.0]
    ramp = np.array([(30, 14, 4), (84, 46, 12), (156, 98, 28), (212, 154, 56), (246, 204, 104), (255, 240, 186), (255, 252, 232)], float)
    t = (lit * 0.5 + 0.5).clip(0, 1)
    return np.stack([np.interp(t, ramp_t, ramp[:, c]) for c in range(3)], -1)


def save(rgb, alpha, size, file):
    # its own colour out past the edge, so that no dark fringe is mixed in
    im = Image.fromarray(np.dstack([rgb.clip(0, 255), alpha * 255]).astype('u1')).resize(size, Image.LANCZOS)
    im.save(file)
    return im


def digits(font, file):
    w, h = 96 * BIG, 128 * BIG
    f = ImageFont.truetype(font, int(h * 0.98))
    box = [f.getbbox(str(d)) for d in range(10)]
    top, low = min(b[1] for b in box), max(b[3] for b in box)
    f = ImageFont.truetype(font, int(h * 0.98 * (h * 0.86) / (low - top)))
    top, low = min(f.getbbox(str(d))[1] for d in range(10)), max(f.getbbox(str(d))[3] for d in range(10))
    m = Image.new('L', (w * 10, h))
    for i in range(10):
        b = f.getbbox(str(i))
        one = Image.new('L', (b[2] - b[0], low - top))
        ImageDraw.Draw(one).text((-b[0], -top), str(i), font=f, fill=255)
        if one.width > w * 0.90:
            one = one.resize((int(w * 0.90), one.height), Image.LANCZOS)
        m.paste(one, (w * i + (w - one.width) // 2, (h - one.height) // 2))
    mask = np.asarray(m, float) / 255
    edge = inside(mask, 9 * BIG // 2)
    rgb = metal(edge, 26)
    y = np.linspace(0, 1, h)[:, None, None]
    rgb *= 1.10 - 0.42 * y              # its foot in shade, as the arcade's
    grain = np.random.default_rng(3).normal(0, 1, mask.shape)
    rgb *= 1 + 0.045 * blur(grain, 3)[..., None] / blur(grain, 3).std()
    dark = np.asarray(m.filter(ImageFilter.MaxFilter(6 * BIG // 2 * 2 + 1)).filter(ImageFilter.GaussianBlur(BIG)), float) / 255
    alpha = np.maximum(mask, dark * 0.95)
    return save(rgb * mask[..., None] + np.array([22, 8, 3.]) * (1 - mask[..., None]), alpha, (960, 128), file)


def coin(emblem, file):
    n = 256 * BIG // 2
    y, x = (np.mgrid[0:n, 0:n] + 0.5) / n * 2 - 1
    r = np.hypot(x, y)
    e = Image.open(emblem).convert('RGBA')
    k = e.width / 400                   # inside its ring: its middle and how far the ring is
    cx, cy, rr = 186 * k, 200 * k, 164 * k
    e = e.crop((int(cx - rr), int(cy - rr), int(cx + rr), int(cy + rr))).resize((int(n * 0.80),) * 2, Image.LANCZOS)
    pad = Image.new('RGBA', (n, n))
    pad.paste(e, ((n - e.width) // 2, (n - e.height) // 2))
    a = np.asarray(pad, float) / 255
    luma = a[..., :3] @ [0.3, 0.59, 0.11]
    # the dragon is steel, what is behind it red and orange
    dragon = ((a[..., 2] - 0.66 * a[..., 0]) / 0.10).clip(0, 1) * ((luma - 0.10) / 0.10).clip(0, 1) * (r < 0.765)
    dragon = blur(dragon, 1.2)
    smooth = lambda v, a0, a1: (lambda k: k * k * (3 - 2 * k))(((v - a0) / (a1 - a0)).clip(0, 1))
    rim = smooth(r, 0.76, 0.82) * (1 - smooth(r, 0.93, 0.99))
    rim -= 0.35 * smooth(r, 0.845, 0.86) * (1 - smooth(r, 0.885, 0.90))
    gold = metal(rim, 17)
    t = (0.20 + 0.78 * luma ** 1.15)[..., None]
    beast = np.concatenate([np.interp(t, [0, 0.25, 0.5, 0.75, 1], c) for c in ((30, 112, 200, 246, 255), (12, 64, 140, 206, 246), (3, 14, 44, 108, 214))], -1)
    beast = beast * 0.86 + metal(inside((dragon > 0.5).astype(float), 5), 9) * 0.14
    gold = np.where((r < 0.765)[..., None], beast, gold)
    field = np.array([66, 10, 8.]) * (1.15 - 0.6 * (y * 0.5 + 0.5))[..., None] * (1 - 0.35 * r[..., None])
    on = np.maximum(smooth(r, 0.75, 0.77), dragon.clip(0, 1))[..., None]
    rgb = field * (1 - on) + gold * on
    alpha = 1 - smooth(r, 0.975, 0.995)
    rgb = np.where((r > 0.955)[..., None], rgb * (1 - smooth(r, 0.955, 0.985))[..., None] + np.array([22, 8, 3.]) * smooth(r, 0.955, 0.985)[..., None], rgb)
    return save(rgb, alpha, (256, 256), file)


if __name__ == '__main__':
    os.makedirs(sys.argv[3], exist_ok=True)
    digits(sys.argv[1], os.path.join(sys.argv[3], 'hud_digits.png'))
    coin(sys.argv[2], os.path.join(sys.argv[3], 'hud_coin.png'))
