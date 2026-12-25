/* How much of the light around reaches each point of a model past the rest of
 * it: the inside of the mouth, the eyes' sockets, under the chin, between the
 * arm and the side. Mortal Kombat X works this out on screen every frame (its
 * models bring no baked light); here it is done once, on the model as it was
 * made, and the game multiplies its own light by it (runtime/hd_rig.c).
 *
 * m: a mesh as readModel gives it (pos, tv, tm, tn); seeThrough(material): hair,
 * which stops no light and takes no shade. Centimetres. -> Float32Array, 0..1 */
import { chain } from './psk.js';
import { sample } from './mkxanim.js';

const REACH = 30, CELL = 2, RAYS = 48, OFF = 0.25;

export function shade(m, seeThrough, P = m.pos, only = null) {
    const n = P.length / 3, T = m.tv, nt = T.length / 3;
    const N = new Float32Array(n * 3), hairy = new Uint8Array(n), lo = [Infinity, Infinity, Infinity], hi = [-Infinity, -Infinity, -Infinity];
    for (let i = 0; i < P.length; i++) { lo[i % 3] = Math.min(lo[i % 3], P[i]); hi[i % 3] = Math.max(hi[i % 3], P[i]); }
    const dim = lo.map((x, i) => Math.floor((hi[i] - x) / CELL) + 1), cells = new Map(), solid = [];
    for (let t = 0; t < nt; t++) {
        const [a, b, c] = [T[t * 3] * 3, T[t * 3 + 1] * 3, T[t * 3 + 2] * 3];
        const e = [0, 1, 2].map(i => P[b + i] - P[a + i]), f = [0, 1, 2].map(i => P[c + i] - P[a + i]);
        const g = [e[1] * f[2] - e[2] * f[1], e[2] * f[0] - e[0] * f[2], e[0] * f[1] - e[1] * f[0]];
        for (const v of [a, b, c]) for (let i = 0; i < 3; i++) N[v + i] += g[i];
        if (seeThrough(m.tm[t])) { for (const v of [a, b, c]) hairy[v / 3] = 1; continue; }
        const s = solid.length; solid.push([P[a], P[a + 1], P[a + 2], ...e, ...f]);
        const from = [0, 1, 2].map(i => Math.floor((Math.min(P[a + i], P[b + i], P[c + i]) - lo[i]) / CELL)), to = [0, 1, 2].map(i => Math.floor((Math.max(P[a + i], P[b + i], P[c + i]) - lo[i]) / CELL));
        for (let z = from[2]; z <= to[2]; z++) for (let y = from[1]; y <= to[1]; y++) for (let x = from[0]; x <= to[0]; x++) {
            const k = (z * dim[1] + y) * dim[0] + x, l = cells.get(k);
            if (l) l.push(s); else cells.set(k, [s]);
        }
    }
    const S = Float32Array.from(solid.flat()), grid = new Array(dim[0] * dim[1] * dim[2]);
    for (const [k, l] of cells) grid[k] = Int32Array.from(l);
    /* the normals' way out: file and faces may disagree on which side is out */
    let out = 0;
    if (m.tn) for (let i = 0; i < T.length; i++) for (let k = 0; k < 3; k++) out += Math.sign(N[T[i] * 3 + k] * m.tn[i * 3 + k]);
    const side = out < 0 ? -1 : 1;
    /* rays spread by the cosine, so each counts the same */
    const rays = Array.from({ length: RAYS }, (_, i) => { const u = (i + 0.5) / RAYS, r = Math.sqrt(u), a = i * 2.399963; return [r * Math.cos(a), r * Math.sin(a), Math.sqrt(1 - u)]; });
    const res = new Float32Array(n).fill(1), last = new Int32Array(solid.length).fill(-1);
    let id = 0;
    /* how near the first thing in the way is, REACH when there is none */
    const cast = (o, d) => {
        id++;
        const c = [0, 1, 2].map(i => Math.floor((o[i] - lo[i]) / CELL)), step = d.map(x => (x < 0 ? -1 : 1));
        const inc = d.map(x => (x ? CELL / Math.abs(x) : Infinity));
        const next = [0, 1, 2].map(i => (d[i] ? (lo[i] + (c[i] + (d[i] > 0 ? 1 : 0)) * CELL - o[i]) / d[i] : Infinity));
        for (let best = REACH, at = 0; ;) {
            if (c.every((x, i) => x >= 0 && x < dim[i])) {
                const l = grid[(c[2] * dim[1] + c[1]) * dim[0] + c[0]];
                if (l) for (const s of l) {
                    if (last[s] === id) continue;
                    last[s] = id;
                    const q = s * 9, ex = S[q + 3], ey = S[q + 4], ez = S[q + 5], fx = S[q + 6], fy = S[q + 7], fz = S[q + 8];
                    const hx = d[1] * fz - d[2] * fy, hy = d[2] * fx - d[0] * fz, hz = d[0] * fy - d[1] * fx, det = ex * hx + ey * hy + ez * hz;
                    if (Math.abs(det) < 1e-9) continue;
                    const sx = o[0] - S[q], sy = o[1] - S[q + 1], sz = o[2] - S[q + 2], u = (sx * hx + sy * hy + sz * hz) / det;
                    if (u < 0 || u > 1) continue;
                    const kx = sy * ez - sz * ey, ky = sz * ex - sx * ez, kz = sx * ey - sy * ex, v = (d[0] * kx + d[1] * ky + d[2] * kz) / det;
                    if (v < 0 || u + v > 1) continue;
                    const t = (fx * kx + fy * ky + fz * kz) / det;
                    if (t > 1e-3 && t < best) best = t;
                }
            }
            const i = next[0] < next[1] ? (next[0] < next[2] ? 0 : 2) : next[1] < next[2] ? 1 : 2;
            at = next[i];
            if (at >= best) return best;
            c[i] += step[i]; next[i] += inc[i];
        }
    };
    for (let v = 0; v < n; v++) {
        if (hairy[v] || (only && !only[v])) continue;
        const l = Math.hypot(N[v * 3], N[v * 3 + 1], N[v * 3 + 2]);
        if (!l) continue;
        const z = [0, 1, 2].map(i => side * N[v * 3 + i] / l), h = Math.abs(z[0]) > 0.7 ? [0, 1, 0] : [1, 0, 0];
        let x = [h[1] * z[2] - h[2] * z[1], h[2] * z[0] - h[0] * z[2], h[0] * z[1] - h[1] * z[0]];
        const k = Math.hypot(...x); x = x.map(q => q / k);
        const y = [z[1] * x[2] - z[2] * x[1], z[2] * x[0] - z[0] * x[2], z[0] * x[1] - z[1] * x[0]];
        const o = [0, 1, 2].map(i => P[v * 3 + i] + z[i] * OFF);
        let sum = 0;
        for (const r of rays) sum += cast(o, [0, 1, 2].map(i => x[i] * r[0] + y[i] * r[1] + z[i] * r[2])) / REACH;
        res[v] = sum / RAYS;
    }
    return res;
}

