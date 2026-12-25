/* A model's own skeleton and its own idle, for the game to play (<skin>.hdrig,
 * src/runtime/hd_rig.c). The .skin beside it hangs on the fighter's bones, as
 * the game needs; with this file the game leaves that alone and moves the
 * mesh with every bone the model came with, face included:
 *
 *   in his stance   the model's own animation, frame by frame
 *   walking, running  its own too, by the ground he covers
 *   in any move     the model's bones turned as the fighter's are, each at
 *                   its own distance from the last, so nothing stretches
 *
 * Little endian:
 *   "HDR1"  bones  vertices  clips  runs  (u32)   rootY  (f32)
 *   a bone    i32 parent (-1: none), i32 the fighter's bone it follows, i32 1 if
 *             it is that bone's joint, f32 x 4 turn and x 3 place at rest in the
 *             mesh's space, f32 x 4 turn from the fighter's bone, x 3 place
 *   a vertex  f32 x 3, u16 x 4 bones (0xffff none), f32 x 4 weights
 *   a clip    u32 kind (0 stance, 1 face, 2 walk ahead, 3 walk back, 4 run),
 *             frames, bones; f32 frames a second, from 2 on how far ahead a
 *             whole turn of it goes;
 *             then u32 its bones, and per frame and bone f32 x 7, turn and place
 *             from the parent
 *   a run     u32 clip, first, last: the frames of the fighter's own that clip
 *             stands for
 * Turns are x y z w and everything is in the game's row vectors (rig.js). */
import { mul3, tr3, vmul, matToQuat, framePose, skinPositions } from './rig.js';
import { chain } from './psk.js';
import { sample } from './mkxanim.js';

const sub = (a, b) => a.map((x, i) => x - b[i]);
const add = (a, b) => a.map((x, i) => x + b[i]);
const from = (w, p) => ({ R: mul3(w.R, tr3(p.R)), T: vmul(sub(w.T, p.T), tr3(p.R)) });

/* f the fighter, mdl the model, r what buildSkin answered with o.apart; clips
 * { stance, cloth, face, ahead, back, run }: mkxanim.js readSequence's, any may
 * be missing */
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

    /* a sequence's frames as every bone's place */
    const pose = (list, n) => {
        const l = mdl.bones.map(b => ({ q: b.q, t: b.t }));
        for (const s of list)
            for (const [name, t] of s.tracks) {
                const i = at.get(name.toLowerCase());
                if (i === undefined) continue;
                const g = Math.min(n, s.frames - 1);
                if (t.rot) { const q = sample(t.rot, g, true); l[i].q = [q[0], -q[1], q[2], q[3]]; }
                if (t.pos) { const p = sample(t.pos, g); l[i].t = [p[0], -p[1], p[2]]; }
            }
        return chain(mdl.bones.map((b, i) => ({ parent: b.parent, ...l[i] }))).map(own);
    };
    const out = [], runs = [];
    const hips = at.get('hips'), over = new Set();
    for (let i = hips; i >= 0; i = mdl.bones[i].parent) if (i !== hips) over.add(i);
    const bake = (kind, seqs, which, place, travel = 0) => {
        const s = seqs[seqs.length - 1], named = new Set(seqs.flatMap(x => [...x.tracks.keys()].map(n => n.toLowerCase())));
        const bones = mdl.bones.map((_, i) => i).filter(i => used[i] && which(i, named.has(mdl.bones[i].name.toLowerCase())));
        const data = new Float32Array(s.frames * bones.length * 7);
        for (let n = 0; n < s.frames; n++) {
            /* what he covers is the game's to move */
            const w = pose(seqs, n).map((x, i) => (travel && !over.has(i) ? { R: x.R, T: [x.T[0] - travel * n / (s.frames - 1), x.T[1], x.T[2]] } : x));
            bones.forEach((i, j) => {
                const l = parent[i] < 0 ? place(w[i]) : from(w[i], w[parent[i]]);
                data.set([...matToQuat(l.R), ...l.T], (n * bones.length + j) * 7);
            });
        }
        out.push({ kind, frames: s.frames, fps: travel || (s.frames - 1) / (s.length || 1) || 60, bones, data });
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
            for (const c of his) runs.push([0, c.from, c.to]);

            /* walking: on the same floor, his feet about where the fighter's
             * are over the whole of it */
            for (const [kind, seq, name] of [[2, clips.ahead, /WALK$/i], [3, clips.back, /WALK$/i], [4, clips.run, /[^P]RUN$/i]]) {
                const own = f.clips.find(c => name.test(c.name));
                if (!seq || !own || seq.frames < 3) continue;
                const l = [...(clips.cloth ? [clips.cloth] : []), seq], last = seq.frames - 1;
                const travel = pose(l, last)[hips].T[0] - pose(l, 0)[hips].T[0];
                if (Math.abs(travel) < 1) continue;
                let a = 0, b = 0;
                for (let n = 0; n < last; n++) a += (mid(pose(l, n), ...mine)[0] - travel * n / last) / last;
                for (let k = own.from; k <= own.to; k++) b += mid(framePose(f.rig, k), ...feet)[0] / (own.to - own.from + 1);
                bake(kind, l, body, x => ({ R: x.R, T: add(x.T, [b - a, move[1], move[2]]) }), travel);
                if (kind !== 3) runs.push([out.length - 1, own.from, own.to]);
            }
        }
    }
    /* the face, and the hair and clothes hanging as they do when he stands:
     * that game leaves them to its physics */
    const always = [clips.cloth, clips.face].filter(x => x);
    if (always.length) bake(1, always, (i, named) => named && (inHead(i) || /^c_/i.test(mdl.bones[i].name)), x => x);

    const nb = mdl.bones.length, nv = r.points.length;
    const buf = new ArrayBuffer(24 + nb * 68 + nv * 36 + out.reduce((a, c) => a + 16 + c.bones.length * 4 + c.data.length * 4, 0) + runs.length * 12), d = new DataView(buf);
    let o = 0;
    const u = x => { d.setUint32(o, x, true); o += 4; }, i32 = x => { d.setInt32(o, x, true); o += 4; }, fl = (...l) => { for (const x of l) { d.setFloat32(o, x, true); o += 4; } };
    for (const c of 'HDR1') d.setUint8(o++, c.charCodeAt(0));
    u(nb); u(nv); u(out.length); u(runs.length); fl(r.bones ? r.bones.rootY : 1);
    rest.forEach((w, i) => {
        const rel = used[i] ? from(w, r.rest[of[i]]) : w;
        i32(parent[i]); i32(of[i]); i32(used[i] && joint.get(of[i]).i === i ? 1 : 0);
        fl(...matToQuat(w.R), ...w.T, ...matToQuat(rel.R), ...rel.T);
    });
    for (const x of r.points) {
        fl(...x.p);
        const l = x.inf.slice().sort((a, b) => b[1] - a[1]).slice(0, 4), s = l.reduce((a, y) => a + y[1], 0) || 1;
        for (let j = 0; j < 4; j++) { d.setUint16(o, l[j] ? l[j][0] : 0xffff, true); o += 2; }
        for (let j = 0; j < 4; j++) fl(l[j] ? l[j][1] / s : 0);
    }
    for (const c of out) { u(c.kind); u(c.frames); u(c.bones.length); fl(c.fps); for (const b of c.bones) u(b); for (const x of c.data) fl(x); }
    for (const x of runs) x.forEach(u);
    return new Uint8Array(buf);
}
