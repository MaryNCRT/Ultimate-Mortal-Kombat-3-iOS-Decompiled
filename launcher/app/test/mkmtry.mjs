/* EXPERIMENT: a fighter's HD mod from MK Mobile's classic ninja: node test/mkmtry.mjs <res> <exported> <psa> <mkx exported> <mods> ID...
 * Its skeleton is Mortal Kombat X's, the bones' axes named another way round
 * (its x y z are that game's y z x) and Spine1/2 being that one's Spine2/3; it
 * is put in that game's way here, and everything after is the launcher's. */
import fs from 'node:fs'; import path from 'node:path'; import zlib from 'node:zlib';
import { loadFighter } from '../ui/src/lib/mods/assets.js';
import { readModel, boneMapStart, buildSkin, bonesText, matsText } from '../ui/src/lib/mods/modelin.js';
import { openPackage } from '../ui/src/lib/mods/mkxpkg.js'; import { readSequence, sample } from '../ui/src/lib/mods/mkxanim.js'; import { hdrigBytes, MOVES } from '../ui/src/lib/mods/hdrig.js';
import { litPictures, litText, masked, numbers } from '../ui/src/lib/mods/hdlight.js'; import { shadeAll } from '../ui/src/lib/mods/hdshade.js'; import { chain, readPsk } from '../ui/src/lib/mods/psk.js'; import { tgaPixels } from '../ui/src/lib/mods/image.js';
import { shangBones, shangFace, taken, between, slow } from './shangface.mjs';
import { madeWalk } from './madewalk.mjs';
import { propMeshset } from '../ui/src/lib/mods/hdfan.js';
import { faceView } from './faceview.mjs'; import { MKX_BONES } from '../ui/src/lib/mods/mkxbones.js'; import { mul3, tr3, vmul, matToQuat, rotBetween, framePose } from '../ui/src/lib/mods/rig.js'; import { LOOKS } from '../ui/src/lib/mods/mkxlooks.js';
const [,, res, exp, psa, mkx, mods, ...ids] = process.argv;
const A = p => path.join(psa, p + '.psa');
export const WHO = {
    RAIN: { floor: 0.094, sheet: 'Rain_KL_A', on: [['Rain_KL_Mask_Sk', 'Rain_KL_Mask', [0, 90, -95], [0, 0, 0], 'Head']], normal: 'Rain_KL_N', stance: 'Rain/Rain_Nav/RAN_Stance_KL', ahead: 'Rain/Rain_Nav/RAN_WalkFwd_Loop', back: 'Rain/Rain_Nav/RAN_WalkBwd_Loop' },
    NOOBSAIBOT: { floor: 0.102, sheet: 'Noob_KL_A', on: [['NoobSaibot_KL_Mask_Sk', 'Noob_KL_Mask', [0, 90, -90], [-0.2577, 0, -0.7785], 'Head']], normal: 'Noob_KL_N', stance: 'NoobSaibot/NoobSaibot_Nav/NOO_Stance', ahead: 'NoobSaibot/NoobSaibot_Nav/NOO_WalkFwd', back: 'NoobSaibot/NoobSaibot_Nav/NOO_WalkBwd' }, OLDSMOKE: { sheet: 'Smoke_KL_A', normal: 'Klassic_Ninja_Male_N', stance: 'Smoke/Smoke_KL_Nav/SMK_Stance', ahead: 'Smoke/Smoke_KL_Nav/SMK_WalkFwd_Loop', back: 'Smoke/Smoke_KL_Nav/SMK_WalkBwd_Loop' },
    JADE: { walk: { frames: 41, duty: 0.6, raise: 5, lane: 0.6, yaw: { Left: -6, Right: 14 }, lift: 9, ahead: 130, back: -115 }, notSpine: /^Spine\d?Base$/i, mesh: 'Jade_KL_Sk', sheet: 'Jade_KL_A', normal: 'Jade_KL_N', look: { pkg: 'CHAR_Kitana_M', anim: 'Char_Kitana_M_ScriptAssets', ref: /Kitana_M\.psk$/i }, stance: 'Jade/JD_Nav/JD_Stance', ahead: 'Jade/JD_Nav/JD_WalkFwd', back: 'Jade/JD_Nav/JD_WalkBwd' },
    /* Mortal Kombat 1's, put together light by claude-tests/mk1/arma.py: that game's own bones already, a sheet a material */
    STRYKER: { mk1: true, level: true, mouth: [['Attack1', /^OBSHOOT$/i, [3, 4]], ['Attack2', /^OBSTIKSWEEP$/i, [3, 4]], ['Attack3', /^OB(THROWBOMB|AIRSTICK)$/i, [3, 4]], ['Attack4', /^OBSTICKFLIP$/i, [3, 4]], ['Smirk', /^OBVICTORY$/i, [3, 4]]], mesh: 'STRYKER', look: { pkg: 'CHAR_SubZero_N', anim: 'Char_Subzero_N_ScriptAssets' }, kinds: { CUERPO: 'Skin', CARA: 'Skin', OJO: 1, PELO: 2, PESTANAS: 2 }, same: { GORRA: 'ROPA' }, cap: 'GORRA', props: [[/^gun 1$/, 'PISTOLA', [0, 1.9033, 0, 0, 0, 1.333, 1.333, 0, 0, -9.252, 0.1143, -1.4236]], [/^gun 002$/, 'PISTOLA', [-0.2879, 1.5488, -0.7193, -0.2727, 0.9567, 1.1197, 1.2727, 0.5554, 0.0772, -4.9053, 1.178, 18.495]], [/^(BATON_HAND|BATTON001)$/, 'PORRA', [0, 0, -0.8474, 0, 0.8474, 0, 0.8474, 0, 0, 0, 0, -16.5709]]], stance: 'Stance_Base', ahead: 'StepWalk_WalkFwd_Loop', back: 'StepWalk_WalkBwd_Loop' },
    NIGHTWOLF: { upright: 'head', mouth: ['Nightwolf/NIT_11_PR_Passive/NIT_Specialmove_Wolf_Spirit', /^IN(ARROW|LIGHTNG|REFLECT|CHARGE)$/i, [11, 17]], mesh: 'Nightwolf_KL_Sk', sheet: 'Nightwolf_KL_A', normal: 'Nightwolf_KL_N', look: { pkg: 'CHAR_SubZero_N', anim: 'Char_Subzero_N_ScriptAssets' }, on: [], stance: 'Nightwolf/NIT_11_PR_Nav/NIT_Stance', ahead: 'Nightwolf/NIT_11_PR_Nav/NIT_WalkFwd_Loop', back: 'Nightwolf/NIT_11_PR_Nav/NIT_WalkBwd_Loop' },
    KABAL: { level: true, upright: 'head', mesh: 'Kabal_KL_Sk', sheet: 'Kabal_KL_A', normal: 'Kabal_KL_N', look: { pkg: 'CHAR_SubZero_N', anim: 'Char_Subzero_N_ScriptAssets' },
        on: [['Kabal_KL_HookSword_Sk', 'Kabal_KL_HookSword', [71.6675, -116.7696, 106.4695], [29.8254, 15.9999, -16.3137], 'Spine2'], ['Kabal_KL_HookSword_Sk', 'Kabal_KL_HookSword', [-84.0219, -69.8747, 118.419], [29.511, -15, -18.0841], 'Spine2']],
        stance: 'Kabal/KAB_Nav/KAB_Stance', ahead: 'Kabal/KAB_Nav/KAB_WalkFwd_Loop', back: 'Kabal/KAB_Nav/KAB_WalkBwd_Loop' },
    /* his sheet painted in the sprite's colours (claude-tests/sk/pinta.py) */
    SHAOKAHN: { statue: true, nearer: 16.6, stands: 'moves', floor: 0.055, mesh: 'ShaoKahn_K_Sk', sheet: 'SK_P1_A', normal: 'SK_P1_N', look: { pkg: 'CHAR_SubZero_N', anim: 'Char_Subzero_N_ScriptAssets' }, on: [], stance: 'ShaoKahn/SK_Nav/SK_Stance', ahead: 'ShaoKahn/SK_Nav/SK_WalkFwd_Loop', back: 'ShaoKahn/SK_Nav/SK_WalkBwd_Loop' },
    SHANGTSUNG: { shapes: true, own: 'ShangTsung/ShangTsung_11_PR_Nav/', nod: 35, wrists: true, mouth: ['ShangTsung/ShangTsung_Supermove/Cinematic/SHT1_Supermove', /^TS(THROWPRO|GROUNDPRO)$/i, [63, 69]], mesh: 'ShangTsung_11_PR_Sk', sheet: 'ShangTsung_11_PR_A', normal: 'ShangTsung_11_PR_N', look: { pkg: 'CHAR_SubZero_N', anim: 'Char_Subzero_N_ScriptAssets' },
        on: [['ShangTsung_11_PR_SoulContainer_Sk', 'ShangTsung_11_PR_SoulContainer', [-16.8295, 93.9761, -178.6549], [10.6756, 22.7135, -5.4417], 'Hips'], ['ShangTsung_11_PR_Scroll_Closed_Sk', 'ShangTsung_11_PR_Scroll', [0, -67.6156, 0], [6.0595, -21.7607, -0.4121], 'Hips']],
        stance: 'ShangTsung/ShangTsung_11_PR_Nav/SHT_Stance', ahead: 'ShangTsung/ShangTsung_11_PR_Nav/SHT_WalkFwd_Loop', back: 'ShangTsung/ShangTsung_11_PR_Nav/SHT_WalkBwd_Loop' },
};
/* as tall as the game's own fighter, the whole of him alike: that one's T-pose over this one's (alturas.mjs) */
const TALL = { SHAOKAHN: 0.967, NIGHTWOLF: 0.932, RAIN: 0.889, NOOBSAIBOT: 0.889, OLDSMOKE: 0.889, JADE: 1.017, KABAL: 0.895, SHANGTSUNG: 0.918, STRYKER: 1.011 };
const extra = process.env.WHO ? JSON.parse(process.env.WHO) : {}; for (const k in extra) Object.assign(WHO[k], extra[k]);
const src = { files: fs.readdirSync(res).concat(['Textures','framelists'].flatMap(d=>fs.readdirSync(path.join(res,d)).map(n=>d+'/'+n))), read: async p=>{try{return new Uint8Array(fs.readFileSync(path.join(res,p)))}catch{return null}} };
const D='E:/SteamLibrary/steamapps/common/MK10/Asset/',all=fs.readdirSync(D);
const seq=async(n,...as)=>{const m=all.find(x=>x.toLowerCase()===n.toLowerCase()+'.xxx'); const f=fs.openSync(D+m,'r'); const p=await openPackage((o,n)=>{const b=Buffer.alloc(n);const k=fs.readSync(f,b,0,n,o);return new Uint8Array(b.buffer,b.byteOffset,k)}); const r=[]; for(const a of as){const e=p.exports.find(e=>e.type==='AnimSequence'&&e.name.toLowerCase()===a.toLowerCase()); r.push(e?await readSequence(p,e):null);} return r;};
function png(p){ const raw=Buffer.alloc(p.h*(p.w*4+1)); for(let y=0;y<p.h;y++) Buffer.from(p.data.buffer,y*p.w*4,p.w*4).copy(raw,y*(p.w*4+1)+1);
  const ch=(t,d)=>{const b=Buffer.alloc(12+d.length); b.writeUInt32BE(d.length,0); b.write(t,4); d.copy(b,8); b.writeUInt32BE(zlib.crc32(b.subarray(4,8+d.length))>>>0,8+d.length); return b;}; const h=Buffer.alloc(13); h.writeUInt32BE(p.w,0); h.writeUInt32BE(p.h,4); h[8]=8; h[9]=6;
  return Buffer.concat([Buffer.from([137,80,78,71,13,10,26,10]),ch('IHDR',h),ch('IDAT',zlib.deflateSync(raw,{level:6})),ch('IEND',Buffer.alloc(0))]); }
