#!/usr/bin/env python3
"""The eyes of each fighter for the fight's bars (src/runtime/hud_bars.c), cut
out of the select's portraits: hud_eyes.py <portraits folder> [sheet.png]

Reads <folder>/<ID>[_C2.._C6].png (the HD models') and <folder>/original/ (the
game's own), writes <folder>/eyes/ and <folder>/eyes/original/, 288x120 with the
portrait's coloured wall taken off, so that the fire is seen behind him. The
portraits come from the player's own games and are not in the repository; neither
are these."""
import glob, os, sys
import numpy as np
from multiprocessing import Pool
from PIL import Image, ImageDraw, ImageFilter

W, H = 288, 120
# the middle of his head, the height of his eyes and how wide the head is, in the portrait's 256
OG = dict(KANO=(130, 76, 58), SONYA=(134, 87, 72), JAX=(134, 70, 68), NIGHTWOLF=(137, 74, 70), SUBZERO=(133, 67, 64),
          STRYKER=(132, 80, 76), SINDEL=(140, 102, 90), SEKTOR=(130, 85, 84), CYRAX=(130, 85, 84), KUNGLAO=(130, 43, 44),
          KABAL=(135, 70, 90), SHEEVA=(122, 88, 90), SHANGTSUNG=(127, 62, 66), LIUKANG=(134, 70, 72), SMOKE=(130, 85, 84),
          KITANA=(132, 75, 92), JADE=(135, 72, 84), MILEENA=(130, 70, 88), SCORPION=(146, 71, 78), REPTILE=(146, 71, 78),
          ERMAC=(136, 76, 66), OLDSUBZERO=(134, 83, 84), OLDSMOKE=(135, 83, 80), NOOBSAIBOT=(134, 83, 80),
          MOTARO=(140, 73, 70), SHAOKAHN=(102, 73, 72), RAIN=(145, 75, 76))
HD = dict(KANO=(124, 75, 78), SONYA=(130, 83, 90), JAX=(125, 64, 84), NIGHTWOLF=(140, 94, 72), SUBZERO=(129, 65, 70),
          STRYKER=(130, 96, 96), SINDEL=(128, 78, 78), SEKTOR=(127, 75, 94), CYRAX=(130, 88, 80), KUNGLAO=(130, 68, 88),
          KABAL=(122, 80, 84), SHEEVA=(124, 85, 70), SHANGTSUNG=(130, 68, 74), LIUKANG=(127, 78, 96), SMOKE=(122, 82, 96),
          KITANA=(140, 56, 110), JADE=(125, 60, 84), MILEENA=(124, 74, 84), SCORPION=(127, 76, 76), REPTILE=(126, 72, 76),
          ERMAC=(130, 82, 74), OLDSUBZERO=(126, 73, 72), OLDSMOKE=(130, 77, 78), NOOBSAIBOT=(129, 64, 76),
          MOTARO=(128, 62, 86), SHAOKAHN=(117, 73, 90), RAIN=(140, 78, 80))

# where the wall cannot be told by its colour: his outline (or, with '+', a part that is surely his)
SHAPE = {('', 'KITANA'): ('+', [(66, 100), (72, 50), (84, 14), (100, 0), (140, 0), (148, 30), (150, 100)]),
         ('', 'ERMAC'): ('=', [(94, 125), (92, 62), (98, 36), (112, 20), (130, 14), (148, 19), (161, 34), (168, 60), (167, 125)]),
         ('original', 'MOTARO'): ('=', [(92, 125), (99, 84), (100, 55), (108, 32), (124, 21), (146, 21), (160, 34), (167, 58), (166, 90), (176, 125)])}


def flood(free, seeds):
    """What of `free` is joined to the seeds."""
    on = seeds & free
    while True:
        g = on.copy()
        g[1:] |= on[:-1]; g[:-1] |= on[1:]; g[:, 1:] |= on[:, :-1]; g[:, :-1] |= on[:, 1:]
        g &= free
        if (g == on).all():
            return on
        on = g


