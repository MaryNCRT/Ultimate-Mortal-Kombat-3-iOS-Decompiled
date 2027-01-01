/* A model's own skeleton and its own idle, for the game to play (<skin>.hdrig,
 * src/runtime/hd_rig.c). The .skin beside it hangs on the fighter's bones, as
 * the game needs; with this file the game leaves that alone and moves the
 * mesh with every bone the model came with, face included:
 *
 *   in his stance   the model's own animation, frame by frame
 *   walking, running  its own too, by the ground he covers
 *   moves named     that game's own, once, at the speed of this one's (MOVES)
 *   in any other    the model's bones turned as the fighter's are, each at
 *                   its own distance from the last, so nothing stretches
 *
 * Little endian:
 *   "HDR1"  bones  vertices  clips  runs  (u32)   rootY  (f32)
 *   a bone    i32 parent (-1: none), i32 the fighter's bone it follows, i32 1 if
 *             it is that bone's joint, f32 x 4 turn and x 3 place at rest in the
 *             mesh's space, f32 x 4 turn from the fighter's bone, x 3 place
 *   a vertex  f32 x 3, u16 x 4 bones (0xffff none), f32 x 4 weights
 *   a clip    u32 kind (0 stance, 1 face, 2 walk ahead, 3 walk back, 4 run, 5 a
 *             move played once, 6 the same but only on a spear, 7 pulled
 *             by it, 8 thrown through the air: his hips where the game has
 *             them, 9 ducking, 10 rising, 11 crouched, a loop, 12 lying:
 *             his hips over where the game has them, 13 a face for the
 *             moves in its runs), 14 his neck and head level, 15 made by hand (hdmade.js): a
 *             frame for each of the game's, then one a tick while it holds the last),
 *             frames, bones; f32 frames a second, from 2 on how far ahead a
 *             whole turn of it goes, from 5 on how many a second;
 *             then u32 its bones, and per frame and bone f32 x 7, turn and place
 *             from the parent
 *   a run     u32 clip, first, last: the frames of the fighter's own that clip
 *             stands for
 *   i32 the bone of his chest, where a spear sticks (-1: none), i32 his hips
 *   maybe u8 a vertex, how much light reaches it (hdshade.js)
 *   maybe, on a multiple of 4, "MRPH", u32 how many, and each: i32 a bone, f32
 *             how far from its place that bone is when it is all there, u32 its
 *             points, and a point u32 which, f32 x 3 how far it goes (Mortal
 *             Kombat 11's faces: clips.morphs, [{ bone, unit, move: Map(the
 *             file's point -> its way) }], all in the file's measures; or
 *             shape(place from the head's joint, 'mesh:point') -> its way, in the game's)
 * Turns are x y z w and everything is in the game's row vectors (rig.js). */
import { mul3, tr3, vmul, matToQuat, quatToMat, framePose, skinPositions } from './rig.js';
import { chain } from './psk.js';
import { sample } from './mkxanim.js';
import { madeBy, madeFor, madeMoves } from './hdmade.js';

/* moves that are the same in both games, taken whole: that game's sequence
 * (`from` its package), the frames of it in the order played, in the ticks this
 * game's takes (measured in TRAINING), on the frames first..last of the
 * fighter's clip, from its end when below 0. Without `from` it is one of the
 * fighter's own, the first of its names there is; without `of`, all its
 * frames. who: only his; without it anyone's, made for hips that high.
 * way: along the ground he goes as there from where the game has him (knocked)
 * or, the game dragging him, comes back to it by the end (dragged). */
const range = (a, b, n) => Array.from({ length: n }, (_, i) => a + (b - a) * i / (n - 1));
/* his face, of the poses that game has for it (his own package): in which of
 * this game's moves is this port's choice, that game's is in its code */
const quatMix = (a, b, k) => {
    const s = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3] < 0 ? -1 : 1, q = [0, 1, 2, 3].map(i => a[i] * (1 - k) + b[i] * s * k), l = Math.hypot(...q);
    return q.map(x => x / l);
};
const smooth = x => x * x * (3 - 2 * x);

/* what goes round and round ends as it begins: how far it was from it is
 * undone over its last frames (data: frames x bones x 7, turn and place) */
export function closed(data, frames, bones) {
    const over = Math.min(8, frames >> 2);
    if (over < 2) return;
    for (let j = 0; j < bones; j++) {
        const at = n => (n * bones + j) * 7, q = o => Array.from(data.subarray(o, o + 4)), a = q(at(0)), z = q(at(frames - 1));
        const inv = [-z[0], -z[1], -z[2], z[3]], mul = (a, b) => [a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1], a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0], a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3], a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2]];
        const off = mul(a, inv), gap = [4, 5, 6].map(k => data[at(0) + k] - data[at(frames - 1) + k]);
        for (let n = frames - over; n < frames; n++) {
            const k = smooth((n - frames + over + 1) / over), o = at(n);
            data.set(mul(quatMix([0, 0, 0, 1], off, k), q(o)), o);
            for (let i = 0; i < 3; i++) data[o + 4 + i] += gap[i] * k;
        }
    }
}

/* his face at rest: Idle's eyes, brows and blinks. Idle also breathes through
 * the mouth, out of breath; the shut one is Blink's */
