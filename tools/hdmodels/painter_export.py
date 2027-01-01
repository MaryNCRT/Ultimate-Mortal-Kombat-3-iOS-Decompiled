# SPDX-License-Identifier: GPL-2.0-or-later
"""painter_export.py -- Substance 3D Painter's pictures, as this game or Godot want them.

Runs INSIDE Painter (Python > plugins folder, or paste in its console), with a
project open. It writes only to the folder it is given and stops when a file
is already there. Written from Painter 12.2.1's own python-doc (export module).

    import painter_export as p
    p.export('D:/somewhere/new', 'umk3')     # or 'godot'; size=11 is 2048
    p.export('D:/somewhere/new', 'umk3', dry=True)       # only say what it would write

  godot   <set>_BaseColor, _Normal (OpenGL), _ORM (occlusion, roughness, metal: ORMMaterial3D), _Emissive
  umk3    <set>_L (colour), _N (normal, DirectX), _MR (occlusion, roughness, metal),
          _E: painter_to_game.py packs them into the two pictures the game reads

The normals name their way of green outright (Normal_OpenGL, Normal_DirectX), so
it does not matter how the project was made.
"""
import os

import substance_painter.export as ex
import substance_painter.project as project
import substance_painter.textureset as ts


def _c(dest, name, src=None, kind='documentMap'):
    return {'destChannel': dest, 'srcChannel': src or dest, 'srcMapType': kind, 'srcMapName': name}


def _rgb(name, kind='documentMap'):
    return [_c(d, name, d, kind) for d in 'RGB']


def _map(name, channels):
    return {'fileName': '$textureSet_' + name, 'channels': channels}


PRESETS = {
    'godot': [
        _map('BaseColor', _rgb('basecolor')),
        _map('Normal', _rgb('Normal_OpenGL', 'virtualMap')),
        _map('ORM', [_c('R', 'AO_Mixed', 'L', 'virtualMap'), _c('G', 'roughness', 'L'), _c('B', 'metallic', 'L')]),
        _map('Emissive', _rgb('emissive')),
    ],
    'umk3': [
        _map('L', _rgb('basecolor')),
        _map('N', _rgb('Normal_DirectX', 'virtualMap')),
        _map('MR', [_c('R', 'AO_Mixed', 'L', 'virtualMap'), _c('G', 'roughness', 'L'), _c('B', 'metallic', 'L')]),
        _map('E', _rgb('emissive')),
    ],
}


def config(folder, preset, size=None):
    p = {'fileFormat': 'png', 'bitDepth': '8', 'dithering': False, 'paddingAlgorithm': 'infinite'}
    if size:
        p['sizeLog2'] = size
    return {
        'exportPath': folder,
        'exportShaderParams': False,
        'defaultExportPreset': preset,
        'exportPresets': [{'name': preset, 'maps': PRESETS[preset]}],
        'exportList': [{'rootPath': str(s)} for t in ts.all_texture_sets() for s in t.all_stacks()],
        'exportParameters': [{'parameters': p}],
    }


def export(folder, preset='umk3', size=None, dry=False):
    if not project.is_open():
        raise RuntimeError('no project open')
    c = config(folder, preset, size)
    files = [f for v in ex.list_project_textures(c).values() for f in v]
    there = [f for f in files if os.path.exists(f)]
    if there:
        raise RuntimeError('already there, nothing written: ' + ', '.join(there[:5]))
    if dry:
        return files
    r = ex.export_project_textures(c)
    if r.status != ex.ExportStatus.Success:
        raise RuntimeError(r.message)
    return [f for v in r.textures.values() for f in v]
