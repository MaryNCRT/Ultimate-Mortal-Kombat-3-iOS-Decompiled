#!/usr/bin/env python3
"""obj_rigid_skin.py -- a low-poly OBJ made of rigid pieces (one mesh per
body segment, the way PS1-era fighters are built) as an added skin for a
fighter of the UMK3 PC port: its .skin, the .mats that gives every piece its
own texture, each texture's COLOR 2 and frozen copies, and the mod.ini.

Port tooling, not in the binary. Written for the three Noob Saibot models
(MK4, Light Black, White Hood); see docs/mods/MULTI-TEXTURE-SKINS.md.

Why not REPLACE MODEL (launcher modelin.js)? It stands an OBJ without bones on
the fighter's bind pose and weights each vertex to the two nearest bones. These
models are posed in a fighting stance, not a T-pose, and their limbs are
separate pieces: nearest-bone weights split a forearm between the forearm and
the hand, or a shoulder pad between the chest and the arm, and they bend where
the model has no geometry to bend. Here:

  * the model is fitted to the fighter's own fighting stance (an animation
    frame, SCSTANCE1 for Noob): a similarity transform G (scale, turn about
    the vertical, offset) found by matching the model's vertices to the posed
    fighter, then refined on the joints;
  * every limb piece is given to ONE bone with weight 1 (upper arm, forearm,
    hand, thigh, shin, foot, head), turned about its own joint so it lies
    along the fighter's bone in that frame (its bend plane matched to the
    fighter's, so the twist is right) and stretched along it to the bone's
    length -- a rigid piece cannot deform, whatever the animation does;
  * pieces that span joints (a torso, a hood, baggy trousers over a knee)
    take the weights of the fighter's own mesh where they lie (the nearest
    vertices of the game's skin, limited to the bones listed for the part),
    or blend two bones along the limb (a "chain");
  * each influence stores the vertex in its bone's space from that bone's
    own placement, so the stance frame reproduces the fitted model exactly.

Inputs: the fighter's rig, dumped with the launcher's readers
(tools/mods/fighter_dump.mjs <res> NOOBSAIBOT 216 rig.json).

    python tools/mods/obj_rigid_skin.py rig.json "<Noob Saibot dir>" MK4 <mod dir>
"""
import json
import math
import os
import struct
import sys

import numpy as np
from PIL import Image

# ---------------------------------------------------------------- presets --
#
# Per model: the OBJ, the skin's word (SKIN box), the model file's name, and
# what each OBJ object is. A role is one of
#   upperarm forearm hand thigh shin foot   a limb piece, left or right found
#                                           from where it lies
#   head                                    rigid on the head
#   torso / hips / cloth / hood             weights from the game's mesh, on
#                                           the bones of that set (SETS)
#   knee                                    thigh and shin blended at the knee
# A list of (min y of the piece's centre, role) picks per piece, highest first.

SETS = {
    'torso': ['pelvis', 'hips', 'spine1', 'spine2', 'spine3', 'chest', 'neck',
              'clavicle.L', 'clavicle.R', 'head'],
    'hips': ['pelvis', 'hips', 'spine1'],
    'skirt': ['pelvis', 'hips', 'spine1'],
    'cloth': ['pelvis', 'hips', 'bone_45', 'bone_46', 'bone_47'],
    'hood': ['head', 'neck', 'chest'],
}

