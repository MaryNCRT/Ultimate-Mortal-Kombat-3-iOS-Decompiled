/* Shang Tsung's face. MK Mobile's has a jaw and nothing else, so his lids, brows
 * and lips are moved here, point by point, on the model's own skin: nothing is
 * added to it. Each way his face can go is a bone that holds nothing, WAY from
 * its place when it is all there (hd_rig.c, "MRPH"); an expression is how much
 * of each, and how open the jaw. In the game's units from FACE (that far from
 * the head's joint), x across, y up, z ahead; measured on his own points. */
import { sample } from '../ui/src/lib/mods/mkxanim.js';
const WAY = 10, MID = -0.1, FACE = [0, 2, 0];
const near = (v, at, wide) => Math.exp(-(((v - at) / wide) ** 2));
/* 0..1 from b to a */
const ease = (v, a, b) => { const t = Math.max(0, Math.min(1, (v - b) / (a - b))); return t * t * (3 - 2 * t); };
const both = f => ([x, y, z]) => { const s = x < MID ? -1 : 1, d = f(Math.abs(x - MID), y, z); return [d[0] * s, d[1], d[2]]; };
const side = (f, s) => ([x, y, z]) => { const k = ease((x - MID) * s, 1.5, -0.5), d = f(Math.abs(x - MID), y, z); return [d[0] * k * (x < MID ? -1 : 1), d[1] * k, d[2] * k]; };
const lid = (x, y, z, far) => {
    const k = Math.max(0, 1 - ((x - 3.45) / 1.95) ** 2) ** 0.6;
    /* the edge comes down to the lower one, and the fold above goes after it */
    const edge = y > 5.45 && y < 6.15 && z > 11.6 ? 1 : 0, fold = y >= 6.15 && y < 7.3 ? 0.38 * ease(y, 6.4, 7.5) : 0;
    return [0, -(edge * (y - 4.9) + fold * 1.1) * k * far, edge * 0.12 * k * far];
};
const grin = (x, y) => { const c = near(x, 2.6, 1.5) * near(y, -3.2, 1.2), cheek = near(x, 4.2, 1.8) * near(y, -0.9, 1.8); return [0.55 * c + 0.12 * cheek, 0.65 * c + 0.3 * cheek, -0.25 * c + 0.18 * cheek]; };
export const SHAPES = {
    blink: both((x, y, z) => lid(x, y, z, 1)),
    /* the brows drawn down and together */
    frown: both((x, y) => { const k = near(x, 2, 1.9) * near(y, 7.6, 1.15), a = near(x, 5, 1.8) * near(y, 7.6, 1); return [-0.42 * k, -0.62 * k - 0.12 * a, 0.18 * k]; }),
    /* their inner ends up */
    grief: both((x, y) => { const k = near(x, 1.5, 1.6) * near(y, 7.7, 1.4); return [-0.15 * k, 0.6 * k, 0.05 * k]; }),
    squint: both((x, y, z) => { const l = lid(x, y, z, 0.4), k = y > 4.3 && y < 5.15 && z > 11.6 ? Math.max(0, 1 - ((x - 3.45) / 1.95) ** 2) : 0, c = near(x, 4, 1.8) * near(y, 2.6, 1.5); return [0, l[1] + 0.3 * k + 0.22 * c, l[2] + 0.1 * c]; }),
    /* the upper lip off the teeth, the nose's wings with it */
    snarl: both((x, y) => { const k = near(x, 1.4, 1.5) * (y > -3.12 ? ease(y, -2.4, 0.4) + (y < -2.4 ? 0 : 0) : 0), l = y <= -2.4 && y > -3.12 ? near(x, 1.4, 1.5) : k, w = near(x, 2, 1.1) * near(y, 0.4, 1.3); return [0.08 * w, 0.42 * l + 0.28 * w, 0.06 * l]; }),
    /* the corners pulled out and down */
    grimace: both((x, y) => { const c = near(x, 2.6, 1.6) * near(y, -3.3, 1.3), u = y > -3.12 && y < -1.8 ? near(x, 0, 2.2) : 0; return [0.62 * c, -0.32 * c + 0.18 * u, -0.28 * c]; }),
    smirk: side(grin, 1),
};
const EXPRESSIONS = {              /* and how open his jaw, of the shout the game has for him */
    Attack1: [{ frown: 1, squint: 0.7, snarl: 0.8 }, 0.35],
    Attack2: [{ frown: 0.9, squint: 0.6, grimace: 0.7 }, 0.25],
    Attack3: [{ frown: 1, squint: 0.4, snarl: 0.6 }, 1],
    Pain1: [{ frown: 0.8, blink: 0.75, grimace: 1 }, 0.55],
    Pain2: [{ grief: 1, squint: 0.8, grimace: 0.6 }, 0.85],
    Pain3: [{ frown: 0.7, blink: 1, grimace: 0.9 }, 0.45],
    PainClosed: [{ frown: 0.6, blink: 1, grimace: 0.5 }, 0.2],
    PainIdle: [{ grief: 0.8, blink: 0.55 }, 0.3],
    Smirk: [{ smirk: 1, frown: 0.35, squint: 0.35 }, 0],
};
/* the points of the biggest piece of his mesh: his eyes, teeth and hair stay as they are */
function skin(m) {
    const n = m.pos.length / 3, up = new Int32Array(n).map((_, i) => i), at = new Map(), root = i => { while (up[i] !== i) i = up[i] = up[up[i]]; return i; };
    for (let i = 0; i < n; i++) { const k = [0, 1, 2].map(a => m.pos[i * 3 + a].toFixed(2)).join(); if (at.has(k)) up[root(i)] = root(at.get(k)); else at.set(k, i); }
    for (let t = 0; t + 2 < m.tv.length; t += 3) for (const o of [1, 2]) up[root(m.tv[t + o])] = root(m.tv[t]);
    const many = new Map(); for (let i = 0; i < n; i++) many.set(root(i), (many.get(root(i)) || 0) + 1);
    const big = [...many].sort((a, b) => b[1] - a[1])[0][0];
    return i => root(i) === big;
}
/* the bones, before the skin is made */
export function shangBones(mdl) {
    const head = mdl.bones.findIndex(b => b.name === 'Head'), h = mdl.bones[head];
    for (const n of Object.keys(SHAPES)) mdl.bones.push({ name: 'Morph_' + n, was: 'Morph_' + n, parent: head, q: [0, 0, 0, 1], t: [0, 0, 0], q0: [0, 0, 0, 1], t0: [0, 0, 0], rest: [...h.rest] });
}
/* jaw: the file's own jaw, shut and open, { rot, pos } of a
 * frame each. -> { morphs, face, faces } for hdrigBytes */