const inverse = M => {
    const r = [M[0], M[4], M[8], 0, M[1], M[5], M[9], 0, M[2], M[6], M[10], 0, 0, 0, 0, 1];
    for (let i = 0; i < 3; i++) r[12 + i] = -(M[12] * r[i] + M[13] * r[4 + i] + M[14] * r[8 + i]);
    return r;
};
const times = (a, b) => a.map((_, i) => { const r = i & ~3, c = i & 3; return a[r] * b[c] + a[r + 1] * b[4 + c] + a[r + 2] * b[8 + c] + a[r + 3] * b[12 + c]; });

/* shade() for a whole character, his mouth's inside as it is with the mouth
 * open: the model comes with it shut, where no light gets in at all. scream:
 * a face of his (mkxanim.js), of which the last frame counts */
export function shadeAll(mdl, seeThrough, scream) {
    const res = mdl.meshes.map(m => shade(m, seeThrough)), head = mdl.bones.findIndex(b => /^head$/i.test(b.name));
    if (!scream || head < 0) return res;
    const under = mdl.bones.map(() => false), l = mdl.bones.map(b => ({ parent: b.parent, q: b.q, t: b.t }));
    mdl.bones.forEach((b, i) => { for (let p = b.parent; p >= 0 && !under[i]; p = mdl.bones[p].parent) under[i] = p === head; });
    for (const [name, t] of scream.tracks) {
        const i = mdl.bones.findIndex(b => b.name.toLowerCase() === name.toLowerCase());
        if (i < 0 || !under[i]) continue;
        const flip = v => v.map((x, k) => (k === 1 ? -x : x));
        if (t.rot) l[i].q = flip(sample(t.rot, scream.frames - 1, true));
        if (t.pos) l[i].t = flip(sample(t.pos, scream.frames - 1));
    }
    const was = chain(mdl.bones), M = chain(l).map((x, i) => (under[i] ? times(inverse(was[i]), x) : null));
    mdl.meshes.forEach((m, k) => {
        if (!m.inf) return;
        const P = Float32Array.from(m.pos), only = new Uint8Array(P.length / 3);
        m.inf.forEach((inf, v) => {
            if (!inf.some(([b]) => M[b])) return;
            only[v] = 1;
            const p = [0, 1, 2].map(i => m.pos[v * 3 + i]), q = [0, 0, 0];
            for (const [b, w] of inf) for (let i = 0; i < 3; i++) q[i] += w * (M[b] ? p[0] * M[b][i] + p[1] * M[b][4 + i] + p[2] * M[b][8 + i] + M[b][12 + i] : p[i]);
            P.set(q, v * 3);
        });
        shade(m, seeThrough, P, only).forEach((x, v) => { if (only[v]) res[k][v] = Math.max(res[k][v], x); });
    });
    return res;
}
