"""The towers of the Godot version, modelled in Blender (nothing of any game's). Their
stone is Substance Painter's: tools/art/towers_painter.py.

    blender -b -P tools/art/towers.py -- <what> <work folder>
    blender -b -P tools/art/towers.py -- join <work folder> godot/tower

what: block0 block1 block2 (one of the tower's rows, 2 x 1 x 1, its window at the
right), base (the one it stands on, no window), plaque (the frame that climbs with
the player's face), spike0..spike3, ground; each kept as <what>.blend, its fine
mesh and its light one. moon: moon.jpg. join: low.fbx and high.fbx for Painter, a
picture a piece, and each piece's .glb for the game.
"""
import bpy, sys, math, random
import numpy as np
from mathutils import Vector, noise
a = sys.argv[sys.argv.index('--') + 1:]; what, out = a[0], a[1]
bpy.ops.wm.read_factory_settings(use_empty=True); sc = bpy.context.scene
PIECES = ['block0', 'block1', 'block2', 'base', 'plaque', 'spike0', 'spike1', 'spike2', 'spike3', 'ground']
if what == 'join':
    low, high = [], []
    for i, n in enumerate(PIECES):
        with bpy.data.libraries.load('%s/%s.blend' % (out, n)) as (f, t): t.objects = f.objects
        for o in t.objects:
            sc.collection.objects.link(o); (high if o.name.endswith('_high') else low).append(o)
    def only(l): bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o in l]; bpy.context.view_layer.objects.active = l[0]
    for o in low:
        only([o]); bpy.ops.export_scene.gltf(filepath='%s/%s.glb' % (a[2], o.name[:-4]), export_format='GLB', use_selection=True, export_materials='NONE', export_tangents=True)
    for l in (low, high):               # apart from one another, so that none shades the next
        for o in l: o.location.x = 14 * PIECES.index(o.name.rsplit('_', 1)[0]) + (60 if 'ground' in o.name else 0)
        only(l); bpy.ops.export_scene.fbx(filepath='%s/%s.fbx' % (out, 'low' if l is low else 'high'), use_selection=True, mesh_smooth_type='OFF', bake_anim=False, add_leaf_bones=False)
    print('HECHO', len(low), len(high), sum(len(o.data.polygons) for o in low), sum(len(o.data.polygons) for o in high)); sys.exit(0)
seed = int(what[-1]) if what[-1].isdigit() else 7; kind = what.rstrip('0123456789'); random.seed(seed * 31 + len(kind))
off = Vector((seed * 13.7 + 3.1, seed * 5.3, len(kind) * 2.9))

def fbm(p, octaves=5): return noise.fractal(p + off, 1.0, 2.05, octaves, noise_basis='PERLIN_ORIGINAL')
def ridge(p, octaves=5): return noise.ridged_multi_fractal(p + off, 0.9, 2.1, octaves, 1.0, 2.0, noise_basis='PERLIN_ORIGINAL')
def smooth(a, b, x): t = min(max((x - a) / (b - a), 0), 1); return t * t * (3 - 2 * t)
def obj(name, verts, faces):
    m = bpy.data.meshes.new(name); m.from_pydata(verts, [], faces); m.validate(); o = bpy.data.objects.new(name, m); sc.collection.objects.link(o)
    bpy.context.view_layer.objects.active = o; o.select_set(True); return o
def mod(o, type_, **k):
    m = o.modifiers.new(type_, type_)
    for n, v in k.items(): setattr(m, n, v)
    bpy.ops.object.modifier_apply(modifier=m.name)
def box(name, x0, x1, y0, y1, z0, z1):
    v = [(x, y, z) for x in (x0, x1) for y in (y0, y1) for z in (z0, z1)]
    return obj(name, v, [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)])

# the window, where the game hangs the opponent's face: x -0.18..+0.79 of a block 2 wide about 0
WIN = (0.18, 0.787, 0.146, 0.854)
def stone(o, rough, chips, window):
    """worn: its corners eaten, its faces uneven; the window's edge left straight"""
    normals = [v.normal.copy() for v in o.data.vertices]      # first: asked for after a point moves, all are made again
    for v, n in zip(o.data.vertices, normals):
        p = v.co.copy()
        keep = 1.0
        if window and p.y < 0.3:
            d = max(WIN[0] - p.x, p.x - WIN[1], WIN[2] - p.z, p.z - WIN[3]); keep = smooth(0.06, 0.13, d) if d > 0 else 0.0
        h = rough * (fbm(p * 1.9) * 0.7 + (ridge(p * 3.2) - 1.0) * 0.35 + fbm(p * 9.0) * 0.20 + (ridge(p * 14.0, 4) - 1.0) * 0.10)
        edge = smooth(0.86, 1.0, abs(p.x)) + smooth(0.36, 0.5, abs(p.z - 0.5)) if kind in ('block', 'base') else 0
        h -= chips * edge * max(0.0, fbm(p * 4.3 + Vector((9, 1, 4))) + 0.05)
        v.co = p + n * h * keep
