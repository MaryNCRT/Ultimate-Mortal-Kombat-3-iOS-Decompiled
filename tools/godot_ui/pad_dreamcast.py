"""The Dreamcast pad: the one of Sonic Rumble's Dreamcast, with a finer mesh and in black.

blender --background --factory-startup --python tools/godot_ui/pad_dreamcast.py -- <Buddy_01_0028_05.gltf> <ControllerButtons.obj> <work dir>

The model is a console, its cable and a pad of 1,265 faces with a 256-pixel
picture. The pad and the cards in its slots are kept, straightened, rounded
(quads, its hard edges held, subdivided) and painted by what each part is: the
black of the Sega Sports pad (the scan in <work dir>/dc_front.png, whose
Dreamcast sign it wears too). The four buttons are Shenmue's, with their letters.
Writes <work dir>/pad_dc.blend, 1 unit = 100 mm, the front facing +z.
"""
import bpy, bmesh, sys, math, numpy as np
from mathutils import Vector, Matrix, kdtree
from mathutils.bvhtree import BVHTree
SRC, KEYS, W = sys.argv[-3:]
SIGN = .66                               # how high the sign is
bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete()
bpy.ops.import_scene.gltf(filepath=SRC); bpy.context.view_layer.update()
o = bpy.data.objects['Mesh_body']; me = o.data.copy(); me.transform(o.matrix_world)
im = next(i for i in bpy.data.images if 'body_col' in i.name); IW, IH = im.size; px = np.array(im.pixels[:]).reshape(IH, IW, 4)
for x in list(bpy.data.objects): bpy.data.objects.remove(x)
bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5); uv = bm.loops.layers.uv.active
def colour(f):
    x = sum(l[uv].uv.x for l in f.loops) / len(f.loops) % 1; y = sum(l[uv].uv.y for l in f.loops) / len(f.loops) % 1
    return px[min(int(y * IH), IH - 1), min(int(x * IW), IW - 1), :3]
def pieces(bm):
    out = []; seen = set()
    for v in bm.verts:
        if v in seen: continue
        st = [v]; seen.add(v); g = []
        while st:
            q = st.pop(); g.append(q)
            for e in q.link_edges:
                n = e.other_vert(q)
                if n not in seen: seen.add(n); st.append(n)
        out.append(g)
    return sorted(out, key=len, reverse=True)
mid = lambda g: sum((v.co for v in g), Vector()) / len(g)
ps = pieces(bm); shell = ps[1]; low = [min(v.co[i] for v in shell) for i in range(3)]; high = [max(v.co[i] for v in shell) for i in range(3)]
cable = ps[4]
part = {}                                # vertex -> what it belongs to
for g in ps:
    if g is ps[0] or g is cable: continue
    c = mid(g); n = len(g)
    if not all(low[i] - .004 < c[i] < high[i] + .01 for i in range(3)): continue
    name = {383: 'shell', 136: 'card', 71: 'stick', 24: 'dpad', 21: 'face', 15: 'start', 57: 'cardkey', 17: 'cardkey'}.get(n)
    if name:
        for v in g: part[v] = name
face = [g for g in ps if part.get(g[0]) == 'face']
near = lambda g, k: float(np.abs(np.mean([colour(f) for v in g for f in v.link_faces], 0) - k).sum())
HUES = {'b0': (.81, .25, .25), 'b1': (0, .41, .70), 'b2': (.90, .71, .14), 'b3': (.29, .73, .69)}
btn = {b: min(face, key=lambda g: near(g, np.array(k))) for b, k in HUES.items()}
C = np.array([mid(g)[:] for g in face]); n = Vector(np.linalg.svd(C - C.mean(0))[2][2]); n = n if n.z > 0 else -n
y = mid(btn['b3']) - mid(btn['b0']); y = (y - n * y.dot(n)).normalized()
bmesh.ops.delete(bm, geom=[v for v in bm.verts if v not in part], context='VERTS')
bm.transform(Matrix((y.cross(n), y, n)).to_4x4())
# straight: turned until its halves are one another's mirror
S = np.array([v.co[:] for v in bm.verts if part[v] == 'shell']); S -= (S.max(0) + S.min(0)) / 2
def turned(p): return np.array(Matrix.Rotation(p[0], 3, 'Y') @ Matrix.Rotation(p[1], 3, 'Z'))
def uneven(p):
    q = S @ turned(p).T; q = q - [(q[:, 0].max() + q[:, 0].min()) / 2, 0, 0]
    t = kdtree.KDTree(len(q)); [t.insert(Vector(a), i) for i, a in enumerate(q)]; t.balance()
    return np.mean([min(t.find(Vector((-a[0], a[1], a[2])))[2], .02) for a in q])
best = min(((uneven((a, b)), a, b) for a in np.radians(np.arange(-14, 14.1, 1)) for b in np.radians(np.arange(-6, 6.1, 1))))
for step in (.5, .25, .1):
    d = math.radians(step); best = min((uneven((best[1] + i * d, best[2] + j * d)), best[1] + i * d, best[2] + j * d) for i in (-1, 0, 1) for j in (-1, 0, 1))