PRESETS = {
    'MK4': {
        'obj': 'NoobSaibot.obj', 'model': 'NOOBSAIBOT_MK4',
        'parts': {
            'Foot': 'foot', 'Leg': 'shin', 'Thigh': 'thigh', 'Cloth': 'cloth',
            'Bicep': 'upperarm', 'Arm': 'forearm', 'Hand': 'hand',
            'Head': 'head', 'Face': 'head', 'Front': 'torso', 'Back': 'torso',
            'Body': [(8.3, 'head'), (-99, 'torso')], 'Hip': 'hips',
        },
    },
    'LIGHT BLACK': {
        'obj': 'NoobSaibot2.obj', 'model': 'NOOBSAIBOT_LIGHTBLACK',
        'parts': {
            'Leg2': 'shin', 'Arm2': 'forearm', 'Thigh2': 'thigh', 'Bicep2': 'upperarm',
            'HeadHandFeet2': [(8.0, 'head'), (1.5, 'hand'), (-99, 'foot')],
            '2Square': 'hips', 'Face2': 'head', 'Front2': 'torso', 'Back2': 'torso',
            'Hip2': 'hips',
        },
    },
    'WHITE HOOD': {
        'obj': 'NoobSaibot3.obj', 'model': 'NOOBSAIBOT_WHITEHOOD',
        'parts': {
            'Jacket3': [(6.0, 'torso'), (-99, 'skirt')], 'Foot3': 'foot',
            'Arms3': [(6.95, 'upperarm'), (-99, 'forearm')],
            'Legs3': [(3.3, 'knee'), (-99, 'shin')], '3Square': 'hips',
            'Hand3': 'hand', 'Hood3': [(8.4, 'head'), (-99, 'torso')],
            'Face3': 'head', 'Boot': 'shin',
        },
    },
}

LIMBS = ('upperarm', 'forearm', 'hand', 'thigh', 'shin', 'foot', 'knee')

# --------------------------------------------------------------- the OBJ --


def read_obj(path):
    """objects: name -> list of faces (v, vt, vn index triples, 0-based) and
    each face's material"""
    d = os.path.dirname(path)
    V, VT, VN, objs, mtl = [], [], [], {}, {}
    cur = mat = None
    for line in open(path, encoding='utf-8', errors='replace'):
        p = line.split()
        if not p:
            continue
        if p[0] == 'mtllib':
            name = None
            for m in open(os.path.join(d, ' '.join(p[1:])), encoding='utf-8', errors='replace'):
                q = m.split()
                if q and q[0] == 'newmtl':
                    name = q[1]
                elif q and q[0] == 'map_Kd':
                    mtl[name] = m.strip()[7:].strip()
        elif p[0] == 'v':
            V.append([float(x) for x in p[1:4]])
        elif p[0] == 'vt':
            VT.append([float(x) for x in p[1:3]])
        elif p[0] == 'vn':
            VN.append([float(x) for x in p[1:4]])
        elif p[0] == 'o':
            cur = p[1]
            objs.setdefault(cur, [])
        elif p[0] == 'usemtl':
            mat = p[1]
        elif p[0] == 'f':
            c = []
            for t in p[1:]:
                s = t.split('/')
                c.append((int(s[0]) - 1, int(s[1]) - 1 if len(s) > 1 and s[1] else -1,
                          int(s[2]) - 1 if len(s) > 2 and s[2] else -1))
            for k in range(1, len(c) - 1):
                objs.setdefault(cur, []).append(([c[0], c[k], c[k + 1]], mat))
    return np.array(V, float), np.array(VT, float), np.array(VN, float) if VN else None, objs, mtl


def pieces(V, faces):
    """the connected pieces of an object's faces (welded by position)"""
    par = {}

    def find(a):
        while par.setdefault(a, a) != a:
            par[a] = par[par[a]]
            a = par[a]
        return a
    key = {}
    for f, _ in faces:
        for v, _, _ in f:
            k = tuple(np.round(V[v], 4))
            if k in key:
                par[find(v)] = find(key[k])
            else:
                key[k] = v
        for v, _, _ in f[1:]:
            par[find(v)] = find(f[0][0])
    groups = {}
    for fc in faces:
        groups.setdefault(find(fc[0][0][0]), []).append(fc)
    return list(groups.values())


def texture_for(src_dir, file):
    """the picture a material names; the model's 'Fixed Textues' copy when
    there is one: its numbered sheets (Body (1), (2), (3)) are one layout,
    each material using its own region of it, and the fixed sheet is the
    regions put together"""
    stem = os.path.splitext(file)[0].split(' (')[0]
    fixed = os.path.join(src_dir, 'Fixed Textues', stem + '.png')
    return fixed if os.path.exists(fixed) else os.path.join(src_dir, file)

# ------------------------------------------------------------- the maths --


