#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""rig_check.py -- what is wrong in a model's skeleton and animations. Reads only.

    python tools/hdmodels/rig_check.py <mods folder | .skin.hdrig ...> [--json out.json] [--all]

Checks each <skin>.hdrig (the layout is in launcher/app/ui/src/lib/mods/hdrig.js):

  skeleton   parents first, no loops, turns of length 1, nothing infinite (several
             roots are allowed: the game hangs each from the fighter's own bone)
  weights    each vertex adds up to 1, points hung from no bone
  jumps      a bone that turns a lot in one step of a clip and little before and after
  loops      the last frame of a clip that repeats is its first
  stretch    a bone farther from its parent than at rest (cloth, face and hips left out)
  tears      sides of triangles that grow a lot between rest and a pose
  sliding    in a walk, frames in which no foot on the ground goes at the ground's pace
  sunk       points under the floor of his stance
  cost       bones, points, bytes of animation: what the game does each frame

Exit code 1 when the skeleton, the weights or a loop is broken: those are never on
purpose. The rest are measures to look at, in Blender, before touching anything.
"""
import argparse, glob, json, os, struct, sys
from concurrent.futures import ProcessPoolExecutor
import numpy as np

KIND = {0: 'stance', 1: 'face', 2: 'ahead', 3: 'back', 4: 'run', 5: 'move', 6: 'spear', 7: 'pulled', 8: 'thrown', 9: 'down',
        10: 'up', 11: 'held', 12: 'lying', 13: 'mood', 14: 'level', 15: 'made'}
LOOPS = {0, 1, 2, 3, 4, 11, 13}
NONE = 65535


def turn(q):
    x, y, z, w = np.moveaxis(np.asarray(q, float), -1, 0)
    return np.stack([1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w),
                     2 * (x * y - z * w), 1 - 2 * (x * x + z * z), 2 * (y * z + x * w),
                     2 * (x * z + y * w), 2 * (y * z - x * w), 1 - 2 * (x * x + y * y)], -1).reshape(x.shape + (3, 3))


def apart(a, b):
    """degrees between two turns"""
    d = np.abs((a * b).sum(-1)) / np.maximum(np.linalg.norm(a, axis=-1) * np.linalg.norm(b, axis=-1), 1e-12)
    return np.degrees(2 * np.arccos(np.clip(d, 0, 1)))


class Rig:
    """rows: v' = v R + T, Y up"""

    def __init__(self, path):
        b = open(path, 'rb').read()
        if b[:4] != b'HDR1':
            raise ValueError('not an .hdrig')
        self.nb, self.nv, self.nc, self.nr = struct.unpack_from('<4I', b, 4)
        B = np.frombuffer(b, [('i', '<i4', 3), ('rest', '<f4', 7), ('rel', '<f4', 7)], self.nb, 24)
        self.parent, self.game, self.joint = B['i'].T
        self.rest = B['rest'].astype(float)
        self.R0, self.T0 = turn(self.rest[:, :4]), self.rest[:, 4:]
        o = 24 + self.nb * 68
        V = np.frombuffer(b, [('p', '<f4', 3), ('b', '<u2', 4), ('w', '<f4', 4)], self.nv, o)
        self.P, self.bones = V['p'].astype(float), V['b'].astype(int)
        self.W = np.where(self.bones == NONE, 0, V['w']).astype(float)
        self.B = np.where(self.bones == NONE, 0, self.bones)
        o += self.nv * 36
        self.clips = []
        for _ in range(self.nc):
            kind, frames, n, fps = struct.unpack_from('<3If', b, o)
            ids = np.frombuffer(b, '<u4', n, o + 16).astype(int)
            o += 16 + n * 4
            self.clips.append(dict(kind=kind, fps=fps, bones=ids, bytes=frames * n * 28,
                                   key=np.frombuffer(b, '<f4', frames * n * 7, o).reshape(frames, n, 7).astype(float)))
            o += frames * n * 28
        self.runs = [struct.unpack_from('<3I', b, o + i * 12) for i in range(self.nr)]
        self.L0 = []
        for i, p in enumerate(self.parent):
            r = self.R0[p].T if 0 <= p < self.nb else np.eye(3)
            t = self.T0[p] if 0 <= p < self.nb else np.zeros(3)
            self.L0.append((self.R0[i] @ r, (self.T0[i] - t) @ r))

    def pose(self, clip, f):
        at = {b: i for i, b in enumerate(clip['bones'])}
        R, T = np.zeros((self.nb, 3, 3)), np.zeros((self.nb, 3))
        for i in range(self.nb):
            p = self.parent[i]
            r, t = (turn(clip['key'][f, at[i], :4]), clip['key'][f, at[i], 4:]) if i in at else self.L0[i]
            R[i], T[i] = (r, t) if p < 0 else (r @ R[p], t @ R[p] + T[p])
        return R, T

    def skin(self, R, T):
        M = np.einsum('bji,bjk->bik', self.R0, R)
        t = T - np.einsum('bi,bij->bj', self.T0, M)
        out = np.zeros_like(self.P)
        for k in range(4):
            out += self.W[:, k:k + 1] * (np.einsum('vi,vij->vj', self.P, M[self.B[:, k]]) + t[self.B[:, k]])
        return out


def edges(path, r):
    """the sides of the .skin's triangles beside it (formats.js, skinBlock)"""
    f = path[:-len('.hdrig')]
    if not os.path.exists(f):
        return np.zeros((0, 2), int)
    b = open(f, 'rb').read()
    for first in (4, 0):
        o, base, tri = first, 0, []
        try:
            for _ in range(struct.unpack_from('<i', b)[0] if first else 1):
                nv, nt = struct.unpack_from('<2i', b, o)
                if not (0 <= nv < 1e6 and 0 <= nt < 1e6):
                    raise ValueError
                o += 8 + nv * 12 + nv * 96 + nt * 24
                tri.append(np.frombuffer(b, '<u2', nt * 3, o).astype(int).reshape(-1, 3) + base)
                o, base = o + nt * 6, base + nv
        except (ValueError, struct.error):
            continue
        if o == len(b) and base == r.nv:
            t = np.concatenate(tri)
            return np.unique(np.sort(np.concatenate([t[:, :2], t[:, 1:], t[:, ::2]]), 1), axis=0)
    return np.zeros((0, 2), int)


def check(path):
    r, bad, out = Rig(path), [], {}
    # ---- skeleton
    roots = int((r.parent < 0).sum())
    if not roots:
        bad.append('no root')
    if any(p >= i for i, p in enumerate(r.parent)):
        bad.append('a parent after its child')
        return dict(bad=bad)
    if not (np.isfinite(r.rest).all() and np.isfinite(r.P).all()):
        bad.append('infinite numbers')
    if (abs(np.linalg.norm(r.rest[:, :4], axis=1) - 1) > 1e-2).any():
        bad.append('a rest turn not of length 1')
    # ---- weights
    sums = r.W.sum(1)
    off = int((abs(sums - 1) > 0.01).sum())
    if off:
        bad.append(f'{off} points whose weights do not add up to 1')
    if (r.B >= r.nb).any():
        bad.append('points hung from a bone that is not there')
    out['influences'] = np.bincount((r.W > 0.001).sum(1), minlength=5).tolist()
    out['roots'] = roots
    out['bones'], out['points'], out['clips'] = r.nb, r.nv, r.nc
    out['anim_mb'] = round(sum(c['bytes'] for c in r.clips) / 1e6, 2)
    lost = [i for i, (p, g) in enumerate(zip(r.parent, r.game)) if p < 0 and g < 0 and (r.W[r.B == i] > 0.01).any()]
    if lost:
        bad.append(f'points on bones that follow nothing: {lost}')
    # bones that carry the body: some points lean on them for real
    held = np.zeros(r.nb)
    np.add.at(held, r.B.ravel(), r.W.ravel())
    tall = np.ptp(r.P[:, 1])
    side = edges(path, r)
    rest = np.linalg.norm(r.P[side[:, 0]] - r.P[side[:, 1]], axis=1) if len(side) else None
    if rest is not None:
        keep = rest > tall * 0.002              # the tiny ones grow by nothing
        side, rest = side[keep], rest[keep]
    floor = None
    out['jumps'], out['open'], out['stretch'], out['tears'], out['slide'], out['sunk'] = [], [], [], [], [], []
    for n, c in enumerate(r.clips):
        name = f"{n}:{KIND.get(c['kind'], c['kind'])}"
        q, t = c['key'][..., :4], c['key'][..., 4:]
        if not np.isfinite(c['key']).all() or (abs(np.linalg.norm(q, axis=-1) - 1) > 0.02).any():
            bad.append(f'{name} has broken turns')
            continue
        frames = len(q)
        if not len(c['bones']):
            continue
        if frames > 3:
            step = apart(q[1:], q[:-1])         # frame, bone
            side_ = np.maximum(np.pad(step, ((1, 0), (0, 0)))[:-1], np.pad(step, ((0, 1), (0, 0)))[1:])
            for f, b in zip(*np.where((step > 25) & (step > 4 * np.maximum(side_, 1)))):
                if held[c['bones'][b]] > 20:
                    out['jumps'].append((name, int(f + 1), named(r, c['bones'][b]), round(float(step[f, b]))))
        if c['kind'] in LOOPS and frames > 2:
            gap = apart(q[0], q[-1])
            if gap.max() > 3:
                out['open'].append((name, named(r, c['bones'][gap.argmax()]), round(float(gap.max()), 1)))
        if c['kind'] in (1, 13, 14):
            continue
        # ---- distances: a limb is as long as at rest
        for k, b in enumerate(c['bones']):
            l0 = np.linalg.norm(r.L0[b][1])
            if r.parent[b] >= 0 and r.game[b] >= 0 and r.joint[b] and l0 > tall * 0.05:
                grow = np.linalg.norm(t[:, k], axis=1) / l0
                w = grow[abs(grow - 1).argmax()]
                if abs(w - 1) > 0.10:
                    out['stretch'].append((name, named(r, b), round(float(w), 2)))
        look = range(0, frames, max(1, frames // 12))
        shapes = [r.skin(*r.pose(c, f)) for f in look]
        if c['kind'] == 0:
            floor = min(s[:, 1].min() for s in shapes)
        if rest is not None and len(rest):
            grow = np.max([np.linalg.norm(s[side[:, 0]] - s[side[:, 1]], axis=1) / rest for s in shapes], 0)
            many = float((grow > 3).mean() * 100)
            if many > 0.5:                      # % of the sides three times as long
                v = side[grow > 3, 0]
                out['tears'].append((name, named(r, int(np.bincount(r.B[v, r.W[v].argmax(1)]).argmax())), round(many, 1)))
        if floor is not None and c['kind'] in (2, 3, 4, 9, 10, 11, 15):
            low = min(shapes, key=lambda s: s[:, 1].min())
            deep = floor - low[:, 1].min()
            if deep > tall * 0.03:
                v = low[:, 1].argmin()
                out['sunk'].append((name, named(r, r.B[v, r.W[v].argmax()]), round(float(deep / tall * 100), 1)))
        if c['kind'] in (2, 3) and frames > 6:
            # the points of the sole: the lowest ones at rest
            sole = np.where(r.P[:, 1] < r.P[:, 1].min() + tall * 0.02)[0]
            S = np.stack([r.skin(*r.pose(c, f))[sole] for f in range(frames)])
            low = S[..., 1].min() + tall * 0.012
            flat = (S[1:, :, 1] < low) & (S[:-1, :, 1] < low)
            if flat.sum() > 20:
                # each frame, the point on the ground that goes best with it: % of the
                # way he goes that even that one slips. One foot plants, the other
                # may brush the ground as it swings.
                v, pace = (S[1:] - S[:-1])[..., [0, 2]], abs(c['fps']) / (frames - 1)
                axis = int(np.ptp(S[..., [0, 2]], axis=0).mean(0).argmax())
                slip = []
                for sign in (1, -1):
                    want = np.zeros(2)
                    want[axis] = sign * pace
                    e = np.where(flat, np.linalg.norm(v - want, axis=2), np.inf).min(1)
                    slip.append(np.where(np.isfinite(e), e, 0) / max(pace, 1e-6) * 100)
                slip = min(slip, key=np.mean)
                if np.quantile(slip, 0.75) > 12:
                    out['slide'].append((name, f'{int((slip > 12).sum())} of {frames - 1} frames', round(float(np.quantile(slip, 0.75)))))
    return dict(bad=bad, **out)


def named(r, b):
    """a bone, and how high it is at rest, 0 the floor, 100 the top of his head"""
    y = r.P[:, 1]
    return f"{b}@{round(float((r.T0[b, 1] - y.min()) / np.ptp(y) * 100))}%"


def one(f):
    try:
        return check(f)
    except (ValueError, struct.error) as e:
        return dict(bad=[str(e)])


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('paths', nargs='+')
    ap.add_argument('--json')
    ap.add_argument('--all', action='store_true', help='every line, not the four worst of each')
    a = ap.parse_args()
    files = [f for p in a.paths for f in (sorted(glob.glob(os.path.join(glob.escape(p), '**', '*.hdrig'), recursive=True)) if os.path.isdir(p) else [p])]
    if not files:
        sys.exit('no .hdrig there')
    res, broken = {}, 0
    with ProcessPoolExecutor(min(6, len(files))) as pool:
        done = list(pool.map(one, files))
    for f, r in zip(files, done):
        n = os.path.basename(f).split('.')[0]
        res[n] = r
        broken += bool(r['bad'] or r.get('open'))
        print(f"{n}: {r.get('bones')} bones, {r.get('points')} points, {r.get('clips')} clips, {r.get('anim_mb')} MB, influences 0..4 {r.get('influences')}"
              + ('  BROKEN: ' + '; '.join(r['bad']) if r['bad'] else ''))
        for k in ('open', 'jumps', 'stretch', 'tears', 'slide', 'sunk'):
            v = r.get(k) or []
            if v:
                v = sorted(v, key=lambda x: -abs(x[-1]))
                print(f"   {k} ({len(v)}):", ' '.join(str(x) for x in (v if a.all else v[:4])))
    if a.json:
        json.dump(res, open(a.json, 'w'), indent=1)
    return 1 if broken else 0


if __name__ == '__main__':
    sys.exit(main())