const MOUTH = /jaw|lip|mouth|chin|tongue|teeth|cheek|laugh|smile|nasolabial/i;
export function restingFace(idle, blink) {
    if (!idle || !blink) return idle;
    const tracks = new Map(idle.tracks);
    for (const [name, t] of blink.tracks)
        if (MOUTH.test(name)) tracks.set(name, Object.fromEntries(Object.entries(t).map(([k, keys]) => [k, keys.slice(0, 1)])));
    return { ...idle, tracks };
}
export const FACES = {
    Attack1: /^..(HI|LO|DUCK|FLI|AIR|FLIP)PUNCH$|^..(ELBO)?COMBO$|^..FLIPUNCH$/i,
    Attack2: /^..((HI|LO|DUCKHI|DUCKLO|JUMP|FLIP|ROUND|SPIN|SWEEP|KNEE|FLY|BIKE|AXE)KICK|SPINHOOK|KNEE|KNEECOMBO)$/i,
    Attack3: /^..(UPPERCUT|SPEAR|TELEPUNCH|THROHAT|THROWPRO|THROWFAN|ZAP|CANNON|QUAKEPUNCH|SUPERPOW|SLAM|AIRSLAM|HAMMER|HAIRTHRO)$/i,
    Pain1: /^..HIHIT$/i,
    Pain2: /^..(LOHIT|STUMBLE)$/i,
    Pain3: /^..(DUCKHIT|SWEEPFALL|FLIPPED)$/i,
    PainClosed: /^..KNOCKDOWN$/i,
    PainIdle: /^..STUNNED$/i,
    Smirk: /^..1?VICTORY$/i,
};
export const MOVES = [
    /* Scorpion's spear: thrown (it leaves the hand at 24), then both hands pull */
    { kind: 5, who: 'SCORPION', from: 'Char_Scorpion_N_ScriptAssets', seq: 'Specialmove_Spear_Miss', of: range(8, 24, 17), ticks: 7, clip: /^SCSPEAR$/i, first: 0, last: 3 },
    { kind: 5, who: 'SCORPION', from: 'Char_Scorpion_N_ScriptAssets', seq: 'Specialmove_Spear_Hit', of: range(0, 60, 61), ticks: 26, clip: /^SCSPEAR$/i, first: 4, last: 8 },
    /* Cyrax's net: his chest opens as the game's does and the net leaves it at
     * its tick (8), then at its own speed until the game shuts it again */
    { kind: 5, who: 'CYRAX', from: 'TRAIT_Triborg2_ScriptAssets', seq: 'Specialmove_Crx_Net', of: [...range(0, 22, 9), ...range(23, 67, 45)], ticks: 53, clip: /^RBCHEST$/i, first: 0, last: 1 },
    /* an uppercut, or anything that throws him on his back: up and over, the
     * ground, and up again */
    { kind: 8, from: 'FightingArt_ScriptAssets', seq: 'Chin07_Uppercut_Land_Back', of: range(0, 33, 34), ticks: 67, clip: /[^P]KNOCKDOWN$/i, first: 0, last: -3, hips: 114.2 },
    { kind: 12, from: 'FightingArt_ScriptAssets', seq: 'Chin07_Uppercut_Land_Back', of: range(33, 54, 22), ticks: 12, clip: /[^P]KNOCKDOWN$/i, first: -2, last: -1, hips: 114.2 },
    { kind: 12, seq: ['Getup_Back_FeetFacing', 'Getup_Back_FeetFacing_FS', 'Getup_Back_FeetFacing_MaleT'], ticks: 24, clip: /GETUP$/i, first: 0, last: -1 },
    /* his feet taken from under him, and up again. Thrown (..FLIPPED) he goes as
     * this game has it: it is in the other one's hands */
    { kind: 12, from: 'FightingArt_ScriptAssets', seq: 'Feet01_Swept_Left02', of: range(0, 30, 31), ticks: 28, clip: /SWEEPFALL$/i, first: 0, last: -1, hips: 114.2 },
    { kind: 12, seq: ['Getup_Back_FeetFacing', 'Getup_Back_FeetFacing_FS', 'Getup_Back_FeetFacing_MaleT'], ticks: 25, clip: /SWEEPUP$/i, first: 0, last: -1 },
    /* down, up and what he does while he is there */
    { kind: 9, seq: ['Stance2Duck'], ticks: 7, clip: /[A-Z]DUCK$/i, first: 0, last: -1 },
    { kind: 11, seq: ['Duckstance'], clip: /[A-Z]DUCK$/i, first: 0, last: -1 },
    { kind: 10, seq: ['Duck2Stance'], ticks: 5, clip: /[A-Z]DUCK$/i, first: 0, last: -1 },
    /* the uppercut: the fist at its highest when this game's is, `hit` ticks in,
     * and held up there as long; then back to his stance */
    { kind: 9, seq: ['Duck_BackPunch_1', 'Duck_BackPunch'], hit: 6, ticks: 66, clip: /UPPERCUT$/i, first: 0, last: -1 },
    { kind: 10, seq: ['Duck_BackPunch_Out_1', 'Duck_BackPunch_1_Out', 'Duck_BackPunch_Out'], ticks: 6, clip: /UPPERCUT$/i, first: 0, last: -1 },
    /* jumping stays the game's own, on his bones: what is seen in the air is
     * what can be hit */
    /* the guard, standing and ducking: up, held as long as it is, and down;
     * who has no way down of his own goes back the way he came */
    ...[['Block', /^..(HI)?BLOCKS?$/i], ['DuckBlock', /^..DUCKBLOCK$/i]].flatMap(([n, clip]) => [
        { kind: 9, seq: [n + '_Into'], ticks: 7, clip, first: 0, last: -1 },
        { kind: 11, seq: [n + '_Loop'], clip, first: 0, last: -1 },
        { kind: 10, seq: [n + '_Out', n + '_Into'], ticks: 6, clip, first: 0, last: -1 }]),
    /* the round won, at its own speed: the longest is 3.6 s, and the game holds
     * its winner's pose 4.8. He stays where the fight ended */
    { kind: 5, seq: ['EndOfRound_Winner_Taunt', 'EndOfRound_Winner_Taunt_v02'], still: true, clip: /^(?!RN)..\d?VICTORY$/i, first: 0, last: -1 },
    /* who it caught: run through where he stands, then dragged */
    { kind: 6, from: 'Char_Scorpion_N_ScriptAssets', seq: 'Specialmove_Spear_Hit_Victim', of: range(0, 28, 29), ticks: 26, clip: /KNOCKDOWN$/i, first: 0, last: 0, way: 'knocked', hips: 114.2 },
    { kind: 7, from: 'Char_Scorpion_N_ScriptAssets', seq: 'Specialmove_Spear_Hit_Victim', of: range(28, 92, 65), ticks: 24, clip: /KNOCKDOWN$/i, first: 0, last: 0, way: 'dragged', hips: 114.2 },
];