def rot_between(a, b):
    a = a / np.linalg.norm(a)
    b = b / np.linalg.norm(b)
    v = np.cross(a, b)
    c = float(np.dot(a, b))
    if c < -0.999999:
        ax = np.cross(a, [1, 0, 0])
        if np.linalg.norm(ax) < 1e-6:
            ax = np.cross(a, [0, 1, 0])
        ax /= np.linalg.norm(ax)
        return 2 * np.outer(ax, ax) - np.eye(3)
    K = np.array([[0, -v[2], v[1]], [v[2], 0, -v[0]], [-v[1], v[0], 0]])
    return np.eye(3) + K + K @ K / (1 + c)


def frame_align(d0, s0, d1, s1):
    """the rotation taking direction d0 onto d1 and the plane (d0, s0) onto
    (d1, s1); just d0 onto d1 when a plane is not well defined"""
    def basis(d, s):
        d = d / np.linalg.norm(d)
        s = s - d * np.dot(s, d)
        n = np.linalg.norm(s)
        if n < 0.25 * np.linalg.norm(s + d * 0) and n < 1e-3:
            return None
        s = s / n
        return np.stack([d, s, np.cross(d, s)], 1)
    if s0 is not None and s1 is not None:
        sin0 = np.linalg.norm(np.cross(d0 / np.linalg.norm(d0), s0 / np.linalg.norm(s0)))
        sin1 = np.linalg.norm(np.cross(d1 / np.linalg.norm(d1), s1 / np.linalg.norm(s1)))
        if sin0 > 0.35 and sin1 > 0.35:
            A, B = basis(d0, s0), basis(d1, s1)
            if A is not None and B is not None:
                return B @ A.T
    return rot_between(d0, d1)


def similarity(P, Q, W):
    """s, R, t minimising sum W |s R P + t - Q|^2 (no mirror)"""
    W = W / W.sum()
    mp, mq = (P * W[:, None]).sum(0), (Q * W[:, None]).sum(0)
    X, Y = P - mp, Q - mq
    C = (Y * W[:, None]).T @ X
    U, S, Vt = np.linalg.svd(C)
    D = np.eye(3)
    if np.linalg.det(U @ Vt) < 0:
        D[2, 2] = -1
    R = U @ D @ Vt
    s = np.trace(np.diag(S) @ D) / (W * (X ** 2).sum(1)).sum()
    return s, R, mq - s * R @ mp


def roty(a):
    c, s = math.cos(a), math.sin(a)
    return np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]])

# ---------------------------------------------------------------- the rig --


class Rig:
    def __init__(self, path):
        d = json.load(open(path))
        self.names = d['names']
        self.parent = d['parent']
        self.idx = {n: i for i, n in enumerate(self.names)}
        self.counted = d['counted']
        self.nblocks = len(d['blocks'])
        self.R = np.array([np.array(p['R']).reshape(3, 3) for p in d['pose']])
        self.T = np.array([p['T'] for p in d['pose']])
        self.verts = np.array(d['vertsPose']).reshape(-1, 3)
        self.strong = np.array(d['strongest'])
        # every influence of the game's skin, to copy weights from
        self.frame = d['frame']

    def J(self, name):
        return self.T[self.idx[name]]

    def centroid(self, bones):
        ids = [self.idx[b] for b in bones]
        m = np.isin(self.strong, ids)
        return self.verts[m].mean(0)

    def to_local(self, b, p):
        """a world point in bone b's space (world = local R + T, row vectors)"""
        return (p - self.T[b]) @ self.R[b].T

    def dir_local(self, b, n):
        return n @ self.R[b].T


# ------------------------------------------------------------- the fitting --


def closest_joint(A, B, k=6):
    """where two pieces meet: the mean of the k closest vertex pairs"""
    d = np.linalg.norm(A[:, None, :] - B[None, :, :], axis=2)
    idx = np.dstack(np.unravel_index(np.argsort(d, axis=None)[:k], d.shape))[0]
    return np.mean([(A[i] + B[j]) / 2 for i, j in idx], axis=0)


def far_end(P, joint, frac=0.25):
    """the end of a piece away from a joint: the mean of its farthest share"""
    d = np.linalg.norm(P - joint, axis=1)
    n = max(3, int(len(P) * frac))
    return P[np.argsort(d)[-n:]].mean(0)


