#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""texture_check.py -- what is wrong or wasted in a model's pictures. Reads only.

    python tools/hdmodels/texture_check.py <mod folder or folder of them> [--json out.json]
    python tools/hdmodels/texture_check.py --normal <normal.png>     DirectX or OpenGL?

For each mod: pictures by size, what they take on the card, sizes that are not a
power of two, pictures all of one colour, the same picture twice, big pictures with
nothing in them that a half-size one would not show, and for each sheet of <skin>.lit
its normals (length, and which way green goes) and its shade.
"""
import argparse, glob, hashlib, json, os, sys
from concurrent.futures import ProcessPoolExecutor
import numpy as np
from PIL import Image


def green(im):
    """+1 OpenGL (green up), -1 DirectX (green down), and how sure, 0..1.

    A normal map comes from a height, so its slopes must not turn round on
    themselves: d(nx/nz)/dy == d(ny/nz)/dx, with y up. Of the two signs of
    green, the right one leaves less of a turn. Measured at a quarter of the
    size too, where the grain of a cloth laid on top does not decide; when the
    two do not agree, or hardly, only the eye can tell (0): light it from above
    and see which one has the brow, not the hollow, bright."""
    big, sure = _green(im)
    w, h = im.size
    if min(w, h) < 256:
        return (big, sure) if sure > 0.1 else (0, sure)
    far, too = _green(im.convert('RGB').resize((w // 4, h // 4), Image.BOX))
    if too > 0.2 or (far == big and too > 0.1):
        return far, too
    return 0, too


def _green(im):
    a = np.asarray(im.convert('RGB'), float) / 127.5 - 1
    x, y = a[..., 0], a[..., 1]
    z = np.sqrt(np.clip(1 - x * x - y * y, 0.05, 1))
    p, q = -x / z, -y / z
    py = -(p[2:, 1:-1] - p[:-2, 1:-1])          # rows go down: up is minus
    qx = q[1:-1, 2:] - q[1:-1, :-2]
    m = (abs(py) + abs(qx)) > 0.02
    if m.sum() < 500:
        return 0, 0.0
    gl, dx = abs(py - qx)[m].sum(), abs(py + qx)[m].sum()
    return (1 if gl < dx else -1), float(abs(gl - dx) / (gl + dx))


def look(f):
    im = Image.open(f)
    w, h = im.size
    a = np.asarray(im.convert('RGBA'))
    r = dict(size=(w, h), mode=im.mode, disk=os.path.getsize(f), md5=hashlib.md5(a.tobytes()).hexdigest(),
             flat=bool((np.ptp(a.reshape(-1, 4), 0) <= 2).all()), alpha=bool(im.mode == 'RGBA' and a[..., 3].min() < 250))
    if max(w, h) >= 1024:
        half = im.convert('RGB').resize((w // 2, h // 2), Image.BOX).resize((w, h), Image.BILINEAR)
        d = np.asarray(im.convert('RGB'), float) - np.asarray(half, float)
        r['lost'] = round(float(np.sqrt((d * d).mean())), 2)
    return r


def sheets(mod):
    """the second picture of each line of a .lit"""
    out = set()
    for f in glob.glob(os.path.join(glob.escape(mod), '*.lit')):
        for l in open(f, encoding='utf8'):
            p = l.split()
            if len(p) > 4 and not l.startswith('#'):
                out.add(p[3])
    return out


def sheet(f):
    a = np.asarray(Image.open(f).convert('RGBA'), float)
    n = np.hypot(a[..., 0] / 127.5 - 1, a[..., 1] / 127.5 - 1)
    way, sure = green(Image.fromarray(a[..., :3].astype('u1')))
    return dict(way={1: 'OpenGL', -1: 'DirectX', 0: '?'}[way], sure=round(sure, 2), over=round(float((n > 1.02).mean() * 100), 2),
                shade=[int(np.quantile(a[..., 3], q)) for q in (0.02, 0.5, 0.98)])


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('path')
    ap.add_argument('--normal', action='store_true')
    ap.add_argument('--json')
    a = ap.parse_args()
    if a.normal:
        way, sure = green(Image.open(a.path))
        print({1: 'OpenGL (Godot: as it is)', -1: 'DirectX (Godot: Normal Map Invert Y)', 0: 'not sure: look at it'}[way], f'{sure:.2f}')
        return 0
    mods = [a.path] if glob.glob(os.path.join(glob.escape(a.path), '*.png')) else sorted(d for d in glob.glob(os.path.join(glob.escape(a.path), '*')) if glob.glob(os.path.join(glob.escape(d), '*.png')))
    res = {}
    with ProcessPoolExecutor(6) as pool:
        for m in mods:
            fs = sorted(glob.glob(os.path.join(glob.escape(m), '*.png')))
            r = dict(zip((os.path.basename(f) for f in fs), pool.map(look, fs)))
            sh = [s for s in sorted(sheets(m)) if s in r]
            s = dict(zip(sh, pool.map(sheet, (os.path.join(m, x) for x in sh))))
            card = sum(x['size'][0] * x['size'][1] * 16 / 3 for x in r.values()) / 1e6
            same = {}
            for n, x in r.items():
                same.setdefault((x['md5'], x['size']), []).append(n)
            o = dict(pictures=len(r), disk_mb=round(sum(x['disk'] for x in r.values()) / 1e6, 1), card_mb=round(card), sheets=s,
                     odd=[n for n, x in r.items() if any(v & (v - 1) for v in x['size'])],
                     flat=[n for n, x in r.items() if x['flat'] and max(x['size']) > 16],
                     twice=[v for v in same.values() if len(v) > 1],
                     soft=[n for n, x in r.items() if x.get('lost', 9) < 1.0 and not x['flat']])
            res[os.path.basename(m)] = o
            print(f"{os.path.basename(m)}: {o['pictures']} pictures, {o['disk_mb']} MB on disk, {o['card_mb']} MB on the card uncompressed")
            for k in ('odd', 'flat', 'twice', 'soft'):
                if o[k]:
                    print(f'   {k}:', ', '.join('='.join(x) if isinstance(x, list) else x for x in o[k][:8]), '...' if len(o[k]) > 8 else '')
            for n, x in s.items():
                print(f"   sheet {n}: {x['way']} {x['sure']}, {x['over']}% too long, shade {x['shade']}")
    if a.json:
        json.dump(res, open(a.json, 'w'), indent=1)
    return 0


if __name__ == '__main__':
    sys.exit(main())