const sub = (a, b) => a.map((x, i) => x - b[i]);
const add = (a, b) => a.map((x, i) => x + b[i]);
const from = (w, p) => ({ R: mul3(w.R, tr3(p.R)), T: vmul(sub(w.T, p.T), tr3(p.R)) });

/* clips.eyes: his head is turned to the opponent as he stands and all through
 * the intro; he walks as that game has it.
 * f the fighter, mdl the model, r what buildSkin answered with o.apart; clips
 * faces: { name: sequence } of FACES; shade: hdshade.js's, a mesh each;
 * { stance, cloth, face, ahead, back, run }: mkxanim.js readSequence's, any may
 * be missing; moves: { sequence name: readSequence's } of MOVES */
export function hdrigBytes(f, mdl, r, clips = {}) {
    const M = r.toGame, k = Math.cbrt(Math.abs(M[0] * (M[5] * M[10] - M[6] * M[9]) - M[1] * (M[4] * M[10] - M[6] * M[8]) + M[2] * (M[4] * M[9] - M[5] * M[8])));
    const turnM = [M[0], M[1], M[2], M[4], M[5], M[6], M[8], M[9], M[10]].map(x => x / k);
    const size = r.scale;
    const game = w => ({ R: mul3([w[0], w[1], w[2], w[4], w[5], w[6], w[8], w[9], w[10]], turnM),
        T: add(vmul([w[12], w[13], w[14]].map(x => x * k), turnM), [M[12], M[13], M[14]]).map(x => x * size) });
    /* a pose is worked out standing as the model's own file has it, facing -Z:
     * some fighters' rests are turned or lean */
    const own = w => ({ R: [w[0], w[1], w[2], w[4], w[5], w[6], w[8], w[9], w[10]], T: [w[12], w[13], w[14]].map(x => x * k * size) });
    const of = r.byFile, used = mdl.bones.map((_, i) => of[i] >= 0);
    const rest = mdl.bones.map(b => game(b.rest));
    const parent = mdl.bones.map((b, i) => (used[i] && b.parent >= 0 && used[b.parent] ? b.parent : -1));
    /* the bone that is a fighter's joint: the nearest to it */
    const joint = new Map();
    rest.forEach((w, i) => {
        if (!used[i]) return;
        const d = Math.hypot(...sub(w.T, r.rest[of[i]].T)), o = joint.get(of[i]);
        if (!o || d < o.d - 1e-3) joint.set(of[i], { i, d });
    });
    const at = new Map(mdl.bones.map((b, i) => [b.name.toLowerCase(), i]));
    const head = at.get('head'), inHead = i => { for (i = mdl.bones[i].parent; i >= 0; i = mdl.bones[i].parent) if (i === head) return true; return false; };

    const hips = at.get('hips');
    /* a sequence's frames as every bone's place */
    const pose = (list, n) => {
        const l = mdl.bones.map(b => ({ q: b.q, t: b.t }));
        for (const s of list)
            for (const [name, t] of s.tracks) {
                const i = at.get(name.toLowerCase());
                if (i === undefined) continue;
                const g = Math.min(n, s.frames - 1);
                if (t.rot) { const q = sample(t.rot, g, true); l[i].q = [q[0], -q[1], q[2], q[3]]; }
                /* another's: his turns on this one's own bones, and the hips' way */
                if (t.pos && s.hips && i === hips) { const p = sample(t.pos, g); l[i].t = [p[0] * s.hips, -p[1] * s.hips, p[2] * s.hips]; } else if (t.pos && !s.hips) { const p = sample(t.pos, g); l[i].t = [p[0], -p[1], p[2]]; }
            }
        return chain(mdl.bones.map((b, i) => ({ parent: b.parent, ...l[i] }))).map(own);
    };
    const out = [], runs = [];
    const over = new Set();
    for (let i = hips; i >= 0; i = mdl.bones[i].parent) if (i !== hips) over.add(i);
    /* clips.eyes: he looks at the opponent. That game turns the head to him
     * as it plays; the animation alone has it down. Half the way is the neck's */
    const turnTo = (a, b) => {          /* rows, the way a goes to b */
        const x = [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], c = a[0] * b[0] + a[1] * b[1] + a[2] * b[2], k = 1 / (1 + c);
        return [c + x[0] * x[0] * k, x[0] * x[1] * k + x[2], x[0] * x[2] * k - x[1], x[1] * x[0] * k - x[2], c + x[1] * x[1] * k, x[1] * x[2] * k + x[0], x[2] * x[0] * k + x[1], x[2] * x[1] * k - x[0], c + x[2] * x[2] * k];
    };
    const unit3 = v => { const l = Math.hypot(...v); return v.map(x => x / l); };
    const gaze = w => {
        const [l, r, b, m] = ['lefteye', 'righteye', 'centerbrow', 'centerlowerlip'].map(n => w[at.get(n)].T), s = sub(r, l), u = sub(b, m);
        const f = unit3([s[1] * u[2] - s[2] * u[1], s[2] * u[0] - s[0] * u[2], s[0] * u[1] - s[1] * u[0]]), n = sub(w[at.get('centernosetip')].T, w[head].T);
        return f[0] * n[0] + f[1] * n[1] + f[2] * n[2] < 0 ? f.map(x => -x) : f;
    };
    const under = (i, top) => { for (; i >= 0; i = mdl.bones[i].parent) if (i === top) return true; return false; };
    const looks = first => {
        const from_ = gaze(first), to = unit3([1, -0.08, 0.08]), half = unit3(from_.map((x, i) => x + to[i])), turn = turnTo(from_, half);
        return w => [at.get('neck'), head].reduce((w, top) => {
            const p = w[top].T;
            return w.map((x, i) => (under(i, top) ? { R: mul3(x.R, turn), T: add(vmul(sub(x.T, p), turn), p) } : x));
        }, w);
    };
    /* clips.plant: a foot that creeps ahead while he stands on it is held where
     * it is, the leg reaching for it: how far each foot is moved in each frame
     * of a walk, eased from one step to the next */
    const planted = (seqs, frames, travel) => ['left', 'right'].map(side => {
        const [thigh, shin, foot, toe] = ['upleg', 'leg', 'foot', 'toebase'].map(n => at.get(side + n)), n = frames - 1;
        const at_ = Array.from({ length: n }, (_, k) => pose(seqs, k)[toe].T), low = Math.min(...at_.map(t => t[1]));
        const step = k => (k === n - 1 ? at_[0][0] + travel : at_[k + 1][0]) - at_[k][0];
        const on = at_.map((t, k) => t[1] < low + 2.5 && Math.abs(step(k)) < Math.abs(travel / n) * 0.6), first = on.findIndex((x, k) => x && !on[(k + n - 1) % n]);
        const runs_ = [], off = Array(n).fill(null), x = k => at_[k % n][0] + (k >= n ? travel : 0);
        for (let k = 0; first >= 0 && k < n;) {
            let m = k; while (m < n && on[(first + m) % n]) m++;
            if (m - k > 4) { const mid = x(first + ((k + m) >> 1)); for (let q = k; q < m; q++) off[(first + q) % n] = mid - x(first + q); runs_.push([first + k, first + m - 1]); }
            k = Math.max(m, k + 1);
        }
        runs_.forEach(([, a], i) => { const b = i + 1 < runs_.length ? runs_[i + 1][0] : runs_[0][0] + n, u = off[a % n], v = off[b % n]; for (let k = a + 1; k < b; k++) { const p = smooth((k - a) / (b - a)); off[k % n] = u * (1 - p) + v * p; } });
        return { thigh, shin, foot, off: k => off[k % n] || 0 };
    });
    const reached = (w, { thigh, shin, foot, off }, k) => {
        const d = off(k), out = w.slice(), len = v => Math.hypot(...v), dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
        if (Math.abs(d) < 0.02) return w;
        const turn = (top, M) => { const p = out[top].T; for (let i = 0; i < out.length; i++) if (under(i, top)) out[i] = { R: mul3(out[i].R, M), T: add(vmul(sub(out[i].T, p), M), p) }; };
        const A = w[thigh].T, B = w[shin].T, C = w[foot].T, la = len(sub(B, A)), lb = len(sub(C, B)), to = sub(add(C, [d, 0, 0]), A), L = Math.min(len(to), (la + lb) * 0.998), u = unit3(to);
        let q = sub(B, A); q = unit3(sub(q, u.map(x => x * dot(q, u))));
        const x = (la * la - lb * lb + L * L) / (2 * L), y = Math.sqrt(Math.max(0, la * la - x * x)), knee = u.map((e, i) => e * x + q[i] * y);
        turn(thigh, turnTo(unit3(sub(B, A)), unit3(knee)));
        turn(shin, turnTo(unit3(sub(out[foot].T, out[shin].T)), unit3(sub(add(A, u.map(e => e * L)), out[shin].T))));
        const keep = mul3(tr3(out[foot].R), w[foot].R); turn(foot, keep);
        return out;
    };
    const bake = (kind, seqs, which, place, travel = 0, once = null) => {
        const up = clips.eyes && kind === 0 ? looks(pose(seqs, 0)) : w => w;
        const s = seqs[seqs.length - 1], named = new Set(seqs.flatMap(x => [...x.tracks.keys()].map(n => n.toLowerCase())));
        const bones = mdl.bones.map((_, i) => i).filter(i => used[i] && which(i, named.has(mdl.bones[i].name.toLowerCase())));
        const frames = once ? once.of.length : s.frames;
        const data = new Float32Array(frames * bones.length * 7), legs = travel && !once && clips.plant ? planted(seqs, frames, travel) : [];
        for (let n = 0; n < frames; n++) {
            /* what he covers is the game's to move */
            const w = up(legs.reduce((w, leg) => reached(w, leg, n), pose(seqs, once ? once.of[n] : n))).map((x, i) => (travel && !over.has(i) ? { R: x.R, T: [x.T[0] - travel * n / (s.frames - 1), x.T[1], x.T[2]] } : x));
            if (once && once.way) for (let i = 0, x = w[hips].T[0] - once.way(w[hips].T[0], n / (frames - 1)); i < w.length; i++) w[i] = { R: w[i].R, T: [w[i].T[0] - x, w[i].T[1], w[i].T[2]] };
            if (once && once.still) for (let i = 0, x = w[hips].T[0] - once.still[0], z = w[hips].T[2] - once.still[2]; i < w.length; i++) w[i] = { R: w[i].R, T: [w[i].T[0] - x, w[i].T[1], w[i].T[2] - z] };
            if (once && once.up === false) for (let i = 0, y = w[hips].T[1]; i < w.length; i++) w[i] = { R: w[i].R, T: [w[i].T[0], w[i].T[1] - y, w[i].T[2]] };
            bones.forEach((i, j) => {
                const l = parent[i] < 0 ? place(w[i]) : from(w[i], w[parent[i]]);
                data.set([...matToQuat(l.R), ...l.T], (n * bones.length + j) * 7);
            });
        }
        if (!once && (kind === 0 || kind === 11)) closed(data, frames, bones.length);
        out.push({ kind, frames, fps: once ? 1 / once.secs : travel || (s.frames - 1) / (s.length || 1) || 60, bones, data });
    };

    if (clips.stance) {
        /* he stands where the fighter stands: turned from ahead to the
         * opponent's side, his feet about the same point, on the floor */
        const his = f.clips.filter(c => /STANCE$/i.test(c.name) && !/\dSTANCE$/i.test(c.name));
        if (his.length) {
            const seqs = [...(clips.cloth ? [clips.cloth] : []), clips.stance];
            const gp = framePose(f.rig, his[0].from), feet = ['foot.L', 'foot.R'].map(n => f.names.indexOf(n));
            const mid = (p, a, b) => [(p[a].T[0] + p[b].T[0]) / 2, 0, (p[a].T[2] + p[b].T[2]) / 2];
            const lowest = v => { let y = Infinity; for (let i = 1; i < v.length; i += 3) y = Math.min(y, v[i]); return y; };
            const Y = [1, 0, 0, 0, 1, 0, 0, 0, 1];
            const w = pose(seqs, 0), mine = feet.map(g => joint.get(g).i);
            const m = vmul(mid(w, ...mine), Y), g = mid(gp, ...feet);
            let low = Infinity;
            for (const x of r.points) {
                let y = 0;
                for (const [b, u] of x.inf) y += u * add(vmul(vmul(sub(x.p, rest[b].T), tr3(rest[b].R)), w[b].R), w[b].T)[1];
                low = Math.min(low, y);
            }
            const move = [g[0] - m[0], lowest(skinPositions(f.rig, gp)) - low, g[2] - m[2]];
            const place = x => ({ R: mul3(x.R, Y), T: add(vmul(x.T, Y), move) });
            const body = i => !inHead(i) && !/^c_/i.test(mdl.bones[i].name);
            bake(0, seqs, body, place);
            /* clips.stands: he stands and walks as the game has it ('moves': only
             * ducks, blocks and uppercuts so), so he is as
             * tall as its own (Shao Kahn, who crouched a tenth lower) */
            if (clips.stands !== true) for (const c of his) runs.push([0, c.from, c.to]);
            if (clips.eyes) {               /* 14: neck and head as he stands, their turns the model's: kept in the intro */
                const w0 = looks(pose(seqs, 0))(pose(seqs, 0)), up = [at.get('neck'), head];
                out.push({ kind: 14, frames: 2, fps: 60, bones: up, data: new Float32Array([...up, ...up].flatMap(i => [...matToQuat(w0[i].R), 0, 0, 0])) });
            }

            /* walking: on the same floor, his feet about where the fighter's
             * are over the whole of it */
            for (const [kind, seq, name] of [[2, clips.ahead, /WALK$/i], [3, clips.back, /WALK$/i], [4, clips.run, /[^P]RUN$/i]]) {
                const own = f.clips.find(c => name.test(c.name));
                if (!seq || !own || seq.frames < 3 || (clips.stands === true && kind !== 4)) continue;
                const l = [...(clips.cloth ? [clips.cloth] : []), seq], last = seq.frames - 1;
                const travel = pose(l, last)[hips].T[0] - pose(l, 0)[hips].T[0];
                if (Math.abs(travel) < 1) continue;
                let a = 0, b = 0;
                for (let n = 0; n < last; n++) a += (mid(pose(l, n), ...mine)[0] - travel * n / last) / last;
                for (let k = own.from; k <= own.to; k++) b += mid(framePose(f.rig, k), ...feet)[0] / (own.to - own.from + 1);
                bake(kind, l, body, x => ({ R: x.R, T: add(x.T, [b - a, move[1], move[2]]) }), travel);
                if (kind !== 3) for (const c of f.clips.filter(c => c === own || (kind === 2 && /WALKLEGS$/i.test(c.name)))) runs.push([out.length - 1, c.from, c.to]);     /* Sub-Zero's legs alone */
            }

            for (const m of MOVES) {
                const names = [].concat(m.seq), seq = clips.moves && names.map(n => clips.moves[n]).find(x => x), all = f.clips.filter(c => m.clip.test(c.name)), own = all[0];
                if (!seq || !own || (m.who && m.who !== f.ch.id) || (clips.stands && m.kind >= 9 && m.kind <= 11) || madeFor(f.ch.id, m.clip)) continue;
                const s = m.who || !m.from ? seq : { ...seq, hips: mdl.bones[hips].rest[13] / m.hips };
                /* where the fighter's own hips are, when the game moves him */
                const l = [...(clips.cloth ? [clips.cloth] : []), s];
                const start = pose(l, 0)[hips].T[0], at0 = m.way ? pose(l, m.of[0])[hips].T[0] - start : 0;
                const way = { knocked: x => x - start, dragged: (_, p) => at0 * (1 - p) }[m.way];
                const x = m.way ? framePose(f.rig, own.from)[f.names.indexOf('hips')] : null;
                const count = own.to - own.from + 1, back = n => own.from + (n < 0 ? count + n : n);
                if (m.still) {          /* any of his winning poses */
                    const [a, b] = [0, s.frames - 1].map(n => pose(l, n)[hips].T);
                    bake(m.kind, l, body, place, 0, { of: range(0, s.frames - 1, s.frames), secs: s.length, still: Math.hypot(b[0] - a[0], b[2] - a[2]) > 10 * k * size ? a : null });
                    for (const c of all) runs.push([out.length - 1, c.from, c.to]);
                    continue;
                }
                if (m.kind === 8 || m.kind === 12) {
                    /* the way is the game's: his hips are put where it has them */
                    bake(m.kind, l, body, w => ({ R: w.R, T: add(w.T, [0, m.kind === 12 ? move[1] : 0, move[2]]) }), 0,
                        { of: m.of || range(0, s.frames - 1, s.frames), secs: m.ticks / 60, way: () => 0, up: m.kind === 12 });
                    runs.push([out.length - 1, back(m.first), back(m.last)]);
                    continue;
                }
                if (!m.from) {
                    if (m.kind === 11) bake(11, l, body, place);
                    else {
                        let of = range(0, s.frames - 1, s.frames);
                        if (m.kind === 10 && /_Into$/.test(names.find(n => clips.moves[n]))) of.reverse();
                        if (m.hit) {
                            const fists = ['lefthand', 'righthand'].map(n => at.get(n)), half = s.frames >> 1;
                            const high = of.slice(0, half).map(n => { const w = pose(l, n); return Math.max(...fists.map(i => w[i].T[1])); });
                            const top = high.indexOf(Math.max(...high));
                            of = range(0, m.ticks, m.ticks + 1).map(t => (t <= m.hit ? top * t / m.hit : top + 4 * (t - m.hit) / (m.ticks - m.hit)));
                        }
                        /* that game steps in with its uppercut, up to 50 of these units: the
                         * fist was seen on who it did not reach. His hips go where the
                         * fighter's own are, and back to his stance from the last of them */
                        let way;
                        if (/UPPERCUT/.test(m.clip.source)) {
                            const g = range(0, own.to - own.from, own.to - own.from + 1).map(k => framePose(f.rig, own.from + k)[f.names.indexOf('hips')].T[0] - move[0]);
                            const past = pose(l, of[0])[hips].T[0] - g[g.length - 1];
                            way = m.hit ? (_, p) => { const x = Math.min(p * m.ticks / m.hit, 1) * (g.length - 1), k = Math.min(Math.floor(x), g.length - 2); return g[k] + (g[k + 1] - g[k]) * (x - k); }
                                : (x, p) => x - past * (1 - p);
                        }
                        bake(m.kind, l, body, place, 0, { of, secs: m.ticks / 60, way });
                    }
                    runs.push([out.length - 1, back(m.first), back(m.last)]);
                    continue;
                }
                bake(m.kind, l, body, x ? w => ({ R: w.R, T: add(w.T, [x.T[0], move[1], move[2]]) }) : place, 0,
                    { of: m.of, secs: m.ticks / 60, way });
                runs.push([out.length - 1, own.from + m.first, own.from + m.last]);
            }
        }
    }
    /* the one made by hand. Its hands are shut as they are in the frame of all
     * her own animations where the fingers are nearest the palm, the thumb over them */
    if (runs.length && madeBy(f.ch.id)) {
        const fist = new Map(), J = n => { const x = joint.get(f.names.indexOf(n)); return x ? x.i : -1; };
        for (const s of ['left', 'right']) {
            const bone = n => at.get(s + 'hand' + n), hand = bone(''), tips = ['index3', 'middle3', 'ring3', 'pinky3'].map(bone);
            const fingers = mdl.bones.map((_, i) => i).filter(i => i !== hand && used[i] && under(i, hand));
            let best = Infinity;
            for (const c of out) {
                if (c.kind === 1 || c.kind === 13 || c.kind === 14) continue;
                const index = new Map(c.bones.map((b, j) => [b, j]));
                if (!fingers.every(i => index.has(i))) continue;
                for (let n = 0; n < c.frames; n += 4) {
                    const l = new Map(fingers.map(i => { const o = (n * c.bones.length + index.get(i)) * 7, q = c.data.subarray(o, o + 7); return [i, { R: quatToMat(q[0], q[1], q[2], q[3]), T: [q[4], q[5], q[6]] }]; }));
                    const place = i => { let p = [0, 0, 0]; for (; i !== hand; i = parent[i]) p = add(vmul(p, l.get(i).R), l.get(i).T); return p; };
                    const d = tips.reduce((a, i) => a + Math.hypot(...place(i)), 0) + 2 * Math.hypot(...sub(place(bone('thumb3')), place(bone('middle2'))));
                    if (d < best) { best = d; for (const [i, x] of l) fist.set(i, x.R); }
                }
            }
        }
        for (const made of madeMoves(f, { parent, of, rest, fist, joint: J, points: r.points, rootY: r.bones ? r.bones.rootY : 1, rel: rest.map((w, i) => (used[i] ? from(w, r.rest[of[i]]) : w)) })) {
            const bones = mdl.bones.map((_, i) => i).filter(i => used[i] && !inHead(i) && !/^c_/i.test(mdl.bones[i].name));
            const data = new Float32Array(made.frames.length * bones.length * 7);
            made.frames.forEach((w, n) => bones.forEach((i, j) => {
                const l = parent[i] < 0 ? w[i] : from(w[i], w[parent[i]]);
                data.set([...matToQuat(l.R), ...l.T], (n * bones.length + j) * 7);
            }));
            out.push({ kind: 15, frames: made.frames.length, fps: Math.round(made.pace / 0.7 * 60), bones, data });
            runs.push([out.length - 1, made.from, made.to]);
        }
    }

    /* the face, and the hair and clothes hanging as they do when he stands:
     * that game leaves them to its physics */
    const always = [clips.cloth, clips.face].filter(x => x);
    if (always.length) bake(1, always, (i, named) => named && (inHead(i) || /^c_/i.test(mdl.bones[i].name)), x => x);

    /* clips.mouth: [{ seq, clip }] -- MK Mobile's faces, a jaw that opens in his
     * specials and nothing else */
    if (clips.faces || clips.mouth)
        for (const [name, re] of [...(clips.faces ? Object.entries(FACES) : []), ...(clips.mouth || []).map(m => [m, m.clip])]) {
            const s = name.seq || clips.faces[name], his = s ? f.clips.filter(c => re.test(c.name)) : [];
            if (!his.length) continue;
            bake(13, [s], (i, named) => named && inHead(i), x => x);
            for (const c of his) runs.push([out.length - 1, c.from, c.to]);
        }

    if (clips.calm) calm(out);

    /* clips.upright: the fighter's neck lies some other way in the game's own
     * rest than the model's, with no bone for the head, and in every move of
     * the game he looked at the floor (Sub-Zero, 66 degrees). What follows the
     * neck is taken as it stands upright, facing ahead, in the game's stance.
     * 'head': one with a head of his own (Kabal, Nightwolf), neck and head
     * each taken as he holds it in his own stance */
    const still = clips.upright && f.clips.find(c => /STANCE$/i.test(c.name) && !/\dSTANCE$/i.test(c.name)), upright = new Map();
    if (still) {
        const his = framePose(f.rig, still.from), mine = clips.upright === 'head' ? pose([clips.stance], 0) : null;
        for (const [name, i] of mine ? [['neck', at.get('neck')], ['head', head]] : [['neck', -1]]) {
            const g = f.names.indexOf(name);
            if (g >= 0) upright.set(g, mul3(mine ? mul3(tr3(rest[i].R), mine[i].R) : [0, 0, -1, 0, 1, 0, 1, 0, 0], tr3(his[g].R)));
        }
    }

    /* clips.nod: how far down (degrees) the game's own head looks in its rest and
     * the model's does not (Shang Tsung, 35, measured on the two heads side by
     * side): without it his was thrown back in every move. clips.wrists: his
     * hands laid along the game's own, wrist to knuckles */
    const lie = new Map();
    if (clips.nod && head >= 0) { const q = clips.nod * Math.PI / 180, c = Math.cos(q), n = Math.sin(q); lie.set(of[head], [1, 0, 0, 0, c, n, 0, -n, c]); }
    if (clips.wrists)
        for (const side of ['L', 'R']) {
            const g = f.names.indexOf('hand.' + side), on = ['finger1_1.', 'finger2_1.'].map(x => f.names.indexOf(x + side)).filter(x => x >= 0 && joint.has(x));
            if (g < 0 || !on.length || !joint.has(g)) continue;
            const way = (at0, T) => { const v = [0, 0, 0]; for (const x of on) { const d = sub(T(x), at0), l = Math.hypot(...d); d.forEach((y, i) => { v[i] += y / l; }); } const l = Math.hypot(...v); return v.map(y => y / l); };
            const his = framePose(f.rig, f.clips[0].from), x = way(rest[joint.get(g).i].T, k => rest[joint.get(k).i].T),
                y = vmul(vmul(way(his[g].T, k => his[k].T), tr3(his[g].R)), r.rest[g].R);
            const ax = [x[1] * y[2] - x[2] * y[1], x[2] * y[0] - x[0] * y[2], x[0] * y[1] - x[1] * y[0]], c = x[0] * y[0] + x[1] * y[1] + x[2] * y[2], h = 1 / (1 + c), [u, v, w] = ax;
            lie.set(g, [c + u * u * h, u * v * h + w, u * w * h - v, u * v * h - w, c + v * v * h, v * w * h + u, u * w * h + v, v * w * h - u, c + w * w * h]);
        }

    const nb = mdl.bones.length, nv = r.points.length;
    const morphs = (clips.morphs || []).map(m => ({ bone: at.get(m.bone.toLowerCase()), unit: m.unit * k * size,
        on: r.points.flatMap((x, i) => { if (m.shape) { const d = m.shape(sub(x.p, rest[head].T), x.src); return d ? [[i, ...d]] : []; } const d = m.move.get(+x.src.split(':')[1]); return d ? [[i, ...vmul(d.map(y => y * k * size), turnM)]] : []; }) }));
    const buf = new ArrayBuffer(24 + nb * 68 + nv * 36 + out.reduce((a, c) => a + 16 + c.bones.length * 4 + c.data.length * 4, 0) + runs.length * 12 + 8 + (clips.shade ? nv : 0) + (morphs.length ? 11 + morphs.reduce((a, m) => a + 12 + m.on.length * 16, 0) : 0)), d = new DataView(buf);
    let o = 0;
    const u = x => { d.setUint32(o, x, true); o += 4; }, i32 = x => { d.setInt32(o, x, true); o += 4; }, fl = (...l) => { for (const x of l) { d.setFloat32(o, x, true); o += 4; } };
    for (const c of 'HDR1') d.setUint8(o++, c.charCodeAt(0));
    u(nb); u(nv); u(out.length); u(runs.length); fl(r.bones ? r.bones.rootY : 1);
    rest.forEach((w, i) => {
        const rel = used[i] ? from(w, r.rest[of[i]]) : w;
        if (used[i] && upright.has(of[i])) rel.R = mul3(w.R, upright.get(of[i]));
        if (used[i] && lie.has(of[i])) rel.R = mul3(mul3(w.R, lie.get(of[i])), tr3(r.rest[of[i]].R));
        i32(parent[i]); i32(of[i]); i32(used[i] && joint.get(of[i]).i === i ? 1 : 0);
        fl(...matToQuat(w.R), ...w.T, ...matToQuat(rel.R), ...rel.T);
    });
    /* a point the model leaves on no bone goes with the nearest that has one */
    for (const x of r.points) if (!x.inf.length) {
        let near = null, far = Infinity;
        for (const y of r.points) if (y.inf.length) { const d = Math.hypot(...sub(x.p, y.p)); if (d < far) { far = d; near = y; } }
        if (near) x.inf = near.inf;
    }
    for (const x of r.points) {
        fl(...x.p);
        const l = x.inf.slice().sort((a, b) => b[1] - a[1]).slice(0, 4), s = l.reduce((a, y) => a + y[1], 0) || 1;
        for (let j = 0; j < 4; j++) { d.setUint16(o, l[j] ? l[j][0] : 0xffff, true); o += 2; }
        for (let j = 0; j < 4; j++) fl(l[j] ? l[j][1] / s : 0);
    }
    for (const c of out) { u(c.kind); u(c.frames); u(c.bones.length); fl(c.fps); for (const b of c.bones) u(b); for (const x of c.data) fl(x); }
    for (const x of runs) x.forEach(u);
    i32(at.has('spine3') ? at.get('spine3') : -1); i32(hips);
    /* mesh:point of the file each vertex came from */
    if (clips.shade) for (const x of r.points) { const [a, b] = x.src.split(':'); d.setUint8(o++, x.src ? Math.round(255 * clips.shade[a][b]) : 255); }
    if (morphs.length) {
        o = (o + 3) & ~3;
        for (const c of 'MRPH') d.setUint8(o++, c.charCodeAt(0));
        u(morphs.length);
        for (const m of morphs) { i32(m.bone); fl(m.unit); u(m.on.length); for (const [i, ...q] of m.on) { u(i); fl(...q); } }
    }
    return new Uint8Array(buf);
}/* clips.calm: a joint that turns all at once, in one frame between quiet ones
 * (a foot as it leaves the floor, 76 degrees; a collar bone as he winds up),
 * turns over the frames about it instead. The idle and the walks are left as
 * their own game has them. */
