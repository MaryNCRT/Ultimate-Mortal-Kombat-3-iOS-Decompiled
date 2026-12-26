/* A fighter's HD mod from Mortal Kombat 11's: node test/mk11try.mjs <res> <read> <mods> [ID]
 * <read> is what tools/hdmodels/mk11 took out of the player's own game: the
 * mesh (its bones that game's), sequences, faces, pictures.
 *
 * THIS GAME'S OWN SETTINGS ARE ALL HERE. What is put right for Mortal Kombat
 * 11 is put right in this file (and its readers), so nothing of it reaches the
 * models of Mortal Kombat X (mkxtry.mjs), Mobile or 1 (mkmtry.mjs). */
import fs from 'node:fs'; import path from 'node:path'; import zlib from 'node:zlib';
import { loadFighter } from '../ui/src/lib/mods/assets.js'; import { readModel, boneMapStart, buildSkin, bonesText, matsText } from '../ui/src/lib/mods/modelin.js';
import { hdrigBytes, MOVES, FACES } from '../ui/src/lib/mods/hdrig.js'; import { clothText } from '../ui/src/lib/mods/hdcloth.js'; import { litText } from '../ui/src/lib/mods/hdlight.js'; import { shadeAll } from '../ui/src/lib/mods/hdshade.js';
import { openPackage } from '../ui/src/lib/mods/mkxpkg.js'; import { readSequence } from '../ui/src/lib/mods/mkxanim.js'; import { tgaPixels } from '../ui/src/lib/mods/image.js';

const [,, res, read, mods, ID = 'SHEEVA'] = process.argv, ST = 'HD_' + ID, d = path.join(mods, 'HD ' + ID);
const MKX = process.env.MKX || 'E:/SteamLibrary/steamapps/common/MK10/Asset/';

/* what each material says of light: roughness, specularity, metallic and
 * subsurface, each where its sheet's blue is 0 and where it is 255. That
 * game's sheets say how rough every point is, so the two ends are the smooth
 * and the rough one */
const LIT = {
    Suit: [0.3, 0.95, 0.35, 0.12, 0, 0, 0.15, 0.15, 0], Cloth: [0.35, 1, 0.3, 0.1, 0, 0, 0.25, 0.25, 0], Metal: [0.15, 0.85, 1, 0.6, 0.9, 0.9, 0, 0, 0],
    Skin: [0.25, 0.85, 0.45, 0.15, 0, 0, 1, 1, 0], Face: [0.25, 0.85, 0.45, 0.15, 0, 0, 1, 1, 0], Eyes: [0.4, 0.1, 0.25, 1, 0, 0, 0.5, 1, 1], Mouth: [0.3, 0.3, 0.5, 0.5, 0, 0, 0.6, 0.6, 0],
    Hair: [0.55, 0.55, 0.2, 0.2, 0, 0, 0, 0, 2], Horns: [0.2, 0.8, 0.7, 0.3, 0.2, 0.2, 0.1, 0.1, 0],
};
/* that game's stance is upright and this one's bent: 1.04 stands as tall as the original in both */
const SIZE = 1.04;
const PICTURE = { Suit: 'SKIN', Cloth: 'SKIN', Metal: 'SKIN', Skin: 'SKIN', Face: 'FACE', Eyes: 'EYES', Mouth: 'EYES', Hair: 'HAIR', Horns: 'HORNS' };