const walk = d => fs.readdirSync(d, { recursive: true }).map(String), expF = walk(exp);
const file = n => { const f = expF.find(x => path.basename(x).toLowerCase() === n.toLowerCase()); if (!f) throw new Error('no ' + n); return new Uint8Array(fs.readFileSync(path.join(exp, f))); };

/* a column of `turn` as a rotation, and back: chain's own way, checked below */
const R = w => [w[0], w[1], w[2], w[4], w[5], w[6], w[8], w[9], w[10]], T = w => [w[12], w[13], w[14]];
const cm = (a, b) => [0, 1, 2].flatMap(c => [0, 1, 2].map(r => a[r] * b[c * 3] + a[3 + r] * b[c * 3 + 1] + a[6 + r] * b[c * 3 + 2]));
const t9 = m => [m[0], m[3], m[6], m[1], m[4], m[7], m[2], m[5], m[8]];
const cv = (a, v) => [0, 1, 2].map(r => a[r] * v[0] + a[3 + r] * v[1] + a[6 + r] * v[2]);
const PERM = [0, 0, 1, 1, 0, 0, 0, 1, 0];               /* that game's x, y, z in this one's axes: z, x, y */
const UP = [1, 0, 0, 0, 0, -1, 0, 1, 0];
const quat = m => { const [a, b, c, d, e, f, g, h, i] = m, s = a + e + i; let q; if (s > 0) { const k = Math.sqrt(s + 1) * 2; q = [(f - h) / k, (g - c) / k, (b - d) / k, k / 4]; } else if (a > e && a > i) { const k = Math.sqrt(1 + a - e - i) * 2; q = [k / 4, (b + d) / k, (g + c) / k, (f - h) / k]; } else if (e > i) { const k = Math.sqrt(1 + e - a - i) * 2; q = [(b + d) / k, k / 4, (f + h) / k, (g - c) / k]; } else { const k = Math.sqrt(1 + i - a - e) * 2; q = [(g + c) / k, (f + h) / k, k / 4, (b - d) / k]; } const n = Math.hypot(...q); return q.map(x => x / n); };
/* worlds -> each from its parent, the root standing still */
function locals(parents, W) {
    return parents.map((p, i) => {
        if (!i) return { parent: 0, q: [0, 0, 0, 1], t: [0, 0, 0] };
        const up = p ? W[p] : { r: UP, t: [0, 0, 0] }, q = quat(cm(t9(up.r), W[i].r));
        return { parent: p, q: [-q[0], -q[1], -q[2], q[3]], t: cv(t9(up.r), W[i].t.map((x, k) => x - up.t[k])) };
    });
}
const YAW = process.env.YAW === '-' ? [0, 0, 1, 0, 1, 0, -1, 0, 0] : [0, 0, -1, 0, 1, 0, 1, 0, 0];      /* it looks a quarter turn aside of that game's */
const turned = list => { const w = chain(list); return locals(list.map(b => b.parent), w.map((m, i) => ({ r: i ? cm(YAW, cm(R(m), PERM)) : UP, t: cv(YAW, T(m)) }))); };
const keys = (frames, get) => Array.from({ length: frames }, (_, n) => [n, get(n)]);
const seqOf = (name, bones, L, secs, pos) => ({ name, frames: L.length, length: secs, tracks: new Map(bones.map((b, i) => [i, b]).filter(x => x[0]).map(([i, b]) => [b.name, { rot: keys(L.length, n => { const q = L[n][i].q; return [q[0], -q[1], q[2], q[3]]; }), ...(pos(b) ? { pos: keys(L.length, n => { const t = L[n][i].t; return [t[0], -t[1], t[2]]; }) } : {}) }])) });

