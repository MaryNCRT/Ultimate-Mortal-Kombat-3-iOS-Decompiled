"""The first screen's covers, from the original UMK3 art:

    python tools/godot_ui/make_covers.py <game's res/Textures>

ULTIMATE's box (skulls, the logo in pieces, the platform's mark on it), the
sides, marquee and desk of LEGACY's arcade machine, its screen, and the
header's dragon. Everything is written to godot/base/ui, which git ignores:
none of this art is the project's, and it is made from the player's own copy.
godot/base/ui/art holds skulls.png, logo.png and screen.png, and may hold whole
figures (sindel.png, scorpion.png) for the machine's sides. """
import os, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont, ImageChops
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.join(HERE, '..', 'decomp')]
import make_art, pvrtc

OUT = os.path.join(HERE, '..', '..', 'godot', 'base', 'ui')
ART = os.path.join(OUT, 'art')
TEX = sys.argv[1]
RING = 86                               # the medallion's radius in logo.png


def game(name):
    p = os.path.join(TEX, name)
    if name.lower().endswith('.pvr'):
        w, h, b = pvrtc.decode(pvrtc.load_pvr(p)); return Image.frombytes('RGBA', (w, h), bytes(b))
    return Image.open(p).convert('RGBA')


def art(name): return Image.open(os.path.join(ART, name)).convert('RGBA')


def fit(im, w): return im.resize((int(w), round(im.height * w / im.width)), Image.LANCZOS)


def fill(im, w, h, at=(.5, .5)):
    k = max(w / im.width, h / im.height); im = im.resize((round(im.width * k), round(im.height * k)), Image.LANCZOS)
    x, y = int((im.width - w) * at[0]), int((im.height - h) * at[1]); return im.crop((x, y, x + w, y + h))


def tone(im, k, grey=0.0, edge=0.0):
    """darker, greyer, and its edges darker still"""
    a = np.asarray(im.convert('RGB'), np.float32) / 255
    a = a * (1 - grey) + a.mean(-1, keepdims=True) * grey
    y, x = np.mgrid[-1:1:a.shape[0] * 1j, -1:1:a.shape[1] * 1j]
    a = a * k * (1 - edge * np.clip((x * x + y * y) / 2, 0, 1))[..., None]
    return Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8)).convert('RGBA')