/* its two pairs of arms on UMK3's: the lower pair has no names there */
const LOW = { Left: 34, Right: 44 }, UP = { Left: '.L', Right: '.R' }, lines = [];
for (const s of ['Left', 'Right']) {
    const b = LOW[s], u = UP[s], f = n => `finger${n}`;
    lines.push(`${s}LowerForeArm_helper = forearm${u} follow`, `${s}FingerBase = hand${u} follow`);
    lines.push(`${s}LowShoulder = bone_${b}`, `${s}LowArm = bone_${b + 1}`, `${s}LowForeArm = bone_${b + 2}`, `${s}LowHand = bone_${b + 3}`);
    for (const x of ['ArmRoll', 'ArmRoll_helper', 'ArmBicep_helper', 'Deltoid_helper']) lines.push(`${s}Low${x} = bone_${b + 1} follow`);
    for (const x of ['ForeArmRoll', 'ForeArm_helper', 'LowerForeArm_helper', 'Elbow_helper', 'ElbowPoint_helper', 'UpperForeArm_helper']) lines.push(`${s}Low${x} = bone_${b + 2} follow`);
    for (const x of ['FingerBase', 'InHandRing', 'InHandPinky']) lines.push(`${s}Low${x} = bone_${b + 3} follow`, `${s}${x} = hand${u} follow`);
    for (const [n, k, at] of [['Thumb', 1, 4], ['Index', 2, 6], ['Middle', 3, 8], ['Ring', 3, 8], ['Pinky', 3, 8]])
        for (const j of [1, 2, 3]) {
            const own = n !== 'Ring' && n !== 'Pinky' && j < 3 ? '' : ' follow', g = Math.min(j, 2);
            lines.push(`${s}Hand${n}${j} = ${f(k)}_${g}${u}${own}`, `${s}LowHand${n}${j} = bone_${b + at + g - 1}${own}`);
        }
}
const MAP = `# Mortal Kombat 11\n[bones]\n${[...new Set(lines)].filter((l, i, a) => a.findIndex(x => x.split(' = ')[0] === l.split(' = ')[0]) === i).join('\n')}\n[options]\nkeep = on\n`;

const src = { files: fs.readdirSync(res).concat(['Textures', 'framelists'].flatMap(q => fs.readdirSync(path.join(res, q)).map(n => q + '/' + n))), read: async p => { try { return new Uint8Array(fs.readFileSync(path.join(res, p))); } catch { return null; } } };
const file = n => new Uint8Array(fs.readFileSync(path.join(read, n)));
function png(p) {
    const raw = Buffer.alloc(p.h * (p.w * 4 + 1)); for (let y = 0; y < p.h; y++) Buffer.from(p.data.buffer, p.data.byteOffset + y * p.w * 4, p.w * 4).copy(raw, y * (p.w * 4 + 1) + 1);
    const ch = (t, b0) => { const b = Buffer.alloc(12 + b0.length); b.writeUInt32BE(b0.length, 0); b.write(t, 4); b0.copy(b, 8); b.writeUInt32BE(zlib.crc32(b.subarray(4, 8 + b0.length)) >>> 0, 8 + b0.length); return b; };
    const h = Buffer.alloc(13); h.writeUInt32BE(p.w, 0); h.writeUInt32BE(p.h, 4); h[8] = 8; h[9] = 6;
    return Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), ch('IHDR', h), ch('IDAT', zlib.deflateSync(raw, { level: 1 })), ch('IEND', Buffer.alloc(0))]);
}

const mdl = await readModel({ name: 'mesh.psk', bytes: file(ID + '.psk'), beside: { 'mesh.bones.txt': new TextEncoder().encode(MAP) } });
const HEAD = mdl.bones.findIndex(b => b.name === 'Head'), WAY = 10;
/* its faces: a bone that holds nothing for each, WAY from its place when the
 * face is all there (hd_rig.c, "MRPH") */
const morphs = []; {
    const b = file('face.bin'), v = new DataView(b.buffer, b.byteOffset, b.byteLength); let o = 4;
    for (let n = v.getUint32(0, true); n--;) {
        const name = Buffer.from(b.subarray(o, o + 16)).toString('latin1').split('\0')[0], c = v.getUint32(o + 16, true), move = new Map(); o += 20;
        for (let i = 0; i < c; i++, o += 16) move.set(v.getUint32(o, true), [4, 8, 12].map(k => v.getFloat32(o + k, true)));
        morphs.push({ name, bone: 'Morph_' + name, unit: WAY, move }); mdl.bones.push({ name: 'Morph_' + name, parent: HEAD, q: [0, 0, 0, 1], t: [0, 0, 0], rest: [...mdl.bones[HEAD].rest] });
    }
}
const jaw = JSON.parse(fs.readFileSync(path.join(read, 'jaw.json'), 'utf8'));
/* a face as a sequence: keys of how much there is of each. All are named in
 * every one: hd_rig.c mixes only what the resting face has too */