function readPsa(b, bones) {
    const v = new DataView(b.buffer, b.byteOffset, b.byteLength), c = {}; for (let i = 0; i + 32 <= b.length;) { const id = Buffer.from(b.subarray(i, i + 20)).toString('latin1').split('\0')[0], s = v.getInt32(i + 24, true), n = v.getInt32(i + 28, true); c[id] = { at: i + 32, s, n }; i += 32 + s * n; }
    const at = new Map(Array.from({ length: c.BONENAMES.n }, (_, j) => [Buffer.from(b.subarray(c.BONENAMES.at + j * c.BONENAMES.s, c.BONENAMES.at + j * c.BONENAMES.s + 64)).toString('latin1').split('\0')[0].trim(), j]));
    const nb = c.BONENAMES.n, frames = c.ANIMKEYS.n / nb, fps = v.getFloat32(c.ANIMINFO.at + 128 + 24, true);
    const L = Array.from({ length: frames }, (_, f) => turned(bones.map(o => { const j = at.get(o.was); if (j === undefined) return { parent: o.parent, q: o.q0, t: o.t0 }; const p = c.ANIMKEYS.at + (f * nb + j) * c.ANIMKEYS.s, g = k => v.getFloat32(p + k * 4, true); return { parent: o.parent, t: [g(0), g(1), g(2)], q: [g(3), g(4), g(5), g(6)] }; })));
    return { L, secs: (frames - 1) / fps, fps };
}
/* a piece the game hangs from a bone by a socket of its skeleton: that
 * socket's turn (pitch, yaw, roll) and place, in the engine's left-handed way;
 * the exported files have Y the other way round. */
