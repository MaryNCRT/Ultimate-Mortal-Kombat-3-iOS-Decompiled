/* EXPERIMENT: Motaro's HD mod, from Mortal Kombat 1's: node test/mk1motaro.mjs <res> <light model and pictures> <psa folder> <mods>
 * A centaur: no human bone map is any use. UMK3's Motaro has the same parts as
 * that game's (back, trunk, arms, four legs, tail), so his bones are named here
 * one by one, and the two are laid on each other in their guard: that game's
 * idle with its limbs along UMK3's. What UMK3 moves then moves the same part. */
import fs from 'node:fs'; import path from 'node:path'; import zlib from 'node:zlib';
import { loadFighter } from '../ui/src/lib/mods/assets.js'; import { readModel, matsText } from '../ui/src/lib/mods/modelin.js'; import { writeSkin } from '../ui/src/lib/mods/fbxin.js';
import { chain } from '../ui/src/lib/mods/psk.js'; import { framePose, skinPositions, mul3, tr3, vmul, matToQuat } from '../ui/src/lib/mods/rig.js';
import { litPictures, litText, numbers } from '../ui/src/lib/mods/hdlight.js'; import { shadeAll } from '../ui/src/lib/mods/hdshade.js'; import { tgaPixels } from '../ui/src/lib/mods/image.js';
const [,, res, st, psa, mods] = process.argv, ID = 'MOTARO', S = 'HD_MOTARO', d = path.join(mods, 'HD ' + ID);
const src = { files: fs.readdirSync(res).concat(['Textures', 'framelists'].flatMap(d => fs.readdirSync(path.join(res, d)).map(n => d + '/' + n))), read: async p => { try { return new Uint8Array(fs.readFileSync(path.join(res, p))); } catch { return null; } } };
const bytes = p => new Uint8Array(fs.readFileSync(p)), add = (a, b) => a.map((x, i) => x + b[i]), sub = (a, b) => a.map((x, i) => x - b[i]), unit = v => { const l = Math.hypot(...v) || 1; return v.map(x => x / l); }, dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
const f = await loadFighter(src, { id: ID, file: 'MOTARO_STANDARD' }), mdl = await readModel({ name: 'm.psk', bytes: bytes(path.join(st, 'MOTARO.psk')), beside: {} });
const B = mdl.bones, at = new Map(B.map((b, i) => [b.name, i])), I = n => { if (!at.has(n)) throw new Error('no ' + n); return at.get(n); };
const under = (i, top) => { for (; i >= 0; i = i ? B[i].parent : -1) if (i === top) return true; return false; };
/* that file looks along z, left x; the game's looks along -x, left z */
const A = [0, 0, 1, 0, 1, 0, -1, 0, 0]; let size = 1;
const world = l => chain(l.map((b, i) => ({ parent: B[i].parent, ...b }))).map(w => ({ R: mul3([w[0], w[1], w[2], w[4], w[5], w[6], w[8], w[9], w[10]], A), T: vmul([w[12], w[13], w[14]], A).map(x => x * size) }));
const still = B.map(b => ({ q: b.q, t: b.t }));

