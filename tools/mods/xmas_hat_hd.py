# SPDX-License-Identifier: GPL-2.0-or-later
"""xmas_hat_hd.py -- where the Christmas hat sits on HD MODELS' fighters, apart
from the game's own (tools/mods/xmas_hat.py). Run in Blender:

    blender -b -P tools/mods/xmas_hat_hd.py -- <mods folder> <hat folder> <out folder> [ID ...]

Every one of them comes with the same head bone (7), its axes the same in all,
so each head is brought to one frame (up +y, facing +z, the bone at 0), the
hat is fitted there against the head and rendered for a look from the front,
both sides and behind. TUNE holds what was then moved by hand. Written:

    HD_KANO = 7  m0 .. m11      row vectors, in that bone's space

which src/runtime/xmas_hat.c puts on the model's own bone (hd_rig.c). """
import bpy, glob, math, os, struct, sys
import numpy as np
from mathutils import Matrix

# how far down from the top of the head the brim is, back, up or down, the tilt
# back in degrees, wider: of the head's own size (chin to top = 1)
USUAL = dict(down=.30, back=.0, tilt=8, size=1.0, wide=1.0, deep=1.0, side=.0, turn=0)
NINJA = dict(back=.10, deep=1.12, wide=1.03)
HAIR = dict(back=.13, deep=1.22, wide=1.06, down=.31)
TUNE = {
    'ERMAC': NINJA, 'OLDSUBZERO': NINJA, 'REPTILE': NINJA, 'SCORPION': NINJA,
    'KITANA': HAIR, 'MILEENA': HAIR,
    # MK Mobile's and MK1's: `turn` takes the bobble back from over the eye to the ear
    'RAIN': dict(NINJA, turn=42), 'NOOBSAIBOT': dict(NINJA, turn=42), 'OLDSMOKE': dict(NINJA, turn=42),
    'JADE': dict(back=.15, deep=1.22, wide=1.10, down=.31, turn=40),
    'KABAL': dict(back=.19, deep=1.24, wide=1.14, turn=42),
    'NIGHTWOLF': dict(back=.12, deep=1.24, wide=1.12, down=.33, turn=42),
    'STRYKER': dict(back=.13, deep=1.20, wide=1.12, down=.36, tilt=17, turn=42),
    'JAX': dict(back=.07, deep=1.10, wide=1.02), 'KANO': dict(back=.13, deep=1.16, wide=1.0),
    'KUNGLAO': dict(back=.10, deep=1.18, wide=1.05), 'LIUKANG': dict(back=.09, deep=1.14, wide=1.02),
    'SONYA': dict(back=.10, deep=1.18, wide=1.05), 'SUBZERO': dict(back=.10, deep=1.18, wide=1.05),
    'SHANGTSUNG': dict(back=.10, deep=1.18, wide=1.08, turn=42),
    'SINDEL': dict(back=.24, deep=1.25, down=.40, tilt=18, wide=1.01),
}


def rig(path):
    b = open(path, 'rb').read()
    nb, nv = struct.unpack_from('<2I', b, 4)
    bone = np.frombuffer(b, np.dtype([('p', '<i4'), ('f', '<i4'), ('j', '<i4'), ('q', '<f4', 4), ('t', '<f4', 3), ('rel', '<f4', 7)]), nb, 24)
    vert = np.frombuffer(b, np.dtype([('p', '<f4', 3), ('b', '<u2', 4), ('w', '<f4', 4)]), nv, 24 + nb * bone.itemsize)
    return bone, vert


def mat(q):                             # row vectors, as mat_of in hd_rig.c
    x, y, z, w = (float(a) for a in q)
    return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y + w * z), 2 * (x * z - w * y)],
                     [2 * (x * y - w * z), 1 - 2 * (x * x + z * z), 2 * (y * z + w * x)],
                     [2 * (x * z + w * y), 2 * (y * z - w * x), 1 - 2 * (x * x + y * y)]])


def skin(path):
    b = open(path, 'rb').read(); n, o = struct.unpack_from('<i', b)[0], 4
    out, first = [], 0
    for _ in range(n):
        nv, nt = struct.unpack_from('<ii', b, o); o += 8 + nv * 4 + nv * 8 + nv * 96
        uv = np.frombuffer(b, '<f4', nt * 6, o).reshape(nt, 3, 2); o += nt * 24
        idx = np.frombuffer(b, '<u2', nt * 3, o).reshape(nt, 3).astype(int) + first; o += nt * 6
        out.append((idx, uv)); first += nv
    return out


