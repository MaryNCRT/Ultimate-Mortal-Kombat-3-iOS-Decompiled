#!/usr/bin/env python3
"""xmas_hat.py -- fits a hat on every playable fighter's head and writes the
file the game places it by (src/runtime/xmas_hat.c). Mary, 2026-12-24.

    python tools/mods/xmas_hat.py <hat folder> <rigs dir> <res dir> <out dir> [--sheet pics dir] [--skin STEM=FIGHTER=folder ...]

<hat folder>  custom_hat_christmas.obj and .png, the player's own copy: the
              model is no part of the repository.
<rigs dir>    <FIGHTER>.json, from TPOSE_RIGID=1 node tools/mods/fighter_dump.mjs
<out dir>     XMAS_HAT.obj, XMAS_HAT.png and XMAS_HAT.ini (ESSENTIALS)

The hat is set on the fighter's T-pose (up +y, facing +z) and written in the
space of the bone that carries the top of the head, so in the game it follows
that bone and nothing else. A line of XMAS_HAT.ini:

    KANO = bone  m0 .. m11      row vectors, a 3x3 and the translation

The picture's alpha says what takes the colour: 255 the grey cloth, 0 the
fur (Mary: the grey part only).
"""
import json, os, shutil, sys
import numpy as np
from PIL import Image

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'preview'))
from skinview import read_skin, pose_verts
from objview import render, rotY

FIGHTERS = ('KANO SONYA JAX NIGHTWOLF SUBZERO STRYKER SINDEL SEKTOR CYRAX KUNGLAO KABAL SHEEVA SHANGTSUNG LIUKANG '
            'SMOKE KITANA JADE MILEENA SCORPION REPTILE ERMAC OLDSUBZERO OLDSMOKE NOOBSAIBOT').split()
# each head's own (Mary: smaller, adjusted one by one), beside what fit()
# finds: how far down it is worn (of his height), how far behind the middle
# his hair still counts as head (a pony tail does not), the tilt back in
# degrees, and the bone when it is not the one of the top of the head
TUNE = {
    'SINDEL': (.066, .075, 6, 7),       # over her hair (Mary)
    'SONYA': (.050, .045, 0), 'MKX_SONYA': (.050, .05, 0),
    'SHEEVA': (.046, .050, 0), 'SHANGTSUNG': (.052, .060, 2), 'KABAL': (.050, .055, 0),
    'NIGHTWOLF': (.046, .055, 0), 'STRYKER': (.056, .06, 0),
    'KITANA': (.046, .058, 0), 'JADE': (.046, .058, 0), 'MILEENA': (.046, .058, 0),
    'NOOBSAIBOT_MK4': (.036, .06, 0),
    'NOOBSAIBOT_WHITEHOOD': (.050, .07, 0),
}
USUAL = (.046, .060, 0)
HATS_MIDDLE = np.array([0.0, 0.03, 0.01])


def shell(V, F):
    """the hat's inside, seen from its middle: how far the cloth is in each
    direction (azimuth by 10 degrees, elevation by 10 from -10 to 90)"""
    T = np.array([[V[c[0]] for c in f] for f in F]) - HATS_MIDDLE
    e1, e2 = T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]
    r = np.full((36, 11), 9.0)
    for i in range(36):
        for j in range(11):
            az, el = np.radians(i * 10), np.radians(j * 10 - 10)
            d = np.array([np.cos(el) * np.sin(az), np.sin(el), np.cos(el) * np.cos(az)])
            h = np.cross(d, e2); det = (e1 * h).sum(1)
            with np.errstate(all='ignore'):
                u = (-T[:, 0] * h).sum(1) / det
                q = np.cross(-T[:, 0], e1)
                v = (q @ d) / det
                t = (e2 * q).sum(1) / det
            ok = (abs(det) > 1e-12) & (u >= -1e-6) & (v >= -1e-6) & (u + v <= 1 + 1e-6) & (t > 1e-4)
            if ok.any():
                r[i, j] = t[ok].min()
    return np.minimum(r, .30)


def read_obj(path):
    V, T, F = [], [], []
    for l in open(path):
        p = l.split()
        if not p:
            continue
        if p[0] == 'v':
            V.append([float(x) for x in p[1:4]])
        elif p[0] == 'vt':
            T.append([float(x) for x in p[1:3]])
        elif p[0] == 'f':
            c = [[int(x) - 1 for x in q.split('/')[:2]] for q in p[1:]]
            for k in range(1, len(c) - 1):
                F.append((c[0], c[k], c[k + 1]))
    return np.array(V), np.array(T), F