function readPsa(name) {
    const b = bytes(walk.find(x => path.basename(x) === name + '.psa')), v = new DataView(b.buffer), c = {};
    for (let i = 0; i + 32 <= b.length;) { const id = Buffer.from(b.subarray(i, i + 20)).toString('latin1').split('\0')[0], s = v.getInt32(i + 24, true), n = v.getInt32(i + 28, true); c[id] = { at: i + 32, s, n }; i += 32 + s * n; }
    const names = Array.from({ length: c.BONENAMES.n }, (_, j) => Buffer.from(b.subarray(c.BONENAMES.at + j * c.BONENAMES.s, c.BONENAMES.at + j * c.BONENAMES.s + 64)).toString('latin1').split('\0')[0].trim()), par = names.map((_, j) => v.getInt32(c.BONENAMES.at + j * c.BONENAMES.s + 72, true));
    const nb = names.length, frames = c.ANIMKEYS.n / nb, fps = v.getFloat32(c.ANIMINFO.at + 152, true), j = new Map(names.map((n, k) => [n, k]));
    /* what the light model leaves out between two bones goes with the lower */
    const to = B.map(b => j.get(b.name));
    return { frames, fps, at: n => { const all = chain(names.map((_, k) => { const p = c.ANIMKEYS.at + (n * nb + k) * c.ANIMKEYS.s, g = i => v.getFloat32(p + i * 4, true); return { parent: k ? par[k] : -1, t: [g(0), g(1), g(2)], q: [g(3), g(4), g(5), g(6)] }; }));
        const own = [], l = B.map((b, i) => {
            if (!i) { own.push(all[0]); return { q: b.q, t: b.t }; }
            if (to[i] === undefined) { own.push(null); return { q: b.q, t: b.t }; }
            own.push(all[to[i]]); const up = own[b.parent]; if (!up) return { q: b.q, t: b.t };
            const U = [up[0], up[1], up[2], up[4], up[5], up[6], up[8], up[9], up[10]], w = all[to[i]], W = [w[0], w[1], w[2], w[4], w[5], w[6], w[8], w[9], w[10]], q = matToQuat(mul3(W, tr3(U)));
            return { q, t: vmul(sub([w[12], w[13], w[14]], [up[12], up[13], up[14]]), tr3(U)), w: true };
        }); return l; } };
}
const walk = fs.readdirSync(psa, { recursive: true }).map(x => path.join(psa, String(x)));
/* matToQuat's sign against the file's own: whichever gives chain() back what it gave */
const test = (() => { const w = chain(still.map((b, i) => ({ parent: B[i].parent, ...b }))), m = w[I('LeftArm')], p = w[B[I('LeftArm')].parent], g = x => [x[0], x[1], x[2], x[4], x[5], x[6], x[8], x[9], x[10]], q = matToQuat(mul3(g(m), tr3(g(p)))), o = B[I('LeftArm')].q; const e = s => Math.min(...[1, -1].map(k => Math.hypot(...q.map((x, i) => (i < 3 ? x * s : x) * k - o[i])))); return e(1) < e(-1) ? [1, e(1)] : [-1, e(-1)]; })();
console.log('signo de giro', test);
const fix = l => l.map(x => (x.w ? { q: [x.q[0] * test[0], x.q[1] * test[0], x.q[2] * test[0], x.q[3]], t: x.t } : x));
const idle = readPsa('CharSelect_Idle'), pace = readPsa('Specialmove_Revlector_Walk_Loop_Kameo');