def obj(path):
    V, T, F = [], [], []
    for l in open(path):
        p = l.split()
        if p[:1] == ['v']: V.append([float(x) for x in p[1:4]])
        elif p[:1] == ['vt']: T.append([float(x) for x in p[1:3]])
        elif p[:1] == ['f']:
            c = [[int(x) - 1 for x in q.split('/')[:2]] for q in p[1:]]
            F += [(c[0], c[k], c[k + 1]) for k in range(1, len(c) - 1)]
    return np.array(V), np.array(T), F


def material(path):
    m = bpy.data.materials.get(path[-60:])
    if m: return m
    m = bpy.data.materials.new(path[-60:]); m.use_nodes = True
    n = m.node_tree.nodes.new('ShaderNodeTexImage'); n.image = bpy.data.images.load(path)
    n.image.alpha_mode = 'NONE'; m.node_tree.nodes.active = n
    return m


def mesh(name, V, tris, uvs, mats):
    me = bpy.data.meshes.new(name)
    me.from_pydata([(v[0], -v[2], v[1]) for v in V.tolist()], [], [list(map(int, t)) for t in tris])     # y up to z up
    for m in dict.fromkeys(mats): me.materials.append(material(m))
    at = {m: i for i, m in enumerate(dict.fromkeys(mats))}
    l = me.uv_layers.new()
    l.data.foreach_set('uv', np.asarray(uvs, np.float32).ravel())
    me.polygons.foreach_set('material_index', [at[m] for m in mats])
    me.polygons.foreach_set('use_smooth', [True] * len(tris)); me.update()
    o = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(o)
    return o


# whose hair is gathered under the hat (hd_rig.c tuck does the same as he moves)
TUCK = {'SINDEL'}


def tuck(q):                            # in the hat's own space
    r = np.hypot(q[:, 0], q[:, 2])
    k = np.minimum(1, .27 / np.maximum(r, 1e-6))
    brim = -.082 + (.128 * q[:, 2] - .087 * q[:, 0]) * k        # its lower edge, not level
    h = brim + np.interp(r, [.19, .22, .27, 1.27], [.03, -.012, -.012, -.012]) + .17 * np.maximum(0, 1 - (r / .19) ** 2)
    y, d = q[:, 1], .02
    o = q.copy(); o[:, 1] = np.where(y > h - d, h - d * np.exp(-np.maximum(y - h + d, 0) / d), y)
    return o


