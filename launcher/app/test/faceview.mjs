/* a dressed model's face in poses, from ahead and from a quarter: faceView(mdl, [[name, seq, frame]], out.ppm) */
import fs from 'node:fs'; import { chain } from '../ui/src/lib/mods/psk.js'; import { sample } from '../ui/src/lib/mods/mkxanim.js';
const inv = M => { const r = [M[0], M[4], M[8], 0, M[1], M[5], M[9], 0, M[2], M[6], M[10], 0, 0, 0, 0, 1]; for (let i = 0; i < 3; i++) r[12 + i] = -(M[12] * r[i] + M[13] * r[4 + i] + M[14] * r[8 + i]); return r; };
const mul = (a, b) => { const r = new Array(16).fill(0); for (let i = 0; i < 4; i++) for (let j = 0; j < 4; j++) for (let k = 0; k < 4; k++) r[i * 4 + j] += a[i * 4 + k] * b[k * 4 + j]; return r; };
export function faceView(mdl, poses, out, { S = 300, cm = 24, up = 3 } = {}) {
    const B = mdl.bones, rest = chain(B), h = B.findIndex(b => b.name === 'Head'), C = rest[h].slice(12, 15), W = S * poses.length, H = S * 2, img = Buffer.alloc(W * H * 3, 40), sc = S / cm;
    poses.forEach(([, s, at], q) => {
        const l = B.map(b => ({ parent: b.parent, q: b.q, t: b.t }));
        if (s) for (const [n, t] of s.tracks) { const i = B.findIndex(b => b.name.toLowerCase() === n.toLowerCase()); if (i <= h) continue; const g = Math.min(at, s.frames - 1); if (t.rot) { const r = sample(t.rot, g, true); l[i].q = [r[0], -r[1], r[2], r[3]]; } if (t.pos) { const r = sample(t.pos, g); l[i].t = [r[0], -r[1], r[2]]; } }
        const w = chain(l), K = w.map((M, i) => mul(inv(rest[i]), M));
        for (const [row, a] of [[0, 0], [1, 0.8]]) {
            const z = new Float32Array(S * S).fill(-1e9), ca = Math.cos(a), sa = Math.sin(a);
            for (const m of mdl.meshes) {
                const P = new Float32Array(m.pos.length);
                for (let v = 0; v < m.inf.length; v++) for (const [b, u] of m.inf[v]) for (let i = 0; i < 3; i++) P[v * 3 + i] += u * (m.pos[v * 3] * K[b][i] + m.pos[v * 3 + 1] * K[b][4 + i] + m.pos[v * 3 + 2] * K[b][8 + i] + K[b][12 + i]);
                for (let t = 0; t < m.tm.length; t++) {
                    const G = mdl.materials[m.tm[t]].image, I = [0, 1, 2].map(k => m.tv[t * 3 + k]);
                    if (!G) continue;
                    const c = I.map(v => { const d = [0, 1, 2].map(k => P[v * 3 + k] - C[k]); return [S / 2 - (d[2] * ca - d[0] * sa) * sc, S / 2 - (d[1] - up) * sc, d[0] * ca + d[2] * sa]; });
                    if (c[0][1] < -S || c[0][1] > 2 * S) continue;
                    const ar = (c[1][0] - c[0][0]) * (c[2][1] - c[0][1]) - (c[2][0] - c[0][0]) * (c[1][1] - c[0][1]); if (Math.abs(ar) < 1e-6) continue;
                    const lim = (k, f) => f(...c.map(x => x[k])), e = [1, 2].map(k => [0, 1, 2].map(i => P[I[k] * 3 + i] - P[I[0] * 3 + i])), N = [e[0][1] * e[1][2] - e[0][2] * e[1][1], e[0][2] * e[1][0] - e[0][0] * e[1][2], e[0][0] * e[1][1] - e[0][1] * e[1][0]], lit = 0.55 + 0.45 * Math.abs(N[0] * 0.9 + N[1] * 0.4) / Math.hypot(...N);
                    for (let y = Math.max(0, Math.floor(lim(1, Math.min))); y <= Math.min(S - 1, lim(1, Math.max)); y++) for (let x = Math.max(0, Math.floor(lim(0, Math.min))); x <= Math.min(S - 1, lim(0, Math.max)); x++) {
                        const u = ((x - c[0][0]) * (c[2][1] - c[0][1]) - (c[2][0] - c[0][0]) * (y - c[0][1])) / ar, v = ((c[1][0] - c[0][0]) * (y - c[0][1]) - (x - c[0][0]) * (c[1][1] - c[0][1])) / ar, o = 1 - u - v;
                        if (u < 0 || v < 0 || o < 0) continue;
                        const d = o * c[0][2] + u * c[1][2] + v * c[2][2]; if (d <= z[y * S + x]) continue;
                        const tu = o * m.tuv[t * 6] + u * m.tuv[t * 6 + 2] + v * m.tuv[t * 6 + 4], tv = o * m.tuv[t * 6 + 1] + u * m.tuv[t * 6 + 3] + v * m.tuv[t * 6 + 5], g = (Math.floor((tv - Math.floor(tv)) * G.h) * G.w + Math.floor((tu - Math.floor(tu)) * G.w)) * 4;
                        if (mdl.materials[m.tm[t]].alpha && G.data[g + 3] < 128) continue;
                        z[y * S + x] = d; const j = ((row * S + y) * W + q * S + x) * 3; for (let i = 0; i < 3; i++) img[j + i] = Math.min(255, G.data[g + i] * lit * 1.4);
                    }
                }
            }
        }
    });
    fs.writeFileSync(out, Buffer.concat([Buffer.from(`P6\n${W} ${H}\n255\n`), img]));
}