def fit(preset_name, rig_path, src_dir, out_dir, log=print):
    pr = PRESETS[preset_name]
    rig = Rig(rig_path)
    V, VT, VN, objs, mtl = read_obj(os.path.join(src_dir, pr['obj']))

    # the pieces and their roles
    plist = []                              # dicts: obj, faces, verts, role
    for oname, faces in objs.items():
        spec = pr['parts'].get(oname)
        if spec is None:
            raise SystemExit('no role for object ' + oname)
        for fs in pieces(V, faces):
            vids = sorted({v for f, _ in fs for v, _, _ in f})
            c = V[vids].mean(0)
            role = spec
            if isinstance(spec, list):
                role = next(r for y, r in spec if c[1] >= y)
            plist.append({'obj': oname, 'faces': fs, 'vids': vids, 'role': role, 'c': c})

    # --- G, first guess: height, then the turn about Y that lays the model
    # over the posed fighter best (both ways round the nearest-point distance)
    allv = V[sorted({v for p in plist for v in p['vids']})]
    gv = rig.verts
    s0 = (gv[:, 1].max() - gv[:, 1].min()) / (allv[:, 1].max() - allv[:, 1].min())
    best = None
    for deg in range(0, 360, 3):
        R = roty(math.radians(deg))
        P = s0 * allv @ R.T
        P += np.array([gv[:, 0].mean() - P[:, 0].mean(), gv[:, 1].min() - P[:, 1].min(),
                       gv[:, 2].mean() - P[:, 2].mean()])
        d = np.linalg.norm(P[:, None, :] - gv[None, ::2, :], axis=2)
        e = d.min(1).mean() + d.min(0).mean()
        if best is None or e < best[0]:
            best = (e, deg, R, P[0] - s0 * R @ allv[0])
    _, deg, R, t = best
    s = s0
    log('%s: first fit turned %d deg, scale %.3f, misfit %.2f' % (preset_name, deg, s, best[0]))

    def G(p):
        return s * (p @ R.T) + t

    # --- each limb piece's side, then the joints, then G again on the joints
    def assign_sides():
        """left or right: the two pieces nearest the body (upper arms,
        thighs) by which lies more to the fighter's left; each further piece
        takes the side of the piece above it that it touches"""
        for p in plist:
            p['side'] = ''
        for roots in (('upperarm',), ('thigh', 'knee')):
            rs = [p for p in plist if p['role'] in roots]
            jl, jr = (rig.J('upperarm.L'), rig.J('upperarm.R')) if roots[0] == 'upperarm'                 else (rig.J('thigh.L'), rig.J('thigh.R'))
            left = (jl - jr) / np.linalg.norm(jl - jr)
            mid = np.median([np.dot(G(p['c']), left) for p in rs])
            for p in rs:
                p['side'] = '.L' if np.dot(G(p['c']), left) > mid else '.R'
        for child, parents in (('forearm', ('upperarm',)), ('hand', ('forearm',)),
                               ('thigh', ('knee',)), ('shin', ('thigh', 'knee')), ('foot', ('shin',))):
            ps = [p for p in plist if p['role'] in parents and p['side']]
            for p in plist:
                if p['role'] != child or p['side']:
                    continue
                if not ps:
                    continue
                A = V[p['vids']]
                near = min(ps, key=lambda q: np.linalg.norm(A[:, None] - V[q['vids']][None], axis=2).min())
                p['side'] = near['side']
            if child == 'shin':     # a boot under the knee piece: by the shin
                for p in plist:
                    if p['role'] == 'shin' and p['side']:
                        ps.append(p)

    def group(role, side):
        vs = [V[p['vids']] for p in plist if p['role'] == role and p['side'] == side]
        return np.concatenate(vs) if vs else None

    def joints():
        J = {}
        torso = np.concatenate([V[p['vids']] for p in plist if p['role'] in ('torso', 'hood')])
        head = group('head', '')
        J['neck'] = closest_joint(head, torso, 8)
        for sd in ('.L', '.R'):
            up, fo, ha = group('upperarm', sd), group('forearm', sd), group('hand', sd)
            th = group('thigh', sd)
            kn = group('knee', sd)
            sh, ft = group('shin', sd), group('foot', sd)
            if kn is not None:      # trousers over the knee: the knee is the
                th = kn             # piece's bend, found as its middle below
            J['elbow' + sd] = closest_joint(up, fo)
            J['wrist' + sd] = closest_joint(fo, ha)
            J['shoulder' + sd] = far_end(up, J['elbow' + sd])
            if kn is not None and group('thigh', sd) is None:
                ankle = closest_joint(np.concatenate([kn, sh]), ft)
                top = far_end(kn, ankle, 0.15)
                low_shin = sh
                # the knee: where the trouser piece is narrowest along its
                # length is not reliable on 33 faces; take the leg's
                # proportion of the fighter instead (thigh / whole leg)
                gl = np.linalg.norm(rig.J('shin' + sd) - rig.J('thigh' + sd))
                gs = np.linalg.norm(rig.J('foot' + sd) - rig.J('shin' + sd))
                J['knee' + sd] = top + (ankle - top) * gl / (gl + gs)
                J['ankle' + sd] = ankle
                J['hip' + sd] = top
            else:
                J['knee' + sd] = closest_joint(th, sh)
                J['ankle' + sd] = closest_joint(sh, ft)
                J['hip' + sd] = far_end(th, J['knee' + sd])
        return J

    GJ = {'neck': 'neck', 'shoulder': 'upperarm', 'elbow': 'forearm', 'wrist': 'hand',
          'hip': 'thigh', 'knee': 'shin', 'ankle': 'foot'}
    weight = {'neck': 3, 'shoulder': 3, 'hip': 3, 'knee': 1, 'ankle': 1, 'elbow': 0.3, 'wrist': 0.2}
    for it in range(3):
        assign_sides()
        J = joints()
        keys = sorted(J)
        P = np.array([J[k] for k in keys])
        Q = np.array([rig.J(GJ[k.split('.')[0]] + ('.' + k.split('.')[1] if '.' in k else '')) for k in keys])
        Wt = np.array([weight[k.split('.')[0]] for k in keys], float)
        s, R, t = similarity(P, Q, Wt)
        err = np.linalg.norm((s * P @ R.T + t) - Q, axis=1)
        log('  joints fit %d: scale %.3f, misfits %s' % (it, s, ' '.join('%s=%.1f' % (k, e) for k, e in zip(keys, err))))

    # --- each bone's placement M_b(v) = A_b v + c_b (stance space)
    Gm = s * R
    place = {}

    def set_place(bone, A, c):
        place[rig.idx[bone]] = (A, c)

    for b in rig.names:
        set_place(b, Gm, t)

    def seg(bone, a0, a1, g0, g1, s_obj=None, s_game=None, stretch=True):
        d0 = G(a1) - G(a0)
        d1 = g1 - g0
        Rb = frame_align(d0, s_obj, d1, s_game)
        k = np.linalg.norm(d1) / np.linalg.norm(d0) if stretch else 1.0
        k = min(1.45, max(0.7, k))
        u = d0 / np.linalg.norm(d0)
        S = np.eye(3) + (k - 1) * np.outer(u, u)          # along the piece
        A = Rb @ S @ Gm
        c = g0 - A @ a0
        set_place(bone, A, c)
        return Rb, k

    stretches = {}
    for sd in ('.L', '.R'):
        sh, el, wr = J['shoulder' + sd], J['elbow' + sd], J['wrist' + sd]
        # the torso's shoulder (what the game's skin gives the clavicle)
        # carried onto the fighter's shoulder joint, where the arm turns:
        # with G alone the arm, on its joint, came off the jacket (Mary)
        set_place('clavicle' + sd, Gm, t + (rig.J('upperarm' + sd) - G(sh)))
        gs, ge, gw = rig.J('upperarm' + sd), rig.J('forearm' + sd), rig.J('hand' + sd)
        _, stretches['upperarm' + sd] = seg('upperarm' + sd, sh, el, gs, ge, G(wr) - G(el), gw - ge)
        Rf, stretches['forearm' + sd] = seg('forearm' + sd, el, wr, ge, gw, G(sh) - G(el), gs - ge)
        hc = group('hand', sd).mean(0)
        fingers = [n for n in rig.names if n.startswith('finger') and n.endswith(sd)]
        gh = rig.centroid(['hand' + sd] + fingers)
        seg('hand' + sd, wr, hc, gw, gh, G(el) - G(wr), ge - gw, stretch=False)
        for fn in fingers:
            place[rig.idx[fn]] = place[rig.idx['hand' + sd]]
        hp, kn, an = J['hip' + sd], J['knee' + sd], J['ankle' + sd]
        gh_, gk, ga = rig.J('thigh' + sd), rig.J('shin' + sd), rig.J('foot' + sd)
        _, stretches['thigh' + sd] = seg('thigh' + sd, hp, kn, gh_, gk, G(an) - G(kn), ga - gk)
        _, stretches['shin' + sd] = seg('shin' + sd, kn, an, gk, ga, G(hp) - G(kn), gh_ - gk)
        # the foot as the model stands on it (flat, its own turn), its ankle
        # on the fighter's: turned onto the foot bone it bent off the floor
        # (Mary: "pies deformes")
        set_place('foot' + sd, Gm, ga - Gm @ an)
        place[rig.idx['toe' + sd]] = place[rig.idx['foot' + sd]]
    # the head keeps the model's own turn on the body (G): turned to the
    # fighter's head it parted from the hood and the collar around it (Mary
    # saw the face cut by the hood): head and torso stay as the model has them
    set_place('head', Gm, t)
    log('  stretch along the bones: ' + ' '.join('%s=%.2f' % kv for kv in sorted(stretches.items())))

    # --- the game's skin weights where a piece takes them from the mesh
    gw_bones, gw_w = game_influences(rig)

    def weights_from_game(p_stance, allowed):
        ids = [rig.idx[b] for b in allowed]
        d = np.linalg.norm(rig.verts - p_stance, axis=1)
        # the nearest game vertices that carry a bone of the set
        has = np.array([any(b in ids for b in gw_bones[i]) for i in range(len(d))])
        order = [i for i in np.argsort(d) if has[i]]
        acc = {}
        got = 0
        for vi in order[:40]:
            ws = {b: w for b, w in zip(gw_bones[vi], gw_w[vi]) if b in ids}
            if not ws:
                continue
            tot = sum(ws.values())
            k = 1.0 / (d[vi] + 1.0)
            for b, w in ws.items():
                acc[b] = acc.get(b, 0) + k * w / tot
            got += 1
            if got >= 4:
                break
        if not acc:
            return [(rig.idx[allowed[0]], 1.0)]
        l = sorted(acc.items(), key=lambda x: -x[1])[:4]
        l = [(b, w) for b, w in l if w > 0.08 * l[0][1]]
        tot = sum(w for _, w in l)
        return [(b, w / tot) for b, w in l]

    # --- the vertices: one per OBJ vertex and piece, each with its weights
    out_v = []          # (influences [(bone, local p, local n, w)])
    tris = []           # (material key, [(vertex, u, v)] x3)
    for p in plist:
        role, sd = p['role'], p['side']
        vmap = {}
        # per-vertex normals for the piece from the file (else the faces')
        nsum = {}
        for f, _ in p['faces']:
            a, b, c = (V[x[0]] for x in f)
            fn = np.cross(b - a, c - a)
            for v, _, vn in f:
                n = VN[vn] if VN is not None and vn >= 0 else fn
                nsum[v] = nsum.get(v, 0) + n / (np.linalg.norm(n) or 1)
        for v in p['vids']:
            x = V[v]
            n = nsum[v] / (np.linalg.norm(nsum[v]) or 1)
            if role in ('upperarm', 'forearm', 'hand', 'thigh', 'shin', 'foot'):
                inf = [(rig.idx[role + sd], 1.0)]
            elif role == 'head':
                inf = [(rig.idx['head'], 1.0)]
            elif role == 'knee':
                # along the leg: thigh above the knee, shin below, blended
                # over a fifth of the thigh's length
                hp, kn, an = J['hip' + sd], J['knee' + sd], J['ankle' + sd]
                ax = (an - hp) / np.linalg.norm(an - hp)
                tpos = np.dot(x - kn, ax) / (0.2 * np.linalg.norm(kn - hp))
                ws = min(1.0, max(0.0, 0.5 + 0.5 * tpos))
                inf = [(rig.idx['thigh' + sd], 1 - ws), (rig.idx['shin' + sd], ws)]
                inf = [(b, w) for b, w in inf if w > 1e-3]
            else:
                inf = weights_from_game(G(x), SETS[role])
            ent = []
            for b, w in inf:
                A, c = place[b]
                ps = A @ x + c
                ns = A @ n
                ns /= np.linalg.norm(ns) or 1
                ent.append((b, rig.to_local(b, ps), rig.dir_local(b, ns), w))
            vmap[v] = len(out_v)
            out_v.append(ent)
        for f, mat in p['faces']:
            tex = texture_for(src_dir, mtl[mat])
            tris.append((tex, [(vmap[v], VT[vt][0], 1 - VT[vt][1]) for v, vt, _ in f]))

    # --- the textures: one part each, in a fixed order
    texs = sorted({t for t, _ in tris}, key=lambda s: os.path.basename(s).lower())
    tris.sort(key=lambda x: texs.index(x[0]))
    model = pr['model']
    os.makedirs(out_dir, exist_ok=True)
    mats = ['# block first count alpha texture texture2 (tools/mods/obj_rigid_skin.py)',
            '# low-poly: SMOOTH MODELS smooths it, parts and all (runtime/skin_mats.c)',
            'smooth']
    first = 0
    for i, tx in enumerate(texs):
        n = sum(1 for t, _ in tris if t == tx)
        stem = '%s_M%d' % (model, i + 1)
        img = Image.open(tx).convert('RGBA')
        img.save(os.path.join(out_dir, stem + '.png'))
        c2 = colour2(img)
        c2.save(os.path.join(out_dir, stem + '_C2.png'))
        ice_picture(img).save(os.path.join(out_dir, stem + '_ICE.png'))
        alpha = int(np.asarray(img)[..., 3].min() < 250)
        mats.append('0 %d %d %d %s.png %s_C2.png' % (first, n, alpha, stem, stem))
        log('  part %d: %s, %d triangles%s' % (i + 1, os.path.basename(tx), n, ', see-through' if alpha else ''))
        first += n
    write_skin(os.path.join(out_dir, model + '.skin'), out_v, [t for _, t in tris], rig)
    open(os.path.join(out_dir, model + '.skin.mats'), 'w', newline='\n').write('\n'.join(mats) + '\n')
    log('  %d vertices, %d triangles, %d textures' % (len(out_v), len(tris), len(texs)))
    title = preset_name.title().replace('Mk4', 'MK4')
    ini = ['name=Noob Saibot %s' % title, 'type=skin', 'skin=%s' % preset_name,
           'character=NOOBSAIBOT', 'model=%s.skin' % model, 'author=MaryNCRT', 'version=1.0',
           'category=skin',
           'description=Noob Saibot %s: a low-poly outfit that adds beside the original, picked with '
           'the SKIN box. %d textures, each on its own part; COLOR 2 is made from Noob Saibot\'s own second '
           'colour. SMOOTH MODELS rounds it. Needs UMK3 PC 0.7.11 or newer.' % (title, len(texs))]
    open(os.path.join(out_dir, 'mod.ini'), 'w', newline='\n').write('\n'.join(ini) + '\n')
    return {'verts': len(out_v), 'tris': len(tris), 'textures': len(texs)}


