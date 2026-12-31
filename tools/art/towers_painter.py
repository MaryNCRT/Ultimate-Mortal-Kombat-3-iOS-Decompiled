"""The towers' stone, in Substance 3D Painter 12 (run inside it, with its project
of low.fbx open and baked by mesh name from high.fbx). Layers of its own materials: rock, worn
lighter at the edges, dark in the hollows. Set OUT, a folder, before running it. Exports a set a piece:
<piece>.jpg its colour, <piece>_n.jpg its relief (OpenGL), <piece>_o.jpg open to the
air (red), rough (green)."""
import substance_painter.resource as Rs, substance_painter.textureset as T, substance_painter.layerstack as L
import substance_painter.export as X
SHELF = Rs.search('')
def res(name, end): return next(r.identifier() for r in SHELF if r.gui_name() == name and end in r.identifier().url())
C = T.ChannelType
def colour(r, g, b):
    """a plain colour (linear) as a picture: scripts can not give Painter one in a project without colour management"""
    import zlib, struct, os
    v = bytes(round(255 * (12.92 * x if x < .0031308 else 1.055 * min(x, 1) ** (1 / 2.4) - .055)) for x in (r, g, b)); name = 'c_' + v.hex(); f = OUT + '/' + name + '.png'
    if name not in COLOURS:
        part = lambda k, d: struct.pack('>I', len(d)) + k + d + struct.pack('>I', zlib.crc32(k + d))
        open(f, 'wb').write(b'\x89PNG\r\n\x1a\n' + part(b'IHDR', struct.pack('>IIBBBBB', 16, 16, 8, 2, 0, 0, 0)) + part(b'IDAT', zlib.compress((b'\0' + v * 16) * 16)) + part(b'IEND', b''))
        COLOURS[name] = Rs.import_session_resource(f, Rs.Usage.TEXTURE).identifier(); os.remove(f)
    return COLOURS[name]
COLOURS = {}
def rock(st, name, what, params, tiles, turn=0, only=None, opacity=None, where=None):
    f = L.insert_fill(where or L.InsertPosition.from_textureset_stack(st)); f.set_name(name); m = f.set_material_source(res(what, '.sbsar')); m.apply_preset(params.pop('as_')); m.set_parameters(params)
    if only: f.active_channels = only
    p = L.UVProjectionParams(); p.uv_transformation = L.UVTransformationParams(scale=[tiles, tiles], rotation=turn, offset=[0.0, 0.0]); f.set_projection_parameters(p)
    if opacity is not None:
        for c in f.active_channels: f.set_opacity(opacity, c)
    return f
def tint(st, name, rgb, mask, opacity, blend=None):
    f = L.insert_fill(L.InsertPosition.from_textureset_stack(st)); f.set_name(name); f.active_channels = {C.BaseColor}; f.set_source(C.BaseColor, colour(*rgb)); f.set_opacity(opacity, C.BaseColor)
    if blend: f.set_blending_mode(blend, C.BaseColor)
    if mask: f.add_mask(L.MaskBackground.Black); L.insert_smart_mask(L.InsertPosition.inside_node(f, L.NodeStack.Mask), res(mask, '.spmsk'))
    return f
# as the arcade's: grey stone with a hint of green, darker than there; the rocks brown
GREY, PALE = (0.115, 0.120, 0.112), (0.36, 0.375, 0.35)
EARTH, SAND = (0.105, 0.072, 0.052), (0.33, 0.24, 0.17)
for t in T.all_texture_sets():
    n, st = t.name(), t.get_stack()
    for l in L.get_root_layer_nodes(st): L.delete_node(l)
    earth = n[:5] in ('spike', 'groun'); k = {'plaque': 1.0, 'ground': 14.0}.get(n, 2.0 if earth else 1.6); a, b = (EARTH, SAND) if earth else (GREY, PALE)
    seed = sum(map(ord, n))
    rock(st, 'Roca', 'Rock Face', dict(as_='Light Stone', saturation=0.0, luminosity=0.5, rock_color_variation=1.0, cracks_intensity=0.7, holes_density=0.35, contrast=0.12, normal_intensity=0.72, height_range=0.6), k, seed * 37 % 360 if earth else 0)
    f = rock(st, 'Vetas', 'Stone Slate', dict(as_='Dry Stone Slate', saturation=0.0, luminosity=0.5, color_variation=1.0, slate_density=0.55, normal_intensity=0.6), k * 0.8, 24, opacity=0.5)
    # a stone's own colour can not be set by script in a project without colour management: grey, and dyed
    tint(st, 'Color', [min(x * 2.6, 1) for x in a], None, 1.0, L.BlendingMode.Multiply)
    tint(st, 'Huecos', [x * 0.12 for x in a], 'Dirt Cavities', 0.85)
    tint(st, 'Cantos gastados', b, 'Edge Stone Cracks', 0.42)
def m(name, ch):
    return {'fileName': name, 'channels': ch, 'parameters': {'fileFormat': 'jpeg', 'bitDepth': '8', 'dithering': False, 'paddingAlgorithm': 'infinite'}}
def c(d, s, kind, name): return {'destChannel': d, 'srcChannel': s, 'srcMapType': kind, 'srcMapName': name}
r = X.export_project_textures({'exportPath': OUT, 'exportShaderParams': False, 'defaultExportPreset': 'torre', 'exportPresets': [{'name': 'torre', 'maps': [
    m('$textureSet', [c(x, x, 'documentMap', 'baseColor') for x in 'RGB']), m('$textureSet_n', [c(x, x, 'virtualMap', 'Normal_OpenGL') for x in 'RGB']),
    m('$textureSet_o', [c('R', 'L', 'virtualMap', 'AO_Mixed'), c('G', 'L', 'documentMap', 'roughness'), c('B', 'L', 'documentMap', 'height')])]}],
    'exportList': [{'rootPath': t.name()} for t in T.all_texture_sets()], 'exportParameters': [{'parameters': {'sizeLog2': 10}}, {'filter': {'dataPaths': ['ground']}, 'parameters': {'sizeLog2': 11}}, {'filter': {'dataPaths': ['plaque']}, 'parameters': {'sizeLog2': 9}}]})
print(r.status, r.message, sum(len(v) for v in r.textures.values()))
