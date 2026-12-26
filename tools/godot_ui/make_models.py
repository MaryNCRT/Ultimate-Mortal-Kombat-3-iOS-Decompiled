"""The first screen's two objects, made in Blender (background):

    blender --background --factory-startup --python tools/godot_ui/make_models.py

godot/ui/box.glb      the big box of ULTIMATE
godot/ui/cabinet.glb  LEGACY's arcade machine
Materials are only names here: godot/choice.gd gives them their pictures. """
import bpy, bmesh, math, os
from mathutils import Vector

OUT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', 'godot', 'ui'))


def clear():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def mat(name):
    return bpy.data.materials.get(name) or bpy.data.materials.new(name)


def mesh(name, verts, faces, mats, uv=None, bevel=0.0, seg=2):
    """faces: (indices, material, [uvs]); z is up, -y the front"""
    me = bpy.data.meshes.new(name)
    me.from_pydata(verts, [], [f[0] for f in faces])
    for m in mats: me.materials.append(mat(m))
    l = me.uv_layers.new(name='UVMap')
    for p, f in zip(me.polygons, faces):
        p.material_index = mats.index(f[1])
        for k, li in enumerate(p.loop_indices):
            l.data[li].uv = f[2][k] if len(f) > 2 and f[2] else (0.5, 0.5)
    ob = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(ob)
    if bevel:
        b = ob.modifiers.new('b', 'BEVEL'); b.width = bevel; b.segments = seg; b.limit_method = 'ANGLE'; b.angle_limit = math.radians(25)
        b.harden_normals = True
    for p in me.polygons: p.use_smooth = True
    return ob


Q = [(0, 0), (1, 0), (1, 1), (0, 1)]


def block(name, x0, x1, y0, y1, z0, z1, m, bevel=0.0, front=None, left=None, right=None, side=None):
    v = [(x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1), (x0, y1, z0), (x1, y1, z0), (x1, y1, z1), (x0, y1, z1)]
    ms = [m] + [k for k in {front, left, right, side} if k and k != m]
    return mesh(name, v, [((0, 1, 2, 3), front or m, Q), ((5, 4, 7, 6), front or m, Q), ((4, 0, 3, 7), left or side or m, Q),
                          ((1, 5, 6, 2), right or side or m, Q), ((3, 2, 6, 7), m, Q), ((4, 5, 1, 0), m, Q)], ms, bevel=bevel)


def cyl(name, x, y, z, r, h, m, tilt=0.0, seg=24, bevel=0.0):
    bpy.ops.mesh.primitive_cylinder_add(vertices=seg, radius=r, depth=h, location=(x, y, z), rotation=(tilt, 0, 0))
    o = bpy.context.object; o.name = name; o.data.materials.append(mat(m))
    if bevel:
        b = o.modifiers.new('b', 'BEVEL'); b.width = bevel; b.segments = 2; b.limit_method = 'ANGLE'
    for p in o.data.polygons: p.use_smooth = True
    e = o.modifiers.new('e', 'EDGE_SPLIT'); e.split_angle = math.radians(40)
    return o


def ball(x, y, z, r, m):
    bpy.ops.mesh.primitive_uv_sphere_add(radius=r, location=(x, y, z), segments=24, ring_count=14)
    o = bpy.context.object; o.data.materials.append(mat(m))
    for p in o.data.polygons: p.use_smooth = True


def export(f):
    bpy.ops.export_scene.gltf(filepath=os.path.join(OUT, f), export_format='GLB', export_apply=True, export_yup=True,
                              export_materials='EXPORT', export_animations=False)


# the box: 1.28 x 1.6 x .275
clear()
block('box', -.64, .64, -.1375, .1375, -.8, .8, 'edge', bevel=.012, front='cover', side='spine')
export('box.glb')

# the cabinet: a side profile (y, z), the front at -y; 1.9 high
clear()
W = .36                                 # half its width, sides apart
prof = [(-.30, 0), (.36, 0), (.36, 1.62), (.30, 1.90), (-.28, 1.90), (-.33, 1.86), (-.33, 1.66), (-.24, 1.60),
        (-.05, 1.12), (-.06, 1.06), (-.42, .94), (-.44, .84), (-.30, .74)]