def put(base, im, cx, y, shadow=0):
    x = int(cx - im.width / 2); y = int(y)
    if shadow:
        s = Image.new('L', base.size, 0); s.paste(im.getchannel('A'), (x, y + shadow // 3)); s = s.filter(ImageFilter.GaussianBlur(shadow))
        base.paste((0, 0, 0, 255), (0, 0), s.point(lambda v: min(255, int(v * 1.1))))
    base.alpha_composite(im, (max(x, 0), max(y, 0)), (max(-x, 0), max(-y, 0)))


def letters(text, h, top, low, gap=9):
    m = make_art.write(G, text, h, gap); m = m.crop(m.getbbox())
    r = np.linspace(0, 1, m.height)[:, None, None]
    c = np.broadcast_to(np.array(top) * (1 - r) + np.array(low) * r, (m.height, m.width, 3)).astype(np.uint8)
    im = Image.fromarray(c.copy()).convert('RGBA'); im.putalpha(m); return im


def ios(h, paper=(245, 245, 247), ink=(12, 12, 14)):
    """the platform's mark, as a box carries it"""
    k = 4; f = ImageFont.truetype('segoeuisl.ttf', int(h * k * .74)); w = int(f.getlength('iOS')) + int(h * k * .62)
    im = Image.new('RGBA', (w, h * k), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    d.rounded_rectangle([0, 0, w - 1, h * k - 1], h * k * .24, fill=paper + (255,)); d.text((w / 2, h * k * .49), 'iOS', font=f, fill=ink + (255,), anchor='mm')
    return im.resize((w // k, h), Image.LANCZOS)


def save(im, name): im.convert('RGB').save(os.path.join(OUT, name), quality=92)


G = make_art.letters()
skulls, wide = art('skulls.png'), art('logo.png')
wide = wide.crop(wide.getbbox())
tall = game('FELOGO.pvr'); tall = tall.crop(tall.getchannel('A').point(lambda v: 255 * (v > 12)).getbbox())

cut = round(tall.height * .322)                 # its title, and the 3 under it
title, three = tall.crop((0, 0, tall.width, cut)), tall.crop((0, cut, tall.width, tall.height))
title = title.crop(title.getchannel('A').point(lambda v: 255 * (v > 60)).getbbox())


def own(name, versus):
    """a fighter: the whole figure if it is in art/, the game's own if not"""
    im = art(name + '.png') if os.path.exists(os.path.join(ART, name + '.png')) else game(versus)
    return im.crop(im.getchannel('A').point(lambda v: 255 * (v > 40)).getbbox())


# the box: title, 3, its line, the mark: each in its own place
w, h = 1024, 1280
c = tone(fill(skulls, w, h, (.5, .3)), .62, .18, .55)
t = fit(title, 660); put(c, t, w / 2 + 14, 52, 26); y = 52 + t.height
t = fit(three, 760); put(c, t, w / 2, y + 4, 22); y += 4 + t.height
t = letters('THE ULTIMATE', 54, (255, 226, 130), (214, 128, 28), 11); put(c, t, w / 2, y + 14, 10)
t = letters('FIGHTING GAME', 54, (255, 226, 130), (214, 128, 28), 11); put(c, t, w / 2, y + 86, 10)
m = ios(58); put(c, m, w - 36 - m.width / 2, h - 34 - m.height, 8)
print('box: line ends at', y + 140, 'mark starts at', h - 34 - 58); save(c, 'ultimate.jpg')
s = tone(fill(skulls, 220, 1280, (.2, .5)), .34, .2)
row = Image.new('RGBA', (1240, 200), (0, 0, 0, 0))
d3 = three.crop((round(three.width * .22), 0, round(three.width * .80), round(three.height * .82)))
t = d3.resize((round(d3.width * 170 / d3.height), 170), Image.LANCZOS); put(row, t, 330, 15)
t = title.resize((round(title.width * 170 / title.height), 170), Image.LANCZOS); put(row, t, 620, 15)
m = ios(56); put(row, m, 960, 72); put(s, row.rotate(90, expand=True), 110, 20)
save(s, 'ultimate_spine.jpg')

# the machine: its side, a tall board with the front at the left
w, h = 768, 1824
c = tone(fill(skulls, w, h, (.5, .5)), .30, .1, .35)
y, x = np.mgrid[0:h, 0:w].astype(np.float32)
ang = np.arctan2(y - 40, x - w * .9); far = np.hypot(x - w * .9, y - 40) / 1100
ray = np.clip(1.15 - far, 0, 1) ** 1.6 * (.55 + .45 * np.sin(ang * 34) * np.sin(ang * 13 + 1))
low = np.clip((y / h - .45) * 1.8, 0, 1) * .34
a = np.asarray(c.convert('RGB'), np.float32) / 255 + ray[..., None] * np.array([.42, .46, .95]) + low[..., None] * np.array([.55, .10, .06])
c = Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8)).convert('RGBA')
# the board narrows beside the screen (make_models.py, prof): the front is at
# the right, and at y 750 only the left half is there
who = own('sindel', 'SINDEL_VERSUS.PNG'); who = who.crop((0, 0, who.width, min(who.height, round(who.width * 1.02)))); who = fit(who, 470)
f = Image.new('L', (1, who.height)); f.putdata([int(255 * min(1, (who.height - y) / 110)) for y in range(who.height)])
who.putalpha(ImageChops.multiply(who.getchannel('A'), f.resize(who.size))); put(c, who, 196, 450, 24)
who = own('scorpion', 'SCORPION_VERSUS.PNG'); who = who.crop((0, 0, who.width, min(who.height, round(who.width * 1.02)))); put(c, fit(who, 610), 312, 905, 30)
fade = Image.new('L', (1, h)); fade.putdata([int(255 * min(1, max(0, (y - h * .76) / (h * .10)))) for y in range(h)]); c.paste((8, 5, 16, 255), (0, 0), fade.resize((w, h)))
put(c, fit(d3, 270), 320, 60, 20)
m = ios(84); put(c, m, 312, h - 150, 8)
save(c, 'legacy_side.jpg')
w, h = 1024, 264
c = tone(fill(skulls, w, h, (.5, .22)), .55, 0, .5); t = wide.crop((0, 100, wide.width, 420))
t = t.resize((round(t.width * 236 / t.height), 236), Image.LANCZOS); put(c, t, w * .5, 14, 14)
m = ios(48); put(c, m, w - 26 - m.width / 2, h - 24 - m.height, 5); save(c, 'legacy_marquee.jpg')
w, h = 1024, 544                                # the desk: blue light from the front, a darker field under each hand
y, x = np.mgrid[0:1:h * 1j, -1:1:w * 1j]
R = np.random.default_rng(4); g = np.exp(-((x * 1.25) ** 2 + ((1.05 - y) * 1.5) ** 2))
ang = np.arctan2(y - 1.15, x); beam = sum(np.exp(-((ang + np.pi * R.uniform(.12, .88)) / R.uniform(.008, .03)) ** 2) * R.uniform(.1, .3) for _ in range(26))
def field(cx):
    q = np.maximum(np.abs(x - cx) / .37, np.abs(y - .62) / .22 + (x - cx) * .12)
    return 1 / (1 + np.exp((q - 1) * 26))
dark = np.maximum(field(-.44), field(.50))
a = np.array([.015, .06, .24]) + g[..., None] * np.array([.10, .62, .78]) + (beam * (.3 + g))[..., None] * np.array([.35, .7, .9])
a = a * (1 - .86 * dark)[..., None] + dark[..., None] * np.array([.01, .02, .07])
a *= (np.clip((1 - np.abs(x)) * 14, 0, 1) * np.clip((1 - y) * 14, 0, 1) * np.clip(y * 14, 0, 1))[..., None] * .8 + .2
c = Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8)).convert('RGBA'); put(c, fit(d3, 96), 527, 400, 8); save(c, 'legacy_desk.jpg')
c = art('screen.png'); hud = round(c.height * .085)     # the fight at 4:3; the bars whole, over it
f = fill(c.crop((300, 150, 1600, 1000)), 1024, 768); f.paste(c.crop((0, 0, c.width, hud)).resize((1024, 66), Image.LANCZOS), (0, 0))
save(Image.fromarray((np.clip((np.asarray(f.convert('RGB'), np.float32) / 255) ** .78 * 1.25, 0, 1) * 255).astype(np.uint8)), 'legacy_screen.jpg')

# the header's dragon: the logo's medallion, ring and all, where he is whole
i = art('logo.png').crop((451 - 112, 369 - 112, 451 + 112, 369 + 112)).resize((896, 896), Image.LANCZOS)
m = Image.new('L', (896, 896), 0); ImageDraw.Draw(m).ellipse([448 - RING * 4, 448 - RING * 4, 448 + RING * 4, 448 + RING * 4], fill=255)
i.putalpha(m); i.crop(i.getbbox()).resize((400, 400), Image.LANCZOS).save(os.path.join(OUT, 'emblem.png'))