const face = (name, frames, length, how) => ({ name, frames, length, tracks: new Map([...morphs.map(m => [m.name, how[m.name] || [[0, 0]]]).map(([n, k]) => ['Morph_' + n, { pos: k.map(([at, x]) => [at, [x * WAY, 0, 0]]) }]),
    ['Jaw', { rot: [[0, jaw[name in jaw ? name : 'rest'].q]], pos: [[0, jaw[name in jaw ? name : 'rest'].t]] }]]) });
const shut = at => [[at - 5, 0], [at - 1, 1], [at + 2, 1], [at + 9, 0]];
/* six seconds and a bit: at rest, and a blink now and then, once two */
const resting = face('rest', 400, 399 / 60, { rest: [[0, 1]], blink: [[0, 0], ...shut(70), ...shut(210), ...shut(232), ...shut(345), [399, 0]] });
const faces = {}; for (const n of Object.keys(FACES)) if (morphs.some(m => m.name === n)) faces[n] = face(n, 3, 2 / 60, { [n]: [[0, 1]] });

const pics = new Map(), pic = n => { if (!pics.has(n)) pics.set(n, tgaPixels(file(n + '.tga'))); return pics.get(n); };
const flat = p => ({ w: p.w, h: p.h, data: p.data.map((x, i) => (i % 4 === 3 ? 255 : x)) }), plain = { w: 8, h: 8, data: new Uint8ClampedArray(256).map((_, i) => [128, 128, 255, 255][i % 4]) };
const whole = new Map(['SKIN', 'FACE', 'EYES', 'HORNS'].map(n => [n, flat(pic(n))]));
for (const m of mdl.materials) {
    const n = PICTURE[m.name], hair = m.name === 'Hair', sheet = fs.existsSync(path.join(read, n + '_sheet.tga')) ? pic(n + '_sheet') : plain;
    m.image = hair ? pic(n) : whole.get(n); m.alpha = hair; m.lit = { colour: hair ? { ...pic(n), tag: 'lit' } : m.image, sheet, numbers: LIT[m.name] };
}

const f = await loadFighter(src, { id: ID, file: ID + '_STANDARD' }), map = boneMapStart(f, mdl) || {}; if (map.unused?.length) console.log('sin usar', map.unused.join());
const r = buildSkin(f, mdl, { keep: true, joints: map.joints, turns: map.turns, size: +process.env.SIZE || SIZE, apart: true, blockOf: mdl.materials.map(() => 0) });
fs.mkdirSync(d, { recursive: true });
const files = new Map(), put = p => { if (!files.has(p)) { const n = `${ST}_M${files.size + 1}.png`; files.set(p, n); fs.writeFileSync(path.join(d, n), png(p)); } return files.get(p); };
fs.writeFileSync(path.join(d, ST + '.skin.mats'), matsText(r.parts, mdl, i => put(mdl.materials[i].image))); fs.writeFileSync(path.join(d, ST + '.skin.lit'), litText(r.parts, mdl, put));
fs.writeFileSync(path.join(d, ST + '.skin'), r.bytes); if (r.bones) fs.writeFileSync(path.join(d, ST + '.skin.bones'), bonesText(r.bones));

/* its other colours (hd_tints.c), made with the sheet */
for (const [p, n] of files) if (p === whole.get('SKIN') && fs.existsSync(path.join(read, 'SKIN.tints'))) {
    const z = n.replace('.png', '_ZONES.png'); fs.copyFileSync(path.join(read, 'SKIN_zones.png'), path.join(d, z));
    fs.writeFileSync(path.join(d, n + '.tints'), fs.readFileSync(path.join(read, 'SKIN.tints'), 'utf8').replace('ZONES', z));
}

const own = JSON.parse(fs.readFileSync(path.join(read, 'seq.json'), 'utf8')), S = n => { const s = own[n]; return s ? { ...s, tracks: new Map(Object.entries(s.tracks)) } : null; };
const shared = async (pkg, names) => { const all = fs.readdirSync(MKX), h = fs.openSync(MKX + all.find(x => x.toLowerCase() === pkg.toLowerCase() + '.xxx'), 'r'), p = await openPackage((o, n) => { const b = Buffer.alloc(n), k = fs.readSync(h, b, 0, n, o); return new Uint8Array(b.buffer, b.byteOffset, k); }), out = [];
    for (const a of names) { const e = p.exports.find(x => x.type === 'AnimSequence' && x.name.toLowerCase() === a.toLowerCase()); out.push(e ? await readSequence(p, e) : null); } return out; };
