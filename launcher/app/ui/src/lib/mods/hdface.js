/* A face for a model that came without one (MK Mobile's, Mortal Kombat 1's):
 * Mortal Kombat X's own face bones, from a fighter of that game, put where
 * this one's eyes, nose and mouth are, and his skin given to them as that
 * one's is. Nothing of how he looks changes: no point moves at rest, and his
 * eyes are the ones his picture has. That game's faces then play on him.
 *
 * mdl      the model, already in that game's axes; it is changed
 * donor    readPsk's of that game's fighter
 * o.marks  [[donor's x, y, z], [his]], from the Head bone (x ahead, y up,
 *          z to his left), z above 0: the other side is the same
 * o.skin   which materials of the donor are his skin (true for a name)
 * o.lips   his lips' line, y; o.back where, behind his face, nothing moves
 * o.keep   bones not brought (a mask over the mouth) */
import { chain } from './psk.js';
import { mul3, tr3, vmul } from './rig.js';

const R = w => [w[0], w[1], w[2], w[4], w[5], w[6], w[8], w[9], w[10]], T = w => [w[12], w[13], w[14]];
const sub = (a, b) => a.map((x, i) => x - b[i]);

/* a smooth way of all space that takes each mark to its other: distances as
 * the kernel, and what is not marked goes along with a plain fit */
function warp(marks) {
    const all = marks.flatMap(([a, b]) => (Math.abs(a[2]) < 1e-6 ? [[a, b]] : [[a, b], [[a[0], a[1], -a[2]], [b[0], b[1], -b[2]]]]));
    const n = all.length, N = n + 4, A = Array.from({ length: N }, () => new Float64Array(N + 3));
    const d = (p, q) => Math.hypot(p[0] - q[0], p[1] - q[1], p[2] - q[2]);
    all.forEach(([a, b], i) => {
        all.forEach(([c], j) => { A[i][j] = d(a, c); });
        A[i][n] = A[n][i] = 1;
        for (let k = 0; k < 3; k++) { A[i][n + 1 + k] = A[n + 1 + k][i] = a[k]; A[i][N + k] = b[k] - a[k]; }
    });
    for (let c = 0; c < N; c++) {
        let p = c;
        for (let i = c + 1; i < N; i++) if (Math.abs(A[i][c]) > Math.abs(A[p][c])) p = i;
        if (Math.abs(A[p][c]) < 1e-9) throw new Error('the marks of the face are in one plane');
        [A[c], A[p]] = [A[p], A[c]];
        for (let i = 0; i < N; i++) if (i !== c) { const k = A[i][c] / A[c][c]; if (k) for (let j = c; j < N + 3; j++) A[i][j] -= k * A[c][j]; }
    }
    const w = A.map((r, i) => [0, 1, 2].map(k => r[N + k] / r[i]));
    return p => [0, 1, 2].map(k => p[k] + w[n][k] + p[0] * w[n + 1][k] + p[1] * w[n + 2][k] + p[2] * w[n + 3][k]
        + all.reduce((s, [a], i) => s + w[i][k] * d(p, a), 0));
}

/* the nearest point of a triangle, as parts of its corners */
function nearest(p, a, b, c) {
    const dot = (x, y) => x[0] * y[0] + x[1] * y[1] + x[2] * y[2];
    const ab = sub(b, a), ac = sub(c, a), ap = sub(p, a), d1 = dot(ab, ap), d2 = dot(ac, ap);
    if (d1 <= 0 && d2 <= 0) return [1, 0, 0];
    const bp = sub(p, b), d3 = dot(ab, bp), d4 = dot(ac, bp);
    if (d3 >= 0 && d4 <= d3) return [0, 1, 0];
    const vc = d1 * d4 - d3 * d2;
    if (vc <= 0 && d1 >= 0 && d3 <= 0) { const v = d1 / (d1 - d3); return [1 - v, v, 0]; }
    const cp = sub(p, c), d5 = dot(ab, cp), d6 = dot(ac, cp);
    if (d6 >= 0 && d5 <= d6) return [0, 0, 1];
    const vb = d5 * d2 - d1 * d6;
    if (vb <= 0 && d2 >= 0 && d6 <= 0) { const v = d2 / (d2 - d6); return [1 - v, 0, v]; }
    const va = d3 * d6 - d5 * d4;
    if (va <= 0 && d4 - d3 >= 0 && d5 - d6 >= 0) { const v = (d4 - d3) / (d4 - d3 + d5 - d6); return [0, 1 - v, v]; }
    const k = 1 / (va + vb + vc);
    return [1 - (vb + vc) * k, vb * k, vc * k];
}