/* ---- his bones on UMK3's: [bone, joint], and the rest go with the one above */
const JOINT = { Reference: 0, Hips: 0, Horse_Spine: 2, Horse_Spine1: 3, Horse_Spine2: 4, Horse_Spine3: 4, Spine: 5, Spine1: 6, Spine2: 8, Neck: 9, Head: 9 };
for (const [s, a, l, fl, bl] of [['Left', 10, 0, 32, 37], ['Right', 18, 0, 27, 42]]) {
    Object.assign(JOINT, { [s + 'Shoulder']: a, [s + 'Arm']: a + 1, [s + 'ForeArm']: a + 2, [s + 'Hand']: a + 3, [s + 'HandThumb1']: a + 4, [s + 'HandThumb2']: a + 5, [s + 'HandThumb3']: a + 5 });
    for (const n of ['Index', 'Middle', 'Ring', 'Pinky']) Object.assign(JOINT, { [`${s}Hand${n}1`]: a + 6, [`${s}Hand${n}2`]: a + 7, [`${s}Hand${n}3`]: a + 7 });
    Object.assign(JOINT, { [`Horse_${s}Shoulder`]: 26, [`Horse_${s}Arm`]: fl, [`Horse_${s}ForeArm`]: fl, [`Horse_${s}Hand`]: fl + 1, [`Horse_${s}HandRing1`]: fl + 2, [`Horse_${s}HandMiddle1`]: fl + 3 });
    Object.assign(JOINT, { [`Horse_${s}UpLeg`]: bl, [`Horse_${s}Leg`]: bl + 1, [`Horse_${s}Foot`]: bl + 2, [`Horse_${s}ToeBase`]: bl + 3 });
}
const stance = f.clips.find(c => c.name === 'MOSTANCE'), P0 = framePose(f.rig, stance.from), T = i => P0[i].T;
const TAIL = Array.from({ length: 28 }, (_, k) => I(`EXT_Tail${k}_M`)), tj = Array.from({ length: 10 }, (_, k) => 47 + k), far = [0]; for (let k = 1; k < 10; k++) far.push(far[k - 1] + Math.hypot(...sub(T(tj[k]), T(tj[k - 1]))));
const seg = k => { const x = k / 27.5 * far[9]; let s = 0; while (s < 8 && far[s + 1] < x) s++; return s; };
TAIL.forEach((b, k) => { JOINT[B[b].name] = tj[seg(k)]; });
const follows = B.map((b, i) => { while (JOINT[B[i].name] === undefined) i = B[i].parent; return JOINT[B[i].name]; });

/* the pose in which the two are laid on each other */
const swing = (w, top, dir) => { const [bone, end] = top, a = unit(sub(w[end].T, w[bone].T)), b = unit(dir), x = [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], c = dot(a, b), k = 1 / (1 + c);
    const M = [c + x[0] * x[0] * k, x[0] * x[1] * k + x[2], x[0] * x[2] * k - x[1], x[1] * x[0] * k - x[2], c + x[1] * x[1] * k, x[1] * x[2] * k + x[0], x[2] * x[0] * k + x[1], x[2] * x[1] * k - x[0], c + x[2] * x[2] * k], p = w[bone].T;
    return w.map((y, i) => (under(i, bone) ? { R: mul3(y.R, M), T: add(vmul(sub(y.T, p), M), p) } : y)); };
const tilt = (v, a) => { const c = Math.cos(a), s = Math.sin(a); return [v[0] * c - v[1] * s, v[0] * s + v[1] * c, v[2]]; };
const lay = lean => { const w0 = world(fix(idle.at(0))); let w = w0; const go = (a, b, j, k) => { w = swing(w, [I(a), I(b)], sub(T(k), T(j))); };
    w = swing(w, [I('Hips'), I('Horse_Spine3')], tilt(sub(T(5), T(1)), lean));
    go('Spine', 'Neck', 5, 9);
    { const h = I('Head'), p = w[h].T, M = mul3(tr3(w[h].R), w0[h].R); w = w.map((y, i) => (under(i, h) ? { R: mul3(y.R, M), T: add(vmul(sub(y.T, p), M), p) } : y)); }
    for (const [s, a, fl, bl] of [['Left', 10, 32, 37], ['Right', 18, 27, 42]]) {
        go(s + 'Arm', s + 'ForeArm', a + 1, a + 2); go(s + 'ForeArm', s + 'Hand', a + 2, a + 3); go(s + 'Hand', s + 'HandMiddle1', a + 3, a + 6);
        go(`Horse_${s}ForeArm`, `Horse_${s}Hand`, fl, fl + 1); go(`Horse_${s}Hand`, `Horse_${s}HandRing1`, fl + 1, fl + 2); go(`Horse_${s}HandRing1`, `Horse_${s}HandMiddle1`, fl + 2, fl + 3);
        go(`Horse_${s}UpLeg`, `Horse_${s}Leg`, bl, bl + 1); go(`Horse_${s}Leg`, `Horse_${s}Foot`, bl + 1, bl + 2); go(`Horse_${s}Foot`, `Horse_${s}ToeBase`, bl + 2, bl + 3);
    }
    TAIL.forEach((b, k) => { if (k < 27) { const s = seg(k); w = swing(w, [b, TAIL[k + 1]], sub(T(tj[s + 1]), T(tj[s]))); } });
    return w; };

