/* how a sequence uses the hair: mkxhair.mjs <pkg> <psk> SEQ... : frames, seconds, and how far each hair bone turns and goes */
import fs from 'node:fs'; import { openPackage } from '../ui/src/lib/mods/mkxpkg.js'; import { readSequence } from '../ui/src/lib/mods/mkxanim.js';
const D = 'E:/SteamLibrary/steamapps/common/MK10/Asset/', all = fs.readdirSync(D), [,, pkg, ...seqs] = process.argv;
const f = fs.openSync(D + all.find(x => x.toLowerCase() === pkg.toLowerCase() + '.xxx'), 'r');
const p = await openPackage((o, n) => { const b = Buffer.alloc(n), k = fs.readSync(f, b, 0, n, o); return new Uint8Array(b.buffer, b.byteOffset, k); });
for (const s of seqs) {
    const e = p.exports.find(e => e.type === 'AnimSequence' && e.name.toLowerCase() === s.toLowerCase()); if (!e) { console.log(s, 'none'); continue; }
    const q = await readSequence(p, e), hair = [...q.tracks].filter(([n]) => /hair/i.test(n));
    const turn = hair.map(([, t]) => t.rot ? Math.max(...t.rot.map(k => 2 * Math.acos(Math.min(1, Math.abs(k[1].reduce((a, x, i) => a + x * t.rot[0][1][i], 0)))) * 57.3)) : 0);
    const go = hair.map(([, t]) => t.pos ? Math.max(...t.pos.map(k => Math.hypot(...k[1].map((x, i) => x - t.pos[0][1][i])))) : 0);
    console.log(s, q.frames, 'frames', q.length?.toFixed(2), 's; hair bones', hair.length, 'turn', turn.map(x => x.toFixed(0)).join(' '), '| go', go.map(x => x.toFixed(0)).join(' '));
}