def game_influences(rig):
    """the game's own skin weights per vertex, read back from the dump"""
    d = json.load(open(rig_path_global))
    return d['infB'], d['infW']


def write_skin(path, verts, tris, rig):
    """the .skin layout the game reads (docs/formats/SKIN-FORMAT.md; the
    launcher's fbxin.js writeSkin): int blocks; per block int verts, int
    tris, per vertex 4 bone bytes, 4 uint16 weights (/65536), 4 weighted
    positions and 4 weighted normals in the bones' spaces, per triangle
    corner its UV, then the corners' vertex indices. A fighter with two
    blocks gets an empty second one (one invisible triangle)."""
    blocks = [(verts, tris)]
    while len(blocks) < rig.nblocks:
        root = rig.idx[rig.names[0]]
        blocks.append(([[(root, np.zeros(3), np.array([0, 1.0, 0]), 1.0)]], [[(0, 0, 0)] * 3]))
    out = bytearray()
    if rig.counted:
        out += struct.pack('<i', len(blocks))
    for vs, ts in blocks:
        if len(vs) > 65535:
            raise SystemExit('too many vertices')
        out += struct.pack('<ii', len(vs), len(ts))
        infl = []
        for ent in vs:
            l = sorted(ent, key=lambda e: -e[3])[:4]
            tot = sum(e[3] for e in l)
            infl.append([(b, lp, ln, w / tot) for b, lp, ln, w in l])
        for l in infl:
            out += bytes([l[k][0] if k < len(l) else 0xff for k in range(4)])
        for l in infl:
            q = [min(65535, int(round(l[k][3] * 65536))) if k < len(l) else 0 for k in range(4)]
            out += struct.pack('<4H', *q)
        for l in infl:
            a = [l[k][1] * l[k][3] if k < len(l) else np.zeros(3) for k in range(4)]
            n = [l[k][2] * l[k][3] if k < len(l) else np.zeros(3) for k in range(4)]
            out += struct.pack('<12f', *np.concatenate(a))
            out += struct.pack('<12f', *np.concatenate(n))
        for t in ts:
            for _, u, v in t:
                out += struct.pack('<2f', u, v)
        for t in ts:
            for vi, _, _ in t:
                out += struct.pack('<H', vi)
    open(path, 'wb').write(out)