/* ---- the points, in the game's space and size, and where a pose has them */
const m = mdl.meshes[0], np = m.pos.length / 3; let rest = world(still);
const raw = Array.from({ length: np }, (_, i) => vmul([m.pos[i * 3], m.pos[i * 3 + 1], m.pos[i * 3 + 2]], A));
const skinned = (w, which) => { const M = w.map((x, i) => { const R = mul3(tr3(rest[i].R), x.R); return { R, T: sub(x.T, vmul(rest[i].T, R)) }; }), o = []; for (let i = 0; i < np; i++) { if (which && !which(m.inf[i])) continue; const p = raw[i].map(x => x * size); let s = [0, 0, 0]; for (const [b, k] of m.inf[i]) s = add(s, add(vmul(p, M[b].R), M[b].T).map(x => x * k)); o.push(s); } return o; };
const on = names => { const t = names.map(I); return l => { const a = l.reduce((x, y) => (y[1] > x[1] ? y : x)); return t.some(b => under(a[0], b)); }; }, low = p => Math.min(...p.map(x => x[1])), high = p => Math.max(...p.map(x => x[1]));
const front = on(['Horse_LeftHand', 'Horse_RightHand']), rear = on(['Horse_LeftFoot', 'Horse_RightFoot']), head = on(['Head']);
let a = -0.5, b = 0.5; for (let k = 0; k < 14; k++) { const c = (a + b) / 2, w = lay(c); if (low(skinned(w, front)) > low(skinned(w, rear))) a = c; else b = c; }
let lean = (a + b) / 2; if (process.env.LEAN) lean = +process.env.LEAN;
const v0 = skinPositions(f.rig, P0), top = (() => { let y = -1e9; const n = f.rig.inf; for (let i = 0; i < n.v.length; i++) if (n.b[i] === 9 && n.w[i] > .6) y = Math.max(y, v0[n.v[i] * 3 + 1]); return y; })(); let floor = 1e9; for (let i = 1; i < v0.length; i += 3) floor = Math.min(floor, v0[i]);
/* as tall as UMK3's as he stands in his guard */
{ const w = world(fix(idle.at(0))), p = skinned(w); size = (top - floor) / (high(skinned(w, head)) - low(p)); }
rest = world(still); const Q0 = lay(lean), low0 = low(skinned(Q0)), HOOF = ['Horse_LeftHandMiddle1', 'Horse_RightHandMiddle1', 'Horse_LeftToeBase', 'Horse_RightToeBase'].map(I), HJ = [35, 30, 40, 45];
const mid = w => HOOF.reduce((s, h) => add(s, w[h].T.map(x => x / 4)), [0, 0, 0]), gm = HJ.reduce((s, h) => add(s, T(h).map(x => x / 4)), [0, 0, 0]);
{ const c = mid(Q0), mv = [gm[0] - c[0], floor - low0, gm[2] - c[2]]; for (const x of Q0) x.T = add(x.T, mv); }
console.log('inclinado', (lean * 57.3).toFixed(1), 'escala', size.toFixed(3), 'alto iOS', (top - floor).toFixed(1), 'pies', low(skinned(Q0, front)).toFixed(1), low(skinned(Q0, rear)).toFixed(1)); for (const n of ['Hips', 'Spine', 'Head', 'LeftHand', 'RightHand', 'Horse_LeftArm', 'EXT_Tail27_M']) console.log('  ', n, Q0[I(n)].T.map(x => x.toFixed(0)).join(), 'iOS', T(follows[I(n)]).map(x => x.toFixed(0)).join());