function putOn(mdl, rests, mesh, pics, [pitch, yaw, roll], loc, name) {
    const b = file(mesh + '.psk'), v = new DataView(b.buffer, b.byteOffset, b.byteLength), c = {}; for (let i = 0; i + 32 <= b.length;) { const n = Buffer.from(b.subarray(i, i + 20)).toString('latin1').split('\0')[0], s = v.getInt32(i + 24, true), k = v.getInt32(i + 28, true); c[n] = { at: i + 32, s, k }; i += 32 + s * k; }
    const r = Math.PI / 180, [sp, cp, sy, cy, sr, cr] = [Math.sin(pitch * r), Math.cos(pitch * r), Math.sin(yaw * r), Math.cos(yaw * r), Math.sin(roll * r), Math.cos(roll * r)];
    const M = [cp * cy, cp * sy, sp, sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, -sr * cp, -(cr * sp * cy + sr * sy), cy * sr - cr * sp * sy, cr * cp];
    const at = c.PNTS0000, W = c.VTXW0000, F = c.FACE0000, bone = mdl.bones.findIndex(x => x.was === name), head = rests[bone], pos = new Float32Array(at.k * 3);
    for (let i = 0; i < at.k; i++) { const p = at.at + i * at.s, u = cv(M, [v.getFloat32(p, true), -v.getFloat32(p + 4, true), v.getFloat32(p + 8, true)]).map((x, k) => x + loc[k]); pos.set(cv(R(head), [u[0], -u[1], u[2]]).map((x, k) => x + T(head)[k]), i * 3); }
    const tv = [], tuv = [], wide = at.k > 65535; for (let t = 0; t < F.k; t++) for (const o of [0, 2, 4]) { const p = W.at + v.getUint16(F.at + t * F.s + o, true) * W.s; tv.push(wide ? v.getInt32(p, true) : v.getUint16(p, true)); tuv.push(v.getFloat32(p + 4, true), v.getFloat32(p + 8, true)); }
    const n = mdl.materials.length; mdl.materials.push({ name: pics, file: pics, image: null, alpha: false }); mdl.meshes.push({ name: 'mask', pos, inf: Array.from({ length: at.k }, () => [[bone, 1]]), tv: new Int32Array(tv), tuv: new Float32Array(tuv), tn: null, tm: new Int32Array(F.k).fill(n) });
}
/* his feet flat where the original's stand: MK1's foot was matched to the game's
 * leaning on its side, some 43 degrees, in every pose that is the game's own.
 * Each foot's and toe's match is turned by what they lean, on average, over his stance */
