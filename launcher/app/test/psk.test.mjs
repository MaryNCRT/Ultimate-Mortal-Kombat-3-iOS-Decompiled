/* PSK files (ui/src/lib/mods/psk.js): `node test/psk.test.mjs`.  The skeleton's
 * maths is held against UE Viewer's own steps (ToAxis, UnTransformCoords, then
 * the mirror its exporter does), written here a second time from its source.
 * With a res folder -- `node test/psk.test.mjs <Test>/res [out folder]` -- real
 * fighters go to PSK and come back through REPLACE MODEL. */
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { readPsk, matDiffuse } from '../ui/src/lib/mods/psk.js';
import { writePsk, fighterPsk } from './pskwrite.mjs';


const cube = { points: [], corners: [], faces: [], materials: ['Body', 'Head'], bones: [], weights: [] };
for (let i = 0; i < 8; i++) { cube.points.push([i & 1 ? 9 : -9, i & 2 ? 9 : -9, i & 4 ? 9 : -9]); cube.corners.push([i, i / 8, 0.25, 0]); }
cube.faces = [[0, 2, 1], [1, 2, 3], [4, 5, 6], [5, 7, 6], [0, 1, 4], [1, 5, 4], [2, 6, 3], [3, 6, 7], [0, 4, 2], [2, 4, 6], [1, 3, 5], [3, 7, 5]].map((f, i) => [...f, i % 2]);

/* a skeleton as Unreal has it, and where UE Viewer puts its bones */
let seed = 7;
const rnd = () => (seed = seed * 16807 % 2147483647) / 2147483647 * 2 - 1;
const src = Array.from({ length: 12 }, (_, i) => {
    const q = [rnd(), rnd(), rnd(), rnd()], l = Math.hypot(...q);
    return { name: 'B_' + i, parent: i ? Math.floor(i / 2) : 0, q: q.map(v => v / l), t: [rnd() * 50, rnd() * 50, rnd() * 50] };
});
const axis = ([X, Y, Z, W]) => [[1 - 2 * (Y * Y + Z * Z), 2 * (X * Y - W * Z), 2 * (X * Z + W * Y)],
    [2 * (X * Y + W * Z), 1 - 2 * (X * X + Z * Z), 2 * (Y * Z - W * X)], [2 * (X * Z - W * Y), 2 * (Y * Z + W * X), 1 - 2 * (X * X + Y * Y)]];
const out = (c, v) => [0, 1, 2].map(k => v[0] * c.ax[0][k] + v[1] * c.ax[1][k] + v[2] * c.ax[2][k]);
const world = [];
src.forEach((b, i) => {
    const ax = axis(i ? b.q : [-b.q[0], -b.q[1], -b.q[2], b.q[3]]);
    const p = i ? world[b.parent] : null;
    world.push(p ? { o: out(p, b.t).map((v, k) => v + p.o[k]), ax: ax.map(a => out(p, a)) } : { o: b.t, ax });
});
cube.bones = src.map(b => ({ ...b, q: [b.q[0], -b.q[1], b.q[2], -b.q[3]], t: [b.t[0], -b.t[1], b.t[2]] }));
cube.weights = [...Array(8).keys()].flatMap(i => [[0.75, i, i], [0.25, i, 11]]);
for (const wide of [false, true]) {
    const r = readPsk(new Uint8Array(writePsk(cube, wide)));
    assert.deepEqual(r.materials, cube.materials);
    assert.equal(r.tm.length, 12);
    assert.equal(r.flipped, false);
    assert.deepEqual(r.inf[3], [[3, 0.75], [11, 0.25]]);
    assert.deepEqual(r.pos.slice(3, 6), [9, -9, 9]);                    /* x, z, -y */
    const up = v => [v[0], v[2], v[1]];                                 /* mirrored in y, then x, z, -y */
    r.bones.forEach((b, i) => {
        assert.equal(b.parent, i ? src[i].parent : -1);
        const near = (a, c) => a.forEach((v, k) => assert.ok(Math.abs(v - c[k]) < 1e-3, `bone ${i}: ${a} / ${c}`));
        near(b.rest.slice(12, 15), up(world[i].o));
        /* the mirrored bone's y axis is the other way */
        [1, -1, 1].forEach((s, a) => near(b.rest.slice(a * 4, a * 4 + 3), up(world[i].ax[a].map(v => v * s))));
    });
}
const inside = readPsk(new Uint8Array(writePsk({ ...cube, faces: cube.faces.map(([a, b, c, m]) => [b, a, c, m]) })));
assert.equal(inside.flipped, true);
assert.equal(readPsk(new Uint8Array(writePsk({ ...cube, bones: [], weights: [] }))).inf, null);
const good = new Uint8Array(writePsk(cube));
/* normals: taken when they look out, one a point; else left to the faces */
const outward = cube.points.map(p => p.map(v => v / 9));
assert.equal(readPsk(good).nrm, null);
const lit = readPsk(new Uint8Array(writePsk({ ...cube, normals: outward })));
lit.nrm.forEach((v, i) => assert.ok(Math.abs(v - lit.pos[i] / Math.hypot(9, 9, 9)) < 1e-6));
assert.equal(readPsk(new Uint8Array(writePsk({ ...cube, normals: outward.map(p => p.map(v => -v)) }))).nrm, null);
assert.equal(readPsk(new Uint8Array(writePsk({ ...cube, normals: outward.slice(1) }))).nrm, null);
assert.throws(() => readPsk(good.slice(0, good.length - 5)), /cut short/);
assert.throws(() => readPsk(new Uint8Array(64).fill(200)), /not a PSK|cut short/);
assert.throws(() => readPsk(new Uint8Array(writePsk({ ...cube, weights: [[1, 99, 0]] }))), /not there/);
assert.throws(() => readPsk(new Uint8Array(writePsk({ ...cube, faces: [[0, 1, 99, 0]] }))), /not there/);
assert.equal(matDiffuse('Normal=N_a\r\nDiffuse=T_Body_D\r\n'), 'T_Body_D');
console.log('psk: ok');