if kind in ('block', 'base'):
    o = box('b', -0.985, 0.985, 0.0, 1.0, 0.018, 0.982); mod(o, 'BEVEL', width=0.075, segments=3)
    if kind == 'block':
        cut = box('c', WIN[0], WIN[1], -0.2, 0.20, WIN[2], WIN[3]); bpy.context.view_layer.objects.active = o; mod(o, 'BOOLEAN', object=cut, operation='DIFFERENCE', solver='EXACT'); bpy.data.objects.remove(cut)
        lip = box('l', WIN[0] - .055, WIN[1] + .055, -0.2, 0.035, WIN[2] - .055, WIN[3] + .055); bpy.context.view_layer.objects.active = o; mod(o, 'BOOLEAN', object=lip, operation='DIFFERENCE', solver='EXACT'); bpy.data.objects.remove(lip)
    mod(o, 'REMESH', mode='VOXEL', voxel_size=0.0115); mod(o, 'SMOOTH', factor=0.5, iterations=2)
    stone(o, 0.030, 0.10, kind == 'block')
elif kind == 'plaque':
    # over the window's size, thick enough to stand out of the block and to go up over its joints
    w, h, t = (WIN[1] - WIN[0]) / 2, (WIN[3] - WIN[2]) / 2, 0.075; o = box('b', -w - t, w + t, -0.06, 0.07, -h - t, h + t); mod(o, 'BEVEL', width=0.022, segments=2)
    cut = box('c', -w, w, -0.3, 0.015, -h, h); bpy.context.view_layer.objects.active = o; mod(o, 'BOOLEAN', object=cut, operation='DIFFERENCE', solver='EXACT'); bpy.data.objects.remove(cut)
    mod(o, 'REMESH', mode='VOXEL', voxel_size=0.0055); mod(o, 'SMOOTH', factor=0.5, iterations=2)
    normals = [v.normal.copy() for v in o.data.vertices]
    for v, n in zip(o.data.vertices, normals):
        p = v.co.copy()
        if abs(p.x) > w - .004 or abs(p.z) > h - .004: v.co = p + n * 0.010 * (fbm(p * 7) + (ridge(p * 11) - 1) * 0.4)
elif kind == 'spike':
    # a rock torn upwards: layers that lean, sharp at its top
    tall, wide, lean = [(1.9, 0.95, 0.5), (1.55, 0.75, -0.35), (2.3, 0.7, 0.25), (1.25, 0.85, 0.15)][seed]; N, M = 300, 260; V = []; F = []
    for j in range(M + 1):
        t = j / M
        for i in range(N):
            g = i / N * math.tau; r = wide * ((1 - t) ** 1.25 * 0.92 + 0.012) * (1 + 0.55 * (1 - t) ** 4)
            q = Vector((math.cos(g) * 0.9, math.sin(g) * 0.9, t * 2.3 + math.sin(g + seed) * 0.35)); layer = ridge(Vector((q.x * 1.5, q.y * 1.5, q.z * 0.55))) - 1.0
            r *= 1 + 0.42 * layer + 0.22 * fbm(q * 3.1) + 0.10 * (ridge(q * 5.5) - 1)
            V.append((math.cos(g) * r * 1.15 + lean * t * t * tall * 0.6 + 0.10 * fbm(Vector((t * 3, 1, 2))), math.sin(g) * r * 0.8, t * tall * (1 + 0.10 * fbm(Vector((math.cos(g) * 1.6, math.sin(g) * 1.6, 5)))) - 0.25))
    F = [(j * N + i, j * N + (i + 1) % N, (j + 1) * N + (i + 1) % N, (j + 1) * N + i) for j in range(M) for i in range(N)]; o = obj('b', V, F)