/* ---- his own idle and walk */
const from = (w, p) => ({ R: mul3(w.R, tr3(p.R)), T: vmul(sub(w.T, p.T), tr3(p.R)) }), parent = B.map((b, i) => (i > 1 ? b.parent : -1)), clips = [], runs = [];
const bake = (kind, frames, fps, get) => { const data = []; for (let n = 0; n < frames; n++) { const w = get(n); w.forEach((x, i) => { const l = parent[i] < 0 ? x : from(x, w[parent[i]]); data.push(...matToQuat(l.R), ...l.T); }); } clips.push({ kind, frames, fps, data }); return clips.length - 1; };
const put = (w, mv) => w.map(x => ({ R: x.R, T: add(x.T, mv) }));
{ const w0 = world(fix(idle.at(0))), c = mid(w0), mv = [gm[0] - c[0], floor - low(skinned(w0)), gm[2] - c[2]], k = 2, n = Math.floor((idle.frames - 1) / k) + 1;
  bake(0, n, idle.fps / k, i => put(world(fix(idle.at(i * k))), mv)); runs.push([0, stance.from, stance.to]); }
{ /* the trunk, legs and tail of that game's walk; his arms as he stands: there he holds them up against a missile */
  const own = f.clips.find(c => c.name === 'MOWALK'), arms = fix(idle.at(0)), isArm = B.map((_, i) => ['LeftShoulder', 'RightShoulder', 'Neck'].some(n => under(i, I(n)))), sp = ['Spine', 'Spine1', 'Spine2'].map(I);
  const pose = n => { const l = fix(pace.at(n)); return world(l.map((x, i) => (isArm[i] || sp.includes(i) ? { q: arms[i].q, t: x.t } : x))); }, W = Array.from({ length: pace.frames }, (_, n) => pose(n));
  /* how far a turn takes him: a hoof on the ground stays where it is */
  const go = W[W.length - 1][1].T[0] - W[0][1].T[0]; let sum = 0, cnt = 0; for (const h of HOOF) { const y = W.map(w => w[h].T[1]), lo = Math.min(...y), hi = Math.max(...y); for (let n = 1; n < W.length; n++) if (y[n] < lo + (hi - lo) * .12 && y[n - 1] < lo + (hi - lo) * .12) { sum += W[n][h].T[0] - W[n - 1][h].T[0]; cnt++; } }
  const stride = go - sum / cnt * (W.length - 1); console.log('camina', pace.frames, 'cuadros', pace.fps, 'cadera avanza', go.toFixed(1), 'paso', stride.toFixed(1));
  const travel = -Math.abs(stride), c = W.reduce((s, w) => add(s, mid(w).map(x => x / W.length)), [0, 0, 0]), flat = Math.min(...[0, .25, .5, .75].map(t => low(skinned(W[Math.floor(t * (W.length - 1))])))), mv = n => [gm[0] - c[0] - go * n / (W.length - 1) + go / 2, floor - flat, gm[2] - c[2]];
  const i = bake(2, W.length, travel, n => put(W[n], mv(n))); bake(3, W.length, -travel, n => put(W[W.length - 1 - n], mv(W.length - 1 - n))); runs.push([i, own.from, own.to]); }

/* ---- his mouth: that game's own faces (Facial/Expressions, a yell to shoot and his teeth shut to grab, by claude-tests/mk1/gesto.py), open in his specials (13), shut else (1) */
if (fs.existsSync(path.join(st, 'Attack4.psa'))) { walk.push(path.join(st, 'Attack4.psa')); walk.push(path.join(st, 'Attack5.psa')); const yell = readPsa('Attack4'), grit = readPsa('Attack5'), bones = B.map((_, i) => i).filter(i => B[i].name.endsWith('_lod'));
  const one = (s, n) => { const w = world(fix(s.at(n))), k = bones.flatMap(i => { const l = from(w[i], w[B[i].parent]); return [...matToQuat(l.R), ...l.T]; }); return [...k, ...k]; };
  clips.push({ kind: 1, frames: 2, fps: 1, bones, data: one(yell, 0) }); for (const [s, own] of [[yell, 'MOTAILSHOOT'], [grit, 'MOGRABHIT']]) { clips.push({ kind: 13, frames: 2, fps: 1, bones, data: one(s, 4) });
    for (const c of f.clips) if (c.name === own) runs.push([clips.length - 1, c.from, c.to]); } }

