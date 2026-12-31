"""The torn rocks at the feet of the towers: against the base's front and round its sides, as the
arcade's. Modelled and baked in Blender; their stone's colour is that of the spikes
(tools/art/towers_painter.py), laid on from three sides.

    blender -b -P tools/art/tower_crags.py -- crag0..crag3 godot/tower
"""
import bpy, sys, math
from mathutils import Vector, noise
what, out = sys.argv[sys.argv.index('--') + 1:][:2]; seed = int(what[-1])
bpy.ops.wm.read_factory_settings(use_empty=True); sc = bpy.context.scene
off = Vector((seed * 17.3 + 4.7, 2.9, seed * 6.1))
def fbm(p, o=5): return noise.fractal(p + off, 1.0, 2.05, o, noise_basis='PERLIN_ORIGINAL')
def ridge(p, o=5): return noise.ridged_multi_fractal(p + off, 0.9, 2.1, o, 1.0, 2.0, noise_basis='PERLIN_ORIGINAL')
# each peak: x, towards who looks, its top, half its width, half its depth, where its top leans to, how blunt
PEAKS = [
    # broken and low at the left, a fang at the right
    [(-.56, .24, .70, .62, .34, -.02, .62), (-.17, .20, .56, .40, .30, .12, .85), (.58, .20, 1.02, .36, .30, -.13, 1.25), (.92, .30, .42, .66, .34, -.22, .9),
     (-1.22, -.12, .72, .62, .46, .30, .95), (1.34, -.16, .60, .60, .46, -.32, .8)],
    # nearly bare: a slab torn up on its left side, rubble in front
    [(-1.42, -.30, 1.62, .66, .46, .26, 1.05), (-.78, .30, .62, .50, .34, .22, .8), (.10, .34, .16, .55, .32, .05, .6), (.70, .30, .30, .42, .30, -.10, .7), (1.30, -.2, .34, .5, .4, -.2, .8)],
    # half buried: one mass that climbs to the right and over the first row's edge
    [(.30, .30, .74, .80, .40, .16, .62), (.86, .16, 1.10, .50, .38, .10, 1.0), (1.30, -.10, .96, .60, .50, -.18, .8), (-.52, .36, .34, .60, .36, .20, .7), (-1.30, -.3, .50, .46, .4, .1, 1.1)],
    # two horns that lean apart, a gap between
    [(-.80, .26, 1.12, .40, .32, -.30, 1.15), (-.40, .32, .46, .46, .32, -.16, .7), (.98, .24, .82, .52, .36, .34, .9), (1.40, .05, .40, .6, .4, .2, .7), (-1.36, -.12, .56, .6, .44, -.14, .75), (.42, .40, .10, .4, .3, 0, .6)]][seed]
LOW = -0.45; N, M = 220, 230; V = []; F = []
for k, (x, y, top, w, d, lean, blunt) in enumerate(PEAKS):
    b = len(V); H = top - LOW
    for j in range(M + 1):
        t = j / M
        for i in range(N):
            g = i / N * math.tau; c, s = math.cos(g), math.sin(g)
            q = Vector((c * .9 + k * 3.1, s * .9, t * 1.5 + math.sin(g * 2 + k) * .22 + c * lean * 1.5))
            layer = ridge(Vector((q.x * 1.25, q.y * 1.25, q.z * .75))) - 1                 # folds that run up to the peak
            r = ((1 - t) ** blunt * 1.02 + .02) * (1 + .52 * layer + .20 * fbm(q * 3.0) + .09 * (ridge(q * 6) - 1))
            V.append((x + c * r * w + lean * t ** 1.4 + .035 * fbm(Vector((t * 5, k, 2))) * t, -y + s * r * d, LOW + t * H * (1 + .22 * fbm(Vector((c * 1.9 + k * 2.3, s * 1.9, 5))))))
    F += [(b + j * N + i, b + j * N + (i + 1) % N, b + (j + 1) * N + (i + 1) % N, b + (j + 1) * N + i) for j in range(M) for i in range(N)]
    F += [tuple(b + i for i in reversed(range(N))), tuple(b + M * N + i for i in range(N))]
m = bpy.data.meshes.new(what); m.from_pydata(V, [], F); h = bpy.data.objects.new(what + '_high', m); sc.collection.objects.link(h)
bpy.context.view_layer.objects.active = h; h.select_set(True)
def mod(o, type_, **k):
    x = o.modifiers.new(type_, type_)
    for n, v in k.items(): setattr(x, n, v)
    bpy.ops.object.modifier_apply(modifier=x.name)