const [res, save] = process.argv.slice(2);
if (res) {
    const { loadFighter } = await import('../ui/src/lib/mods/assets.js');
    const { skinPositions } = await import('../ui/src/lib/mods/rig.js');
    const { buildSkin, withSkin, readModel } = await import('../ui/src/lib/mods/modelin.js');
    const list = fs.readdirSync(res).concat(['Textures', 'framelists'].flatMap(d => fs.readdirSync(path.join(res, d)).map(n => d + '/' + n)));
    const from = { files: list, read: async p => { try { return new Uint8Array(fs.readFileSync(path.join(res, p))); } catch { return null; } } };
    for (const id of ['SCORPION', 'SUBZERO', 'REPTILE', 'OLDSMOKE', 'KANO', 'KITANA', 'MILEENA', 'SHAOKAHN']) {
        const f = await loadFighter(from, { id, file: id + '_STANDARD' });
        const rest = f.tpose || f.bind.pose, rig = f.rig;
        const { order, P, file } = fighterPsk(f, id);
        if (save) fs.writeFileSync(path.join(save, id + '.psk'), file);
        const mdl = await readModel({ name: id + '.psk', bytes: new Uint8Array(file), beside: {} });
        let bone = 0, far = 0;
        order.forEach((i, k) => mdl.bones[k + 1].rest.forEach((v, n) => { if (n % 4 < 3) bone = Math.max(bone, Math.abs(v - (n < 12 ? rest[i].R[(n >> 2) * 3 + n % 4] : rest[i].T[n - 12]))); }));
        mdl.meshes[0].pos.forEach((v, i) => { far = Math.max(far, Math.abs(v - P[i])); });
        const s = buildSkin(f, mdl), q = withSkin(f, s.bytes, s.bones);
        const A = skinPositions(q.rig, rest), box = a => [0, 1, 2].flatMap(k => { let lo = Infinity, hi = -Infinity; for (let i = k; i < a.length; i += 3) { lo = Math.min(lo, a[i]); hi = Math.max(hi, a[i]); } return [lo, hi]; });
        const d = Math.max(...box(A).map((v, i) => Math.abs(v - box(P)[i])));
        console.log(id.padEnd(9), 'bones', mdl.bones.length, 'off', bone.toFixed(5), ' points off', far.toFixed(5), ' built:', s.matched + '/' + s.of, 'bones, box off', d.toFixed(4), 'weighted again', s.auto);
        assert.ok(bone < 1e-2 && far < 1e-3, id);
        assert.equal(s.auto, 0, id);
        assert.ok(d < 0.05, id + ' box ' + d);
    }
}
