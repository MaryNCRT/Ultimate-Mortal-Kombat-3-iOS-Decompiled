"""REBORN's pictures: its box and spine for the first screen, and the logo that
the START screen carries.

    python tools/godot_ui/make_reborn.py

Everything is written to godot/base/ui, which git ignores. godot/base/ui/art
holds what they are made from: reborn.png (the mode's logo, whole, on nothing)
and skulls.png. The older ones (ultimate.jpg, ultimate_spine.jpg, start_*.png)
stay where they are. """
import os
import numpy as np
from PIL import Image, ImageFilter
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'godot', 'base', 'ui')
ART = os.path.join(OUT, 'art')


def fit(im, w): return im.resize((int(w), round(im.height * w / im.width)), Image.LANCZOS)


def light(im, reach, pad, k=1.0):
    """the shape blurred in two sizes, a quarter as large, white with alpha"""
    a = Image.new('L', (im.width + 2 * pad, im.height + 2 * pad), 0); a.paste(im.getchannel('A'), (pad, pad))
    a = a.resize((a.width // 4, a.height // 4), Image.BOX)
    n = np.asarray(a.filter(ImageFilter.GaussianBlur(reach / 4)), np.float32) * .75 + np.asarray(a.filter(ImageFilter.GaussianBlur(reach / 14)), np.float32) * .6
    out = Image.new('RGBA', a.size, (255, 255, 255, 0)); out.putalpha(Image.fromarray(np.clip(n * k, 0, 255).astype(np.uint8))); return out


def bones(w, h, at, k, edge):
    """the skulls, in the red of the rooftop's sky"""
    im = Image.open(os.path.join(ART, 'skulls.png')).convert('RGB')
    s = max(w / im.width, h / im.height); im = im.resize((round(im.width * s), round(im.height * s)), Image.LANCZOS)
    x, y = int((im.width - w) * at[0]), int((im.height - h) * at[1])
    a = np.asarray(im.crop((x, y, x + w, y + h)), np.float32) / 255
    l = (a @ np.array([.35, .4, .25], np.float32))[..., None]
    low, mid, top = (np.array(c, np.float32) for c in ((.03, .0, .004), (.62, .035, .03), (1., .62, .50)))
    a = np.where(l < .5, low + (mid - low) * l * 2, mid + (top - mid) * (l * 2 - 1))
    y, x = np.mgrid[-1:1:h * 1j, -1:1:w * 1j]
    return a * k * (1 - edge * np.clip((x * x + y * y) / 2, 0, 1))[..., None]


def laid(a, im, cx, cy, reach, tint, shade):
    """`im` over it, with darkness and then its own light behind"""
    h, w = a.shape[:2]; at = (round(cx - im.width / 2), round(cy - im.height / 2))
    m = Image.new('RGBA', (w, h), (0, 0, 0, 0)); m.paste(im, at)
    A = m.getchannel('A')
    dark = np.asarray(A.filter(ImageFilter.GaussianBlur(reach)), np.float32)[..., None] / 255
    a = a * (1 - np.clip(dark * 1.5, 0, 1) * shade)
    near = np.asarray(A.filter(ImageFilter.GaussianBlur(reach / 3)), np.float32)[..., None] / 255
    a = a + near * np.array(tint)
    o = np.asarray(m, np.float32) / 255
    return a * (1 - o[..., 3:]) + o[..., :3] * o[..., 3:]


def save(a, name): Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8)).save(os.path.join(OUT, name), quality=93); print(name, a.shape)


logo = Image.open(os.path.join(ART, 'reborn.png')).convert('RGBA'); logo = logo.crop(logo.getbbox())
logo.save(os.path.join(OUT, 'start_reborn.png')); print('start_reborn', logo.size)
light(logo, 70, 240).save(os.path.join(OUT, 'start_reborn_glow.png'))

save(laid(bones(1024, 1280, (.5, .3), .82, .6), fit(logo, 968), 512, 560, 42, (.30, .012, .03), .72), 'reborn.jpg')
row = laid(np.rot90(bones(220, 1280, (.2, .5), .50, .2), -1), fit(logo, 400), 600, 110, 16, (.20, .01, .02), .7)
save(np.rot90(row, 1), 'reborn_spine.jpg')