print('straightened by', [round(math.degrees(v), 2) for v in best[1:]], 'left', best[0])
bm.transform(Matrix(turned(best[1:])).to_4x4())
P = [v.co for v in bm.verts if part[v] == 'shell']
lo = Vector([min(v[i] for v in P) for i in range(3)]); hi = Vector([max(v[i] for v in P) for i in range(3)])
k = 1.62 / (hi.x - lo.x); bm.transform(Matrix.Scale(k, 4) @ Matrix.Translation(-(lo + hi) / 2)); print('size', (hi - lo) * k)

def mat(name, c, rough=.45, tex=None):
    m = bpy.data.materials.new(name); m.use_nodes = True; b = next(q for q in m.node_tree.nodes if q.type == 'BSDF_PRINCIPLED')
    b.inputs['Roughness'].default_value = rough
    b.inputs['Base Color'].default_value = tuple(c) + (1,)
    if tex:
        t = m.node_tree.nodes.new('ShaderNodeTexImage'); t.image = tex
        m.node_tree.links.new(t.outputs[0], b.inputs['Base Color']); m.node_tree.links.new(t.outputs[1], b.inputs['Alpha']); m.surface_render_method = 'BLENDED'
    return m
M = {'shell': mat('shell', (.0085, .0085, .009), .42), 'plate': mat('plate', (.012, .012, .013), .48), 'line': mat('line', (.002, .002, .002), .7),
     'grey': mat('grey', (.030, .030, .032), .38), 'card': mat('card', (.60, .59, .55), .5), 'key': mat('key', (.10, .11, .30), .5),
     'lcd': mat('lcd', (.17, .27, .21), .25)}
where = {b: mid(g) for b, g in btn.items()}
wide = {b: .060 for b in btn}
for v in bm.verts:                       # one corner of a card stands up like a horn
    if part[v] == 'card' and v.co.y > .79: v.co.y = .745
objs = []
def cut(names, title, levels, hard, paint, soft=2):
    """The pieces of those names as an object of their own, finer."""
    keep = {v for v in bm.verts if part[v] in names}; idx = {}
    b2 = bmesh.new()
    for v in keep: idx[v] = b2.verts.new(v.co)
    slots = []
    for f in bm.faces:
        if f.verts[0] in keep:
            try: g = b2.faces.new([idx[v] for v in f.verts])
            except ValueError: continue
            m = paint(colour(f), f); g.material_index = slots.index(m) if m in slots else (slots.append(m), len(slots) - 1)[1]
    b2.normal_update()
    if levels: bmesh.ops.join_triangles(b2, faces=b2.faces[:], cmp_materials=True, angle_face_threshold=math.radians(28), angle_shape_threshold=math.radians(60))
    cr = b2.edges.layers.float.new('crease_edge')
    for e in b2.edges:
        a = e.calc_face_angle(0) if len(e.link_faces) == 2 else 9
        if a > math.radians(hard): e[cr] = .75 if a > math.radians(hard + 18) else .35
        elif len(e.link_faces) == 2 and e.link_faces[0].material_index != e.link_faces[1].material_index: e[cr] = .5
    x = bpy.data.meshes.new(title); b2.to_mesh(x); b2.free(); ob = bpy.data.objects.new(title, x); bpy.context.scene.collection.objects.link(ob)
    for m in slots: x.materials.append(M[m])
    bpy.context.view_layer.objects.active = ob; ob.select_set(True)
    if levels:
        s = ob.modifiers.new('s', 'SUBSURF'); s.levels = s.render_levels = levels; bpy.ops.object.modifier_apply(modifier='s')
        s = ob.modifiers.new('m', 'SMOOTH'); s.factor = .5; s.iterations = soft; bpy.ops.object.modifier_apply(modifier='m')
    for p in x.polygons: p.use_smooth = True
    x.set_sharp_from_angle(angle=math.radians(50))
    objs.append(ob); print(title, len(x.polygons), slots); return ob
def shell_paint(c, f):
    if c.max() < .5: return 'line'
    if c[2] < .73 and c.max() < .765: return 'plate'
    return 'shell'