# ------------------------------------------------------------ the colours --


def colour2(img):
    """COLOR 2 from Noob Saibot's own: his NOOBSAIBOT_DIFFUSE2 is his
    DIFFUSE with every grey 1.96 times as bright (fitted on the neutral
    pixels: r, g, b = 1.964, 1.964, 1.967 x + 0.0..0.2) and the coloured
    ones (the red eyes) left alone. The same here: a pixel's greyness (low
    saturation) takes that brightening, its colour stays. Where 1.96 x would
    burn out (these sheets have bright greys his never had), the curve
    255 (1 - (1 - v/255)^1.96) takes over: the same slope at black, no clip
    at white."""
    a = np.asarray(img).astype(np.float64)
    rgb = a[..., :3]
    mx = rgb.max(-1)
    mn = rgb.min(-1)
    sat = np.where(mx > 0, (mx - mn) / np.maximum(mx, 1e-6), 0)
    k = 1.964
    lin = rgb * k
    curve = 255 * (1 - (1 - rgb / 255) ** k)
    bright = np.minimum(lin, curve)
    # greys take it fully; above 0.35 saturation a pixel keeps its colour
    g = np.clip((0.35 - sat) / 0.2, 0, 1)[..., None]
    out = rgb * (1 - g) + bright * g
    a[..., :3] = np.clip(np.round(out), 0, 255)
    return Image.fromarray(a.astype(np.uint8), 'RGBA')


def ice_picture(img):
    """the frozen look, as the launcher makes it (image.js icePicture): the
    brightness on a pale blue, transparency kept"""
    a = np.asarray(img).astype(np.float64)
    L = a[..., 0] * 0.299 + a[..., 1] * 0.587 + a[..., 2] * 0.114
    a[..., 0] = np.minimum(255, 113 + 0.55 * L)
    a[..., 1] = np.minimum(255, 205 + 0.19 * L)
    a[..., 2] = 255
    return Image.fromarray(np.round(a).astype(np.uint8), 'RGBA')


rig_path_global = None

if __name__ == '__main__':
    if len(sys.argv) != 5:
        print(__doc__)
        sys.exit(1)
    rig_path_global = sys.argv[1]
    fit(sys.argv[3].upper(), sys.argv[1], sys.argv[2], sys.argv[4])