elif kind == 'ground':
    # broken earth out to a line of low hills; flat where the towers stand
    N, M = 420, 270; V = []
    for j in range(M + 1):
        y = -12 + 92 * (j / M) ** 1.7
        for i in range(N + 1):
            x = (i / N * 2 - 1) * (26 + max(y, 0) * 0.95); p = Vector((x * 0.16, y * 0.16, 0)); far = smooth(9, 60, y)
            h = (ridge(p * 1.7) - 1) * 0.28 + fbm(p * 5) * 0.10
            h += far * (max(0, fbm(Vector((x * 0.050, y * 0.035, 3))) + 0.28) * 11 + (ridge(Vector((x * 0.09, y * 0.07, 1))) - 1) * 1.7)
            calm = smooth(0.0, 1.0, min(max(abs(x + 1.5) - 6.4, 0), 1)) if -0.4 < y < 1.6 else 1.0; V.append((x, y, h * (0.35 + 0.65 * calm)))
    F = [(j * (N + 1) + i, j * (N + 1) + i + 1, (j + 1) * (N + 1) + i + 1, (j + 1) * (N + 1) + i) for j in range(M) for i in range(N)]; o = obj('b', V, F)
elif kind == 'moon':
    bpy.ops.mesh.primitive_plane_add(size=2); o = bpy.context.object
if kind in ('block', 'base', 'plaque'):       # nobody sees its back
    import bmesh; q = bmesh.new(); q.from_mesh(o.data); back = .93 if kind != 'plaque' else -.055
    bmesh.ops.delete(q, geom=[f for f in q.faces if (f.calc_center_median().y > back if kind != 'plaque' else f.calc_center_median().y > .055)], context='FACES'); q.to_mesh(o.data); q.free()
bpy.ops.object.shade_smooth()

if kind == 'moon':
    m = bpy.data.materials.new('s'); m.use_nodes = True; nt = m.node_tree; nt.nodes.clear(); L = nt.links.new
    def nd(t, **k):
        n = nt.nodes.new(t)
        for q, v in k.items():
            if q in n.inputs: n.inputs[q].default_value = v
            else: setattr(n, q, v)
        return n
    co = nd('ShaderNodeTexCoord'); shift = nd('ShaderNodeVectorMath', operation='ADD'); shift.inputs[1].default_value = off; L(co.outputs['Object'], shift.inputs[0]); P = shift.outputs[0]
    def tex(scale, detail=8, rough=0.6, warp=0.0):
        n = nd('ShaderNodeTexNoise', Scale=scale, Detail=detail, Roughness=rough, Distortion=warp); L(P, n.inputs['Vector']); return n.outputs[0]
    def math_(op, x, y):
        n = nd('ShaderNodeMath', operation=op)
        for i, v in enumerate((x, y)):
            if isinstance(v, (int, float)): n.inputs[i].default_value = v
            else: L(v, n.inputs[i])
        return n.outputs[0]
    def ramp(x, *stops):
        n = nd('ShaderNodeValToRGB'); L(x, n.inputs[0]); e = n.color_ramp.elements
        while len(e) < len(stops): e.new(0.5)
        for q, (at, c) in zip(e, stops): q.position = at; q.color = (*c, 1) if len(c) == 3 else c
        return n.outputs[0]
    def mix(f, x, y, how='MIX'):
        n = nd('ShaderNodeMix', data_type='RGBA', blend_type=how); 
        for i, v in ((0, f), (6, x), (7, y)):
            if isinstance(v, (int, float)): n.inputs[i].default_value = v
            elif isinstance(v, tuple): n.inputs[i].default_value = (*v, 1)
            else: L(v, n.inputs[i])
        return n.outputs[2]
    # a disc seen flat: worn yellow and orange, seas of red
    e = tex(4.6, 12, 0.72, 0.15); s_ = tex(2.6, 6, 0.55, 0.2); f_ = tex(24, 8, 0.75)
    c = ramp(e, (0.30, (0.33, 0.045, 0.006)), (0.47, (0.72, 0.20, 0.018)), (0.62, (0.98, 0.50, 0.07)), (0.78, (1.0, 0.72, 0.22)))
    c = mix(ramp(s_, (0.53, (0, 0, 0)), (0.62, (0.85,) * 3)), c, (0.55, 0.030, 0.006)); c = mix(0.55, c, ramp(f_, (0.3, (0.2,) * 3), (0.7, (0.85,) * 3)), 'OVERLAY')
    em = nd('ShaderNodeEmission'); L(c, em.inputs[0]); mo = nd('ShaderNodeOutputMaterial'); L(em.outputs[0], mo.inputs[0]); o.data.materials.append(m)
    im = bpy.data.images.new('moon', 512, 512); it = nd('ShaderNodeTexImage'); it.image = im; nt.nodes.active = it; sc.render.engine = 'CYCLES'; sc.cycles.samples = 4; sc.view_settings.view_transform = 'Standard'
    bpy.ops.object.bake(type='EMIT'); im.filepath_raw = out + '/moon.jpg'; im.file_format = 'JPEG'; im.save(quality=90); print('HECHO moon'); sys.exit(0)