def soft(m, r):
    m = np.asarray(m, float)
    im = Image.fromarray((m * 255).clip(0, 255).astype('u1')).filter(ImageFilter.GaussianBlur(r))
    return np.asarray(im, float) / 255


def wall(a):
    """The portrait's wall: one tone, darker outwards. Fitted to what is surely it."""
    y, x = np.mgrid[0:256, 0:256] / 128.0 - 1
    base = np.stack([x ** i * y ** j for i in range(5) for j in range(5 - i)], -1).reshape(-1, 15)
    on = np.zeros((256, 256), bool)
    on[2:110, 2:34] = on[2:110, 222:254] = on[2:12, 2:254] = True
    fit = None
    for turn in range(8):
        k = on.reshape(-1)
        fit = (base @ np.linalg.lstsq(base[k], a.reshape(-1, 3)[k], rcond=None)[0]).reshape(256, 256, 3)
        near = np.abs(a - fit).max(-1) < (22 if turn < 3 else 12)
        near[150:] = False
        rim = np.zeros((256, 256), bool)
        rim[:3] = rim[:110, :4] = rim[:110, 252:] = True
        on = flood(near, rim)
        if on.sum() < 400:
            on[2:10, 2:254] = True
    return fit, on


def cut(file, place, who):
    im = Image.open(file).convert('RGB').resize((256, 256), Image.LANCZOS)
    a = np.asarray(im, float)
    fit, on = wall(a)
    # him, not specks of the wall
    seed = np.zeros((256, 256), bool)
    seed[place[1] - 6:place[1] + 7, place[0] - 12:place[0] + 13] = True
    if who in SHAPE:
        how, shape = SHAPE[who]
        him = Image.new('L', (256, 256))
        ImageDraw.Draw(him).polygon(shape, fill=255)
        him = np.asarray(him) > 0
        on = ~him if how == '=' else on & ~him
    man = flood(~on, seed)
    alpha = ((soft(man, 1.3) - 0.45) / 0.5).clip(0, 1)
    cx, cy, wide = place
    w = wide * 1.42
    h = w * H / W
    box = (cx - w * 0.44, cy - h * 0.52, cx + w * 0.56, cy + h * 0.48)
    # at the edge, his own colour and not the wall's
    sure = (alpha > 0.95).astype(float)
    far = [soft(sure * a[..., c] / 255, 3) / np.maximum(soft(sure, 3), 0.02) * 255 for c in range(3)]
    a = np.where(sure[..., None] > 0, a, np.stack(far, -1))
    rgb = Image.fromarray(a.clip(0, 255).astype('u1')).resize((W, H), Image.BICUBIC, box).filter(ImageFilter.UnsharpMask(2.2, 90, 2))
    al = Image.fromarray((alpha * 255).astype('u1')).resize((W, H), Image.BICUBIC, box)
    rgb.putalpha(al)
    return rgb


def one(job):
    file, place, who, to = job
    e = cut(file, place, who)
    e.save(to)
    return e


def main():
    root = sys.argv[1]
    jobs = []
    for sub, table in (('', HD), ('original', OG)):
        out = os.path.join(root, 'eyes', sub)
        os.makedirs(out, exist_ok=True)
        for n, place in table.items():
            for f in [os.path.join(root, sub, n + '.png')] + sorted(glob.glob(os.path.join(root, sub, n + '_C[2-6].png'))):
                if not os.path.exists(f):
                    print('missing', f)
                    continue
                jobs.append((f, place, (sub, n), os.path.join(out, os.path.basename(f))))
    with Pool(6) as pool:
        made = pool.map(one, jobs)
    print(len(made), 'made')
    sheet = [e for e, j in zip(made, jobs) if '_C' not in os.path.basename(j[0])]
    if len(sys.argv) > 2:
        s = Image.new('RGB', (6 * 300, 9 * 130), (255, 96, 0))
        for i, e in enumerate(sheet):
            s.paste(e, (i % 6 * 300, i // 6 * 130), e)
        s.save(sys.argv[2])


if __name__ == '__main__':
    main()
