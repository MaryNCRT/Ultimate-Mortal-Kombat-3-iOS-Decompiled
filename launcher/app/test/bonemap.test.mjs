/* The bone map (ui/src/lib/mods/bonemap.js): `node test/bonemap.test.mjs`.
 * With a res folder -- `node test/bonemap.test.mjs <Test>/res` -- real
 * fighters too: their own mesh and skeleton, as a file whose bones are
 * named bone_x_00.., must come back through a map as it does through its names. */
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { parseBoneMap, boneMapBeside, resolveBoneMap } from '../ui/src/lib/mods/bonemap.js';
import { mapBones, humanoidRole } from '../ui/src/lib/mods/retarget.js';

const enc = s => new TextEncoder().encode(s);
const m = parseBoneMap('# c\nA = hips\nBip01 L Arm = upperarm.L follow\nx=y = head\nW = -\nbroken\n[turn]\nhead = 0 5 0\n[options]\nkeep = off\nscale = 1.5\nwhat = 1\n[nope]\n');
assert.deepEqual(m.bones.map(b => [b.from, b.to, b.follow]), [['A', 'hips', false], ['Bip01 L Arm', 'upperarm.L', true], ['x=y', 'head', false], ['W', '-', false]]);
assert.equal(m.options.keep, false);
assert.equal(m.options.scale, 1.5);
assert.equal(m.errors.length, 3);

/* patterns, an exact name over them, what is not there */
const r = resolveBoneMap(parseBoneMap('Cape_* = chest follow\nCape_1 = -\nGone = hips\nA = tail\n[turn]\nhead = 1 2 3'), ['A', 'cape_1', 'Cape_2'], ['hips', 'chest', 'head']);
assert.deepEqual(r.at, [undefined, { none: true }, { g: 1, follow: true }]);
assert.deepEqual(r.turn, { 2: [1, 2, 3] });
assert.equal(r.unused, 1);
assert.equal(r.notes.length, 1);

/* the folder's map under the model's own */
const both = boneMapBeside('Scorpion.FBX', { 'skeleton.bones.txt': enc('A = hips\n[options]\nkeep=on\nscale=2'), 'scorpion.bones.txt': enc('A = head\n[options]\nkeep=off') });
assert.deepEqual(resolveBoneMap(both, ['A'], ['hips', 'head']).at, [{ g: 1, follow: false }]);
assert.deepEqual(both.options, { keep: false, scale: 2 });
assert.equal(boneMapBeside('a.glb', {}), null);

/* a readable rig with one bone put right: the others still by their names */
const F = { names: ['root', 'hips', 'spine1', 'chest', 'neck', 'head', 'upperarm.L', 'forearm.L', 'hand.L'] };
const bones = ['mixamorig:Hips', 'mixamorig:Spine', 'mixamorig:Spine1', 'mixamorig:Neck', 'mixamorig:Head', 'LeftArm', 'LeftForeArm', 'LeftHand', 'Sash'].map((name, i) => ({ name, parent: i === 8 ? 0 : i === 5 ? 2 : i - 1 }));
const plain = mapBones(F, { bones });
const put = mapBones(F, { bones, boneMap: parseBoneMap('Sash = chest follow') });
assert.deepEqual(put.byFile.slice(0, 8), plain.byFile.slice(0, 8));
assert.deepEqual([...put.prim], [...plain.prim]);
assert.equal(plain.byFile[8], 1);
assert.equal(put.byFile[8], 3);
console.log('bone map: ok');

const res = process.argv[2];
if (res) {
    const { loadFighter } = await import('../ui/src/lib/mods/assets.js');
    const { skinPositions } = await import('../ui/src/lib/mods/rig.js');
    const { buildSkin } = await import('../ui/src/lib/mods/modelin.js');
    const list = fs.readdirSync(res).concat(['Textures', 'framelists'].flatMap(d => fs.readdirSync(path.join(res, d)).map(n => d + '/' + n)));
    const src = { files: list, read: async p => { try { return new Uint8Array(fs.readFileSync(path.join(res, p))); } catch { return null; } } };
    for (const id of ['SCORPION', 'SUBZERO', 'OLDSUBZERO', 'REPTILE', 'ERMAC', 'OLDSMOKE', 'NOOBSAIBOT', 'SHAOKAHN', 'MOTARO']) {
        const f = await loadFighter(src, { id, file: id + '_STANDARD' });
        const rest = f.tpose || f.bind.pose, rig = f.rig;
        const inf = Array.from({ length: rig.numVerts }, () => []);
        rig.inf.v.forEach((v, i) => inf[v].push([rig.inf.b[i], rig.inf.w[i]]));
        const tv = [...f.topo.faces].map(o => f.topo.src[o]);
        const model = name => ({
            bones: rest.map((p, i) => ({ name: name(i), parent: rig.bones.parent[i],
                rest: [p.R[0], p.R[1], p.R[2], 0, p.R[3], p.R[4], p.R[5], 0, p.R[6], p.R[7], p.R[8], 0, ...p.T, 1] })),
            meshes: [{ name: 'm', pos: Array.from(skinPositions(rig, rest)), inf, tv, tuv: tv.flatMap(() => [0, 0]), tn: null, tm: new Array(tv.length / 3).fill(0) }],
            materials: [{ name: 'a', image: null, file: '' }],
        });
        const known = i => humanoidRole(f.names[i]) && !/^finger/.test(f.names[i]);
        const odd = i => 'x_' + String(i).padStart(2, '0');
        assert.equal(mapBones(f, model(odd)), null, id + ': not readable without a map');
        /* Motaro's bones have no names of their own (bone_00..): a map can
         * still say every one */
        const map = f.names.map((n, i) => odd(i) + ' = ' + n + (known(i) || /^bone_/.test(f.names[i]) ? '' : ' follow')).join('\n');
        const want = buildSkin(f, model(i => f.names[i])), got = buildSkin(f, { ...model(odd), boneMap: parseBoneMap(map) }, { keep: false });
        assert.equal(got.rig, 'humanoid');
        assert.equal(got.auto, 0, id + ': every vertex keeps its weights');
        const pos = async s => { const { withSkin } = await import('../ui/src/lib/mods/modelin.js'); const q = withSkin(f, s.bytes, s.bones); return skinPositions(q.rig, rest); };
        const a = await pos(want), b = await pos(got);
        assert.equal(a.length, b.length, id);
        let far = 0;
        for (let i = 0; i < a.length; i++) far = Math.max(far, Math.abs(a[i] - b[i]));
        console.log(id.padEnd(11), 'vertices', a.length / 3, 'mapped', got.matched + '/' + got.of, 'farthest from the named build', far.toFixed(4));
        assert.ok(far < 0.05, id + ': ' + far);
    }
}
