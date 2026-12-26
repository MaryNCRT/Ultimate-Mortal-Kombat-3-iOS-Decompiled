/* how tall each HD fighter stands against the game's own: node test/alturas.mjs <res> <mods> [ID...]
 * the T-pose, top of the head and the head's joint over the feet; then both standing in their stance */
import fs from 'node:fs'; import path from 'node:path';
import { loadFighter } from '../ui/src/lib/mods/assets.js'; import { skinPositions, framePose } from '../ui/src/lib/mods/rig.js';
const [,, res, mods, ...ids] = process.argv;
const src = { files: fs.readdirSync(res).concat(['Textures', 'framelists'].flatMap(d => fs.readdirSync(path.join(res, d)).map(n => d + '/' + n))), read: async p => { try { return new Uint8Array(fs.readFileSync(path.join(res, p))); } catch { return null; } } };
const span = (p, step = 3, at = 1) => { let a = 1e9, b = -1e9; for (let i = at; i < p.length; i += step) { if (p[i] < a) a = p[i]; if (p[i] > b) b = p[i]; } return [a, b]; };
export function readRig(file) {
    const b = fs.readFileSync(file), u = o => b.readUInt32LE(o), f = o => b.readFloatLE(o); let o = 24; const nb = u(4), nv = u(8), nc = u(12), bones = [], v = [], clips = [];
    for (let i = 0; i < nb; i++, o += 68) bones.push({ up: b.readInt32LE(o), of: b.readInt32LE(o + 4), is: b.readInt32LE(o + 8), q: [0, 1, 2, 3].map(k => f(o + 12 + k * 4)), t: [0, 1, 2].map(k => f(o + 28 + k * 4)) });
    for (let i = 0; i < nv; i++, o += 36) v.push({ p: [f(o), f(o + 4), f(o + 8)], b: [0, 1, 2, 3].map(k => b.readUInt16LE(o + 12 + k * 2)), w: [0, 1, 2, 3].map(k => f(o + 20 + k * 4)) });
    for (let i = 0; i < nc; i++) { const c = { kind: u(o), frames: u(o + 4), n: u(o + 8), fps: f(o + 12) }; o += 16; c.bones = Array.from({ length: c.n }, (_, k) => u(o + k * 4)); o += c.n * 4; c.at = o; c.key = (fr, k) => { const q = c.at + (fr * c.n + k) * 28; return { q: [0, 1, 2, 3].map(j => f(q + j * 4)), t: [0, 1, 2].map(j => f(q + 16 + j * 4)) }; }; o += c.frames * c.n * 28; clips.push(c); }
    const runs = Array.from({ length: u(16) }, (_, i) => [0, 1, 2].map(k => u(o + i * 12 + k * 4)));
    return { bones, v, clips, runs };
}
const M = ([x, y, z, w]) => [1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w), 2 * (x * y - z * w), 1 - 2 * (x * x + z * z), 2 * (y * z + x * w), 2 * (x * z + y * w), 2 * (y * z - x * w), 1 - 2 * (x * x + y * y)];
const vm = (v, m) => [0, 1, 2].map(c => v[0] * m[c] + v[1] * m[3 + c] + v[2] * m[6 + c]), mm = (a, b) => [0, 1, 2].flatMap(r => vm(a.slice(r * 3, r * 3 + 3), b)), tr = m => [m[0], m[3], m[6], m[1], m[4], m[7], m[2], m[5], m[8]];
const stand = (g, c) => { const R = g.bones.map(b => ({ r: M(b.q), t: b.t })), W = [], loc = new Map(c.bones.map((b, k) => [b, c.key(0, k)]));
    g.bones.forEach((b, i) => { const l = loc.get(i); let r, t; if (l) { r = M(l.q); t = l.t; } else if (b.up >= 0) { const p = R[b.up], q = tr(p.r); r = mm(R[i].r, q); t = vm(R[i].t.map((x, k) => x - p.t[k]), q); } else { r = R[i].r; t = R[i].t; }
        const p = b.up >= 0 ? W[b.up] : null; W.push(p ? { r: mm(r, p.r), t: vm(t, p.r).map((x, k) => x + p.t[k]) } : { r, t }); });
    return Float32Array.from(g.v.flatMap(x => { const s = [0, 0, 0]; let n = 0; x.b.forEach((b, k) => { if (b === 65535) return; const q = vm(vm(x.p.map((y, j) => y - R[b].t[j]), tr(R[b].r)), W[b].r); q.forEach((y, j) => { s[j] += (y + W[b].t[j]) * x.w[k]; }); n += x.w[k]; }); return n ? s : x.p; })); };
if (ids.length || mods) for (const id of ids.length ? ids : fs.readdirSync(mods).filter(n => /^HD /.test(n)).map(n => n.slice(3))) try {
    const f = await loadFighter(src, { id: id === 'RAIN' ? 'SCORPION' : id, file: (id === 'RAIN' ? 'SCORPION' : id) + '_STANDARD' }), T = f.tpose || f.rig && f.bind.pose, pose = f.tpose || f.bind.pose, p = skinPositions(f.rig, pose), [lo, hi] = span(p), names = Array.isArray(f.names) ? f.names : [], hi0 = names.findIndex(n => /^head$/i.test(n)), P = pose.pose || pose;
    const G = readRig(path.join(mods, 'HD ' + id, 'HD_' + id + '.skin.hdrig')), run0 = G.runs.find(x => G.clips[x[0]].kind === 0), at0 = run0 ? run0[1] : 0;
    const s = span(skinPositions(f.rig, framePose(f.rig, at0))), hf = path.join(mods, 'HD ' + id, 'HD_' + id + '.skin.hdrig'); if (!fs.existsSync(hf)) continue;
    const g = readRig(hf), [a, b] = span(Float32Array.from(g.v.flatMap(x => x.p))), hj = g.bones[7].t[1] - a, ij = hi0 >= 0 ? P[hi0].T[1] - lo : NaN, c = g.clips.find(x => x.kind === 0), z = c ? span(stand(g, c)) : [0, 0];
    console.log(id.padEnd(11), 'T iOS', (hi - lo).toFixed(1), 'HD', (b - a).toFixed(1), 'x', ((hi - lo) / (b - a)).toFixed(3), '| cabeza', ij.toFixed(1), hj.toFixed(1), 'x', (ij / hj).toFixed(3), '| guardia (cuadro ' + at0 + ')', (s[1] - s[0]).toFixed(1), (z[1] - z[0]).toFixed(1), 'x', ((s[1] - s[0]) / (z[1] - z[0])).toFixed(3));
} catch (e) { console.log(id, 'FALLO', e.message, String(e.stack).split('\n')[1]); }