y0, y1, z1 = -.44, .36, 1.90
for s in (-1, 1):                       # the two side boards
    a, b = s * W, s * (W + .035)
    n = len(prof)
    v = [(a, y, z) for y, z in prof] + [(b, y, z) for y, z in prof]
    uv = [((y - y0) / (y1 - y0), z / z1) for y, z in prof]
    if s > 0: uvb = uv
    else: uvb = [(1 - u, w) for u, w in uv]
    inn, out = list(range(n)), list(range(n, 2 * n))
    f = [(inn if s < 0 else inn[::-1], 'black', uv if s < 0 else uv[::-1]), (out[::-1] if s < 0 else out, 'side', uvb[::-1] if s < 0 else uvb)]
    for i in range(n):
        j = (i + 1) % n
        q = (i, i + n, j + n, j) if s > 0 else (i, j, j + n, i + n)
        f.append((q, 'mould', None))
    o = mesh('board', v, f, ['black', 'side', 'mould'], bevel=.006, seg=2)
    bpy.context.view_layer.objects.active = o; o.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.normals_make_consistent(inside=False); bpy.ops.object.mode_set(mode='OBJECT'); o.select_set(False)


def panel(name, p, q, m, inset=0.0, push=0.0):
    """a board across, from profile point p to q (y, z)"""
    d = Vector((0, q[0] - p[0], q[1] - p[1])).normalized(); nrm = Vector((0, -d.z, d.y)) * push
    w = W - inset
    return mesh(name, [(-w, p[0] + nrm.y, p[1] + nrm.z), (w, p[0] + nrm.y, p[1] + nrm.z), (w, q[0] + nrm.y, q[1] + nrm.z), (-w, q[0] + nrm.y, q[1] + nrm.z)],
                [((0, 1, 2, 3), m, Q)], [m])


panel('front', (-.28, .0), (-.28, .75), 'black')
panel('under', (-.28, .75), (-.41, .85), 'black')
panel('lip', (-.41, .85), (-.395, .935), 'black')
panel('desk', (-.395, .935), (-.03, 1.055), 'desk')
panel('bezel', (-.02, 1.05), (-.20, 1.60), 'bezel')
panel('speaker', (-.20, 1.60), (-.31, 1.665), 'black')
panel('marquee', (-.31, 1.67), (-.31, 1.855), 'marquee')
panel('top', (-.31, 1.86), (-.26, 1.885), 'black'); panel('roof', (-.26, 1.885), (.35, 1.885), 'black'); panel('back', (.345, 1.88), (.345, 0), 'black')
# the screen, a little curved, in its bezel
n = 10; v = []; f = []
a, b = Vector((0, -.055, 1.135)), Vector((0, -.178, 1.52)); up = b - a; nr = Vector((0, -up.z, up.y)).normalized()
for j in range(n + 1):
    for i in range(n + 1):
        u, w = i / n, j / n; c = .022 * (1 - (2 * u - 1) ** 2) * (1 - (2 * w - 1) ** 2) + .004
        p = a + up * w + nr * c; v.append((-.27 + .54 * u, p.y, p.z))
for j in range(n):
    for i in range(n):
        k = j * (n + 1) + i; f.append(((k, k + 1, k + n + 2, k + n + 1), 'screen', [(i / n, j / n), ((i + 1) / n, j / n), ((i + 1) / n, (j + 1) / n), (i / n, (j + 1) / n)]))
mesh('screen', v, f, ['screen'])
# the desk's sticks and buttons
tilt = math.atan2(.12, .365)
def on(y, h=0): return .935 + (y + .395) * .12 / .365 + h
for s in (-1, 1):
    x = s * .17 - .07
    cyl('washer', x, -.25, on(-.25, .003), .022, .006, 'trim', tilt); cyl('stick', x, -.25, on(-.25, .04), .006, .08, 'metal', tilt); ball(x, -.262, on(-.25, .088), .019, 'red' if s < 0 else 'blue')
    for i, (dx, dy) in enumerate(((.07, -.02), (.12, .0), (.17, .0), (.07, -.075), (.12, -.055), (.17, -.055))):
        if x + dx < W - .02:
            cyl('button', x + dx, -.23 + dy, on(-.23 + dy, .006), .0165, .014, 'red' if s < 0 else 'blue', tilt, bevel=.003)
for x in (-.05, .05): cyl('start', x, -.09, on(-.09, .005), .012, .01, 'trim', tilt, bevel=.002)
# the coin door
block('door', -.13, .13, -.292, -.275, .22, .58, 'door', bevel=.006)
for x in (-.055, .055):
    block('slot', x - .035, x + .035, -.302, -.288, .40, .50, 'trim', bevel=.004); block('coin', x - .004, x + .004, -.3045, -.300, .425, .475, 'screen')
    block('return', x - .03, x + .03, -.300, -.288, .27, .33, 'black', bevel=.003)
export('cabinet.glb')