export function shangFace(mdl, shut, open) {
    const his = skin(mdl.meshes[0]);
    const morphs = Object.entries(SHAPES).map(([name, f]) => {
        /* above his nape only, and in front of his ears */
        return { bone: 'Morph_' + name, unit: WAY, shape: (at, src) => { const p = at.map((x, k) => x - FACE[k]), [m, i] = src.split(':'); if (m !== '0' || p[2] < 6 || Math.hypot(...p) > 19 || !his(+i)) return null; const d = f(p); return Math.hypot(...d) > 0.01 ? d : null; } };
    });
    const mix = (a, b, t) => { const s = a.length === 4 && a.reduce((x, y, i) => x + y * b[i], 0) < 0 ? -1 : 1, q = a.map((x, i) => x * (1 - t) + b[i] * s * t), l = a.length === 4 ? Math.hypot(...q) : 1; return q.map(x => x / l); };
    /* all are named in every one: hd_rig.c mixes only what the resting face has too */
    const make = (name, frames, length, how, jaw) => ({ name, frames, length, tracks: new Map([...Object.keys(SHAPES).map(n => ['Morph_' + n, { pos: (how[n] || [[0, 0]]).map(([at, x]) => [at, [x * WAY, 0, 0]]) }]),
        ['Jaw', Object.fromEntries(['rot', 'pos'].filter(k => shut[k] && open[k]).map(k => [k, [[0, mix(shut[k], open[k], jaw)]]]))]]) });
    const blink = at => [[at - 5, 0], [at - 1, 1], [at + 2, 1], [at + 9, 0]];
    return { morphs, face: make('rest', 420, 419 / 60, { blink: [[0, 0], ...blink(84), ...blink(236), ...blink(262), ...blink(372), [419, 0]] }, 0),
        faces: Object.fromEntries(Object.entries(EXPRESSIONS).map(([n, [how, jaw]]) => [n, make(n, 3, 2 / 60, Object.fromEntries(Object.entries(how).map(([k, x]) => [k, [[0, x]]])), jaw)])) };
}

/* a sequence's end or start taken to another pose (frame 0 of `to`): the moves
 * he borrows begin and end in the stance of who they are from, and he bent
 * over for a moment on his way in and out. how: how much of `to` at 0..1 */
export function taken(seq, to, how) {
    const tracks = new Map();
    for (const [name, t] of seq.tracks) {
        const o = to.tracks.get(name), key = k => (o && o[k] ? Array.from({ length: seq.frames }, (_, n) => {
            const w = how(seq.frames > 1 ? n / (seq.frames - 1) : 0), a = sample(t[k], n, k === 'rot'), b = sample(o[k], 0, k === 'rot');
            return [n, k === 'rot' ? mixed(a, b, w) : a.map((x, i) => x + (b[i] - x) * w)];
        }) : t[k]);
        tracks.set(name, Object.fromEntries(Object.keys(t).map(k => [k, key(k)])));
    }
    return { ...seq, tracks };
}
const mixed = (a, b, t) => { const s = a.reduce((x, y, i) => x + y * b[i], 0) < 0 ? -1 : 1, q = a.map((x, i) => x * (1 - t) + b[i] * s * t), l = Math.hypot(...q); return q.map(x => x / l); };
export const slow = (p, a, b) => ease(p, b, a);
/* from one pose to another in so many frames */
export const between = (from, to, frames) => taken({ ...taken(from, from, () => 1), frames, length: (frames - 1) / 60, tracks: new Map([...from.tracks].map(([n, t]) => [n, Object.fromEntries(Object.entries(t).map(([k, v]) => [k, [[0, sample(v, 0, k === 'rot')]]]))])) }, to, p => slow(p, 0, 1));
