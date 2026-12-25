#!/usr/bin/env python3
"""gold_skin.py -- a model ripped from MK Gold (one OBJ object per bone, a
COLLADA .dae beside it with the skeleton) as an added skin for a fighter of
the UMK3 PC port: its .skin, a .mats with its one sheet, the sheet's COLOR 2
and frozen copies, and the mod.ini.

Port tooling, not in the binary. Written for the three Noob Saibot models
(Default, Alternate1, Alternate2); see docs/mods/MULTI-TEXTURE-SKINS.md.

The rips come in two poses. NoobSaibot_*.obj is MK Gold's rest pose, every
limb pointing up its bone (the knees above the hips); *_TPose_Manual.obj is the
same mesh stood in a T-pose, its .dae carrying the joints. The launcher builds
a T-pose for the game's fighter too (rig.js tPose), so the model is fitted
there, bone to bone:

  * the file's axes (Z up) are turned onto the game's (Y up, facing +Z); the
    sides are checked from the joints, not assumed;
  * one similarity transform G (scale, turn, offset) takes the model's joints
    onto the fighter's, then every limb piece is turned about its own joint
    to lie along the fighter's bone and stretched to its length (0.8..1.25);
  * the .dae's weights are respected: each object is ONE bone with weight 1
    (upper arm, forearm, hand, thigh, shin, head); the foot takes the
    original's foot and toe weights, the game's foot bending at the toe. The game's torso is
    five bones where MK Gold's is one, so the torso, the pelvis and the
    loincloth take the weights of the fighter's own mesh where they lie,
    limited to the bones of that part (obj_rigid_skin.SETS): a rigid torso on
    one of the five would open at the waist when Noob bends.

    python tools/mods/gold_skin.py rig.json "<mk gold dir>" MK4 <mod dir> [--keep-tpose]

--keep-tpose builds on the launcher's T-pose as it stands (the ninjas'
T-pose is Mary's since 2026-12-18), not turned onto MK Gold's first.

rig.json is tools/mods/fighter_dump.mjs's dump (it carries vertsT, the
fighter's mesh in the T-pose).
"""
import json
import os
import sys
import xml.etree.ElementTree as ET

import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from obj_rigid_skin import (SETS, read_obj, rot_between, similarity,  # noqa: E402
                            write_skin, colour2, ice_picture)

PRESETS = {
    # MK4's head looked up and squashed seen from below, and its neck was
    # narrow (Mary): leaned 12 deg forward, the neck widened by a quarter
    'MK4': {'dir': 'noob 1', 'stem': 'NoobSaibot_Default', 'model': 'NOOBSAIBOT_MK4',
            'head_pitch': 12.0, 'neck_widen': 1.25, 'neck_seal': (-7.0, 1.0), 'flat': ('extra_pelvis',)},
    # LIGHT BLACK's bare muscled shoulders rose with the clavicles as the
    # stance hunches them (Mary): its torso takes half their weight
    'LIGHT BLACK': {'dir': 'Noob 2', 'stem': 'NoobSaibot_Alternate1', 'model': 'NOOBSAIBOT_LIGHTBLACK',
                    'clavicle': 0.5, 'foot_like': 'MK4', 'neck_follows_head': True,
                    'head_pitch': 22.0, 'seam_weld': 5.0, 'neck_seal': (-7.0, 1.0),
                    # its pieces parted at the shoulders in the moves and its
                    # front foot was a wedge (Mary, 2026-12-12): the arms'
                    # tops go further with the torso, and the boots take
                    # MK4's shape (the same mesh) under their own picture
                    'top_blend': {'upperarm': (0.9, 0.5)},
                    'mesh_like': ('MK4', ('foot_L', 'foot_R'))},
    # WHITE HOOD keeps its head as first fitted, bowed 24 deg as in MK Gold's
    # stance (Mary's picture)
    'WHITE HOOD': {'dir': 'Noob 3', 'stem': 'NoobSaibot_Alternate2', 'model': 'NOOBSAIBOT_WHITEHOOD',
                   'head_world': True, 'head_pitch': 24.0, 'neck_seal': (-4.0, 4.0)},
}

LIMBS = ('upperarm', 'forearm', 'hand', 'thigh', 'shin', 'foot')
CHILD = {'upperarm': 'forearm', 'forearm': 'hand', 'thigh': 'shin', 'shin': 'foot'}
# what the rip's objects that are not a limb or the head are
ROLE = {'torso': 'torso', 'pelvis': 'hips', 'extra_pelvis': 'cloth'}
NS = {'c': 'http://www.collada.org/2005/11/COLLADASchema'}


def to_game(p):
    """the file's Z-up axes onto the game's Y-up: (x, y, z) -> (x, z, -y), a
    turn (no mirror). The rip then faces +Z like the game's fighter (its face
    ahead of the head joint) with its _L on +X, the game's .L. (A first try
    judged the front by the feet of the rest pose, where the legs point up,
    and turned the model round: Mary saw it backwards, knees bent the wrong
    way.)"""
    p = np.asarray(p, float)
    return np.stack([p[..., 0], p[..., 2], -p[..., 1]], -1)


def dae_joints(path):
    """the skeleton's joints, world positions in the game's axes"""
    root = ET.parse(path).getroot()
    out = {}

    def walk(n, M):
        for ch in n.findall('c:node', NS):
            m = ch.find('c:matrix', NS)
            L = np.array([float(x) for x in m.text.split()]).reshape(4, 4) if m is not None else np.eye(4)
            W = M @ L
            if ch.get('type') == 'JOINT':
                out[ch.get('name')] = to_game(W[:3, 3])
            walk(ch, W)
    for vs in root.findall('.//c:visual_scene', NS):
        walk(vs, np.eye(4))
    return out


class TRig:
    """the fighter in the launcher's T-pose: bones' R, T and the mesh"""

    def __init__(self, path):
        d = json.load(open(path))
        if not d.get('tpose') or not d.get('vertsT'):
            raise SystemExit('the dump has no T-pose (fighter_dump.mjs, vertsT)')
        self.names = d['names']
        self.idx = {n: i for i, n in enumerate(self.names)}
        self.parent = d['parent']
        self.counted = d['counted']
        self.nblocks = len(d['blocks'])
        self.R = np.array([np.array(p['R']).reshape(3, 3) for p in d['tpose']])
        self.T = np.array([p['T'] for p in d['tpose']])
        self.verts = np.array(d['vertsT']).reshape(-1, 3)
        self.infB, self.infW = d['infB'], d['infW']
        self.strong = np.array(d['strongest'])

    def J(self, name):
        return self.T[self.idx[name]]

    def centroid(self, bones):
        m = np.isin(self.strong, [self.idx[b] for b in bones])
        return self.verts[m].mean(0)

    def to_local(self, b, p):
        return (p - self.T[b]) @ self.R[b].T

    def dir_local(self, b, n):
        return n @ self.R[b].T


def euler(ax, ay, az):
    cx, sx, cy, sy, cz, sz = np.cos(ax), np.sin(ax), np.cos(ay), np.sin(ay), np.cos(az), np.sin(az)
    X = np.array([[1, 0, 0], [0, cx, -sx], [0, sx, cx]])
    Y = np.array([[cy, 0, sy], [0, 1, 0], [-sy, 0, cy]])
    Z = np.array([[cz, -sz, 0], [sz, cz, 0], [0, 0, 1]])
    return Y @ Z @ X


def seat_turn(P, B, piv, span=36, step=6):
    """the turn about piv (within span degrees each way) that lays the
    points P over B best: the mean nearest distance both ways, searched on a
    grid and then on finer ones"""
    def cost(Rm):
        X = (P - piv) @ Rm.T + piv
        d = np.linalg.norm(X[::2, None] - B[None], axis=2)
        return d.min(1).mean() + d.min(0).mean()
    best = (cost(np.eye(3)), (0.0, 0.0, 0.0))
    before = best[0]
    centre = np.zeros(3)
    while step >= 0.5:
        r = np.arange(-span, span + 1e-6, step)
        for ax in r:
            for ay in r:
                for az in r:
                    a = centre + np.radians([ax, ay, az])
                    c = cost(euler(*a))
                    if c < best[0]:
                        best = (c, tuple(a))
        centre = np.array(best[1])
        span, step = step, step / 3
    return euler(*best[1]), before, best[0]