def cloth_mask(im):
    """the grey cloth's island: flooded over what is not the black ground,
    from its middle"""
    a = np.asarray(im.convert('RGB')).astype(int)
    solid = a.max(2) > 12
    seen = np.zeros(solid.shape, bool)
    todo = [(300, 150)]
    while todo:
        y, x = todo.pop()
        if not (0 <= y < solid.shape[0] and 0 <= x < solid.shape[1]) or seen[y, x] or not solid[y, x]:
            continue
        seen[y, x] = True
        todo += [(y + 1, x), (y - 1, x), (y, x + 1), (y, x - 1)]
    for _ in range(4):                  # its edge, for the filtering
        g = seen.copy()
        g[1:] |= seen[:-1]; g[:-1] |= seen[1:]; g[:, 1:] |= seen[:, :-1]; g[:, :-1] |= seen[:, 1:]
        seen = g & (~solid | seen)
    return seen


def fit(rig, skins, name, shell_r):
    pose = rig['tpose']
    if name == 'SUBZERO':               # his T-pose has the head thrown back: his stance, turned to the front
        Q = rotY(3 * np.pi / 2).T
        pose = [{'R': list((np.array(p['R']).reshape(3, 3) @ Q).ravel()), 'T': list(np.array(p['T']) @ Q)} for p in rig['pose']]
    P = np.vstack([pose_verts(b, [list(p['R']) + list(p['T']) for p in pose]) for b in skins])
    H = P[:, 1].max() - P[:, 1].min()
    b0 = skins[0]
    P0 = P[:len(b0[0])]
    down, back, tilt, *rest = TUNE.get(name, USUAL)
    # the bone of the top of the head
    c = {}
    for v in np.argsort(-P0[:, 1])[:60]:
        for k in range(4):
            if b0[0][v, k] != 255:
                c[int(b0[0][v, k])] = c.get(int(b0[0][v, k]), 0) + float(b0[1][v, k])
    bone = rest[0] if rest else max(c, key=c.get)
    # the head's surface: its corners, its edges' middles, its faces'
    pts, n0 = [], 0
    for b in (skins if name == 'SINDEL' else skins[:1]):
        t = P[n0:n0 + len(b[0])][b[4].astype(int)]
        pts += [t.reshape(-1, 3), (t[:, 0] + t[:, 1]) / 2, (t[:, 1] + t[:, 2]) / 2, (t[:, 2] + t[:, 0]) / 2, t.mean(1)]
        n0 += len(b[0])
    pts = np.vstack(pts)
    face = P0[np.argsort(-P0[:, 1])[:60]].mean(0)
    ytop = pts[(abs(pts[:, 0] - face[0]) < .05 * H)][:, 1].max()
    pts = pts[(pts[:, 1] > ytop - .11 * H) & (abs(pts[:, 0] - face[0]) < .075 * H) & (abs(pts[:, 2] - face[2]) < .1 * H)]
    zf = np.percentile(pts[pts[:, 1] > ytop - .05 * H][:, 2], 98)
    zm = zf - .045 * H                  # the head's middle, from its forehead
    pts = pts[pts[:, 2] > zm - back * H]
    a = np.radians(-6 - tilt)           # worn a little back
    T = np.array([[1, 0, 0], [0, np.cos(a), np.sin(a)], [0, -np.sin(a), np.cos(a)]])
    rng, best = np.random.default_rng(1), None
    y0 = ytop - down * H                # the brim's middle on the forehead
    for turn in range(2):
        for _ in range(2500):
            if turn == 0 or best is None:
                s = rng.uniform((.17, .19, .17), (.40, .34, .40)) * H
                off = rng.uniform((-.006, -.003, -.02), (.006, .012, .02)) * H
            else:
                s = best[1] * rng.uniform(.93, 1.04, 3)
                off = best[2] + rng.normal(0, .0025, 3) * H
                off = np.clip(off, np.array((-.006, -.003, -.02)) * H, np.array((.006, .012, .02)) * H)
                s = np.maximum(s, .17 * H)
            if not (.86 < s[0] / s[1] < 1.16 and .86 < s[2] / s[1] < 1.16 and .86 < s[0] / s[2] < 1.16):
                continue
            at = np.array([face[0], y0, zm]) + off
            q = ((pts - at) @ T.T) / s - HATS_MIDDLE
            r = np.sqrt((q ** 2).sum(1)) + 1e-9
            el = np.degrees(np.arcsin(q[:, 1] / r))
            m = el > -8                 # what is over the brim's middle
            if not m.any():
                continue
            i = (np.round(np.degrees(np.arctan2(q[m, 0], q[m, 2])) / 10).astype(int)) % 36
            j = np.clip(np.round(el[m] / 10).astype(int) + 1, 0, 10)
            out = (r[m] > shell_r[i, j] * .96).mean()
            cost = s.prod() ** (1 / 3) / H + max(0, out - .004) * 12
            if best is None or cost < best[0]:
                best = (cost, s, off, out)
    _, s, off, out = best
    R = np.diag(s) @ T
    at = np.array([face[0], y0, zm]) + off
    Rb = np.array(pose[bone]['R']).reshape(3, 3)
    Tb = np.array(pose[bone]['T'])
    inv = np.linalg.inv(Rb)
    print('   through the cloth: %.1f%%' % (out * 100), 'size %.0f %.0f %.0f' % tuple(s), end='  ')
    return bone, R @ inv, (at - Tb) @ inv, R, at, P, H, s.mean()