mod(h, 'REMESH', mode='VOXEL', voxel_size=.0095)
N_ = [v.normal.copy() for v in h.data.vertices]
for v, n in zip(h.data.vertices, N_):               # its grain, longer along the folds
    p = v.co; v.co = p + n * (.016 * (ridge(Vector((p.x * 6, p.y * 6, p.z * 2.4)), 4) - 1) + .007 * fbm(p * 16, 4))
h.data.shade_smooth()
o = h.copy(); o.data = h.data.copy(); o.name = what; sc.collection.objects.link(o); h.select_set(False); bpy.context.view_layer.objects.active = o; o.select_set(True)
mod(o, 'DECIMATE', ratio=14000 / (2 * len(o.data.polygons))); mod(o, 'TRIANGULATE')
bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT')
bpy.ops.uv.smart_project(angle_limit=math.radians(62), island_margin=.004, area_weight=.3); bpy.ops.object.mode_set(mode='OBJECT')

# ---- what the fine one says to the light one's pictures
sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.view_settings.view_transform = 'Standard'
def material(ob):
    m = bpy.data.materials.new('s'); m.use_nodes = True; ob.data.materials.clear(); ob.data.materials.append(m); m.node_tree.nodes.clear(); return m.node_tree
nt = material(h); L = nt.links.new
def nd(k, **a):
    n = nt.nodes.new(k)
    for x, v in a.items(): setattr(n, x, v)
    return n
pos = nd('ShaderNodeNewGeometry'); mp = nd('ShaderNodeMapping'); mp.inputs['Scale'].default_value = (.62, .62, .42); L(pos.outputs['Position'], mp.inputs[0])
def stone(end, space):
    t = nd('ShaderNodeTexImage', projection='BOX', projection_blend=.35); t.image = bpy.data.images.load('%s/spike%d%s.jpg' % (out, seed, end)); t.image.colorspace_settings.name = space; L(mp.outputs[0], t.inputs[0]); return t.outputs[0]
col, orh = stone('', 'sRGB'), stone('_o', 'Non-Color')
ao = nd('ShaderNodeAmbientOcclusion', samples=8); ao.inputs['Distance'].default_value = .22
def mix(kind, f, a, b):
    n = nd('ShaderNodeMix', data_type='RGBA', blend_type=kind); [L(x, n.inputs[i]) if hasattr(x, 'is_linked') else setattr(n.inputs[i], 'default_value', x) for i, x in ((0, f), (6, a), (7, b))]; return n.outputs[2]
def ramp(v, *p):
    n = nd('ShaderNodeValToRGB'); L(v, n.inputs[0])
    for e, (at, g) in zip(n.color_ramp.elements, p): e.position = at; e.color = (g, g, g, 1)
    return n.outputs[0]
hollow = ramp(ao.outputs['AO'], (.25, 0), (.85, 1)); worn = ramp(pos.outputs['Pointiness'], (.51, 0), (.60, .55))
c = mix('MIX', hollow, (.012, .008, .006, 1), col); c = mix('MIX', worn, c, (.36, .25, .17, 1))
sep = nd('ShaderNodeSeparateColor'); L(orh, sep.inputs[0]); com = nd('ShaderNodeCombineColor'); L(ao.outputs['AO'], com.inputs[0]); L(sep.outputs[1], com.inputs[1])
bump = nd('ShaderNodeBump'); bump.inputs['Strength'].default_value = .35; bump.inputs['Distance'].default_value = .02; L(sep.outputs[2], bump.inputs['Height'])
bsdf = nd('ShaderNodeBsdfDiffuse'); L(bump.outputs[0], bsdf.inputs['Normal']); em = nd('ShaderNodeEmission'); mo = nd('ShaderNodeOutputMaterial')
lo = material(o); it = lo.nodes.new('ShaderNodeTexImage'); lo.nodes.active = it
b = sc.render.bake; b.use_selected_to_active = True; b.cage_extrusion = .03; b.max_ray_distance = .07; b.margin = 12
h.select_set(True)
for end, src, kind, n in (('', c, 'EMIT', 12), ('_o', com.outputs[0], 'EMIT', 12), ('_n', None, 'NORMAL', 4)):
    im = bpy.data.images.new('b' + end, 2048, 2048); im.colorspace_settings.name = 'sRGB' if end == '' else 'Non-Color'; it.image = im; sc.cycles.samples = n; b.margin = 12
    if src: L(src, em.inputs[0])
    L((em if src else bsdf).outputs[0], mo.inputs[0]); bpy.ops.object.bake(type=kind)
    im.filepath_raw = '%s/%s%s.jpg' % (out, what, end); im.file_format = 'JPEG'; im.save(quality=88)
h.select_set(False); bpy.ops.export_scene.gltf(filepath='%s/%s.glb' % (out, what), export_format='GLB', use_selection=True, export_materials='NONE', export_tangents=True)
print('HECHO', what, len(o.data.polygons), len(h.data.polygons))