def surface_dist(Q, X, T):
    """each point of Q's distance to the nearest of the triangles T (rows of
    three vertex numbers into X)"""
    best = np.full(len(Q), 1e9)
    T = np.asarray(T)
    for k in range(0, len(T), 256):
        a, b, c = (X[T[k:k + 256, i]][None] for i in range(3))
        q = Q[:, None]
        ab, ac, ap = b - a, c - a, q - a
        d00, d01, d11 = (ab * ab).sum(-1), (ab * ac).sum(-1), (ac * ac).sum(-1)
        d20, d21 = (ap * ab).sum(-1), (ap * ac).sum(-1)
        den = d00 * d11 - d01 * d01 + 1e-12
        v = (d11 * d20 - d01 * d21) / den
        w = (d00 * d21 - d01 * d20) / den
        inside = (v >= 0) & (w >= 0) & (v + w <= 1)
        proj = a + v[..., None] * ab + w[..., None] * ac
        dist = np.where(inside, np.linalg.norm(q - proj, axis=-1), 1e9)
        for P0, P1 in ((a, b), (b, c), (c, a)):
            e = P1 - P0
            t = np.clip(((q - P0) * e).sum(-1) / ((e * e).sum(-1) + 1e-12), 0, 1)
            dist = np.minimum(dist, np.linalg.norm(q - (P0 + t[..., None] * e), axis=-1))
        best = np.minimum(best, dist.min(1))
    return best


def split_name(o):
    """'upperarm_L' -> ('upperarm', '_L'); 'extra_hand_R' -> ('hand', '_R')"""
    base, sd = o, ''
    if o[-2:] in ('_L', '_R'):
        base, sd = o[:-2], o[-2:]
    if base.startswith('extra_') and base[6:] in LIMBS:
        base = base[6:]
    return base, sd


