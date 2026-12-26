/* mkxlen.mjs <pkg> SEQ...: how long each is, and its hips' height and way every tenth of it */
import fs from 'node:fs'; import { openPackage } from '../ui/src/lib/mods/mkxpkg.js'; import { readSequence } from '../ui/src/lib/mods/mkxanim.js';
const D = 'E:/SteamLibrary/steamapps/common/MK10/Asset/', [,, pkg, ...seqs] = process.argv;
const f = fs.openSync(D + fs.readdirSync(D).find(x => x.toLowerCase() === pkg.toLowerCase() + '.xxx'), 'r');
const p = await openPackage((o, n) => { const b = Buffer.alloc(n), k = fs.readSync(f, b, 0, n, o); return new Uint8Array(b.buffer, b.byteOffset, k); });
for (const s of seqs) { const e = p.exports.find(e => e.type === 'AnimSequence' && e.name.toLowerCase() === s.toLowerCase()); if (!e) { console.log(s, 'none'); continue; }
    const q = await readSequence(p, e), t = [...q.tracks].find(([n]) => /^hips$/i.test(n))?.[1];
    console.log(s, q.frames, 'frames', q.length?.toFixed(2), 's', t?.pos ? Array.from({ length: 11 }, (_, i) => { const k = t.pos.reduce((a, x) => (x[0] <= i / 10 * (q.frames - 1) ? x : a)); return k[1].map(x => x.toFixed(0)).join('/'); }).join(' ') : ''); }