def main():
    a = sys.argv[1:]
    sheet, skins = None, []
    if '--sheet' in a:
        i = a.index('--sheet'); sheet = a[i + 1]; del a[i:i + 2]
    while '--skin' in a:
        i = a.index('--skin'); skins.append(a[i + 1].split('=')); del a[i:i + 2]
    hat, rigs, res, out = a[:4]
    os.makedirs(out, exist_ok=True)
    V, VT, F = read_obj(os.path.join(hat, 'custom_hat_christmas.obj'))
    inside = shell(V, F)
    shutil.copyfile(os.path.join(hat, 'custom_hat_christmas.obj'), os.path.join(out, 'XMAS_HAT.obj'))
    im = Image.open(os.path.join(hat, 'custom_hat_christmas.png')).convert('RGB')
    m = cloth_mask(im)
    im.putalpha(Image.fromarray((m * 255).astype(np.uint8)))
    im.save(os.path.join(out, 'XMAS_HAT.png'))
    pic = np.asarray(im).astype(np.float32).copy()
    red = pic[..., :3].mean(2, keepdims=True) * np.array([[[1.75, .16, .14]]])
    pic[..., :3] = np.where(m[..., None], red, pic[..., :3]); pic[..., 3] = 255
    lines = ['; where the hat sits: bone, a 3x3 and a translation in its space',
             '; (written by tools/mods/xmas_hat.py)']
    todo = [(f, f, os.path.join(res, f + '_STANDARD.skin'), None) for f in FIGHTERS] + \
           [(s[0], s[1], os.path.join(s[2], s[0] + '.skin'), s[2]) for s in skins]
    tiles = []
    for name, rigname, sk, folder in todo:
        own = os.path.join(rigs, name + '.json')     # a skin's own T-pose (.skin.tpose)
        rig = json.load(open(own if os.path.exists(own) else os.path.join(rigs, rigname + '.json')))
        blk = read_skin(sk)
        bone, Rl, Tl, R, at, P, H, scale = fit(rig, blk, name, inside)
        lines.append('%s = %d  %s' % (name, bone, ' '.join('%.5f' % x for x in list(Rl.ravel()) + list(Tl))))
        print('%-22s bone %2d size %.1f of %.0f' % (name, bone, scale, H))
        if sheet:
            tx = {'hat': pic}
            A, UV, FF, n0 = [P], [], [], 0
            nuv = 0
            for i, b in enumerate(blk):
                uv = b[3].reshape(-1, 2).copy(); uv[:, 1] = 1 - uv[:, 1]
                UV.append(uv)
                p = [os.path.join(res, 'Textures', t + e) for t in [rig['blockTex'][min(i, len(rig['blockTex']) - 1)]] for e in ('.png', '3.png', '4.png')]
                if folder:
                    p = [os.path.join(folder, x) for x in sorted(os.listdir(folder)) if x.lower().endswith('_m1.png')] + p
                p = [x for x in p if os.path.exists(x)]
                tx[i] = np.asarray(Image.open(p[0]).convert('RGBA')).astype(np.float32).copy() if p else np.full((4, 4, 4), 150, np.float32)
                tx[i][..., 3] = 255
                FF += [(None, i, [int(v) + n0 for v in t], [nuv + k * 3, nuv + k * 3 + 1, nuv + k * 3 + 2]) for k, t in enumerate(b[4])]
                n0 += len(b[0]); nuv += len(uv)
            A.append(V @ R + at); UV.append(VT)
            FF += [(None, 'hat', [c[0] + n0 for c in t], [c[1] + nuv for c in t]) for t in F]
            A = np.vstack(A); UV = np.vstack(UV)
            t = Image.new('RGB', (540, 200))
            for k, an in enumerate((0, 90, 180)):
                q = A - at
                r = 0.13 * H
                t.paste(render(q, UV, FF, tx, rotY(np.radians(an)), size=180, bbox=(np.array([-r, -r * 1.2, 0]), np.array([r, r * .8, 0]))), (k * 180, 18))
            from PIL import ImageDraw
            ImageDraw.Draw(t).text((4, 3), name, fill=(255, 255, 0))
            tiles.append(t)
    open(os.path.join(out, 'XMAS_HAT.ini'), 'w').write('\n'.join(lines) + '\n')
    if tiles:
        os.makedirs(sheet, exist_ok=True)
        for g in range(0, len(tiles), 15):
            t = tiles[g:g + 15]
            c = Image.new('RGB', (540 * 3, 200 * ((len(t) + 2) // 3)))
            for i, x in enumerate(t):
                c.paste(x, (i % 3 * 540, i // 3 * 200))
            c.save(os.path.join(sheet, 'heads%d.png' % (g // 15)))


if __name__ == '__main__':
    main()