def fit(preset_name, rig_path, src_dir, out_dir, log=print, smooth=True, keep_tpose=False):
    pr = PRESETS[preset_name]
    rig = TRig(rig_path)
    base = os.path.join(src_dir, pr['dir'], pr['stem'] + '_TPose_Manual')
    V, VT, VN, objs, mtl = read_obj(base + '.obj')
    V = to_game(V)
    J = dae_joints(base + '.dae')
    ml_ = pr.get('mesh_like')
    if os.environ.get('GOLD_MESH_LIKE'):        # 'MK4:foot_L,foot_R' to try
        k_, o_ = os.environ['GOLD_MESH_LIKE'].split(':')
        ml_ = (k_, tuple(o_.split(',')))
    if ml_:
        # pieces shaped as another rip's: MK Gold's LIGHT BLACK boot is MK4's
        # mesh, the same faces on the same vertex numbers, but bent into a
        # wedge with a straight heel and a flat pointed toe (Mary: the front
        # foot looks awful). Its own pictures and UVs stay; the vertices take
        # the other rip's places, kept on this rip's joint
        lk = PRESETS[ml_[0]]
        lb_ = os.path.join(src_dir, lk['dir'], lk['stem'] + '_TPose_Manual')
        V2, _, _, objs2, _ = read_obj(lb_ + '.obj')
        V2 = to_game(V2)
        J2 = dae_joints(lb_ + '.dae')
        for o_ in ml_[1]:
            f1 = [tuple(v for v, _, _ in f) for f, _ in objs[o_]]
            f2 = [tuple(v for v, _, _ in f) for f, _ in objs2[o_]]
            i1 = sorted({v for f in f1 for v in f})
            i2 = sorted({v for f in f2 for v in f})
            m_ = dict(zip(i1, i2))
            if len(i1) != len(i2) or any(tuple(m_[v] for v in a) != b for a, b in zip(f1, f2)):
                log("  %s: not the same mesh as %s's, kept" % (o_, ml_[0]))
                continue
            for a, b in m_.items():
                V[a] = V2[b] + (J[o_] - J2[o_])
            log("  %s: shaped as %s's" % (o_, ml_[0]))

    # the rip's side names onto the game's: whichever of .L/.R its _L lies on
    gl = rig.J('upperarm.L')[0] > rig.J('upperarm.R')[0]
    ml = J['upperarm_L'][0] > J['upperarm_R'][0]
    side = {'_L': '.L', '_R': '.R'} if gl == ml else {'_L': '.R', '_R': '.L'}
    log('%s: the rip\'s _L is the game\'s %s' % (preset_name, side['_L']))

    def gname(b, sd):
        return b + (side[sd] if sd else '')

    # --- G on the joints both skeletons have
    pairs = [('head', 'head', 2.0)]
    for sd in ('_L', '_R'):
        for b, w in (('upperarm', 3), ('forearm', 1), ('hand', 0.5), ('thigh', 3), ('shin', 1), ('foot', 1)):
            pairs.append((b + sd, gname(b, sd), w))
    P = np.array([J[a] for a, _, _ in pairs])
    Q = np.array([rig.J(g) for _, g, _ in pairs])
    s, R, t = similarity(P, Q, np.array([w for _, _, w in pairs], float))
    Gm = s * R
    err = np.linalg.norm(P @ Gm.T + t - Q, axis=1)
    log('  G: scale %.2f, joint misfits %s' % (s, ' '.join('%s=%.1f' % (a, e) for (a, _, _), e in zip(pairs, err))))

    def G(p):
        return p @ Gm.T + t

    # --- the fighter's T-pose rebuilt on MK Gold's (Mary: the launcher's
    # T-pose of the ninjas has the head, hands and feet badly set; MK Gold's
    # is the reference). Each bone of the fighter is turned about its joint:
    # the clavicles, arms and legs to run the way MK Gold's do, the head, the
    # hands and the feet until the fighter's own piece covers MK Gold's.
    # The game's vertices go with their strongest bone.
    kids_of = {i: [] for i in range(len(rig.names))}
    for i, pa in enumerate(rig.parent):
        if pa >= 0:
            kids_of[pa].append(i)

    def subtree(i):
        out = [i]
        for c in kids_of[i]:
            out += subtree(c)
        return out
    sb = np.maximum(rig.strong, 0)
    loc = np.einsum('vj,vkj->vk', rig.verts - rig.T[sb], rig.R[sb])

    def game_verts():
        return np.einsum('vj,vjk->vk', loc, rig.R[sb]) + rig.T[sb]

    def turn(bone, Rc):
        """bone and all under it turned by Rc (column vectors) about its joint"""
        i = rig.idx[bone]
        piv = rig.T[i].copy()
        for d in subtree(i):
            rig.R[d] = rig.R[d] @ Rc.T
            rig.T[d] = (rig.T[d] - piv) @ Rc.T + piv

    def ang(Rc):
        return np.degrees(np.arccos(np.clip((np.trace(Rc) - 1) / 2, -1, 1)))

    # the reference for the fix is always MK Gold's Noob of the MK4 skin
    # (Mary): the three rips share one skeleton, and the hood of WHITE HOOD
    # is not a head's shape -- seated on the game's head it turned 90 deg
    rbase = os.path.join(src_dir, PRESETS['MK4']['dir'], PRESETS['MK4']['stem'] + '_TPose_Manual')
    if rbase == base:
        RV, robjs = V, objs
    else:
        RV, _, _, robjs, _ = read_obj(rbase + '.obj')
        RV = to_game(RV)

    def piece(oname):
        ids = sorted({v for f, _ in robjs[oname] for v, _, _ in f})
        return RV[ids]

    fixes = []
    head_turns = []     # (bone, turn) the neck and head took, for <model>.skin.tpose
    # keep_tpose (2026-12-18): the launcher's T-pose of the ninjas is now
    # Mary's own (rig.js tPose, ninja_tpose.js), close to MK Gold's rips;
    # the skins are built on it as it stands, the fighter's bones not turned
    # onto MK Gold's, so the viewer shows each skin in the pose it was
    # fitted in. The neck and head still turn (below), and the hands' and
    # feet's pieces onto the fighter's own
    if not keep_tpose:
        for sd in ('_L', '_R'):
            g = side[sd]
            # the clavicle to MK Gold's shoulder, then each segment along MK's
            d = G(J['upperarm' + sd]) - rig.J('clavicle' + g)
            Rc = rot_between(rig.J('upperarm' + g) - rig.J('clavicle' + g), d)
            turn('clavicle' + g, Rc)
            fixes.append(('clavicle' + g, ang(Rc)))
            for bb, ch in CHILD.items():
                Rc = rot_between(rig.J(ch + g) - rig.J(bb + g), Gm @ (J[ch + sd] - J[bb + sd]))
                turn(bb + g, Rc)
                fixes.append((bb + g, ang(Rc)))
    # the neck and head turn onto MK Gold's head with keep_tpose too: built
    # on the launcher's head, MK's head sat 30 deg bowed and parted from its
    # neck in the moves (Mary: the heads lower than before, holes at the
    # neck). Their pieces keep the fit the skins first had
    # the head, hands and feet: the fighter's piece onto MK Gold's, MK's put
    # with its joint on the fighter's
    # the head first by the neck: the game's head joint sits 11 units behind
    # its neck, so turning the head alone left it too far back (Mary). The
    # neck turns until the fighter's head covers MK Gold's where the model
    # has it on its torso (G), then the head itself
    neck = rig.names[rig.parent[rig.idx['head']]]
    gv = game_verts()[rig.strong == rig.idx['head']]
    Rc, before, after = seat_turn(gv, G(piece('head')), rig.J(neck), span=60, step=10)
    turn(neck, Rc)
    head_turns.append((neck, Rc))
    fixes.append(('%s (%.1f->%.1f)' % (neck, before, after), ang(Rc)))
    # then where it sits over the shoulders as MK Gold's does: the head's
    # middle at the same place from the shoulders' middle (Mary: still too
    # far back)
    gv = game_verts()[rig.strong == rig.idx['head']]
    sh = (rig.J('upperarm.L') + rig.J('upperarm.R')) / 2
    mk_sh = G((J['upperarm_L'] + J['upperarm_R']) / 2)
    want = sh + (G(piece('head')).mean(0) - mk_sh)
    Rc = rot_between(gv.mean(0) - rig.J(neck), want - rig.J(neck))
    turn(neck, Rc)
    head_turns.append((neck, Rc))
    fixes.append(('%s over the shoulders' % neck, ang(Rc)))
    gv = game_verts()[rig.strong == rig.idx['head']]
    Rc, before, after = seat_turn(gv, G(piece('head')) - G(piece('head')).mean(0) + gv.mean(0),
                                  rig.J('head'), span=30, step=5)
    turn('head', Rc)
    head_turns.append(('head', Rc))
    fixes.append(('head (%.1f->%.1f)' % (before, after), ang(Rc)))
    seats = []
    piece_turn = {}
    sole_dy = {}
    ankle_fix = {}
    for sd in ('_L', '_R'):
        g = side[sd]
        seats.append(('hand' + sd, 'hand' + g, ['hand' + g] + [n for n in rig.names if n.startswith('finger') and n.endswith(g)]))
        seats.append(('foot' + sd, 'foot' + g, ['foot' + g, 'toe' + g]))
    for oname, bone, gb in seats:
        mk = piece(oname) @ Gm.T + (rig.J(bone) - Gm @ J[oname])
        gv = game_verts()[np.isin(rig.strong, [rig.idx[x] for x in gb])]
        if bone.startswith('foot'):
            # the foot laid on what lies under the ankle only (the ankle's
            # own verts pulled the turn about); LIGHT BLACK's left foot was
            # tipped 42 deg where the same foot on the other skins took 22
            ay = rig.J(bone)[1] + 1.0
            if pr.get('foot_like') and not os.environ.get('GOLD_NO_FOOT_LIKE'):
                # LIGHT BLACK's feet are MK4's, every vertex 2 cm over, and
                # laid by themselves they took another turn (42 deg against
                # 22): laid as MK4's are
                lk = PRESETS[pr['foot_like']]
                lb_ = os.path.join(src_dir, lk['dir'], lk['stem'] + '_TPose_Manual')
                V2, _, _, objs2, _ = read_obj(lb_ + '.obj')
                V2 = to_game(V2)
                J2 = dae_joints(lb_ + '.dae')
                ids2 = sorted({v for f, _ in objs2[oname] for v, _, _ in f})
                mk = V2[ids2] @ Gm.T + (rig.J(bone) - Gm @ J2[oname])
            gv_, mk_ = gv[gv[:, 1] < ay], mk[mk[:, 1] < ay]
            Rc, before, after = seat_turn(gv_, mk_, rig.J(bone), span=60, step=10)
        else:
            Rc, before, after = seat_turn(gv, mk, rig.J(bone), span=60, step=10)
        # the bone is not turned: whatever turn the T-pose gives it, the
        # fighter's frames carry it into every pose, and the feet stood
        # tilted 22-29 deg off the floor (Mary: strange feet on the ground).
        # MK Gold's piece turns instead, onto the fighter's own (below)
        if bone.startswith('foot'):
            upv = np.array([0, 1.0, 0])
            tilt = np.degrees(np.arccos(np.clip(np.dot(Rc @ upv, upv), -1, 1)))
            log('  %s piece: tilt %.0f deg of its %.0f' % (bone, tilt, ang(Rc)))
        piece_turn[bone] = Rc
        fixes.append(('%s piece (%.1f->%.1f)' % (bone, before, after), ang(Rc)))
    rig.verts = game_verts()
    if os.environ.get('GOLD_HEAD_OUT'):
        np.savez(os.environ['GOLD_HEAD_OUT'], game=rig.verts[rig.strong == rig.idx['head']],
                 mk=G(piece('head')), hj=rig.J('head'), nj=rig.J(neck))
    if os.environ.get('GOLD_TPOSE_OUT'):        # the fixed T-pose, to look at
        json.dump([{'R': list(rig.R[i].ravel()), 'T': list(rig.T[i])} for i in range(len(rig.names))],
                  open(os.environ['GOLD_TPOSE_OUT'], 'w'))
    log('  T-pose fixed on MK Gold\'s, turns in degrees: ' + ' '.join('%s=%.0f' % kv for kv in fixes))

    # --- each bone's placement M_b(v) = A_b v + c_b in the fixed T-pose: the
    # model as it stands (G), each limb piece moved so its joint is on the
    # fighter's and stretched along its bone to the fighter's length
    place = {i: (Gm, t) for i in range(len(rig.names))}

    def set_place(bone, A, c):
        place[rig.idx[bone]] = (A, c)

    stretches = {}
    turns_on = {}
    for sd in ('_L', '_R'):
        g = side[sd]
        # (the clavicle stays on G: the T-pose is fixed on MK Gold's, and
        # moving it to meet the arm raised the shoulder -- Mary)
        for bb, ch in CHILD.items():
            a0, a1 = J[bb + sd], J[ch + sd]
            g0, g1 = rig.J(bb + g), rig.J(ch + g)
            d0 = Gm @ (a1 - a0)
            k = min(1.25, max(0.8, np.linalg.norm(g1 - g0) / np.linalg.norm(d0)))
            u = d0 / np.linalg.norm(d0)
            A = (np.eye(3) + (k - 1) * np.outer(u, u)) @ Gm
            if bb == 'upperarm':
                # the upper arm keeps its shoulder where MK Gold has it (the
                # fighter's shoulder joint is about 5 units further out, and
                # carried there the arm rose over the shoulder pad -- Mary),
                # turned and stretched to reach the fighter's elbow
                s0 = G(a0)
                Rr = rot_between(Gm @ (a1 - a0), g1 - s0)
                k = min(1.25, max(0.8, np.linalg.norm(g1 - s0) / np.linalg.norm(d0)))
                u = (g1 - s0) / np.linalg.norm(g1 - s0)
                A = (np.eye(3) + (k - 1) * np.outer(u, u)) @ Rr @ Gm
                set_place(bb + g, A, s0 - A @ a0)
                stretches[bb + g] = k
                continue
            if keep_tpose:
                # the fighter's limbs are not turned onto MK Gold's (keep_tpose):
                # MK's piece turns onto the fighter's bone instead, or the shin
                # ended off the ankle the foot sits on and the boots came apart
                # (Mary: skins 2, 3 and 4, deformed feet)
                Rr = rot_between(d0, g1 - g0)
                k = min(1.25, max(0.8, np.linalg.norm(g1 - g0) / np.linalg.norm(d0)))
                u = (g1 - g0) / np.linalg.norm(g1 - g0)
                A = (np.eye(3) + (k - 1) * np.outer(u, u)) @ Rr @ Gm
                turns_on[bb + g] = ang(Rr)
            set_place(bb + g, A, g0 - A @ a0)
            stretches[bb + g] = k
        for bb, kids in (('hand', [n for n in rig.names if n.startswith('finger') and n.endswith(g)]),
                         ('foot', ['toe' + g])):
            A = piece_turn.get(bb + g, np.eye(3)).T @ Gm
            c = rig.J(bb + g) - A @ J[bb + sd]
            if bb == 'foot':
                # the sole where the fighter's is: MK Gold's sat higher under
                # the ankle and the feet floated, crouched most (Mary)
                ids = sorted({v for f, _ in objs['foot' + sd] for v, _, _ in f})
                mk_low = np.percentile((V[ids] @ A.T + c)[:, 1], 2)
                gv = rig.verts[np.isin(rig.strong, [rig.idx['foot' + g], rig.idx['toe' + g]])]
                dy = np.percentile(gv[:, 1], 2) - mk_low
                c = c + np.array([0.0, dy, 0.0])
                sole_dy[bb + g] = dy
                # the ankle as thick as the fighter's: MK Gold's is 65 to 80%
                # of its width (Mary: thin ankles, LIGHT BLACK most)
                mkp_ = V[ids] @ A.T + c
                fwv = rig.J('toe' + g) - rig.J(bb + g)
                fwv[1] = 0
                fwv /= np.linalg.norm(fwv)
                sdv = np.cross([0, 1.0, 0], fwv)

                def width_at(P_, lo, hi):
                    hy = P_[:, 1] - rig.J(bb + g)[1]
                    m_ = (hy > lo) & (hy < hi)
                    if m_.sum() < 4:
                        return None
                    w_ = P_[m_] @ sdv
                    return w_.max() - w_.min()
                wg, wm = width_at(gv, -2, 2), width_at(mkp_, -2, 2)
                wg2, wm2 = width_at(gv, -8, -4), width_at(mkp_, -8, -4)
                s0 = min(1.6, max(1.0, wg / wm)) if wg and wm else 1.0
                s1 = min(1.4, max(1.0, wg2 / wm2)) if wg2 and wm2 else 1.0
                ankle_fix[g] = (s0, s1, sdv)
                log('  %s: ankle widened x%.2f, sole x%.2f' % (bb + g, s0, s1))
                if os.environ.get('GOLD_DEBUG'):
                    mkp = V[ids] @ A.T + c
                    fw_ = rig.J('toe' + g) - rig.J(bb + g); fw_[1] = 0; fw_ /= np.linalg.norm(fw_)
                    sd_ = np.cross([0, 1.0, 0], fw_)
                    for nm_, P_ in (('game', gv), ('mk', mkp)):
                        hy = P_[:, 1] - rig.J(bb + g)[1]
                        for lo, hi in ((-2, 2), (-8, -4), (-14, -10)):
                            m_ = (hy > lo) & (hy < hi)
                            if m_.sum() > 3:
                                w_ = P_[m_] @ sd_; l_ = P_[m_] @ fw_
                                log('    %s %s y %+d..%+d: width %.1f length %.1f' % (bb + g, nm_, lo, hi, w_.max() - w_.min(), l_.max() - l_.min()))
                log('  %s: sole moved %.1f to the fighter sole' % (bb + g, dy))
            for n in [bb + g] + kids:
                set_place(n, A, c)
    log('  stretch along the bones: ' + ' '.join('%s=%.2f' % kv for kv in sorted(stretches.items())))
    if turns_on:
        log('  pieces turned onto the fighter\'s bones, deg: ' + ' '.join('%s=%.0f' % kv for kv in sorted(turns_on.items())))
    if os.environ.get('GOLD_DEBUG'):
        for sd, g in side.items():
            for n in ('clavicle', 'upperarm', 'thigh'):
                if n + g in rig.idx:
                    log('  %s: game %s  MK Gold %s' % (n + g, np.round(rig.J(n + g), 1), np.round(G(J.get(n + sd, J['upperarm' + sd])), 1)))
    # the head where the model has it on its torso (G), but held as the
    # fighter's own head is (Mary: the head's pose must match): MK Gold's
    # head is tilted back about 11 deg from it, measured from the crown to
    # the face
    def crown_face(P):
        top = P[P[:, 1] > np.percentile(P[:, 1], 95)].mean(0)
        fr = P[P[:, 2] > np.percentile(P[:, 2], 95)].mean(0)
        return fr - top
    mkh = G(piece('head'))
    # all of it in the head bone's own frame, where the fighter's head is
    # mirror-even across local z (its T-pose head is turned in the world, so
    # world-axis measures leaned MK Gold's head sideways: Mary, the head's
    # turn and the neck). First MK Gold's own left-right axis onto local z,
    # then the crown-to-face line turned onto the fighter's about it, then the
    # two heads' middles in line across.
    hb = rig.idx['head']
    Rb = rig.R[hb]
    gl = rig.to_local(hb, rig.verts[rig.strong == hb])
    ml = rig.to_local(hb, mkh)
    lat_m = rig.dir_local(hb, Gm @ np.array([1.0, 0, 0]))
    lat_m /= np.linalg.norm(lat_m)
    ez = np.array([0, 0, 1.0]) * (1 if lat_m[2] >= 0 else -1)
    Q1 = rot_between(lat_m, ez)

    def cf_local(P):
        # the head's own up line, base to crown: the face's front lands on
        # a jaw, a mask or a hood's brim and tipped the skull down
        top = P[P[:, 0] > np.percentile(P[:, 0], 90)].mean(0)
        bot = P[P[:, 0] < np.percentile(P[:, 0], 15)].mean(0)
        v = top - bot
        v[2] = 0
        return v
    cl = ml.mean(0)
    ml1 = (ml - cl) @ Q1.T + cl
    Q2 = rot_between(cf_local(ml1), cf_local(gl))
    Q = Q2 @ Q1
    # per skin: a further lean back (+) or forward about the head's own
    # left-right axis, degrees, and a stretch along its up line
    hp = np.radians(float(os.environ.get('GOLD_HEAD_PITCH', pr.get('head_pitch', 0.0))))
    Qp = np.array([[np.cos(hp), -np.sin(hp), 0], [np.sin(hp), np.cos(hp), 0], [0, 0, 1.0]])
    Q = Qp @ Q
    ml2 = (ml - cl) @ Q.T + cl
    dz = (gl[:, 2].min() + gl[:, 2].max()) / 2 - (ml2[:, 2].min() + ml2[:, 2].max()) / 2
    Rh = Rb.T @ Q @ Rb
    # turned about its base, where it meets the neck, and left where MK
    # Gold has it: turned about its middle, the base swung off the collar
    # and the neck stretched (Mary: the head's place was right, keep it)
    bl = ml[ml[:, 0] < np.percentile(ml[:, 0], 15)].mean(0)
    ch_ = bl @ Rb + rig.T[hb]
    if pr.get('head_world'):
        # WHITE HOOD only: its head as it was first fitted, held by world
        # axes about its middle (Mary preferred it on this skin)
        Rh = rot_between(crown_face(mkh), crown_face(rig.verts[rig.strong == hb]))
        # its lean, about the head's own left-right axis, as in MK Gold's
        # stance (Mary's picture): the hood bowed forward
        Rh = (Rb.T @ Qp @ Rb) @ Rh
        ch_ = mkh.mean(0)
        log('  head kept as first fitted (world axes): %.0f deg' % ang(Rh))
    set_place('head', Rh @ Gm, Rh @ (t - ch_) + ch_)
    if os.environ.get('GOLD_DEBUG'):
        hv_ = rig.to_local(hb, (mkh - ch_) @ Rh.T + ch_)
        log('  head local (x up the head): fighter base %s mid %s | MK base %s mid %s' % (
            np.round(gl[gl[:, 0] < np.percentile(gl[:, 0], 15)].mean(0), 1), np.round(gl.mean(0), 1),
            np.round(hv_[hv_[:, 0] < np.percentile(hv_[:, 0], 15)].mean(0), 1), np.round(hv_.mean(0), 1)))
    head_turn = (Rh, ch_) if not pr.get('head_world') else (np.eye(3), ch_)
    ang = lambda M: np.degrees(np.arccos(np.clip((np.trace(M) - 1) / 2, -1, 1)))
    log('  head: left-right %.0f deg, crown-face %.0f deg' % (ang(Q1), ang(Q2)))
    log('  head across: fighter z %.1f..%.1f, MK Gold %.1f..%.1f (not moved)' % (
        gl[:, 2].min(), gl[:, 2].max(), ml2[:, 2].min(), ml2[:, 2].max()))
    log('  head held as the fighter does: %.0f deg' % np.degrees(np.arccos(np.clip((np.trace(Rh) - 1) / 2, -1, 1))))

    TOP_BLEND = {'upperarm': (0.6, 0.25), 'thigh': (0.4, 0.25)}
    TOP_BLEND.update(pr.get('top_blend', {}))
    if os.environ.get('GOLD_TOP_ARM'):          # cap,frac to try
        TOP_BLEND['upperarm'] = tuple(map(float, os.environ['GOLD_TOP_ARM'].split(',')))

    def joint_set(bone):
        """a limb bone with the bones it meets"""
        g = bone[-2:] if bone[-2:] in ('.L', '.R') else ''
        base = bone[:-2] if g else bone
        # the upper arm only with the forearm: the
        # body's bones they met there took half the arm (spine3, clavicle)
        # and dragged it across the chest (Mary); the body comes in only at
        # the joint, by TOP_BLEND
        near = {'upperarm': ['forearm'], 'forearm': ['upperarm', 'hand'],
                'hand': ['forearm'], 'thigh': ['shin'], 'shin': ['thigh', 'foot'],
                'foot': ['shin', 'toe'], 'head': []}[base]
        out = [bone] + [n + g for n in near]
        if base == 'thigh':
            out += ['hips', 'pelvis']           # the hip stays closed with them
        if base == 'head':
            out += [rig.names[rig.parent[rig.idx['head']]]]
        return [n for n in out if n in rig.idx]
    # the torso without the head's bone and the arms' (with them the face and
    # the shoulder pads rose -- Mary); the pelvis without the thighs (the
    # crotch stretched in the stance): the limbs blend into them instead
    WELD = {'torso': [b for b in SETS['torso'] if b != 'head'],
            'hips': SETS['hips'], 'cloth': SETS['cloth']}

    def weights_from_game(p, allowed):
        ids = [rig.idx[b] for b in allowed]
        d = np.linalg.norm(rig.verts - p, axis=1)
        acc, got = {}, 0
        for vi in np.argsort(d):
            ws = {b: w for b, w in zip(rig.infB[vi], rig.infW[vi]) if b in ids}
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
        lst = sorted(acc.items(), key=lambda x: -x[1])[:4]
        lst = [(b, w) for b, w in lst if w > 0.08 * lst[0][1]]
        tot = sum(w for _, w in lst)
        return [(b, w / tot) for b, w in lst]

    def clav_share(inf):
        """the torso's weights with the preset's share of the clavicles
        (pr['clavicle']), the rest given to their parent spine bone"""
        cf = pr.get('clavicle', 1.0)
        if cf == 1.0:
            return inf
        cl = {rig.idx[nm] for nm in ('clavicle.L', 'clavicle.R') if nm in rig.idx}
        give = sum(w * (1 - cf) for bi, w in inf if bi in cl)
        if give <= 0:
            return inf
        sp = rig.idx[rig.names[rig.parent[rig.idx['clavicle.L']]]]
        mix = {}
        for bi, w in inf:
            mix[bi] = mix.get(bi, 0) + (w * cf if bi in cl else w)
        mix[sp] = mix.get(sp, 0) + give
        return sorted(mix.items(), key=lambda e: -e[1])[:4]

    # --- the vertices: welded by position within each object (the rip has
    # three a triangle), smooth normals over the object
    out_v, tris = [], []
    ranges = {}                 # object -> its vertices [first, end)
    obj_tris = {}               # object -> its triangles (vertex numbers)
    tex = None
    for oname, faces in objs.items():
        b, sd = split_name(oname)
        if b in LIMBS:
            rigid = gname(b, sd)
        elif b == 'head':
            rigid = 'head'
        elif b in ROLE:
            rigid = None
        else:
            raise SystemExit('no role for object ' + oname)
        key, nsum, pos = {}, {}, {}
        for f, mat in faces:
            tex = tex or mtl[mat]
            a, bb, c = (V[x[0]] for x in f)
            fn = np.cross(bb - a, c - a)
            ln = np.linalg.norm(fn)
            for v, _, _ in f:
                k = tuple(np.round(V[v], 5))
                key[v] = k
                pos[k] = V[v]
                if ln > 0:
                    nsum[k] = nsum.get(k, 0) + fn / ln
        vmap = {}
        ranges[oname] = [len(out_v), len(out_v) + len(pos)]
        for k, x in pos.items():
            n = nsum.get(k, np.array([0, 1.0, 0]))
            n = n / (np.linalg.norm(n) or 1)
            if rigid == 'head':
                # rigid, all of it: the mask's chin lies under the head joint
                # and bent with the neck (Mary: the head must not deform)
                inf = [(rig.idx['head'], 1.0)]
            elif rigid and rigid.startswith('hand'):
                # a fist must not bend either (Mary: hands deformed): rigid,
                # only behind the wrist joint blending into the forearm
                A0, c0 = place[rig.idx[rigid]]
                sd2 = rigid[-2:]
                fa = 'forearm' + sd2
                ax = rig.J(rigid) - rig.J(fa)
                ax /= np.linalg.norm(ax)
                p0 = A0 @ x + c0
                behind = -np.dot(p0 - rig.J(rigid), ax)
                wf = 0.5 * np.clip(behind / 4.0, 0, 1)
                inf = [(rig.idx[rigid], 1 - wf)] + ([(rig.idx[fa], wf)] if wf > 1e-3 else [])
            elif rigid and rigid.startswith('foot'):
                # the foot rigid as well (Mary: strange feet): the toe bone
                # ahead of its joint, the shin above the ankle, each blended
                # over a few units
                A0, c0 = place[rig.idx[rigid]]
                p0 = A0 @ x + c0
                sd2 = rigid[-2:]
                toe, sh = 'toe' + sd2, 'shin' + sd2
                fw = rig.J(toe) - rig.J(rigid)
                fw[1] = 0
                fw /= np.linalg.norm(fw)
                wt = np.clip(0.5 + np.dot(p0 - rig.J(toe), fw) / 8.0, 0, 1)
                # above the ankle the boot is the shin's, all of it (LIGHT
                # BLACK's boot rises up the shin and sheared -- Mary)
                ws = np.clip((p0[1] - rig.J(rigid)[1] + 1.0) / 7.0, 0, 1)
                wt *= 1 - ws
                wf = max(0.0, 1 - wt - ws)
                inf = [(bi, w) for bi, w in ((rig.idx[rigid], wf), (rig.idx[toe], wt), (rig.idx[sh], ws)) if w > 1e-3]
            elif rigid:
                # welded as the original is: the game's own weights where the
                # vertex lies, limited to the bone and its neighbours at the
                # joints (MK Gold's pieces only overlap; rigid, they part
                # when a joint bends -- Mary: one model, no gaps)
                A0, c0 = place[rig.idx[rigid]]
                p0 = A0 @ x + c0
                base_b = rigid[:-2]
                if base_b in ('upperarm', 'forearm'):
                    # the elbow as a hinge (Mary: the elbow): each piece on
                    # its own bone, blending half into the other only within
                    # 5 units past the elbow joint; the game's weights there
                    # folded the elbow in when the arm bent far
                    sd2 = rigid[-2:]
                    ua, fa, hd = rig.J('upperarm' + sd2), rig.J('forearm' + sd2), rig.J('hand' + sd2)
                    if base_b == 'upperarm':
                        ax = (fa - ua) / np.linalg.norm(fa - ua)
                        past = np.dot(p0 - fa, ax)
                        wo = 0.5 * np.clip((past + 2.0) / 5.0, 0, 1)
                        inf = [(rig.idx[rigid], 1 - wo), (rig.idx['forearm' + sd2], wo)]
                    else:
                        ax = (hd - fa) / np.linalg.norm(hd - fa)
                        behind = -np.dot(p0 - fa, ax)
                        wo = 0.5 * np.clip((behind + 2.0) / 5.0, 0, 1)
                        # and at the wrist into the hand, as the hand does
                        # into it
                        wh = 0.5 * np.clip((np.dot(p0 - hd, ax) + 2.0) / 4.0, 0, 1)
                        inf = [(rig.idx[rigid], 1 - wo - wh), (rig.idx['upperarm' + sd2], wo),
                               (rig.idx['hand' + sd2], wh)]
                    inf = [(bi, w) for bi, w in inf if w > 1e-3]
                elif base_b in ('thigh', 'shin'):
                    # the knee as a hinge too (Mary: the uppercut's knee): the
                    # thigh keeps the hip's weights, never the shin's, and
                    # each blends half into the other only near the knee
                    sd2 = rigid[-2:]
                    th, sh, ft = rig.J('thigh' + sd2), rig.J('shin' + sd2), rig.J('foot' + sd2)
                    if base_b == 'thigh':
                        ax = (sh - th) / np.linalg.norm(sh - th)
                        wo = 0.5 * np.clip((np.dot(p0 - sh, ax) + 2.0) / 5.0, 0, 1)
                        inf = weights_from_game(p0, [rigid, 'hips', 'pelvis'])
                        inf = [(bi, w * (1 - wo)) for bi, w in inf] + [(rig.idx['shin' + sd2], wo)]
                    else:
                        ax = (ft - sh) / np.linalg.norm(ft - sh)
                        wo = 0.5 * np.clip((-np.dot(p0 - sh, ax) + 2.0) / 5.0, 0, 1)
                        wf = 0.5 * np.clip((np.dot(p0 - ft, ax) + 2.0) / 4.0, 0, 1)
                        inf = [(rig.idx[rigid], 1 - wo - wf), (rig.idx['thigh' + sd2], wo),
                               (rig.idx['foot' + sd2], wf)]
                    inf = [(bi, w) for bi, w in inf if w > 1e-3]
                else:
                    inf = weights_from_game(p0, joint_set(rigid))
                if base_b in TOP_BLEND:
                    # the top of the upper arm and of the thigh goes with the
                    # body it tucks into (the clavicle, the hips), more the
                    # nearer the joint: the shoulder and the hip stay closed
                    # while the torso and the pelvis keep their own weights
                    # (Mary: close the shoulder and the hip)
                    cap, frac = TOP_BLEND[base_b]
                    ch = CHILD[base_b] + rigid[-2:]
                    ax = rig.J(ch) - rig.J(rigid)
                    ln_ = np.linalg.norm(ax)
                    tt = np.dot(p0 - rig.J(rigid), ax / ln_) / (frac * ln_)
                    wp = cap * np.clip(1 - tt, 0, 1)
                    if wp > 1e-3:
                        # the body's own mix there (the torso's or the
                        # pelvis's weights), so the two move as one
                        body = weights_from_game(p0, WELD['hips' if base_b == 'thigh' else 'torso'])
                        if base_b == 'upperarm':
                            # the torso's clavicle share as the torso has it
                            # (LIGHT BLACK: with the torso's halved and the
                            # arm's top at full, the shoulder opened -- Mary)
                            body = clav_share(body)
                        mix = {}
                        for bi, w in inf:
                            mix[bi] = mix.get(bi, 0) + w * (1 - wp)
                        for bi, w in body:
                            mix[bi] = mix.get(bi, 0) + w * wp
                        inf = sorted(mix.items(), key=lambda e: -e[1])[:4]
            else:
                neck_turn = 0.0
                inf = weights_from_game(G(x), WELD[ROLE[b]])
                if ROLE[b] == 'torso':
                    inf = clav_share(inf)
                if ROLE[b] == 'torso':
                    # the collar above the neck joint follows the head, so
                    # the rigid head stays in it (Mary: the head must not
                    # deform, and nothing may part)
                    nk = rig.names[rig.parent[rig.idx['head']]]
                    up = G(x)[1] - (rig.J(nk)[1] - 2.0)
                    neck_turn = np.clip(up / 6.0, 0, 1)
                    # the neck on the neck bone, as the original's is (its
                    # neck is neck and chest only): the clavicles and spine3
                    # mixed in stretched and narrowed it (Mary: the heads'
                    # weights); only the top edge, inside the head, follows
                    # the head
                    fn = np.clip((up + 2.0) / 4.0, 0, 1)
                    if pr.get('neck_follows_head'):
                        fn = 0.0        # LIGHT BLACK: its neck as it was (Mary)
                    if fn > 1e-3:
                        own = weights_from_game(G(x), [nk, 'chest'])
                        mix = {}
                        for bi, w in inf:
                            mix[bi] = mix.get(bi, 0) + w * (1 - fn)
                        for bi, w in own:
                            mix[bi] = mix.get(bi, 0) + w * fn
                        inf = sorted(mix.items(), key=lambda e: -e[1])[:4]
                    wh = 0.5 * np.clip((up - 3.0) / 3.0, 0, 1)
                    if pr.get('neck_follows_head'):
                        wh = 0.6 * np.clip(up / 6.0, 0, 1)
                    if wh > 1e-3:
                        inf = [(bi, w * (1 - wh)) for bi, w in inf] + [(rig.idx['head'], wh)]
            # one rest place for the vertex, its own piece's, whatever bones
            # it blends between: placed by each bone's own placement, a
            # blended vertex was pulled between two places and the joints
            # thinned (Mary: the ankle thin and deformed)
            if rigid:
                A, c = place[rig.idx[rigid]]
            else:
                A, c = Gm, t
            ps = A @ x + c
            nw = float(os.environ.get('GOLD_NECK_WIDEN', pr.get('neck_widen', 1.0)))
            if not rigid and ROLE[b] == 'torso' and nw != 1.0:
                # the neck's girth, per skin: across, about the neck's line,
                # most at the neck's middle, none on the shoulders
                nk_ = rig.names[rig.parent[rig.idx['head']]]
                up_ = ps[1] - (rig.J(nk_)[1] - 2.0)
                fw_ = np.clip((up_ + 4.0) / 4.0, 0, 1)
                cxz = (rig.J(nk_) + rig.J('head')) / 2
                k_ = 1 + (nw - 1) * fw_
                ps = np.array([cxz[0] + (ps[0] - cxz[0]) * k_, ps[1], cxz[2] + (ps[2] - cxz[2]) * k_])
            if not rigid and ROLE[b] == 'torso' and neck_turn > 0:
                # the neck's top turned with the head, a little more the
                # higher, so the head sits in its collar as MK Gold has it
                # (Mary: keep the head's turn, but not its neck torn)
                Rh_, ch2 = head_turn
                a_ = np.arccos(np.clip((np.trace(Rh_) - 1) / 2, -1, 1))
                if a_ > 1e-6:
                    ax_ = np.array([Rh_[2, 1] - Rh_[1, 2], Rh_[0, 2] - Rh_[2, 0], Rh_[1, 0] - Rh_[0, 1]])
                    ax_ /= np.linalg.norm(ax_)
                    K = np.array([[0, -ax_[2], ax_[1]], [ax_[2], 0, -ax_[0]], [-ax_[1], ax_[0], 0]])
                    a2 = a_ * neck_turn
                    Rn = np.eye(3) + np.sin(a2) * K + (1 - np.cos(a2)) * K @ K
                    ps = Rn @ (ps - ch2) + ch2
                    A = Rn @ A
            if rigid and rigid.startswith('foot'):
                # above the ankle the boot keeps the shin's line: only what is
                # under the ankle turns onto the fighter's foot, and the turn
                # is shared out over the ankle as a bend -- a straight blend
                # of the two places pinched the ankle (Mary: thin ankles in
                # the idle)
                Au = Gm
                jt = rig.J(rigid)
                pu = Au @ x + jt - Gm @ J[oname]
                k_up = np.clip((pu[1] - jt[1] + 2.0) / 8.0, 0, 1)
                Rf = piece_turn.get(rigid, np.eye(3)).T
                ang_ = np.arccos(np.clip((np.trace(Rf) - 1) / 2, -1, 1))
                if ang_ > 1e-6:
                    axv = np.array([Rf[2, 1] - Rf[1, 2], Rf[0, 2] - Rf[2, 0], Rf[1, 0] - Rf[0, 1]])
                    axv /= np.linalg.norm(axv)
                    a2 = ang_ * (1 - k_up)
                    K = np.array([[0, -axv[2], axv[1]], [axv[2], 0, -axv[0]], [-axv[1], axv[0], 0]])
                    Rk = np.eye(3) + np.sin(a2) * K + (1 - np.cos(a2)) * K @ K
                else:
                    Rk = np.eye(3)
                ps = Rk @ (pu - jt) + jt + np.array([0.0, sole_dy.get(rigid, 0.0) * (1 - k_up), 0.0])
                ns = Rk @ (Au @ n)
                ns /= np.linalg.norm(ns) or 1
            if not (rigid and rigid.startswith('foot')):
                ns = A @ n
                ns /= np.linalg.norm(ns) or 1
            ps0_ = ps.copy()
            if rigid and rigid[:-2] in ('foot', 'shin') and rigid[-2:] in ankle_fix and not os.environ.get('GOLD_NOWIDEN'):
                s0, s1, sdv = ankle_fix[rigid[-2:]]
                jt = rig.J('foot' + rigid[-2:])
                hy = ps[1] - jt[1]
                d = ps - jt
                if hy >= 0:
                    # above the ankle: round the shin's line, fading out
                    kw = s0 + (1 - s0) * np.clip(hy / 12.0, 0, 1)
                    if rigid.startswith('foot'):
                        fwv = np.cross(sdv, [0, 1.0, 0])
                        near = np.clip((9.0 - abs(np.dot(d, fwv))) / 4.0, 0, 1)
                        kw = 1 + (kw - 1) * near
                    ps = jt + np.array([d[0] * kw, d[1], d[2] * kw])
                elif rigid.startswith('foot'):
                    # under it: the width only, towards the sole's
                    # under it: the width towards the sole's, and the depth
                    # (heel to instep) fading back over three units, so the
                    # boot does not part at the ankle's line
                    kw = s0 + (s1 - s0) * np.clip(-hy / 6.0, 0, 1)
                    fwv = np.cross(sdv, [0, 1.0, 0])
                    # the toe lies about the ankle's height: only the ankle's
                    # own column deepens, not the foot ahead of it
                    near = np.clip((9.0 - abs(np.dot(d, fwv))) / 4.0, 0, 1)
                    kf = 1 + (s0 - 1) * np.clip(1 + hy / 3.0, 0, 1) * near
                    ps = ps + sdv * np.dot(d, sdv) * (kw - 1) + fwv * np.dot(d, fwv) * (kf - 1)
            if os.environ.get('GOLD_DBGW') and rigid and rigid.startswith('foot'):
                log('W %s %.2f %.2f %.2f -> %.2f %.2f %.2f' % ((rigid,) + tuple(ps0_) + tuple(ps)))
            ent = []
            for bi, w in inf:
                ent.append((bi, rig.to_local(bi, ps), rig.dir_local(bi, ns), w))
            vmap[k] = len(out_v)
            out_v.append(ent)
        for f, _ in faces:
            ks = [key[v] for v, _, _ in f]
            if len(set(ks)) < 3:
                continue                        # a degenerate face
            tri = [(vmap[key[v]], VT[vt][0], 1 - VT[vt][1]) for v, vt, _ in f]
            if oname in pr.get('flat', ()):
                # left unsmoothed (Mary: MK4's front flap smoothed into a
                # blob): SMOOTH MODELS welds two corners only when their
                # weights match too (smooth_models.c weld_keys), and holds
                # every open edge as made -- so each triangle gets corners
                # of its own, their weights a few 1/65536 apart from its
                # neighbours', and is drawn flat
                units = len(tris) % 61 + 1
                d = units / 65536.0
                wp = []
                for vi, _, _ in tri:
                    bi, lp, _, _ = max(out_v[vi], key=lambda e: e[3])
                    wp.append(lp @ rig.R[bi] + rig.T[bi])
                fnw = np.cross(wp[1] - wp[0], wp[2] - wp[0])
                fnw = fnw / (np.linalg.norm(fnw) or 1)
                nt = []
                for vi, u_, v_ in tri:
                    ent = [list(e) for e in out_v[vi]]
                    sg = 1.0 if np.dot(fnw, max(out_v[vi], key=lambda e: e[3])[2] @ rig.R[max(out_v[vi], key=lambda e: e[3])[0]]) >= 0 else -1.0
                    for e in ent:
                        e[2] = rig.dir_local(e[0], fnw * sg)
                    ent.sort(key=lambda e: -e[3])
                    if len(ent) < 4:
                        ent.append([ent[0][0], ent[0][1], ent[0][2], d])
                    else:
                        ent[1][3] += d
                    ent[0][3] -= d
                    nt.append((len(out_v), u_, v_))
                    out_v.append([tuple(e) for e in ent])
                tri = nt
            tris.append(tri)
            obj_tris.setdefault(oname, []).append([x[0] for x in tri])

    # --- seams welded (pr['seam_weld'] = radius): where a limb piece meets
    # the body piece it tucks into, its rim takes the body's weights there,
    # fading over the radius, so the two move as one and cannot part
    # (LIGHT BLACK's bare shoulders opened in the moves -- Mary)
    sw = pr.get('seam_weld', 0.0)
    if sw > 0:
        def rest(ent):
            bi, lp, ln_, _ = max(ent, key=lambda e: e[3])
            return lp @ rig.R[bi] + rig.T[bi], ln_ @ rig.R[bi]
        def blend(ent, others, s_):
            """ent's weights moved by s_ towards the mean of ent's and others'"""
            mix = {}
            for bi, _, _, w in ent:
                mix[bi] = mix.get(bi, 0) + w * (1 - 0.5 * s_)
            for bi, _, _, w in others:
                mix[bi] = mix.get(bi, 0) + w * 0.5 * s_
            return sorted(mix.items(), key=lambda e: -e[1])[:4]
        welded = 0
        orig = list(out_v)
        for body, limb in (('torso', 'upperarm_L'), ('torso', 'upperarm_R'),
                           ('pelvis', 'thigh_L'), ('pelvis', 'thigh_R')):
            if body not in ranges or limb not in ranges:
                continue
            # both rims meet half-way: the limb's rim takes half the body's
            # weights where it touches it and the body's rim (LIGHT BLACK's
            # shoulder caps are the torso's) half the limb's, fading over the
            # radius, so at the seam the two are the same mix
            sides = ((list(range(*ranges[limb])), list(range(*ranges[body]))),
                     (list(range(*ranges[body])), list(range(*ranges[limb]))))
            for mine, other in sides:
                PO = np.array([rest(orig[i])[0] for i in other])
                for vi in mine:
                    p_, n_ = rest(orig[vi])
                    dd = np.linalg.norm(PO - p_, axis=1)
                    j = int(np.argmin(dd))
                    s_ = np.clip(1 - dd[j] / sw, 0, 1)
                    if s_ <= 1e-3:
                        continue
                    lst = blend(out_v[vi], orig[other[j]], s_)
                    tot = sum(w for _, w in lst)
                    out_v[vi] = [(bi, rig.to_local(bi, p_), rig.dir_local(bi, n_), w / tot) for bi, w in lst]
                    welded += 1
        log('  seams welded: %d vertices within %.1f units of the body' % (welded, sw))

    # --- every joint sealed (Mary, 2026-12-17: the head parted from the neck
    # -- "une las partes del modelo y que nunca se vean separadas en ninguna
    # animacion"). MK Gold's pieces share no vertices, and where two meet
    # each kept weights of its own, so a bend opened them (neck 11..16 units,
    # shoulders up to 27, hips 8..14 in the worst frames). Here both pieces'
    # vertices where they touch take the SAME weights: one field, the mean of
    # the two pieces' weights there (or the rigid piece's own, for the head,
    # the hands and the feet, which must not bend). Two vertices with the same
    # weights stay as far apart as they are in the T-pose in every pose,
    # the game's own written poses included, so the seam cannot open. Past
    # the contact the vertex's own weights come back over SEAL_FADE units.
    seal_in = float(os.environ.get('GOLD_SEAL_IN', pr.get('seal_in', 4.0)))
    seal_fade = float(os.environ.get('GOLD_SEAL_FADE', pr.get('seal_fade', 6.0)))
    # (none, all): heights over the neck joint between which the torso takes
    # the head's weight at the head's seam
    neck_seal = pr.get('neck_seal')
    if os.environ.get('GOLD_NECK_SEAL'):
        neck_seal = tuple(map(float, os.environ['GOLD_NECK_SEAL'].split(',')))
    # a `flat` part's triangles have corners of their own, copied before
    # this pass: it keeps its weights and the piece it meets takes them
    RIGID_PIECES = ('head', 'hand_L', 'hand_R', 'foot_L', 'foot_R') + tuple(pr.get('flat', ()))
    SEAL = [('head', 'torso'), ('torso', 'upperarm_L'), ('torso', 'upperarm_R'),
            ('upperarm_L', 'forearm_L'), ('upperarm_R', 'forearm_R'),
            ('forearm_L', 'hand_L'), ('forearm_R', 'hand_R'),
            ('torso', 'pelvis'), ('pelvis', 'extra_pelvis'), ('torso', 'extra_pelvis'),
            ('pelvis', 'thigh_L'), ('pelvis', 'thigh_R'),
            ('extra_pelvis', 'thigh_L'), ('extra_pelvis', 'thigh_R'),
            ('thigh_L', 'shin_L'), ('thigh_R', 'shin_R'),
            ('shin_L', 'foot_L'), ('shin_R', 'foot_R')]
    if seal_in > 0 and not os.environ.get('GOLD_NOSEAL'):
        def rest_of(ent):
            bi, lp, ln_, _ = max(ent, key=lambda e: e[3])
            return lp @ rig.R[bi] + rig.T[bi], ln_ @ rig.R[bi]
        snap = list(out_v)
        RP = np.array([rest_of(e)[0] for e in snap])
        RN = np.array([rest_of(e)[1] for e in snap])

        def field_of(idx, p):
            """the weights of the piece's vertices idx at p: inverse distance
            over the four nearest"""
            d = np.linalg.norm(RP[idx] - p, axis=1)
            near = np.argsort(d)[:4]
            mix = {}
            for j in near:
                k = 1.0 / (d[j] + 0.25)
                for bi, _, _, w in snap[idx[j]]:
                    mix[bi] = mix.get(bi, 0) + k * w
            tot = sum(mix.values())
            return {bi: w / tot for bi, w in mix.items()}
        # one field for the whole seam: at a point, every piece that meets
        # the vertex's own counts by how near it is (its own fully), the
        # rigid ones over the rest -- the same function on both sides of a
        # seam, so the two rims take the same weights. Pair by pair, a thigh
        # sealed to the pelvis and then to the loincloth lost the first
        meets = {}
        for a, b in SEAL:
            if a in ranges and b in ranges:
                meets.setdefault(a, set()).add(b)
                meets.setdefault(b, set()).add(a)
        idx_of = {o: np.arange(*ranges[o]) for o in meets}
        sealed = 0
        for own, others in meets.items():
            if own in RIGID_PIECES:
                continue                # a rigid piece keeps its own
            # how near each piece it meets lies: to its surface, not its
            # vertices (a rim over a wide triangle is touching it)
            dist = {o: surface_dist(RP[idx_of[own]], RP, obj_tris[o]) for o in others}
            for n_, vi in enumerate(idx_of[own]):
                p_ = RP[vi]
                near = []
                for o in others:
                    d_ = dist[o][n_]
                    s_ = np.clip((seal_in + seal_fade - d_) / seal_fade, 0, 1)
                    if s_ > 1e-3:
                        near.append((o, s_))
                if not near:
                    continue
                s_max = max(s_ for _, s_ in near)
                rig_near = [(o, s_) for o, s_ in near if o in RIGID_PIECES]
                soft = [(own, 1.0)] + [(o, s_) for o, s_ in near if o not in RIGID_PIECES]
                fld, tot = {}, sum(s_ for _, s_ in soft)
                for o, s_ in soft:
                    for bi, w in field_of(idx_of[o], p_).items():
                        fld[bi] = fld.get(bi, 0) + w * s_ / tot
                if rig_near:
                    o, sr = max(rig_near, key=lambda e: e[1])
                    if o == 'head' and neck_seal:
                        # only the neck goes with the head: a chest or a
                        # coat the chin rests on was drawn up over the face
                        # when the head is thrown back
                        up = p_[1] - rig.J(neck)[1]
                        sr *= np.clip((up - neck_seal[0]) / (neck_seal[1] - neck_seal[0]), 0, 1)
                    fr = field_of(idx_of[o], p_)
                    fld = {bi: fld.get(bi, 0) * (1 - sr) + fr.get(bi, 0) * sr for bi in set(fld) | set(fr)}
                mix = {}
                for bi, _, _, w in out_v[vi]:
                    mix[bi] = mix.get(bi, 0) + w * (1 - s_max)
                for bi, w in fld.items():
                    mix[bi] = mix.get(bi, 0) + w * s_max
                lst = sorted(mix.items(), key=lambda e: -e[1])[:4]
                lst = [(bi, w) for bi, w in lst if w > 1e-4]
                tot = sum(w for _, w in lst)
                out_v[vi] = [(bi, rig.to_local(bi, p_), rig.dir_local(bi, RN[vi]), w / tot)
                             for bi, w in lst]
                sealed += 1
        log('  joints sealed: %d vertices (contact %.1f, fade %.1f units)' % (sealed, seal_in, seal_fade))

    # the winding: the game draws front faces counter-clockwise; check it
    # against the normals and turn the triangles if most face inwards
    def facing(tri):
        ids = [x[0] for x in tri]
        pts = []
        for i in ids:
            bi, lp, ln_, w = max(out_v[i], key=lambda e: e[3])
            pts.append(lp @ rig.R[bi] + rig.T[bi])
        nrm = np.cross(pts[1] - pts[0], pts[2] - pts[0])
        bi, lp, ln_, w = max(out_v[ids[0]], key=lambda e: e[3])
        return np.dot(nrm, ln_ @ rig.R[bi])
    agree = sum(1 for tr in tris if facing(tr) > 0)
    if agree < len(tris) / 2:
        tris = [[tr[0], tr[2], tr[1]] for tr in tris]
    log('  winding: %d of %d triangles agreed with the normals%s' % (
        agree, len(tris), '' if agree >= len(tris) / 2 else ', turned'))

    # --- the sheet, its COLOR 2 and frozen copies, the .mats, the mod.ini
    model = pr['model']
    os.makedirs(out_dir, exist_ok=True)
    img = Image.open(os.path.join(src_dir, pr['dir'], tex)).convert('RGBA')
    # opaque: no triangle samples the sheet's empty (alpha 0) areas, but
    # filtered at the seams they let the background through -- the waist of
    # LIGHT BLACK showed it (Mary)
    img.putalpha(255)
    stem = model + '_M1'
    img.save(os.path.join(out_dir, stem + '.png'))
    colour2(img).save(os.path.join(out_dir, stem + '_C2.png'))
    ice_picture(img).save(os.path.join(out_dir, stem + '_ICE.png'))
    alpha = int(np.asarray(img)[..., 3].min() < 250)
    mats = ['# block first count alpha texture texture2 (tools/mods/gold_skin.py)']
    if smooth:
        mats += ['# SMOOTH MODELS smooths it (runtime/skin_mats.c)', 'smooth']
    mats.append('0 0 %d %d %s.png %s_C2.png' % (len(tris), alpha, stem, stem))
    write_skin(os.path.join(out_dir, model + '.skin'), out_v, tris, rig)
    if os.environ.get('GOLD_PARTS_OUT'):
        json.dump(ranges, open(os.environ['GOLD_PARTS_OUT'], 'w'))
    open(os.path.join(out_dir, model + '.skin.mats'), 'w', newline='\n').write('\n'.join(mats) + '\n')
    if keep_tpose:
        # the neck's and head's turns the fit took, for the launcher: its
        # T-pose takes them too and shows the skin as it was built, head up
        # (rig.js applyTpose). The game reads no such file. Each line: the
        # bone, then its turn as rig.js turns, row vectors, row by row
        tl = ['# the turns the fit gave the T-pose (tools/mods/gold_skin.py --keep-tpose)']
        for bn, Rc in head_turns:
            tl.append(bn + ' ' + ' '.join('%.6f' % x for x in Rc.T.ravel()))
        open(os.path.join(out_dir, model + '.skin.tpose'), 'w', newline='\n').write('\n'.join(tl) + '\n')
    log('  %d vertices, %d triangles, sheet %s %dx%d' % (len(out_v), len(tris), tex, *img.size))
    title = preset_name.title().replace('Mk4', 'MK4')
    ini = ['name=Noob Saibot %s' % title, 'type=skin', 'skin=%s' % preset_name,
           'character=NOOBSAIBOT', 'model=%s.skin' % model, 'author=MaryNCRT', 'version=1.0',
           'category=skin',
           'description=Noob Saibot %s, from MK Gold: an outfit that adds beside the original, picked '
           'with the SKIN box. COLOR 2 is made from Noob Saibot\'s own second colour. '
           'Needs UMK3 PC 0.7.11 or newer.' % title]
    open(os.path.join(out_dir, 'mod.ini'), 'w', newline='\n').write('\n'.join(ini) + '\n')
    return {'verts': len(out_v), 'tris': len(tris)}


if __name__ == '__main__':
    args = [a for a in sys.argv[1:] if a not in ('--no-smooth', '--keep-tpose')]
    if len(args) != 4:
        print(__doc__)
        sys.exit(1)
    fit(args[2].upper(), args[0], args[1], args[3], smooth='--no-smooth' not in sys.argv,
        keep_tpose='--keep-tpose' in sys.argv)