function levelFeet(f, r) {
    const st = f.clips.find(c => /^..STANCE$/i.test(c.name));
    const up = [0, 1, 0], unit = v => v.map(x => x / Math.hypot(...v));
    for (const s of ['L', 'R']) for (const n of ['foot.', 'toe.']) {
        const b = f.names.indexOf(n + s); let sum = [0, 0, 0];
        /* the sole's way up is the rest's: seen from the game's bone, then in each frame */
        const own = vmul(up, tr3(r.rest[b].R)), poses = []; for (let i = st.from; i <= st.to; i++) { const P = framePose(f.rig, i)[b].R; poses.push(P); sum = sum.map((x, k) => x + vmul(own, P)[k]); }
        const lean = unit(sum), P = poses[poses.length >> 1], Q = rotBetween(lean, up);
        r.rest[b] = { R: mul3(mul3(mul3(P, tr3(Q)), tr3(P)), r.rest[b].R), T: r.rest[b].T };
        console.log('  ', n + s, 'inclinado', (Math.acos(lean[1]) * 180 / Math.PI).toFixed(1));
    }
}
/* every clip of his own (not the cloth's, kind 1) towards the eye: his hips
 * where the original's are, he stood that much behind them */
function nearer(b, z) {
    const nb = b.readUInt32LE(4), nv = b.readUInt32LE(8), nc = b.readUInt32LE(12);
    for (let c = 0, o = 24 + nb * 68 + nv * 36; c < nc; c++) {
        const kind = b.readUInt32LE(o), frames = b.readUInt32LE(o + 4), n = b.readUInt32LE(o + 8), at = o + 16 + n * 4;
        for (let k = 0; k < n && kind !== 1; k++) if (b.readInt32LE(24 + b.readUInt32LE(o + 16 + k * 4) * 68) < 0)
            for (let f = 0; f < frames; f++) { const p = at + (f * n + k) * 28 + 24; b.writeFloatLE(b.readFloatLE(p) + z, p); }
        o = at + frames * n * 28;
    }
}
for (const id of ids) try {
  const w = WHO[id], look = w.look || LOOKS[id], d = path.join(mods, 'HD ' + id), st = 'HD_' + id;
  const mdl = await readModel({ name: 'mesh.psk', bytes: file((w.mesh || 'Klassic_Ninja_Male_Sk') + '.psk'), beside: { 'skeleton.bones.txt': new TextEncoder().encode(MKX_BONES) } });
  const raw = mdl.bones.map(b => ({ parent: b.parent, q: b.q, t: b.t })), done = turned(raw), rest = chain(done);
  mdl.bones.forEach((b, i) => Object.assign(b, { was: b.name, q0: b.q, t0: b.t, name: !w.mk1 && { Spine1: 'Spine2', Spine2: 'Spine3' }[b.name] || b.name, q: done[i].q, t: done[i].t, rest: rest[i] }));
  if (w.notSpine) mdl.notSpine = w.notSpine;
  if (w.shapes) shangBones(mdl);
  for (const o of w.on || []) putOn(mdl, chain(raw), ...o);
  for (const m of mdl.meshes) for (const k of ['pos', 'tn', 'nrm']) if (m[k]) for (let i = 0; i + 2 < m[k].length; i += 3) m[k].set(cv(YAW, m[k].slice(i, i + 3)), i);
  /* the same bones as that game's: said if not */
  const mf = walk(path.join(mkx, look.pkg)).find(x => (look.ref || /SubZero_N\.psk$/i).test(x)), ref = readPsk(new Uint8Array(fs.readFileSync(path.join(mkx, look.pkg, mf))));
  const rb = new Map(ref.bones.map(b => [b.name, b])); let worst = [0, ''], turnW = [0, '']; for (const b of mdl.bones) { const o = rb.get(b.name); if (!o || b.name === 'Reference') continue; const e = Math.hypot(...T(b.rest).map((x, k) => x - T(o.rest)[k])), a = Math.acos(Math.min(1, (R(b.rest).reduce((s, x, k) => s + x * R(o.rest)[k], 0) - 1) / 2)) * 57.3; if (e > worst[0]) worst = [e, b.name]; if (a > turnW[0]) turnW = [a, b.name]; if (process.env.V) console.log(b.name, e.toFixed(2), a.toFixed(1)); }
  console.log(id, 'huesos: lejos', worst, 'girado', turnW);
  const open = n => { const p = tgaPixels(file(n + '.tga')); return p; };
  if (w.mk1) mdl.materials.forEach((m, i) => { const as = w.same && mdl.materials.find(x => x.name === w.same[m.name]); if (as) { m.image = as.image; m.alpha = as.alpha; m.lit = as.lit; return; }
    const pic = open(m.name + '_A'), nor = open(m.name + '_N'), k = w.kinds[m.name], see = k === 2; if (!see) for (let j = 3; j < pic.data.length; j += 4) pic.data[j] = 255;
    m.image = pic; m.alpha = see; const l = { i, kind: 'cloth', p: {}, mask: null, eyes: k === 1 ? { w: 1, h: 1, data: [255, 255, 255, 255] } : null, normal: nor, detail: [null, null], numbers: numbers({}, +k || 0, k === 'Skin' ? k : '') }, lp = litPictures(mdl, [l], pic, look); if (see) { /* what is cut out keeps its cut in the lit picture too, and is not its shade */
      for (let j = 3; j < lp.sheet.data.length; j += 4) lp.sheet.data[j] = 255; lp.colour = { ...pic, tag: 'lit' }; if (m.name === 'PESTANAS') l.numbers = [1, 1, 0, 0, 0, 0, 0, 0, 2]; } if (expF.some(x => path.basename(x) === m.name + '_ART.tga')) l.numbers = masked(lp.sheet, open(m.name + '_ART'), true);
    m.lit = { colour: lp.colour, sheet: lp.sheet, numbers: l.numbers }; });
  else mdl.materials.forEach((m, i) => { const pic = open(i ? w.on[i - 1][1] + '_A' : w.sheet), nor = open(i ? w.on[i - 1][1] + '_N' : w.normal); for (let k = 3; k < pic.data.length; k += 4) pic.data[k] = 255;
    m.image = pic; m.alpha = false; const l = { i, kind: 'cloth', p: {}, mask: null, eyes: null, normal: nor, detail: [null, null], numbers: numbers({}, 0) }, lp = litPictures(mdl, [l], pic, look), P = (i ? w.on[i - 1][1] : w.sheet.replace(/_A$/, '')) + '_P.tga', has = expF.some(x => path.basename(x).toLowerCase() === P.toLowerCase()); m.lit = { colour: lp.colour, sheet: lp.sheet, numbers: has ? masked(lp.sheet, tgaPixels(file(P))) : l.numbers }; });
  const f = await loadFighter(src, { id: look.model || id, file: (look.model || id) + '_STANDARD' }), map = boneMapStart(f, mdl) || {}, r = buildSkin(f, mdl, { keep: true, joints: map.joints, turns: map.turns, size: 1.1 * (TALL[id] || 1), apart: true, blockOf: mdl.materials.map(() => 0) });
  if (w.level) levelFeet(f, r);
  if (w.floor && r.bones) r.bones.rootY += w.floor;      /* his soles on the floor in the game's poses */
  fs.mkdirSync(d, { recursive: true }); for (const n of fs.readdirSync(d)) fs.rmSync(path.join(d, n));
  const files = new Map(), put = p => { if (!files.has(p)) { const n = `${st}_M${files.size + 1}.png`; files.set(p, n); fs.writeFileSync(path.join(d, n), png(p)); } return files.get(p); };
  fs.writeFileSync(path.join(d, st + '.skin.mats'), matsText(r.parts, mdl, i => put(mdl.materials[i].image))); if (w.cap) fs.appendFileSync(path.join(d, st + '.skin.mats'), r.parts.flatMap((ps, b) => ps.filter(q => mdl.materials[q.mat].name === w.cap).map(q => `# not drawn under the Christmas hat (skin_mats.c)\ncap ${b} ${q.first}\n`)).join('')); fs.writeFileSync(path.join(d, st + '.skin.lit'), litText(r.parts, mdl, put));
  fs.writeFileSync(path.join(d, st + '.skin'), r.bytes); if (r.bones) fs.writeFileSync(path.join(d, st + '.skin.bones'), bonesText(r.bones));
  const own = n => { if (!n) return null; const a = readPsa(new Uint8Array(fs.readFileSync(A(n))), mdl.bones); const s = seqOf(path.basename(n), mdl.bones, a.L, a.secs, b => !w.places || b.name === 'Hips'); console.log('  ', n, s.frames, 'fps', a.fps.toFixed(1), 'caderas', a.L[0][1].t.map(x => x.toFixed(1)).join(), '->', a.L.at(-1)[1].t.map(x => x.toFixed(1)).join()); return s; };
  /* walk: that game's is a lunge (215 cm a cycle, a third of a second): made by hand from her stance (madewalk.mjs) */
  const walked = travel => { const a = readPsa(new Uint8Array(fs.readFileSync(A(w.stance))), mdl.bones), Z = t9(UP), W = madeWalk(mdl.bones, chain(a.L[0]).map(m => ({ r: cm(Z, R(m)), t: cv(Z, T(m)) })), { ...w.walk, travel }); console.log('   caminado', travel, 'corto', W.short.join()); return seqOf('walk', mdl.bones, W.map(x => locals(mdl.bones.map(b => b.parent), x.map(m => ({ r: cm(UP, m.r), t: cv(UP, m.t) })))), 1, b => b.name === 'Hips'); };
  /* that game's, on these bones: the turns of what it has between go with them */
  /* MK1's arm and thigh turn whole and helpers take the turn back near the shoulder; its forearm's turn is in helpers */
  const roll = w.mk1 ? n => n.replace(/^(Left|Right)(Arm|UpLeg)$/, '$1$2Roll') : n => n, asOf = n => !w.mk1 ? null : n.replace(/^(Left|Right)(LowForeArm|WristBase)_helper$/, '$1ForeArmRoll').replace(/^(Left|Right)ShoulderRoll_helper$/, '$1Arm').replace(/^(Left|Right)UpThighRoll_helper$/, '$1UpLeg');
  const tall = mdl.bones.find(b => b.name === 'Hips').rest[13] / ref.bones.find(b => b.name === 'Hips').rest[13];
  const theirs = s => { if (!s) return null; const at = new Map(ref.bones.map((b, i) => [b.name.toLowerCase(), i]));
    const L = Array.from({ length: s.frames }, (_, n) => { const l = ref.bones.map(b => ({ parent: b.parent, q: b.q, t: b.t })); for (const [name, t] of s.tracks) { const i = at.get(name.toLowerCase()); if (i === undefined) continue; if (t.rot) { const q = sample(t.rot, n, true); l[i].q = [q[0], -q[1], q[2], q[3]]; } if (t.pos && /^(hips|reference)$/i.test(name)) { const p = sample(t.pos, n); l[i].t = [p[0], -p[1], p[2]]; } }
      const W = chain(l), mine = []; mdl.bones.forEach((b, i) => { const j = at.get(roll(b.name).toLowerCase()), up = b.parent ? mine[b.parent] : null; if (!i) mine.push({ r: UP, t: [0, 0, 0] }); else if (j !== undefined && !/^(c_|jaw)|_.rag_/i.test(b.name)) mine.push({ r: R(W[j]), t: b.name === 'Hips' ? T(W[j]).map(x => x * (w.mk1 ? tall : 1)) : up ? up.t.map((x, k) => x + cv(up.r, b.t)[k]) : T(b.rest) }); else { const o = up || { r: UP, t: [0, 0, 0] }, a = at.get((asOf(b.name) || '').toLowerCase()), or = a !== undefined && asOf(b.name) !== b.name ? R(W[a]) : o.r, q = b.q, w1 = chain([{ parent: 0, q: [0, 0, 0, 1], t: [0, 0, 0] }, { parent: 0, q, t: b.t }])[1]; mine.push({ r: cm(or, cm(t9(UP), R(w1))), t: cv(o.r, b.t).map((x, k) => x + o.t[k]) }); } });
      return locals(mdl.bones.map(b => b.parent), mine); });
    return seqOf(s.name, mdl.bones.map(b => ({ name: b.name })), L, s.length, b => b.name === 'Hips'); };
  /* his face as MK Mobile has it: the jaw is all that moves in it, open and
   * shut in his specials; no fighter there blinks or frowns in a fight: of its
   * 6947 animations only 7 turn a lid or a brow, faces of fatalities.
   * Mortal Kombat 1's have that game's own faces of attack, Facial/Expressions
   * (claude-tests/mk1/gesto.py): jaw, lower teeth, tongue, lips and chin */
  let mouth = null, face = null; if (w.mouth) {
    /* the game goes in and out of a face by itself: his at rest, and his open as long as he holds it there */
    mouth = (Array.isArray(w.mouth[0]) ? w.mouth : [w.mouth]).map(([file, clip, span]) => {
    const m = own(file), part = (a, b) => ({ ...m, frames: b - a + 1, length: m.length * (b - a) / (m.frames - 1), tracks: new Map([...m.tracks].filter(([n]) => /^Jaw$|_lod$/.test(n)).map(([n, t]) => [n, Object.fromEntries(Object.entries(t).map(([k, l]) => [k, l.filter(x => x[0] >= a && x[0] <= b).map(x => [x[0] - a, x[1]])]))])) });
    face ||= part(0, 2); return { clip, seq: part(...span) }; });
    if (process.env.GESTOS) { faceView(mdl, process.env.GESTOS.split(',').map(n => [n, own(n), 4]), process.env.FACES + '-gestos.ppm', { S: 200 }); continue; }
    if (process.env.FACES) { faceView(mdl, [['reposo', null], ...mouth.map(m => ['boca', m.seq, 3])], process.env.FACES + '-' + id + '.ppm'); if (process.env.FACES_ONLY) continue; } }
  let made = {}; if (w.shapes) { const j = q => { const t = q.tracks.get('Jaw'), n = q.frames >> 1; return { rot: t.rot && sample(t.rot, n, true), pos: t.pos && sample(t.pos, n) }; }; made = shangFace(mdl, j(face), j(mouth[0].seq)); face = made.face; mouth = null; }
  const [xs, xa, xb, xr] = await seq(look.anim, 'Stance', 'WalkFwd_Loop', 'WalkBwd_Loop', 'RunFwd');
  const stance = own(w.stance) || theirs(xs), cloth = { ...stance, tracks: new Map([...stance.tracks].filter(([n]) => /^c_|_.rag_/i.test(n))) };
  const moves = {}; for (const m of MOVES) if (!m.who || m.who === id) { const n = [].concat(m.seq).filter(x => !(x in moves)); if (n.length) (await seq(m.from || look.anim, ...n)).forEach((x, i) => { const s = theirs(x); if (s) for (const k of [...s.tracks.keys()]) if (/^c_|_.rag_/i.test(k)) s.tracks.delete(k); moves[n[i]] = s; }); }
  /* his own guard and way up, the others' moves in and out of his own stance, and the game's own victory */
  if (w.own) { const g = n => own(w.own + n), guard = g('SHT_Block_Loop'), up = g('SHT_Getup_Back_FeetFacing');
    Object.assign(moves, { Block_Loop: guard, Block_Into: between(stance, guard, 9), Block_Out: between(guard, stance, 12), Getup_Back_FeetFacing: up });
    for (const n in moves) if (/^EndOfRound|^Getup_Back_FeetFacing_/.test(n)) delete moves[n];
    const go = (n, how) => { if (moves[n]) moves[n] = taken(moves[n], stance, how); };
    go('Stance2Duck', p => 1 - slow(p, 0.05, 0.65));
    go('Duck2Stance', p => slow(p, 0.3, 0.95)); for (const n in moves) if (/Duck_BackPunch.*Out/.test(n)) go(n, p => slow(p, 0.15, 0.7)); }
  fs.writeFileSync(path.join(d, st + '.skin.hdrig'), hdrigBytes(f, mdl, r, { calm: id === 'RAIN' || id === 'NOOBSAIBOT', stance, cloth, upright: w.upright, nod: w.nod, wrists: w.wrists, stands: w.stands, ahead: w.walk ? walked(w.walk.ahead) : own(w.ahead) || theirs(xa), back: w.walk ? walked(w.walk.back) : own(w.back) || theirs(xb), run: theirs(xr), moves, face, mouth, faces: made.faces, morphs: made.morphs, shade: shadeAll(mdl, () => false, null) }));
  if (w.nearer) { const p = path.join(d, st + '.skin.hdrig'), b = fs.readFileSync(p); nearer(b, w.nearer); fs.writeFileSync(p, b); }
  if (w.props) { const nm = id + '_STANDARD.meshset', m = propMeshset(await src.read(nm), w.props.map(([pieces, n, at]) => ({ pieces, at, mesh: readPsk(file(n + '.psk')), picture: st + '_' + n }))); fs.writeFileSync(path.join(d, nm), m.bytes);
    for (const n of new Set(w.props.map(p => p[1]))) fs.writeFileSync(path.join(d, `${st}_${n}.png`), png(open(n))); console.log(id, 'objetos', m.done.join()); }
  if (w.statue) { const { statueBytes } = await import('../ui/src/lib/mods/hdstatue.js'), { parseMeshset } = await import('../ui/src/lib/mods/formats.js'), rd = n => new Uint8Array(fs.readFileSync(path.join(d, st + n)));
    const s = statueBytes(f, parseMeshset(await src.read('SK_LOOP.meshset'))[0], rd('.skin.hdrig'), rd('.skin'), files.get(mdl.materials[r.parts[0][0].mat].image)); fs.writeFileSync(path.join(d, st + '.skin.statue'), s.bytes); console.log(id, 'muerte: puntos', s.pairs, 'huesos', s.bones, 'error', s.miss.toFixed(2), 'talla', s.size.toFixed(4)); }
  if (process.env.TRIS) { const T = [], miss = []; mdl.meshes.forEach((m, k) => { const at = new Map(), first = new Map(), key = i => [0, 1, 2].map(a => m.pos[i * 3 + a].toFixed(2)).join(); r.points.forEach((x, i) => { const [a, j] = String(x.src || '').split(':'); if (a === String(k) && j) { at.set(+j, i); first.set(key(+j), i); } });
    for (let t = 0; t < m.tm.length; t++) { const p = [0, 1, 2].map(c => { const j = m.tv[t * 3 + c]; return at.get(j) ?? first.get(key(j)); }); if (p.some(x => x === undefined)) miss.push(k); else T.push([p, [0, 1, 2].map(c => [m.tuv[t * 6 + c * 2], 1 - m.tuv[t * 6 + c * 2 + 1]]), w.mk1 ? r.parts[0].findIndex(q => q.mat === m.tm[t]) : k]); } }); console.log('  sin punto', miss.length); fs.writeFileSync(path.join(d, 'tris.json'), JSON.stringify(T)); }
  fs.writeFileSync(path.join(d, 'mod.ini'), `name=HD ${id}\ntype=skin\nhd=1\nfrom=${w.mk1 ? 'mk1' : 'apk'}\nskin=HD ${id}\ncharacter=${id}\nmodel=${st}.skin\n`);
  console.log(id, 'escala', r.scale.toFixed(3), 'verts', r.verts, 'tris', r.tris, 'fotos', files.size);
} catch (e) { console.log(id, 'FALLO', e.stack.split('\n').slice(0, 5).join(' | ')); }
