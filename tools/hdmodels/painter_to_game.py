#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""painter_to_game.py -- a texturing program's pictures into what is drawn here.

    python tools/hdmodels/painter_to_game.py <folder of exports> <new folder> [--for umk3|godot] [--normal dx|gl]

Finds each set's pictures by their names (Painter's, Blender's or the usual ones:
_BaseColor/_Albedo/_L, _Normal/_Normal_OpenGL/_Normal_DirectX/_N, _ORM/_MR,
_Roughness, _Metallic, _AO/_AmbientOcclusion, _Emissive/_E) and writes, for

  umk3    <set>_L.png, colour; <set>_S.png, the sheet of <skin>.lit (hdlight.js):
          red, green the normal, DirectX; blue how rough and whether a metal
          (mkx_light, `k0.x > 1.5`); alpha the shade; <set>_E.png
          and the numbers for its line in <set>.lit.txt
  godot   <set>_BaseColor.png, _Normal.png (OpenGL), _ORM.png, _Emissive.png
          and <set>.tres, an ORMMaterial3D

Which way green goes comes from the name; else from --normal; else it is
measured (texture_check.py), and when that is not sure it stops and says so.
Reads the exports, never writes over anything: the folder has to be new.
"""
import argparse, glob, os, re, sys
import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from texture_check import green  # noqa: E402

NAMES = [('colour', r'base_?colou?r|albedo|diffuse|col|L'), ('gl', r'normal_?(?:opengl|gl|ogl)'), ('dx', r'normal_?(?:directx|dx)'),
         ('normal', r'normal|nrm|N'), ('orm', r'orm|occlusionroughnessmetallic|MR'), ('rough', r'roughness|rough'), ('metal', r'metallic|metalness|metal'),
         ('shade', r'ao|ambient_?occlusion|mixed_?ao|occlusion'), ('light', r'emissive|emission|E')]


def sets(folder):
    out = {}
    for f in sorted(glob.glob(os.path.join(glob.escape(folder), '*.*'))):
        n, e = os.path.splitext(os.path.basename(f))
        if e.lower() not in ('.png', '.tga', '.tif', '.tiff', '.jpg', '.jpeg'):
            continue
        for k, r in NAMES:
            m = re.fullmatch(rf'(.+)[_ .-](?:{r})', n, re.I)
            if m:
                if k in out.setdefault(m[1], {}):
                    sys.exit(f'{m[1]}: two pictures for {k}: {out[m[1]][k]} and {f}')
                out[m[1]][k] = f
                break
    return out


def grey(f, size, none):
    """one channel, 0..1"""
    if not f:
        return np.full(size[::-1], none, float)
    im = Image.open(f)
    a = np.asarray(im, float) / (65535 if im.mode.startswith('I') else 1) if im.mode.startswith(('I', 'F')) else np.asarray(im.convert('L'), float) / 255
    if a.shape != size[::-1]:
        sys.exit(f'{f} is not the size of its colour, {size[0]}x{size[1]}')
    return a


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('folder')
    ap.add_argument('out')
    ap.add_argument('--for', dest='to', choices=('umk3', 'godot'), default='umk3')
    ap.add_argument('--normal', choices=('dx', 'gl'))
    a = ap.parse_args()
    if os.path.exists(a.out) and os.listdir(a.out):
        sys.exit(f'{a.out} has things in it: give a new folder')
    found = {k: v for k, v in sets(a.folder).items() if 'colour' in v}
    if not found:
        sys.exit('no <set>_BaseColor there')
    todo = []
    for name, s in found.items():
        colour = Image.open(s['colour']).convert('RGBA')
        size = colour.size
        if any(v & (v - 1) for v in size):
            print(f'{name}: {size[0]}x{size[1]} is not a power of two')
        nf = s.get('gl') or s.get('dx') or s.get('normal')
        if nf:
            nm = Image.open(nf).convert('RGB')
            if nm.size != size:
                sys.exit(f'{nf} is not the size of its colour')
            way = 1 if 'gl' in s else -1 if 'dx' in s else {'gl': 1, 'dx': -1}.get(a.normal) or green(nm)[0]
            if not way:
                sys.exit(f'{nf}: can not tell DirectX from OpenGL, say --normal dx or gl')
            n = np.asarray(nm).copy()
            if way != (1 if a.to == 'godot' else -1):
                n[..., 1] = 255 - n[..., 1]
        else:
            n = np.zeros((size[1], size[0], 3), 'u1') + np.array([128, 128, 255], 'u1')
        if 'orm' in s:
            o = np.asarray(Image.open(s['orm']).convert('RGB'), float) / 255
            if o.shape[:2] != size[::-1]:
                sys.exit(f"{s['orm']} is not the size of its colour")
            shade, rough, metal = np.moveaxis(o, -1, 0)
        else:
            shade, rough, metal = (grey(s.get(k), size, v) for k, v in (('shade', 1.0), ('rough', 0.6), ('metal', 0.0)))
        todo.append((name, s, colour, n, shade, rough, metal))
    os.makedirs(a.out, exist_ok=True)
    u8 = lambda v: np.clip(np.rint(v * 255), 0, 255).astype('u1')
    for name, s, colour, n, shade, rough, metal in todo:
        p = os.path.join(a.out, name)
        if a.to == 'umk3':
            # rough is 1 - |2 b - 1|: up to half cloth and skin, from there back metal
            blue = np.where(metal > 0.5, np.clip(u8(1 - rough / 2), 128, 255), np.clip(u8(rough / 2), 0, 127)).astype('u1')
            colour.save(p + '_L.png')
            Image.fromarray(np.dstack([n[..., 0], n[..., 1], blue, np.maximum(u8(shade), 1)])).save(p + '_S.png')
            open(p + '.lit.txt', 'w').write(f'# block first colour sheet, numbers: 2 says the sheet has each point\'s own (mkx_light)\n<block> <first> {name}_L.png {name}_S.png 2 2 0.5 0.5 0 0 0 0 0\n')
        else:
            colour.save(p + '_BaseColor.png')
            Image.fromarray(n).save(p + '_Normal.png')
            Image.fromarray(np.dstack([u8(shade), u8(rough), u8(metal)])).save(p + '_ORM.png')
            lit = 'light' in s
            pics = ['BaseColor', 'Normal', 'ORM'] + ['Emissive'] * lit
            t = f'[gd_resource type="ORMMaterial3D" load_steps={len(pics) + 1} format=3]\n\n'
            t += ''.join(f'[ext_resource type="Texture2D" path="{name}_{x}.png" id="{i + 1}"]\n' for i, x in enumerate(pics))
            t += '\n[resource]\nalbedo_texture = ExtResource("1")\norm_texture = ExtResource("3")\nnormal_enabled = true\nnormal_texture = ExtResource("2")\n'
            if lit:
                t += 'emission_enabled = true\nemission_texture = ExtResource("4")\n'
            open(p + '.tres', 'w', newline='\n').write(t)
        if 'light' in s:
            Image.open(s['light']).convert('RGB').save(p + ('_E.png' if a.to == 'umk3' else '_Emissive.png'))
        print(name, 'done')


if __name__ == '__main__':
    main()