def main():
    mods, hat, out, *only = sys.argv[sys.argv.index('--') + 1:]
    os.makedirs(out, exist_ok=True)
    HV, HT, HF = obj(os.path.join(hat, 'XMAS_HAT.obj'))
    sc = bpy.context.scene
    for o in list(bpy.data.objects): bpy.data.objects.remove(o)
    sc.render.engine = 'BLENDER_WORKBENCH'
    sh = sc.display.shading; sh.light = 'STUDIO'; sh.color_type = 'TEXTURE'; sh.show_cavity = True
    sc.render.resolution_x = sc.render.resolution_y = 330; sc.view_settings.view_transform = 'Standard'
    sc.render.image_settings.file_format = 'PNG'
    cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); sc.collection.objects.link(cam); sc.camera = cam
    cam.data.type = 'ORTHO'; cam.data.clip_end = 1000
    base = mat(rig(glob.glob(os.path.join(mods, 'HD SCORPION', '*.hdrig'))[0])[0]['q'][7])
    lines = []
    for folder in sorted(glob.glob(os.path.join(mods, 'HD *'))):
        f = glob.glob(os.path.join(folder, '*.hdrig'))
        if not f: continue
        stem = os.path.basename(f[0]).split('.')[0]; who = stem[3:]
        if only and who not in only: continue
        bone, vert = rig(f[0]); HEAD = 6 if len(bone) < 70 else 7; R, T = mat(bone['q'][HEAD]), bone['t'][HEAD].astype(float)
        P = (vert['p'] - T) @ R.T @ base     # every head as Scorpion's stands
        own = (vert['b'] == HEAD) * vert['w']
        kids = {HEAD}
        for i in range(len(bone)):
            if int(bone['p'][i]) in kids: kids.add(i)
        near = (np.isin(vert['b'], list(kids)) * vert['w']).sum(1) > .5
        H = P[near]
        front = H[(abs(H[:, 0]) < 9) & (H[:, 1] > -6)]
        t = dict(USUAL, **TUNE.get(who, {}))
        top = np.percentile(P[(abs(P[:, 0]) < 6) & (abs(P[:, 2]) < 14) & near][:, 1], 99.7)
        # the skull, over the brim: its middle and its half widths
        s = H[(H[:, 1] > top - 11) & (abs(H[:, 0]) < 16) & (H[:, 2] > -17)]
        lo, hi = np.percentile(s, 1, 0), np.percentile(s, 99, 0)
        mid, half = (lo + hi) / 2, (hi - lo) / 2
        print('HEAD %-11s top %.1f mid %.1f %.1f half %.1f %.1f head-own %d turn %s' % (who, top, mid[0], mid[2], half[0], half[2], own.sum(), np.round((R.T @ base)[1], 2)))
        # the hat's opening is .45 wide and .47 deep of its own units
        k = 1.0
        S = np.array([half[0] * t['wide'] * t['size'] / HALF[0], 0, half[2] * t['deep'] * t['size'] / HALF[1]]); S[1] = (S[0] + S[2]) / 2
        a = math.radians(-t['tilt']); c, n = math.cos(a), math.sin(a)
        w = math.radians(t['turn']); u, v_ = math.cos(w), math.sin(w)
        M = np.array([[u, 0, v_], [0, 1, 0], [-v_, 0, u]]) @ np.diag(S) @ np.array([[1, 0, 0], [0, c, n], [0, -n, c]])
        at = np.array([mid[0] + t['side'], top - t['down'] * 24, mid[2] - t['back'] * 24])
        back = base.T                   # Scorpion's frame to the bone's
        lines.append('%s = %d  %s' % (stem, HEAD, ' '.join('%.5f' % x for x in [*(M @ back).ravel(), *(at @ back)])))
        if who in TUCK:
            q = tuck((P[near] - at) @ np.linalg.inv(M)); P = P.copy(); P[near] = q @ M + at
        body = []
        for l in open(glob.glob(os.path.join(folder, '*.mats'))[0]):
            p = l.split()
            if len(p) >= 5 and p[0].isdigit(): body.append(p)
        sk = skin(f[0][:-6]); tris, uvs, ms = [], [], []
        for p in body:
            idx, uv = sk[int(p[0])]; i0, n0 = int(p[1]), int(p[2]); pic = os.path.join(folder, p[4])
            if not os.path.exists(pic): continue
            keep = (P[idx[i0:i0 + n0]][:, :, 1].max(1) > -26) & (abs(P[idx[i0:i0 + n0]][:, :, 0]).min(1) < 40)
            tris.append(idx[i0:i0 + n0][keep]); u = uv[i0:i0 + n0][keep].copy(); u[..., 1] = 1 - u[..., 1]; uvs.append(u); ms += [pic] * int(keep.sum())
        a_ = mesh(who, P, np.vstack(tris), np.vstack(uvs), ms)
        b_ = mesh('hat', HV @ M + at, [[c_[0] for c_ in t_] for t_ in HF], [[HT[c_[1]] for c_ in t_] for t_ in HF], [os.path.join(hat, 'XMAS_HAT.png')] * len(HF))
        # what comes through the cloth: seen first from outside, over the brim
        from mathutils.bvhtree import BVHTree
        cloth = BVHTree.FromPolygons([tuple(v) for v in HV @ M + at], [[c_[0] for c_ in t_] for t_ in HF])
        ti = np.vstack(tris); C = P[ti].mean(1); core = at + np.array([0, 2., 0]); bad = {}
        U = np.diag(1 / S) @ np.eye(3); q = (C - at) @ np.linalg.inv(M)
        for c_, q_ in zip(C[q[:, 1] > .02], q[q[:, 1] > .02]):
            d = c_ - core; l = np.linalg.norm(d)
            h_ = cloth.ray_cast(tuple(core), tuple(d / l))
            if h_[0] is not None and h_[3] < l - .05 and l < 26:
                w_ = 'atras' if c_[2] < mid[2] - 6 else 'frente' if c_[2] > mid[2] + 6 else 'lado'
                bad[w_] = bad.get(w_, 0) + 1
        print('HEAD    fuera de la tela', who, bad, 'de', int((q[:, 1] > .02).sum()))
        cam.data.ortho_scale = 58
        for name, az in (('0', 0), ('1', 90), ('2', 180), ('3', -90), ('4', 40)):
            r = math.radians(az); d = np.array([math.sin(r), -math.cos(r), 0])
            cam.location = d * 300 + np.array([0, 0, 8]); cam.rotation_euler = (math.pi / 2, 0, r)
            sc.render.filepath = os.path.join(out, who + '_' + name + '.png'); bpy.ops.render.render(write_still=True)
        for o in (a_, b_): bpy.data.objects.remove(o)
    open(os.path.join(out, 'lines.txt'), 'w').write('\n'.join(lines) + '\n')


HALF = (.20, .21)                       # the hat's inside at the brim, half
main()