# ---- the light one, of it, and unwrapped
LOW = {'block': 5000, 'base': 4000, 'plaque': 2600, 'spike': 5000, 'ground': 60000}[kind]
o.name = what + '_high'; h = o; o = h.copy(); o.data = h.data.copy(); o.name = what + '_low'; sc.collection.objects.link(o); h.select_set(False)
bpy.context.view_layer.objects.active = o; o.select_set(True)
mod(o, 'TRIANGULATE'); mod(o, 'DECIMATE', ratio=min(LOW / len(o.data.polygons), 1)); mod(o, 'WEIGHTED_NORMAL', keep_sharp=False)
uv = (o.data.uv_layers.active or o.data.uv_layers.new(name='uv')) if kind != 'moon' else None
def lay(at): 
    for l in o.data.loops: uv.data[l.index].uv = at(o.data.vertices[l.vertex_index].co)
if kind == 'ground':
    lay(lambda p: (p.x / (26 + max(p.y, 0) * .95) * .499 + .5, max((p.y + 12) / 92, 0) ** (1 / 1.7) * .998 + .001))
elif kind == 'spike':
    # round it, a face over the seam goes on past 1: its picture repeats
    for f in o.data.polygons:
        g = [math.atan2(o.data.vertices[v].co.y, o.data.vertices[v].co.x - lean * max(o.data.vertices[v].co.z / tall, 0) ** 2 * tall * .6) / math.tau % 1 for v in f.vertices]
        if max(g) - min(g) > .5: g = [x + 1 if x < .5 else x for x in g]
        for l, x in zip(f.loop_indices, g): uv.data[l].uv = (x * .94 + .002, min(max((o.data.vertices[o.data.loops[l].vertex_index].co.z + .3) / (tall * 1.15 + .3), 0), 1) * .996 + .002)
elif kind != 'moon':
    # each side of it flat on the picture, most of it for the front; what is inside the window apart
    X, Z = (1.0, 1.0) if kind != 'plaque' else ((WIN[1] - WIN[0]) / 2 + .09, ((WIN[3] - WIN[2]) / 2 + .09) * 2); Z0 = 0 if kind != 'plaque' else -Z / 2
    for f in o.data.polygons:
        n, m_ = f.normal, f.center; inside = kind == 'plaque' and max(abs(m_.x) / (X - .09), abs(m_.z) / (Z / 2 - .09)) < 1.02 or kind == 'block' and WIN[0] - .06 < m_.x < WIN[1] + .06 and WIN[2] - .06 < m_.z < WIN[3] + .06
        side = 'y' if abs(n.y) > .5 or max(abs(n.x), abs(n.z)) < .6 else 'x' if abs(n.x) > abs(n.z) else 'z'
        for l in f.loop_indices:
            p = o.data.vertices[o.data.loops[l].vertex_index].co; x, y, z = (p.x + X) / (2 * X), p.y + (.08 if kind == 'plaque' else 0), (p.z - Z0) / Z
            y = min(max(y / (1.0 if kind != 'plaque' else .17), 0), 1)
            if side == 'y': q = (x * .98 + .01, z * .49 + .005)
            elif inside: q = ((.77 if n.x > 0 else .83) + y * .25 if side == 'x' else .77 + x * .2, .51 + z * .22 if side == 'x' else (.76 if n.z > 0 else .83) + y * .3)
            elif side == 'x': q = ((.01 if n.x < 0 else .39) + y * .35, .51 + z * .24)
            else: q = (.01 + x * .72, (.77 if n.z > 0 else .885) + y * .105)
            uv.data[l].uv = q
for x in (o, h):
    x.data.materials.clear(); x.data.materials.append(bpy.data.materials.get(what) or bpy.data.materials.new(what))
bpy.ops.wm.save_as_mainfile(filepath='%s/%s.blend' % (out, what), compress=True)
print('HECHO', what, len(o.data.polygons), len(h.data.polygons))
