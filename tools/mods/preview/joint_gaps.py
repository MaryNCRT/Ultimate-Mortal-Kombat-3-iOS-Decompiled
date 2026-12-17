#!/usr/bin/env python3
"""joint_gaps.py -- how far an added skin's pieces part at each joint, over
every animation frame of the fighter. Port tooling, not in the binary.

    node tools/mods/fighter_dump.mjs <Test>/res NOOBSAIBOT 216 rig.json
    node tools/mods/fighter_poses.mjs <Test>/res NOOBSAIBOT poses.json
    python tools/mods/preview/joint_gaps.py rig.json poses.json "<mk gold dir>" MK4 <out dir>

It builds the skin with gold_skin.fit (into <out dir>), then for each pair of
pieces that meet (head/torso, torso/upperarm, ...) takes the vertices of one
that lie within 3 units of the other's SURFACE in the T-pose, poses both on
every frame by linear blend skinning, and prints the worst growth of that
distance (and the 99th percentile over frames). 0 means the rim never leaves
the other piece. GOLD_NOSEAL=1 measures the skin as it was before the joints
were sealed. DIAG=pieceA,pieceB,frame prints the three worst vertices of that
pair in that frame with their weights and their nearest neighbour's.

Known floor: the crotch's middle (pelvis vertices weighted to both thighs)
reads 3..5 at the hip in splits -- it cannot stay on both thighs, the game's
own model either.
"""
import io
import json
import os
import sys
import tempfile

import numpy as np

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import gold_skin  # noqa: E402

PAIRS = [('head', 'torso'), ('torso', 'upperarm_L'), ('torso', 'upperarm_R'),
         ('upperarm_L', 'forearm_L'), ('upperarm_R', 'forearm_R'),
         ('forearm_L', 'hand_L'), ('forearm_R', 'hand_R'),
         ('pelvis', 'thigh_L'), ('pelvis', 'thigh_R'), ('torso', 'pelvis'),
         ('thigh_L', 'shin_L'), ('thigh_R', 'shin_R'), ('shin_L', 'foot_L'), ('shin_R', 'foot_R')]
RIM = 3.0


def main(rig_json, poses_json, src, preset, outdir):
    cap = {}
    write = gold_skin.write_skin

    def grab(path, out_v, tris, rig):
        cap.update(v=out_v, t=tris, rig=rig)
        write(path, out_v, tris, rig)
    gold_skin.write_skin = grab
    parts = os.path.join(tempfile.gettempdir(), 'joint_gaps_%d.json' % os.getpid())
    os.environ['GOLD_PARTS_OUT'] = parts
    buf = io.StringIO()
    gold_skin.fit(preset.upper(), rig_json, src, outdir, log=lambda *a: buf.write(' '.join(map(str, a)) + '\n'))
    ranges = json.load(open(parts))
    os.remove(parts)
    rig, out_v = cap['rig'], cap['v']
    poses = np.array(json.load(open(poses_json))['poses'])
    F = len(poses)
    Rf = poses[:, :, :9].reshape(F, -1, 3, 3)
    Tf = poses[:, :, 9:12]
    NV = len(out_v)
    B = np.zeros((NV, 4), int)
    L = np.zeros((NV, 4, 3))
    W = np.zeros((NV, 4))
    for i, ent in enumerate(out_v):
        for k, (bi, lp, _, w) in enumerate(ent[:4]):
            B[i, k], L[i, k], W[i, k] = bi, lp, w

    def pose(R, T):
        return ((np.einsum('vki,vkij->vkj', L, R[B]) + T[B]) * W[..., None]).sum(1)
    rest = pose(rig.R, rig.T)
    frames = [pose(Rf[f], Tf[f]) for f in range(F)]
    TR = np.array([[t[0][0], t[1][0], t[2][0]] for t in cap['t']])
    for a, b in PAIRS:
        if a not in ranges or b not in ranges:
            continue
        ia, ib = np.arange(*ranges[a]), np.arange(*ranges[b])
        worst = []
        for mine, other in ((ia, ib), (ib, ia)):
            ot = TR[np.isin(TR, other).all(1)]
            d0 = gold_skin.surface_dist(rest[mine], rest, ot)
            sel, base = mine[d0 < RIM], d0[d0 < RIM]
            if not len(sel):
                continue
            g = np.array([np.max(gold_skin.surface_dist(fr[sel], fr, ot) - base) for fr in frames])
            worst.append((g.max(), int(g.argmax()), np.percentile(g, 99), len(sel)))
        if worst:
            m = max(worst)
            print('%-24s worst %5.2f (frame %3d)  p99 %5.2f  rim %d' % (a + '/' + b, m[0], m[1], m[2], m[3]))
    if os.environ.get('DIAG'):
        a, b, f = os.environ['DIAG'].split(',')
        f = int(f)
        ia, ib = np.arange(*ranges[a]), np.arange(*ranges[b])
        fmt = lambda i: ' '.join('%s:%.2f' % (rig.names[B[i, q]], W[i, q]) for q in range(4) if W[i, q] > 0)
        for mine, other in ((ia, ib), (ib, ia)):
            ot = TR[np.isin(TR, other).all(1)]
            d0 = gold_skin.surface_dist(rest[mine], rest, ot)
            sel, base = mine[d0 < RIM], d0[d0 < RIM]
            g = gold_skin.surface_dist(frames[f][sel], frames[f], ot) - base
            for k in np.argsort(-g)[:3]:
                v = sel[k]
                dv = np.linalg.norm(rest[other] - rest[v], axis=1)
                j = other[dv.argmin()]
                print('gap %.2f v%d [%s] | nearest v%d at %.2f [%s] rest %s' % (
                    g[k], v, fmt(v), j, dv.min(), fmt(j), np.round(rest[v], 1)))


if __name__ == '__main__':
    if len(sys.argv) != 6:
        print(__doc__)
        sys.exit(1)
    main(*sys.argv[1:])
