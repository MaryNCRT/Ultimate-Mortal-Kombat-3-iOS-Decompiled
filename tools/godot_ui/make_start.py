"""The START screen's pieces (godot/menu.gd), from the original art:

    python tools/godot_ui/make_start.py <game's res/Textures>

The logo is taken apart, so that the 3 stands alone as in the arcade's title:
the 3, ULTIMATE and MORTAL KOMBAT, each by itself, with its glow. Everything is
written to godot/base/ui, which git ignores: none of this art is the project's.
godot/base/ui/art holds what they are made from: logo_big.png (the logo with
ULTIMATE over the 3), skellies.png, title.png and mk3.ttf (all four from
mortalkombatwarehouse.com or the player's own pictures). """
import os, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'decomp'))
import pvrtc

OUT = os.path.join(HERE, '..', '..', 'godot', 'base', 'ui')
ART = os.path.join(OUT, 'art')
Image.MAX_IMAGE_PIXELS = None


def save(im, name): im.save(os.path.join(OUT, name + '.png')); print(name, im.size)


def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)


def glow(im, name, reach, pad):
    """its light: the shape blurred in two sizes, small, white with alpha"""
    a = Image.new('L', (im.width + 2 * pad, im.height + 2 * pad), 0); a.paste(im.getchannel('A'), (pad, pad))
    a = a.resize((a.width // 4, a.height // 4), Image.BOX)
    n = np.asarray(a.filter(ImageFilter.GaussianBlur(reach / 4)), np.float32) * .75 + np.asarray(a.filter(ImageFilter.GaussianBlur(reach / 14)), np.float32) * .6
    out = Image.new('RGBA', a.size, (255, 255, 255, 0)); out.putalpha(Image.fromarray(np.clip(n, 0, 255).astype(np.uint8))); save(out, name)


big = Image.open(os.path.join(ART, 'logo_big.png')).convert('RGBA')
B = np.asarray(big, np.float32)
w, h, px = pvrtc.decode(pvrtc.load_pvr(os.path.join(sys.argv[1], 'FELOGO.pvr')))
tall = np.asarray(Image.frombytes('RGBA', (w, h), bytes(px)), np.float32)

# ---- the 3. FELOGO.pvr has it with nothing over it, but small: it is laid
# over the big one, and fills what the I and the M of ULTIMATE hide there.
K = 3155 / 2576                         # the measures below were read at 2576


def grey(a, w):
    g = (a[..., :3].mean(-1) * a[..., 3] / 255)
    return Image.fromarray(g.astype(np.float32)).resize((w, round(a.shape[0] * w / a.shape[1])), Image.BOX)


def laid(im, k, x, y, size):            # `im` k times larger, its corner at x, y
    return im.transform(size, Image.AFFINE, (1 / k, 0, -x / k, 0, 1 / k, -y / k), Image.BICUBIC)


Q = 789                                 # aligned at a quarter
b, t = grey(B, Q), Image.fromarray((tall[..., :3].mean(-1) * tall[..., 3] / 255).astype(np.float32))
q = Q / 3155
s0 = 3.49 * K / 1.28
at = [s0 * q, (820 * K - 135 * 1.28 * s0) * q, (1003 * K - 490 * 1.28 * s0) * q]
box = tuple(int(v * K * q) for v in (1010, 370, 1680, 1000))
nb = np.asarray(b.crop(box))
def off(p):
    a = np.asarray(laid(t, *p, b.size).crop(box))
    return -np.corrcoef(a.ravel(), nb.ravel())[0, 1]
best = off(at)
for step in (8, 4, 2, 1, .5, .25, .12):
    moved = True
    while moved:
        moved = False
        for i, d in ((0, step * .004), (1, step), (2, step)):
            for sgn in (1, -1):
                p = list(at); p[i] += sgn * d
                if i == 0:              # about the 3's middle
                    p[1] -= sgn * d * 332; p[2] -= sgn * d * 480
                e = off(p)
                if e < best - 1e-6: best, at, moved = e, p, True
print('3 laid:', np.round(at, 3), 'alike', round(-best, 4))
rgba = Image.fromarray(tall.astype(np.uint8))
under = np.asarray(laid(rgba, at[0] / q, at[1] / q, at[2] / q, big.size), np.float32)
x0, y1 = int(790 * K), int(1026 * K)
u = np.clip(under[:y1, x0:int(1720 * K)], 0, 255)
# without its white light: what can be reached from outside over light or nothing
pale = (u[..., 3] < 250) | (u[..., :3].min(-1) > 105)
m = Image.fromarray((np.pad(pale, 4, constant_values=True) * 128).astype(np.uint8)).copy()
ImageDraw.floodfill(m, (0, 0), 255)
m = m.point(lambda v: 0 if v == 255 else 255).filter(ImageFilter.MinFilter(5)).filter(ImageFilter.GaussianBlur(2.2)).point(lambda v: max(0, min(255, int((v - 110) * 4))))
m = m.crop((4, 4, m.width - 4, m.height - 4))
l, t, r, b_ = m.getbbox(); k = (r - l) / 560     # the medallion is whole: its silver rim touches the outside
ImageDraw.Draw(m).ellipse([l + 129 * k, t + 193 * k, l + 465 * k, t + 531 * k], fill=255)
ImageDraw.Draw(m).ellipse([l + 335 * k, t + 160 * k, l + 440 * k, t + 260 * k], fill=255)   # and the glint on it
three = Image.fromarray(u.astype(np.uint8)); three.putalpha(m)
three = three.filter(ImageFilter.UnsharpMask(2.5, 60, 2)); three.putalpha(m)
three = three.crop(m.getbbox()); save(three, 'start_three'); glow(three, 'start_three_glow', 90, 260)

# ---- ULTIMATE: its letters one by one, farther apart, white to violet
lets = []
for a, b_ in ((45, 178), (383, 519), (718, 864), (1075, 1168), (1366, 1552), (1742, 1882), (2050, 2207), (2400, 2545)):
    c = B[int(34 * K):int(338 * K), int(a * K):int(b_ * K)]
    v = smooth(140, 215, c[..., :3].min(-1)) * c[..., 3]
    k = Image.fromarray(v.astype(np.uint8)).filter(ImageFilter.MedianFilter(5)); lets.append(k.crop(k.point(lambda q: 255 * (q > 90)).getbbox()))
H, gap = 340, 215
row = Image.new('L', (sum(l.width for l in lets) + gap * 7, H), 0); x = 0
for l in lets:
    l = l.resize((l.width, H), Image.LANCZOS); row.paste(l, (x, 0)); x += l.width + gap
t = np.linspace(0, 1, H)[:, None, None]
c = np.array([250, 250, 252.]) + (np.array([150, 128, 205.]) - np.array([250, 250, 252.])) * smooth(.62, 1.05, t)
im = Image.fromarray(np.broadcast_to(c, (H, row.width, 3)).astype(np.uint8)).convert('RGBA'); im.putalpha(row)
save(im, 'start_ultimate'); glow(im, 'start_ultimate_glow', 46, 160)

# ---- MORTAL KOMBAT, on one line
l, r = (big.crop((int(a * K), int(482 * K), int(b_ * K), int(727 * K))) for a, b_ in ((108, 812), (1698, 2465)))
row = Image.new('RGBA', (l.width + r.width + 90, l.height)); row.paste(l, (0, 0)); row.paste(r, (l.width + 90, 0))
save(row, 'start_mk'); glow(row, 'start_mk_glow', 50, 160)

# ---- START GAME: the MK3 letters, leaning, gold
font = ImageFont.truetype(os.path.join(ART, 'mk3.ttf'), 230)
x = 20; k = Image.new('L', (2200, 330), 0); d = ImageDraw.Draw(k)
for ch in 'START GAME':
    d.text((x, 20), ch, font=font, fill=255); x += font.getlength(ch) + 22
k = k.transform((2300, 330), Image.AFFINE, (1, .22, -70, 0, 1, 0), Image.BICUBIC); k = k.crop(k.getbbox())
t = np.linspace(0, 1, k.height)[:, None, None]
c = np.where(t < .5, np.array([255, 246, 158.]) + (np.array([246, 205, 74.]) - np.array([255, 246, 158.])) * t * 2, np.array([246, 205, 74.]) + (np.array([176, 104, 22.]) - np.array([246, 205, 74.])) * (t * 2 - 1))
im = Image.fromarray(np.broadcast_to(c, (k.height, k.width, 3)).astype(np.uint8)).convert('RGBA'); im.putalpha(k)
save(im, 'start_game'); glow(im, 'start_game_glow', 40, 130)

# ---- MIDWAY, off the arcade's title screen
t = Image.open(os.path.join(ART, 'title.png')).convert('RGB').crop((298, 204, 378, 224)).resize((640, 160), Image.LANCZOS)
a = np.asarray(t, np.float32); red = smooth(70, 150, a[..., 0] - np.maximum(a[..., 1], a[..., 2] * 1.15))
im = Image.new('RGBA', t.size, (225, 22, 26, 255)); im.putalpha(Image.fromarray((red * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(5)).point(lambda v: max(0, min(255, (v - 105) * 6))))
im = im.crop(im.getchannel('A').point(lambda v: 255 * (v > 100)).getbbox()); save(im, 'start_midway')

# ---- the skeletons, a power of two wide, twice as wide as tall: the sheet beside its mirror
sk = Image.open(os.path.join(ART, 'skellies.png')).convert('RGB')
sk = sk.resize((1024, 1489), Image.LANCZOS); w2 = Image.new('RGB', (2048, 1489)); w2.paste(sk, (0, 0)); w2.paste(sk.transpose(Image.FLIP_LEFT_RIGHT), (1024, 0))
w2.save(os.path.join(OUT, 'start_skulls.jpg'), quality=93)
