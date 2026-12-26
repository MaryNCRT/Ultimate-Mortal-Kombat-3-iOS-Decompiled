"""Shao Kahn's second colour for the game's own model, painted over his own sheet
(he comes with one): wine for the red, gold for the helmet and horns, slate for
the trunks, as HD SHAOKAHN's second colour. The first colour is not touched.
    python kahn_palette2.py <SHAOKAHN_DIFFUSE as a picture> <out.png>"""
import sys
import numpy as np
from PIL import Image, ImageFilter

im = Image.open(sys.argv[1]).convert('RGB'); a = np.asarray(im).astype(float) / 255; h, w = a.shape[:2]
mx, mn = a.max(2), a.min(2); sat = np.where(mx > 0, (mx - mn) / np.maximum(mx, 1e-6), 0)
r, g, b = a[..., 0], a[..., 1], a[..., 2]; lum = .299 * r + .587 * g + .114 * b
yy, xx = np.mgrid[0:h, 0:w]; x, y = xx / w, yy / h
box = lambda x0, y0, x1, y1: (x >= x0) & (x <= x1) & (y >= y0) & (y <= y1)
soft = lambda m: np.asarray(Image.fromarray((m * 255).astype('uint8')).filter(ImageFilter.GaussianBlur(1.2))).astype(float)[..., None] / 255
red = (sat > .62) & (r > .16) & (g < r * .42) & (b < r * .45)
eyes = box(.16, .27, .26, .36)
helmet = box(0, 0, .36, .27)
horns = box(.775, .655, .975, .86) & (sat < .2) & (lum > .3)
trunks = (box(.12, .835, .305, 1) | box(.36, .39, .53, .525)) & (lum < .42) & (sat > .18) & ~red
out = a.copy()
def put(mask, colour, ref, power=1.0):
    global out
    m = soft(mask); shade = (np.clip(lum / ref, 0, 1.9) ** power)[..., None]
    out = out * (1 - m) + np.clip(np.array(colour) / 255 * shade, 0, 1) * m
def mid(m): return float(np.median(lum[m])) if m.any() else .5
wine, gold = red & ~eyes & ~helmet, red & helmet
put(wine, (128, 58, 68), mid(wine)); put(gold, (176, 150, 84), mid(gold)); put(horns, (178, 156, 92), .82); put(trunks, (62, 78, 92), mid(trunks))
Image.fromarray((np.clip(out, 0, 1) * 255 + .5).astype('uint8')).save(sys.argv[2]); print('red', wine.mean(), 'helmet', gold.mean(), 'horns', horns.mean(), 'trunks', trunks.mean())
