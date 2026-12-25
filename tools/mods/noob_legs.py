#!/usr/bin/env python3
"""noob_legs.py -- the legs' weights of Noob Saibot's added skins, made again.

Port tooling, not in the binary. It reads a .skin made by gold_skin.py and
writes it back with new weights on the vertices of the thighs, the shins and
the feet, and with the thighs' share taken off the pelvis. Every other byte (their
rest places, the torso, the arms, the pictures' coordinates, the triangles)
stays as it was. Run it on a .skin with its joints sealed (no GOLD_NOSEAL).

    TPOSE_RIGID=1 node tools/mods/fighter_dump.mjs <res> NOOBSAIBOT 216 rig.json
    GOLD_PARTS_OUT=parts.json python tools/mods/gold_skin.py ... --keep-tpose
    python tools/mods/noob_legs.py rig.json parts.json MK4 in.skin out.skin

What was wrong: at the knee the weights went 0, then half on a wide band, then
1, so the knee bent in two hard steps; the thigh's top kept most of the
pelvis's weight for 30 units and was drawn out to a point in a crouch; and the
two pieces of a joint each had weights of their own, so they parted.

Here each joint has ONE smooth field, a function of the place alone, and both
pieces read it. The figures are each skin's own (LEGS), chosen over the
fighter's 347 frames and looked at in Blender:

  knee  (centre, half width)        along the leg, from the knee joint down
  hip   (centre, half width, tilt)  below the hip joint; the tilt, in degrees,
                                    lowers the change at the front or the back
  ankle (centre, half width)        above the ankle joint
"""
import json
import struct
import sys

import numpy as np

LEGS = {
    'MK4': {'knee': (0, 10), 'hip': (2, 12, 0), 'ankle': (5, 8)},
    'LIGHT BLACK': {'knee': (0, 10), 'hip': (2, 12, 0), 'ankle': (5, 8)},
    # its trousers bulge over the boot at the knee, and the thigh's top must
    # stay under the coat
    'WHITE HOOD': {'knee': (-6, 12), 'hip': (0, 14, 0), 'ankle': (5, 8)},
}


def smooth(x):
    x = np.clip(x, 0, 1)
    return x * x * (3 - 2 * x)


def leg_weights(P, W0, parts, idx, J, cfg):
    """new dense weights (vertices x bones) for the leg pieces; P the vertices
    in the T-pose, W0 their weights now"""
    W = W0.copy()
    legs = [idx[b + g] for g in ('.L', '.R') for b in ('thigh', 'shin', 'foot', 'toe')]
    pel = np.arange(*parts['pelvis'])
    ramp = lambda d, c, h: smooth(0.5 + (d - c) / (2.0 * h))
    for sd, g in (('_L', '.L'), ('_R', '.R')):
        hip, knee, ankle = J('thigh' + g), J('shin' + g), J('foot' + g)
        th, sh, ft, toe = (idx[b + g] for b in ('thigh', 'shin', 'foot', 'toe'))
        u1 = (knee - hip) / np.linalg.norm(knee - hip)
        u2 = (ankle - knee) / np.linalg.norm(ankle - knee)
        along = (u1 + u2) / np.linalg.norm(u1 + u2)
        tilt = np.radians(cfg['hip'][2])
        down = np.array([0, -np.cos(tilt), np.sin(tilt)])
        for piece in ('thigh', 'shin', 'foot'):
            i = np.arange(*parts[piece + sd])
            p, w = P[i], np.zeros((len(i), W.shape[1]))
            kn = ramp((p - knee) @ along, *cfg['knee'])
            up = ramp(p[:, 1] - ankle[1], *cfg['ankle'])
            if piece == 'thigh':
                # over the hip it goes as the pelvis does where it touches it
                d = np.linalg.norm(P[pel][None] - p[:, None], axis=2)
                near = np.argsort(d, 1)[:, :4]
                body = W0[pel].copy()
                body[:, legs] = 0
                body = np.einsum('vn,vnb->vb', 1 / (np.take_along_axis(d, near, 1) + 0.5), body[near])
                body /= body.sum(1, keepdims=True)
                hp = ramp((p - hip) @ down, *cfg['hip'][:2])
                w += body * (1 - hp)[:, None]
                w[:, th] += hp * (1 - kn)
                w[:, sh] += hp * kn
            elif piece == 'shin':
                s = np.where(p[:, 1] < (knee[1] + ankle[1]) / 2, up, 1)
                w[:, th], w[:, sh], w[:, ft] = 1 - kn, kn * s, kn * (1 - s)
            else:
                # the foot and the toe share what they had
                t = W0[i, toe] / np.maximum(W0[i, toe] + W0[i, ft], 1e-6)
                w[:, sh], w[:, toe], w[:, ft] = up, (1 - up) * t, (1 - up) * (1 - t)
            W[i] = w
    np.put_along_axis(W, np.argsort(-W, 1)[:, 4:], 0, 1)      # four bones a vertex
    W[W < 1e-3] = 0
    return W / W.sum(1, keepdims=True)