export function addFace(mdl, donor, o) {
    const W = chain(mdl.bones), D = chain(donor.bones), find = (l, n) => l.findIndex(b => b.name === n);
    const h = find(mdl.bones, 'Head'), dh = find(donor.bones, 'Head');
    const Hr = R(W[h]), Ht = T(W[h]), Dr = R(D[dh]), Dt = T(D[dh]);
    /* both heads the same way: what is measured is the model's own space */
    const go = warp(o.marks), under = i => { for (i = donor.bones[i].parent; i > 0; i = donor.bones[i].parent) if (i === dh) return true; return false; };
    const turn = mul3(tr3(Dr), Hr);                             /* the donor's head to his */
    const placed = p => vmul(go(sub(p, Dt)), turn).map((x, k) => x + Ht[k]);

    /* the bones, each turned as there */
    const to = new Map([[dh, h]]), world = W.map(w => ({ R: R(w), T: T(w) })), first = mdl.bones.length;
    donor.bones.forEach((b, i) => {
        if (!under(i) || (o.keep && o.keep(b.name))) return;
        const mine = find(mdl.bones, b.name), up = to.get(b.parent) ?? h, w = { R: mul3(R(D[i]), turn), T: placed(T(D[i])) };
        const t = vmul(sub(w.T, world[up].T), tr3(world[up].R)), at = mine >= 0 ? mine : mdl.bones.length;
        world[at] = w;
        to.set(i, at);
        /* a jaw of his own turns some other way: it is that game's from here on */
        if (mine >= 0) Object.assign(mdl.bones[at], { parent: up, q: b.q, t });
        else mdl.bones.push({ name: b.name, was: b.name, parent: up, q: b.q, t, q0: b.q, t0: t });
    });
    chain(mdl.bones).forEach((w, i) => { mdl.bones[i].rest = w; });

    /* his skin on them: each point as the nearest of the donor's */
    const low = new Set([find(donor.bones, 'Jaw')]);
    donor.bones.forEach((b, i) => { if (low.has(b.parent)) low.add(i); });
    const share = (l, s) => l.reduce((a, [b, w]) => a + (s.has(b) ? w : 0), 0), headed = new Set(to.keys());
    const tris = [];
    for (let t = 0; t < donor.tm.length; t++) {
        if (!o.skin(donor.materials[donor.tm[t]])) continue;
        const v = [0, 1, 2].map(k => donor.tv[t * 3 + k]);
        if (!v.every(i => share(donor.inf[i], headed) > 0.5)) continue;
        const p = v.map(i => placed([...donor.pos.slice(i * 3, i * 3 + 3)]));
        tris.push({ v, p, low: v.reduce((a, i) => a + share(donor.inf[i], low), 0) / 3, c: [0, 1, 2].map(k => (p[0][k] + p[1][k] + p[2][k]) / 3),
            r: Math.max(...p.map(x => Math.hypot(...sub(x, p[0])))) });
    }
    const jaw = find(mdl.bones, 'Jaw'), his = new Set([h, jaw]);
    let moved = 0;
    /* the skin is the piece his nose is of: his teeth, tongue and eyes are
     * others, and keep to the bones they had */
    const pieceOf = m => {
        const at = new Map(), n = m.inf.length, up = Array.from({ length: n }, (_, i) => { const k = [0, 1, 2].map(c => m.pos[i * 3 + c].toFixed(2)).join(); if (!at.has(k)) at.set(k, i); return at.get(k); });
        const top = i => { while (up[i] !== i) i = up[i] = up[up[i]]; return i; };
        for (let t = 0; t < m.tm.length; t++) for (const k of [1, 2]) up[top(m.tv[t * 3 + k])] = top(m.tv[t * 3]);
        return top;
    };
    const nose = o.marks.reduce((a, [, b]) => (Math.abs(b[2]) < 1e-6 && b[0] > a[0] ? b : a), [0, 0, 0]);
    for (const m of mdl.meshes) {
        if (!m.inf) continue;
        const piece = pieceOf(m), size = new Map();
        for (let i = 0; i < m.inf.length; i++) {
            const q = sub([...m.pos.slice(i * 3, i * 3 + 3)], Ht);
            if (q[0] > 9 && Math.hypot(...sub(q, nose)) < 3) size.set(piece(i), (size.get(piece(i)) || 0) + 1);
        }
        const skin = new Set([...size].filter(x => x[1] > 3).map(x => x[0]));
        for (let i = 0; i < m.inf.length; i++) {
            if (!skin.has(piece(i))) continue;
            const all = share(m.inf[i], his), p = [...m.pos.slice(i * 3, i * 3 + 3)], q = sub(p, Ht);
            if (all < 0.5 || q[0] < o.back) continue;
            /* over and under his lips' line each takes from its own side */
            const near = Math.abs(q[1] - o.lips) < 2 && Math.abs(q[2]) < 4.2 && q[0] > 9, below = share(m.inf[i], new Set([jaw])) > 0.4;
            let best = null, far = Infinity;
            for (const t of tris) {
                if (near && t.low > 0.45 !== below) continue;
                if (Math.hypot(...sub(p, t.c)) - 2 * t.r > far) continue;
                const u = nearest(p, ...t.p), e = Math.hypot(...[0, 1, 2].map(k => p[k] - u[0] * t.p[0][k] - u[1] * t.p[1][k] - u[2] * t.p[2][k]));
                if (e < far) { far = e; best = [t, u]; }
            }
            if (!best || far > (o.reach || 4)) continue;
            const sum = new Map(m.inf[i].filter(([b]) => !his.has(b)));
            best[0].v.forEach((v, k) => {
                const l = donor.inf[v].filter(([b]) => to.has(b)), s = l.reduce((a, x) => a + x[1], 0) || 1;
                for (const [b, w] of l) sum.set(to.get(b), (sum.get(to.get(b)) || 0) + all * best[1][k] * w / s);
            });
            /* from the face to the back of his head, little by little */
            const k = Math.min(1, (q[0] - o.back) / 3);
            const l = [...sum].map(([b, w]) => [b, his.has(b) || b >= first ? w * k : w]);
            for (const [b, w] of m.inf[i]) if (his.has(b)) l.push([b, w * (1 - k)]);
            const one = new Map();
            for (const [b, w] of l) one.set(b, (one.get(b) || 0) + w);
            const top = [...one].sort((a, b) => b[1] - a[1]).slice(0, 4), s = top.reduce((a, x) => a + x[1], 0);
            m.inf[i] = top.map(([b, w]) => [b, w / s]);
            moved++;
        }
    }
    /* a sequence of the donor's on his bones: how far each goes from its rest is
     * that game's, from where he has it. Its eyes and head stay his own. */
    const theirs = s => {
        if (!s) return s;
        const tracks = new Map();
        for (const [name, t] of s.tracks) {
            const i = donor.bones.findIndex(b => b.name.toLowerCase() === name.toLowerCase()), j = i > 0 && under(i) ? to.get(i) : undefined;
            if (j === undefined || /eye$|iris$/i.test(name)) continue;
            const a = donor.bones[i].t, b = mdl.bones[j].t;
            tracks.set(mdl.bones[j].name, { ...t, pos: t.pos && t.pos.map(([n, p]) => [n, [p[0] - a[0] + b[0], p[1] + a[1] - b[1], p[2] - a[2] + b[2]]]) });
        }
        return { ...s, tracks };
    };
    return { theirs, bones: mdl.bones.length - first, moved };
}