SH = cut({'shell'}, 'shell', 3, 55, shell_paint, 10)
cut({'stick'}, 'stick', 2, 60, lambda c, f: 'grey')
cut({'dpad', 'start'}, 'dpad', 0, 60, lambda c, f: 'grey')
b = objs[-1].modifiers.new('b', 'BEVEL'); b.width = .012; b.segments = 3; b.limit_method = 'ANGLE'
cut({'card'}, 'card', 0, 40, lambda c, f: 'lcd' if c[2] > c[0] + .12 else 'card')
b = objs[-1].modifiers.new('b', 'BEVEL'); b.width = .006; b.segments = 2; b.limit_method = 'ANGLE'; b.angle_limit = .9
cut({'cardkey'}, 'cardkey', 0, 40, lambda c, f: 'key')
t = BVHTree.FromPolygons([v.co[:] for v in SH.data.vertices], [p.vertices[:] for p in SH.data.polygons])
was = set(bpy.data.objects); bpy.ops.wm.obj_import(filepath=KEYS); new = [q for q in bpy.data.objects if q not in was]; caps = {}
for q in new:                            # they stand up, their letters to -y
    x = q.data.copy(); x.transform(Matrix.Rotation(-math.pi / 2, 4, 'X') @ q.matrix_world); q.data = x; q.matrix_world = Matrix()
    c = sum((Vector(v) for v in q.bound_box), Vector()) / 8
    caps['b0' if c.y < -.01 else 'b3' if c.y > .08 else 'b2' if c.x < 0 else 'b1'] = q
    m = x.materials[0]; pic = next(n for n in m.node_tree.nodes if n.type == 'TEX_IMAGE').image; pic.scale(512, 512); pic.pack()
    b = next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED'); b.inputs['Roughness'].default_value = .3
    for l in list(m.node_tree.links):
        if l.to_socket == b.inputs['Alpha']: m.node_tree.links.remove(l)
    b.inputs['Alpha'].default_value = 1
    b2 = bmesh.new(); b2.from_mesh(x); bmesh.ops.remove_doubles(b2, verts=b2.verts, dist=1e-5); b2.to_mesh(x); b2.free()
    bpy.context.view_layer.objects.active = q; q.select_set(True)
    v = q.modifiers.new('s', 'SUBSURF'); v.levels = v.render_levels = 3; bpy.ops.object.modifier_apply(modifier='s')
    k = [v.co for v in x.vertices]; c = Vector([(min(v[i] for v in k) + max(v[i] for v in k)) / 2 for i in range(3)])
    x.transform(Matrix.Scale(.120 / (max(v.x for v in k) - min(v.x for v in k)), 4) @ Matrix.Translation(-c))
    x.transform(Matrix.Diagonal((1, 1, 2.2, 1)))    # a pressed coin there, a button here
    x.shade_smooth()
for n_ in ('b0', 'b1', 'b2', 'b3'):       # where its own flat ten-sided discs were
    q = caps[n_]; objs.append(q)
    # on the shell as it is now, leaning as it does there
    hits = [t.ray_cast(Vector((where[n_].x + r_ * math.cos(a_), where[n_].y + r_ * math.sin(a_), 3)), Vector((0, 0, -1))) for r_ in (.02, wide[n_]) for a_ in np.linspace(0, 5.5, 8)]
    nn = sum((h_[1] if h_[1].z > 0 else -h_[1] for h_ in hits), Vector()).normalized(); where[n_] = Vector((where[n_].x, where[n_].y, sum(h_[0].z for h_ in hits[:8]) / 8))
    q.data.transform(Matrix.Translation(where[n_]) @ Vector((0, 0, 1)).rotation_difference(nn).to_matrix().to_4x4() @ Matrix.Translation((0, 0, .004)))
# the sign, from the scan's own front: a small sheet lying on the shell
S = 2048; f = bpy.data.images.load(W + '/dc_front.png'); a = np.array(f.pixels[:]).reshape(S, S, 4)
box = (440, 560, 150, 246)               # x and y from the top, in its 1000ths
a = a[S - 1 - int(box[3] * 2.048):S - int(box[2] * 2.048), int(box[0] * 2.048):int(box[1] * 2.048)].copy()
a[..., 3] = np.clip((a[..., :3].max(-1) - .22) / .22, 0, 1); h, wd = a.shape[:2]
sign = bpy.data.images.new('sign', wd, h, alpha=True); sign.pixels.foreach_set(a.astype('f').ravel()); sign.filepath_raw = W + '/pad_dc_sign.png'; sign.file_format = 'PNG'; sign.save()
M['sign'] = mat('sign', (1, 1, 1), .4, bpy.data.images.load(W + '/pad_dc_sign.png'))
b2 = bmesh.new(); l2 = b2.loops.layers.uv.new(); grid = {}
sw = .30; sh = sw * h / wd; cy = SIGN
for j in range(9):
    for i in range(9):
        x_ = (i / 8 - .5) * sw; y_ = cy + (j / 8 - .5) * sh; hit = t.ray_cast(Vector((x_, y_, 3)), Vector((0, 0, -1)))[0]
        grid[i, j] = b2.verts.new((x_, y_, hit.z + .003))
for j in range(8):
    for i in range(8):
        q = b2.faces.new([grid[i, j], grid[i + 1, j], grid[i + 1, j + 1], grid[i, j + 1]])
        for l, (u_, v_) in zip(q.loops, ((i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1))): l[l2].uv = (u_ / 8, v_ / 8)
x = bpy.data.meshes.new('sign'); b2.to_mesh(x); b2.free(); x.materials.append(M['sign']); bpy.context.scene.collection.objects.link(bpy.data.objects.new('sign', x))
print('buttons', {b: [round(v, 3) for v in where[b]] for b in where})
for g in ('stick', 'dpad', 'start'):
    vs = [v.co for v in bm.verts if part[v] == g]; print(g, [round(sum(v[i] for v in vs) / len(vs), 3) for i in range(3)])
bpy.ops.wm.save_as_mainfile(filepath=W + '/pad_dc.blend')