const moves = {}; for (const m of MOVES) if (!m.who || m.who === ID) { const n = [].concat(m.seq).filter(x => !(x in moves)); if (m.from) { if (fs.existsSync(MKX) && n.length) (await shared(m.from, n)).forEach((x, i) => { moves[n[i]] = x; }); } else for (const x of n) moves[x] = S(x); }
const t0 = Date.now(), shade = shadeAll(mdl, k => mdl.materials[k].alpha, null); console.log('sombra', Date.now() - t0, 'ms');
fs.writeFileSync(path.join(d, ST + '.skin.hdrig'), hdrigBytes(f, mdl, r, { stance: S('Stance'), face: resting, ahead: S('WalkFwd_Loop'), back: S('WalkBwd_Loop'), run: S('RunFwd'), moves, faces, morphs, shade }));

/* her skirt, before and behind: that game's own cloth is in a newer form of
 * Havok's than this reads, so it is a net laid on the bones it moves, with
 * the numbers Mortal Kombat X gives such a cloth */
{
    const M = r.toGame, unit = r.scale * Math.cbrt(Math.abs(M[0] * (M[5] * M[10] - M[6] * M[9]) - M[1] * (M[4] * M[10] - M[6] * M[8]) + M[2] * (M[4] * M[9] - M[5] * M[8]))), at = new Map(mdl.bones.map((b, i) => [b.name, i])), T = n => mdl.bones[at.get(n)].rest.slice(12, 15);
    const net = (cols, rows) => {
        const verts = [], tris = [], moves = [], w = rows + 1;
        cols.forEach((c, i) => { for (let k = 0; k <= rows; k++) {
            const n = `C_${c}Joint${Math.min(k, rows - 1)}`, a = T(n), up = T(`C_${c}Joint${rows - 2}`), p = k < rows ? a : a.map((x, q) => x * 2 - up[q]);
            verts.push({ p, fixed: k === 0, radius: 1.2, bend: 0.25, on: [[k ? n : 'Hips', 1]] }); if (k < rows) moves.push(n);
            if (i && k) { const v = i * w + k; tris.push([v - w - 1, v - 1, v - w], [v - w, v - 1, v]); } } });
        const all = verts.map((_, i) => i).filter(i => i % w), caps = ['Left', 'Right'].flatMap(s => [[s + 'UpLeg', s + 'Leg', 9, 7], [s + 'Leg', s + 'Foot', 6.5, 5]].map(([b, e, ra, rb]) => ({ bone: b, a: T(b), b: T(e), ra, rb, whom: all })));
        /* and one between her legs, from the hips: her skirt before stays before, and behind behind */
        const mid = T('Hips'); caps.push({ bone: 'Hips', a: mid, b: [mid[0], mid[1] - 42, mid[2]], ra: 8, rb: 8, whom: all });
        return [{ name: 'normal', gravity: -980, damping: 0.1, friction: 0.5, stiff: 0.95, verts, tris, caps, moves }];
    };
    const t = clothText(mdl, { Front_CLOTH: net(['Left1Lrag', 'CenterLrag', 'Right1Lrag'], 5), Back_CLOTH: net(['Left3Brag', 'Left2Brag', 'Left1Brag', 'CenterBrag', 'Right1Brag', 'Right2Brag', 'Right3Brag'], 3) }, unit); if (t) fs.writeFileSync(path.join(d, ST + '.skin.cloth'), t);
}
fs.writeFileSync(path.join(d, 'mod.ini'), `name=HD ${ID}\ntype=skin\nhd=1\nfrom=mk11\nskin=HD ${ID}\ncharacter=${ID}\nmodel=${ST}.skin\n`);
const headY = i => mdl.bones[i].rest.slice(12, 15); console.log('cabeza', headY(HEAD), 'pie', headY(mdl.bones.findIndex(b => b.name === 'LeftFoot')));
console.log(ID, 'escala', r.scale.toFixed(3), 'auto', r.auto, 'verts', r.verts, 'tris', r.tris, 'imagenes', files.size, 'huesos', mdl.bones.length, 'casados', r.matched);