const CALM = { turn: 24, over: 1.8, before: 3, after: 4 };
function calm(out) {
    for (const c of out) {
        if (c.kind < 4 || c.kind > 12 || c.frames < 4) continue;
        const nb = c.bones.length, at = (n, j) => (n * nb + j) * 7, get = (n, j) => Array.from(c.data.subarray(at(n, j), at(n, j) + 4));
        const step = (j, n) => { const p = get(n, j), q = get(n + 1, j); return 2 * Math.acos(Math.min(1, Math.abs(p[0] * q[0] + p[1] * q[1] + p[2] * q[2] + p[3] * q[3]))) * 180 / Math.PI; };
        for (let j = 0; j < nb; j++) {
            const d = Array.from({ length: c.frames - 1 }, (_, n) => step(j, n));
            d.forEach((x, n) => {
                if (x < CALM.turn || x < CALM.over * Math.max(d[n - 1] || 0, d[n + 1] || 0)) return;
                const a = Math.max(0, n - CALM.before), b = Math.min(c.frames - 1, n + CALM.after), p = get(a, j); let q = get(b, j);
                let dot = p[0] * q[0] + p[1] * q[1] + p[2] * q[2] + p[3] * q[3]; if (dot < 0) { q = q.map(v => -v); dot = -dot; }
                const w = Math.acos(Math.min(1, dot)); if (w < 1e-4) return;
                for (let m = a + 1; m < b; m++) {
                    const t = (m - a) / (b - a), e = t * t * (3 - 2 * t), u = Math.sin((1 - e) * w) / Math.sin(w), v = Math.sin(e * w) / Math.sin(w);
                    c.data.set(p.map((y, k) => u * y + v * q[k]), at(m, j));
                }
            });
        }
    }
}