def main(rig_json, parts_json, preset, src, dst):
    d = json.load(open(rig_json))
    parts = json.load(open(parts_json))
    idx = {n: i for i, n in enumerate(d['names'])}
    R = np.array([np.array(p['R']).reshape(3, 3) for p in d['tpose']])
    T = np.array([p['T'] for p in d['tpose']])
    raw = bytearray(open(src, 'rb').read())
    if struct.unpack_from('<i', raw, 0)[0] != 1:
        raise SystemExit('one block expected')
    nv = struct.unpack_from('<i', raw, 4)[0]
    ob, ow, oa = 12, 12 + nv * 4, 12 + nv * 12
    B = np.frombuffer(raw, np.uint8, nv * 4, ob).reshape(nv, 4).astype(int)
    Q = np.frombuffer(raw, '<u2', nv * 4, ow).reshape(nv, 4) / 65536.0
    A = np.frombuffer(raw, '<f4', nv * 24, oa).reshape(nv, 24).astype(float)
    v = np.arange(nv)
    k = np.argmax(np.where(B == 255, -1, Q), 1)               # its strongest bone
    b, q = B[v, k], Q[v, k][:, None]
    P = np.einsum('vk,vkj->vj', A[:, :12].reshape(nv, 4, 3)[v, k] / q, R[b]) + T[b]
    n = np.einsum('vk,vkj->vj', A[:, 12:].reshape(nv, 4, 3)[v, k] / q, R[b])
    n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
    W0 = np.zeros((nv, len(idx)))
    for s in range(4):
        m = B[:, s] != 255
        np.add.at(W0, (v[m], B[m, s]), Q[m, s])
    # gold_skin's seal lends the pelvis some of the thighs' weight, which drew
    # it down with them: the pelvis keeps to the body, the thighs come to it
    pel = np.arange(*parts['pelvis'])
    legs = [idx[b + g] for g in ('.L', '.R') for b in ('thigh', 'shin', 'foot', 'toe')]
    W0[np.ix_(pel, legs)] = 0
    lone = pel[W0[pel].sum(1) < 1e-3]
    W0[lone, idx['pelvis']] = 1
    W0[pel] /= W0[pel].sum(1, keepdims=True)
    W = leg_weights(P, W0, parts, idx, lambda x: T[idx[x]], LEGS[preset.upper()])
    done = 0
    for piece in ('pelvis', 'thigh_L', 'shin_L', 'foot_L', 'thigh_R', 'shin_R', 'foot_R'):
        for i in range(*parts[piece]):
            bones = [x for x in np.argsort(-W[i], kind='stable')[:4] if W[i, x] > 0]
            w = [int(round(W[i, x] * 65536)) for x in bones]
            w[0] += 65535 - sum(w)
            pad = 4 - len(bones)
            struct.pack_into('<4B', raw, ob + i * 4, *(list(bones) + [255] * pad))
            struct.pack_into('<4H', raw, ow + i * 8, *(w + [0] * pad))
            pos, nor = np.zeros((4, 3)), np.zeros((4, 3))
            for s, x in enumerate(bones):
                pos[s] = (P[i] - T[x]) @ R[x].T * W[i, x]
                nor[s] = n[i] @ R[x].T * W[i, x]
            struct.pack_into('<24f', raw, oa + i * 96, *pos.ravel(), *nor.ravel())
            done += 1
    open(dst, 'wb').write(raw)
    print('%s: %d of %d vertices weighted again' % (preset, done, nv))


if __name__ == '__main__':
    if len(sys.argv) != 6:
        print(__doc__)
        sys.exit(1)
    main(*sys.argv[1:])
