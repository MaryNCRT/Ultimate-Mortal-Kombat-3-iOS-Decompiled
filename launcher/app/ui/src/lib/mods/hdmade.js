/* A move made by hand: the game's own, pose by pose, on an HD body.
 * KITANA's uppercut. Mortal Kombat X's took longer to be over than this game's,
 * so hers is the original's: each of its frames is a pose here, turned on her
 * bones as hd_rig.c turns the moves that have no animation, and then set right,
 * worked out beside the original in Blender: the spine as straight as the
 * original's, the arms where it has them, wrists in line, fists shut, the soles
 * on the floor by her legs, her eyes on the opponent. After the last, held as
 * long as the game holds it, a tick each: the blow carried on, then her breath.
 * hd_rig.c plays it by the game's frame (kind 15), so it lasts what that lasts.
 * STRYKER's victory is his own of this game: out with the pistol, a shot in the
 * air, round his finger, its smoke blown away and his arms crossed, looking at
 * what he does. What he holds a pistol or a nightstick in has its hand shut on it. */
import { mul3, tr3, vmul, framePose, matToQuat, quatToMat } from './rig.js';

const sub = (a, b) => a.map((x, i) => x - b[i]), add = (a, b) => a.map((x, i) => x + b[i]), times = (a, k) => a.map(x => x * k);
const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2], len = a => Math.hypot(...a), unit = a => times(a, 1 / len(a));
const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
const ONE = [1, 0, 0, 0, 1, 0, 0, 0, 1];
/* rows: how far round an axis, degrees; part of the way from u to v */
const about = (k, deg) => {
    const a = deg * Math.PI / 180, [x, y, z] = unit(k), c = Math.cos(a), s = Math.sin(a), C = 1 - c;
    return [c + x * x * C, x * y * C + z * s, x * z * C - y * s, x * y * C - z * s, c + y * y * C, y * z * C + x * s, x * z * C + y * s, y * z * C - x * s, c + z * z * C];
};
const toward = (u, v, k = 1) => {
    const a = unit(u), b = unit(v), n = cross(a, b), s = len(n);
    return s < 1e-6 ? ONE : about(n, Math.atan2(s, dot(a, b)) * 180 / Math.PI * k);
};

/* part of the way from a turn to another */
const mix = (A, B, k) => {
    const a = matToQuat(A), b = matToQuat(B), s = a.reduce((d, x, i) => d + x * b[i], 0) < 0 ? -1 : 1;
    const q = a.map((x, i) => x * (1 - k) + b[i] * s * k), l = Math.hypot(...q);
    return quatToMat(...q.map(x => x / l));
};

/* a frame of the original's: the look, up and to the side; how much higher the
 * hips. own: the look is so much from where the original looks, not from ahead;
 * then how shut the right hand is and the left one, 1 a fist, and grip that the
 * first of its fingers is on a trigger. only: nothing but the hand is changed.
 * pace: how much of the way to the game's frame he goes in a tick */
const V = (up, side, right, left = 0.55) => [up, side, 0, right, left];
const MADE = {
    KITANA: [{ clip: /UPPERCUT$/i, hold: 58, kick: 7.2, poses: [[-14, 14, 4], [-10, 12, 4.5], [-5, 10, 5], [2, 10, 5.5], [10, 14, 7.5]] }],
    STRYKER: [
        { clip: /^..1?VICTORY$/i, hold: 308, own: true, grip: true, pace: 0.3, poses: [
            V(-10, 8, 0.8), V(-6, 6, 1), V(2, 4, 1), V(12, 4, 1), V(18, 4, 1), V(20, 4, 1), V(12, 6, 1),
            V(-6, 16, 1), V(-10, 20, 1), V(-10, 20, 0.8), V(-10, 20, 0.7), V(-10, 20, 0.7), V(-10, 20, 0.7), V(-8, 18, 0.8), V(-4, 14, 1),
            V(0, 4, 1), V(-6, -6, 0.9), V(-4, 0, 0.6), V(0, 0, 0.5, 0.5), V(3, 0, 0.5, 0.5)] },
        { clip: /^..SHOOT$/i, only: true, grip: true },
        { clip: /^..(AIRSTICK|STICKFLIP|STIKSWEEP)$/i, only: true },
    ],
};
export const madeFor = (id, clip) => (MADE[id] || []).some(m => m.clip.source === clip.source);
export const madeBy = id => !!MADE[id];