/* ---- pictures */
function png(p) { const raw = Buffer.alloc(p.h * (p.w * 4 + 1)); for (let y = 0; y < p.h; y++) Buffer.from(p.data.buffer, y * p.w * 4, p.w * 4).copy(raw, y * (p.w * 4 + 1) + 1);
  const ch = (t, d) => { const b = Buffer.alloc(12 + d.length); b.writeUInt32BE(d.length, 0); b.write(t, 4); d.copy(b, 8); b.writeUInt32BE(zlib.crc32(b.subarray(4, 8 + d.length)) >>> 0, 8 + d.length); return b; }, h = Buffer.alloc(13); h.writeUInt32BE(p.w, 0); h.writeUInt32BE(p.h, 4); h[8] = 8; h[9] = 6;
  return Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), ch('IHDR', h), ch('IDAT', zlib.deflateSync(raw, { level: 6 })), ch('IEND', Buffer.alloc(0))]); }
const KIND = { CUERPO: 'Skin', CARA: 'Skin', OJO: 1, PELO: 2, PESTANAS: 2, METAL: 'Metal' };
mdl.materials.forEach((x, i) => { const open = n => tgaPixels(bytes(path.join(st, n + '.tga')));
  if (x.name === 'METAL') { const r = mdl.materials.find(y => y.name === 'ROPA'); x.image = r.image; x.alpha = false; x.lit = { ...r.lit, numbers: numbers({}, 0, 'Metal') }; return; }
  const pic = open(x.name + '_A'), k = KIND[x.name], see = k === 2; if (!see) for (let j = 3; j < pic.data.length; j += 4) pic.data[j] = 255; x.image = pic; x.alpha = see;
  const l = { i, kind: 'cloth', p: {}, mask: null, eyes: k === 1 ? { w: 1, h: 1, data: [255, 255, 255, 255] } : null, normal: open(x.name + '_N'), detail: [null, null], numbers: numbers({}, typeof k === 'number' ? k : 0, typeof k === 'string' ? k : '') }, lp = litPictures(mdl, [l], pic, {});
  if (see) { for (let j = 3; j < lp.sheet.data.length; j += 4) lp.sheet.data[j] = 255; lp.colour = { ...pic, tag: 'lit' }; if (x.name === 'PESTANAS') l.numbers = [1, 1, 0, 0, 0, 0, 0, 0, 2]; }
  x.lit = { colour: lp.colour, sheet: lp.sheet, numbers: l.numbers }; });

