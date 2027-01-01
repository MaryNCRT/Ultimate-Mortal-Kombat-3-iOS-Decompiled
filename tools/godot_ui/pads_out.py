"""Writes godot/ui/pads/<k>.glb and godot/ui/pads/pads.json: where each button is.

blender --background --factory-startup --python tools/godot_ui/pads_out.py -- <work dir> <repo>/godot/ui/pads

pads.json: {kind: {"b0".."b12" | "dpad" | "stick": [x, y, z, radius]}}, the
buttons as platform.h numbers them (SOUTH EAST WEST NORTH L1 R1 L2 R2 SELECT
START L3 R3 HOME). Their places were read off front and top views (100 mm
units); how deep each lies is measured on the model.
"""
import bpy, sys, json
from mathutils import Vector
W, OUT = sys.argv[-2:]
def pair(x, z): return [('T', -x, z), ('T', x, z)]
AT = {
    'ps': [(.5, .105), (.615, .22), (.38, .22), (.5, .34)] + pair(.485, .10) + pair(.485, -.09) + [(-.375, .40), (.375, .40), (-.255, 0), (.255, 0), (0, 0), (-.5, .225)],
    'p4': [(.505, .09), (.62, .205), (.39, .205), (.505, .32)] + pair(.485, .11) + pair(.485, -.08) + [(-.33, .365), (.33, .365), (-.255, -.015), (.255, -.015), (0, -.03), (-.505, .205)],
    'xb': [(.385, .175), (.49, .265), (.285, .275), (.39, .37)] + pair(.41, -.04) + pair(.41, -.20) + [(-.11, .275), (.11, .275), (-.385, .28), (.195, .065), (0, .42), (-.2, .035)],
    'ns': [(.385, .115), (.51, .22), (.27, .215), (.385, .315)] + pair(.42, .06) + pair(.42, -.16) + [(-.19, .33), (.18, .33), (-.41, .225), (.19, .015), (.105, .22), (-.205, .02)],
    'dc': [(.528, .046), (.673, .169), (.38, .169), (.528, .31), None, None] + pair(.60, -.13) + [None, (0, -.36), (-.605, .313), None, None, (-.488, -.042)],
}
R = [.052] * 4 + [.085] * 2 + [.095] * 2 + [.035] * 2 + [.085] * 2 + [.045, .13]
out = {}
for k, at in AT.items():
    bpy.ops.wm.open_mainfile(filepath='%s/pad_%s.blend' % (W, k))
    dg = bpy.context.evaluated_depsgraph_get(); sc = bpy.context.scene; o = {}
    for i, a in enumerate(at):
        if not a: continue
        if a[0] == 'T': h = sc.ray_cast(dg, Vector((a[1], 3, a[2])), Vector((0, -1, 0)))
        else: h = sc.ray_cast(dg, Vector((a[0], a[1], 3)), Vector((0, 0, -1)))
        if not h[0]: print('MISS', k, i); continue
        o['dpad' if i == 13 else 'b%d' % i] = [round(v, 3) for v in h[1]] + [R[i] * (1.2 if k == 'dc' and i < 4 else 1)]
    out[k] = o
    for m in bpy.data.objects: m.rotation_mode = 'XYZ'
    # the file keeps this script's axes: y up, z to the viewer
    bpy.ops.export_scene.gltf(filepath='%s/%s.glb' % (OUT, k), export_format='GLB', export_yup=False, export_image_format='JPEG' if k != 'ps' else 'AUTO',
                              export_jpeg_quality=88, export_apply=True, export_animations=False, export_cameras=False, export_lights=False)
    print('OUT', k, o)
json.dump(out, open(OUT + '/pads.json', 'w'), indent=1)