/* f the fighter; m: { parent, of, joint(name), rel, rest, rootY, points,
 * fist: Map(bone -> its turn from its parent, the hand shut) }. Answers
 * [{ from, to, pace, frames: [[{ R, T }] a bone] }] */
export const madeMoves = (f, m) => (MADE[f.ch.id] || []).flatMap(it => f.clips.filter(c => it.clip.test(c.name)).map(c => madeMove(f, m, it, c))).filter(x => x);

function madeMove(f, m, it, clip) {
    if (it.poses && clip.to - clip.from + 1 !== it.poses.length) return null;
    const n = m.parent.length, kids = m.parent.map(() => []), J = m.joint;
    m.parent.forEach((p, i) => { if (p >= 0) kids[p].push(i); });
    const under = m.parent.map((_, i) => { const l = [i]; for (const x of l) l.push(...kids[x]); return l; });
    const hips = J('hips'), spine = ['spine1', 'spine2', 'spine3'].map(J), neck = J('neck');
    const head = kids[neck].find(i => under[i].length > 20) ?? kids[neck][0], g = x => f.names.indexOf(x);
    const local = m.rest.map((w, i) => (m.parent[i] < 0 ? w.T : vmul(sub(w.T, m.rest[m.parent[i]].T), tr3(m.rest[m.parent[i]].R))));

    const raw = pose => {
        const lift = pose[0].T[1] * (m.rootY - 1), out = [], base = m.of.map((b, i) => (b < 0 ? null : { R: mul3(m.rel[i].R, pose[b].R), T: add(add(vmul(m.rel[i].T, pose[b].R), pose[b].T), [0, lift, 0]) }));
        for (let i = 0; i < n; i++) {
            const p = m.parent[i];
            if (!base[i]) out.push({ R: m.rest[i].R, T: m.rest[i].T });
            else if (p < 0) out.push(base[i]);
            else out.push({ R: mul3(mul3(base[i].R, tr3(base[p].R)), out[p].R), T: add(vmul(local[i], out[p].R), out[p].T) });
        }
        return out;
    };
    const soles = ['L', 'R'].map(s => { const l = new Set(under[J('foot.' + s)]); return m.points.filter(p => p.p[1] < 22 && p.inf.length && l.has(p.inf.reduce((a, b) => (b[1] > a[1] ? b : a))[0])); });
    const sole = (w, k) => Math.min(...soles[k].map(p => p.inf.reduce((y, [b, u]) => y + u * (vmul(vmul(sub(p.p, m.rest[b].T), tr3(m.rest[b].R)), w[b].R)[1] + w[b].T[1]), 0)));

    const make = (k, more = 0, breath = 0) => {
        const pose = framePose(f.rig, clip.from + k), was = raw(pose), w = was.map(x => ({ R: x.R, T: x.T })), [up, side, high, right = 1, left = 1] = it.poses ? it.poses[k] : [0, 0, 0];
        const turn = (i, M) => { const p = w[i].T; for (const j of under[i]) w[j] = { R: mul3(w[j].R, M), T: add(vmul(sub(w[j].T, p), M), p) }; };
        const set = (i, R) => turn(i, mul3(tr3(w[i].R), R));
        const axis = (i, v) => vmul(vmul(v, tr3(m.rest[i].R)), w[i].R);
        const reach = (a, b, c, want) => {      /* two bones to a place, the knee kept to its side */
            const A = w[a].T, B = w[b].T, la = len(sub(B, A)), lb = len(sub(w[c].T, B)), d = sub(want, A), L = Math.min(len(d), (la + lb) * 0.997), u = unit(d), keep = w[c].R;
            let q = sub(B, A); q = unit(sub(q, times(u, dot(q, u))));
            const x = (la * la - lb * lb + L * L) / (2 * L), knee = add(add(A, times(u, x)), times(q, Math.sqrt(Math.max(0, la * la - x * x))));
            turn(a, toward(sub(B, A), sub(knee, A)));
            turn(b, toward(sub(w[c].T, w[b].T), sub(add(A, times(u, L)), w[b].T)));
            set(c, keep);
        };
        const shut = (s, by) => {
            const h = J('hand.' + s), first = it.grip && s === 'R' ? under[J('finger2_1.R')] : [];
            for (const i of under[h]) if (i !== h && m.fist.has(i)) {
                const l = mul3(m.rest[i].R, tr3(m.rest[m.parent[i]].R));
                set(i, mul3(mix(l, m.fist.get(i), first.includes(i) ? by * 0.6 : by), w[m.parent[i]].R));
            }
        };
        if (it.only) { shut('R', 1); return w; }
        for (const j of under[hips]) w[j].T = add(w[j].T, [0, high + breath * 0.35, 0]);
        const want = sub(pose[g('neck')].T, pose[g('hips')].T);
        spine.forEach((i, j) => turn(i, toward(sub(w[neck].T, w[hips].T), want, [0.34, 0.5, 1][j])));
        const from = it.own ? vmul(vmul([0, 0, 1], tr3(m.rest[head].R)), was[head].R) : [1, 0, 0];
        if (more || breath) for (const i of spine) turn(i, about([-from[2], 0, from[0]], more / 3 + breath * 0.4));
        for (const s of ['L', 'R']) for (const b of ['upperarm.', 'forearm.', 'hand.']) set(J(b + s), was[J(b + s)].R);

        const pi = (up + more) * Math.PI / 180 + Math.asin(from[1]), ya = side * Math.PI / 180 + Math.atan2(from[2], from[0]), look = [Math.cos(pi) * Math.cos(ya), Math.sin(pi), Math.cos(pi) * Math.sin(ya)];
        turn(neck, toward(axis(head, [0, 0, 1]), look, 0.5));
        turn(head, toward(axis(head, [0, 0, 1]), look));
        const ahead = axis(head, [0, 0, 1]);
        turn(head, toward(axis(head, [0, 1, 0]), sub([0, 1, 0], times(ahead, ahead[1])), 0.85));

        for (const s of ['L', 'R']) {
            const h = J('hand.' + s), mid = J('finger3_1.' + s);
            shut(s, s === 'R' ? right : left);
            if (!it.grip || s === 'L') turn(h, toward(sub(w[mid].T, w[h].T), sub(w[h].T, w[J('forearm.' + s)].T), 0.6));
        }
        ['L', 'R'].forEach((s, k) => {
            const l = ['thigh.', 'shin.', 'foot.'].map(b => J(b + s)), foot = l[2];
            reach(...l, sub(was[foot].T, [0, sole(was, k), 0]));
            set(foot, was[foot].R);
            if (it.own) for (const i of [foot, J('toe.' + s)]) turn(i, toward(axis(i, [0, 1, 0]), [0, 1, 0]));      /* flat on the floor */
            reach(...l, sub(w[foot].T, [0, sole(w, k), 0]));
        });
        return w;
    };
    const frames = Array.from({ length: clip.to - clip.from + 1 }, (_, k) => make(k)), last = frames.length - 1, ease = x => { x = Math.min(Math.max(x, 0), 1); return x * x * (3 - 2 * x); };
    for (let t = 1; t <= (it.hold || 0); t++)
        frames.push(make(last, (it.kick || 0) * Math.sin(Math.PI * Math.min(t / 9, 1)) * Math.exp(-t / 7), ease((t - 8) / 14) * Math.sin((t - 8) / 60 * 1.6 * Math.PI) * 2.2));
    return { from: clip.from, to: clip.to, pace: it.pace || 0.7, frames };
}
