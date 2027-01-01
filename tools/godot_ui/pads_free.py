"""The other four pads: models people share for free, made ready for the game.

blender --background --factory-startup --python tools/godot_ui/pads_free.py -- <ps|p4|xb|ns> <downloads dir> <work dir>

godot/ui/pads/CREDITS.md says who made each. One mesh, 1 unit = 100 mm, facing
+z, its pictures at 1K, at most ~60,000 faces; writes <work dir>/pad_<k>.blend.
"""
import bpy, sys, glob
from mathutils import Matrix, Vector
k, src, out = sys.argv[-3:]
WIDE = {'ps': 1.60, 'p4': 1.61, 'xb': 1.53, 'ns': 1.52}      # the real ones', in 100 mm
BACK = {'ps'}                            # facing +y in its file, not -y
TILT = {'xb': 33.0}                      # its front looks up this many degrees
bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete()
f = [g for g in glob.glob(src + '/' + k + '/**/*', recursive=True) if g.lower().endswith('.glb')][0]
bpy.ops.import_scene.gltf(filepath=f); bpy.context.view_layer.update()
ms = [o for o in bpy.context.scene.objects if o.type == 'MESH']
turn = Matrix.Rotation(-1.5707963, 4, 'X')                     # Blender's front (-y) to +z
if k in BACK: turn = turn @ Matrix.Rotation(3.14159265, 4, 'Z')
if k in TILT: turn = Matrix.Rotation(TILT[k] * 3.14159265 / 180, 4, 'X') @ turn
for o in ms:
    me = o.data.copy(); me.transform(turn @ o.matrix_world); o.data = me; o.parent = None; o.matrix_world = Matrix()
c = [v.co for o in ms for v in o.data.vertices]
lo = Vector([min(v[i] for v in c) for i in range(3)]); hi = Vector([max(v[i] for v in c) for i in range(3)])
s = WIDE[k] / (hi.x - lo.x); T = Matrix.Scale(s, 4) @ Matrix.Translation(-(lo + hi) / 2)
faces = sum(len(o.data.polygons) for o in ms)
for o in bpy.context.scene.objects: o.select_set(o in ms)
for o in ms:
    o.data.transform(T)
    if faces > 70000:
        bpy.context.view_layer.objects.active = o
        d = o.modifiers.new('d', 'DECIMATE'); d.ratio = 60000 / faces; bpy.ops.object.modifier_apply(modifier='d')
    for p in o.data.polygons: p.use_smooth = True
bpy.context.view_layer.objects.active = ms[0]; bpy.ops.object.join(); o = bpy.context.object; o.name = 'body'
for x in list(bpy.data.objects):
    if x is not o: bpy.data.objects.remove(x)
for m in o.data.materials:
    m.surface_render_method = 'DITHERED'
    if k == 'ps' and m.name == '1001': continue     # the clear caps over its buttons' signs
    b = next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
    for l in list(m.node_tree.links):    # nothing else is see-through
        if l.to_socket == b.inputs['Alpha']: m.node_tree.links.remove(l)
    b.inputs['Alpha'].default_value = 1
for i in bpy.data.images:
    if i.source == 'FILE' and max(i.size) > 1024: i.scale(1024 * i.size[0] // max(i.size), 1024 * i.size[1] // max(i.size))
    if i.size[0] and i.source == 'FILE': i.pack()
bpy.ops.wm.save_as_mainfile(filepath=out + '/pad_' + k + '.blend')
print('PAD', k, faces, '->', len(o.data.polygons), 'size', (hi - lo) * s, 'mats', [m.name for m in o.data.materials])