/* ---- the files */
const verts = raw.map((p, i) => { const g = new Map(); for (const [b, k] of m.inf[i]) g.set(follows[b], (g.get(follows[b]) || 0) + k); return { p: p.map(x => x * size), n: [0, 0, 0], inf: [...g] }; }), byMat = mdl.materials.map(() => []);
for (let t = 0; t < m.tm.length; t++) { const tri = [0, 1, 2].map(c => ({ o: m.tv[t * 3 + c], uv: [m.tuv[t * 6 + c * 2], m.tuv[t * 6 + c * 2 + 1]] })), [x, y, z] = tri.map(q => verts[q.o]), e1 = sub(y.p, x.p), e2 = sub(z.p, x.p), n = [e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]]; for (const q of [x, y, z]) q.n = add(q.n, n); byMat[m.tm[t]].push(tri); }
const parts = [[]], tris = []; byMat.forEach((l, mat) => { if (l.length) { parts[0].push({ mat, first: tris.length, count: l.length }); tris.push(...l); } });
fs.mkdirSync(d, { recursive: true }); for (const n of fs.readdirSync(d)) fs.rmSync(path.join(d, n));
const files = new Map(), save = p => { if (!files.has(p)) { const n = `${S}_M${files.size + 1}.png`; files.set(p, n); fs.writeFileSync(path.join(d, n), png(p)); } return files.get(p); };
fs.writeFileSync(path.join(d, S + '.skin'), writeSkin([{ verts, tris }], P0.map(x => ({ R: x.R, T: x.T })), f.rig.skin.counted !== false)); fs.writeFileSync(path.join(d, S + '.skin.mats'), matsText(parts, mdl, i => save(mdl.materials[i].image))); fs.writeFileSync(path.join(d, S + '.skin.lit'), litText(parts, mdl, save));
const shade = shadeAll(mdl, () => false, null)[0], nb = B.length, buf = new DataView(new ArrayBuffer(24 + nb * 68 + np * 36 + clips.reduce((s, c) => s + 16 + (c.bones?.length ?? nb) * 4 + c.data.length * 4, 0) + runs.length * 12 + 8 + np)); let o = 0; const u = x => { buf.setUint32(o, x, true); o += 4; }, i32 = x => { buf.setInt32(o, x, true); o += 4; }, fl = (...l) => { for (const x of l) { buf.setFloat32(o, x, true); o += 4; } };
for (const c of 'HDR1') buf.setUint8(o++, c.charCodeAt(0)); u(nb); u(np); u(clips.length); u(runs.length); fl(1);
const joint = new Map(); Q0.forEach((w, i) => { const g = follows[i], e = Math.hypot(...sub(w.T, T(g))), j = joint.get(g); if (i && JOINT[B[i].name] !== undefined && (!j || e < j.e)) joint.set(g, { i, e }); });
rest.forEach((w, i) => { const r = from(Q0[i], P0[follows[i]]); i32(parent[i]); i32(i ? follows[i] : -1); i32(joint.get(follows[i])?.i === i ? 1 : 0); fl(...matToQuat(w.R), ...w.T, ...matToQuat(r.R), ...r.T); });
verts.forEach((x, i) => { fl(...x.p); const l = m.inf[i].slice().sort((a, b) => b[1] - a[1]).slice(0, 4), s = l.reduce((a, y) => a + y[1], 0) || 1; for (let j = 0; j < 4; j++) { buf.setUint16(o, l[j] ? l[j][0] : 0xffff, true); o += 2; } for (let j = 0; j < 4; j++) fl(l[j] ? l[j][1] / s : 0); });
for (const c of clips) { u(c.kind); u(c.frames); const on = c.bones ?? B.map((_, i) => i); u(on.length); fl(c.fps); on.forEach(u); for (const x of c.data) fl(x); } for (const r of runs) r.forEach(u); i32(I('Spine2')); i32(I('Hips')); for (let i = 0; i < np; i++) buf.setUint8(o++, Math.round(255 * shade[i]));
fs.writeFileSync(path.join(d, S + '.skin.hdrig'), new Uint8Array(buf.buffer)); fs.writeFileSync(path.join(d, 'mod.ini'), `name=HD ${ID}\ntype=skin\nhd=1\nfrom=mk1\nskin=HD ${ID}\ncharacter=${ID}\nmodel=${S}.skin\n`);
if (process.env.POSES) fs.writeFileSync(process.env.POSES, JSON.stringify({ clips: f.clips.map(c => [c.name, c.from, c.to]), pal: Array.from({ length: Math.max(...f.clips.map(c => c.to)) + 1 }, (_, n) => framePose(f.rig, n).map(x => [...x.R, ...x.T].map(y => +y.toFixed(5)))), }));
console.log('puntos', np, 'triangulos', tris.length, 'huesos', nb, 'fotos', files.size, 'KB', Math.round(buf.byteLength / 1024));
