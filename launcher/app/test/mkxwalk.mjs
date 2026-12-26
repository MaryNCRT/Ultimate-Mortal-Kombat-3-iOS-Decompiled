/* where head and hips go in a character's sequences, on his own bones: mkxwalk.mjs <ID> <sequence>... */
import fs from 'node:fs'; import path from 'node:path'; import { openPackage, properties } from '../ui/src/lib/mods/mkxpkg.js'; import { readSequence, sample } from '../ui/src/lib/mods/mkxanim.js'; import { readPsk, chain } from '../ui/src/lib/mods/psk.js'; import { LOOKS } from '../ui/src/lib/mods/mkxlooks.js';
const D = 'E:/SteamLibrary/steamapps/common/MK10/Asset/', X = 'D:/MK3 PROJECT/WORK/claude-tests/mkx/exp/', [id, ...names] = process.argv.slice(2), look = LOOKS[id];
const dir = fs.readdirSync(X).find(x => x.toLowerCase() === look.pkg.toLowerCase()), n = look.pkg.replace(/^char_/i, '').toLowerCase() + '.psk';
const m = readPsk(new Uint8Array(fs.readFileSync(X + dir + '/' + fs.readdirSync(X + dir, { recursive: true }).map(String).find(x => path.basename(x).toLowerCase() === n))));
const f = fs.openSync(D + fs.readdirSync(D).find(x => x.toLowerCase() === look.anim.toLowerCase() + '.xxx'), 'r');
const p = await openPackage((o, k) => { const b = Buffer.alloc(k); const g = fs.readSync(f, b, 0, k, o); return new Uint8Array(b.buffer, b.byteOffset, g); });
if (!names.length) console.log(p.exports.filter(e => e.type === 'AnimSequence' && /walk|stance|run|idle/i.test(e.name)).map(e => `${e.name}:${e.size}`).join(' '));
for (const nm of names) for (const e of p.exports.filter(e => e.type === 'AnimSequence' && e.name === nm)) {
    const d = await p.bytes(e.at, e.size), q = properties(p, d).props; const s = await readSequence(p, e);
    console.log(`## ${id} ${nm} de ${p.exports[e.outer - 1]?.name} frames ${s.frames} largo ${s.length} pistas ${s.tracks.size} props ${Object.entries(q).map(([k, v]) => k + (v.value !== undefined ? '=' + v.value : '')).join(' ')}`);
    const miss = m.bones.filter(b => ![...s.tracks.keys()].some(k => k.toLowerCase() === b.name.toLowerCase()) && /spine|neck|^head$|hips|shoulder|arm$|leg$|foot/i.test(b.name)).map(b => b.name); if (miss.length) console.log('sin pista', miss.join(' '));
    for (const g of [0, Math.floor(s.frames / 4), Math.floor(s.frames / 2), s.frames - 1]) {
        const l = m.bones.map(b => ({ parent: b.parent, q: b.q, t: b.t }));
        for (const [k, t] of s.tracks) { const i = m.bones.findIndex(b => b.name.toLowerCase() === k.toLowerCase()); if (i < 0) continue; if (t.rot) { const r = sample(t.rot, g, true); l[i].q = [r[0], -r[1], r[2], r[3]]; } if (t.pos) { const r = sample(t.pos, g); l[i].t = [r[0], -r[1], r[2]]; } }
        const w = chain(l), at = k => w[m.bones.findIndex(b => b.name === k)].slice(12, 15).map(x => +x.toFixed(0)); console.log(g, ...['Hips', 'Spine3', 'Neck', 'Head', 'LeftFoot', 'RightFoot', 'LeftHand', 'RightHand'].map(k => k + ' ' + at(k).join(',')));
    }
}
