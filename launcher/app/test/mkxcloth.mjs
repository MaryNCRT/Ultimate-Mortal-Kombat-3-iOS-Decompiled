/* the cloth of a character's package, as hdcloth.js reads it: mkxcloth.mjs <pkg>... */
import fs from 'node:fs'; import { openPackage } from '../ui/src/lib/mods/mkxpkg.js'; import { clothsOf } from '../ui/src/lib/mods/hdcloth.js';
const D = 'E:/SteamLibrary/steamapps/common/MK10/Asset/', all = fs.readdirSync(D);
for (const pkg of process.argv.slice(2)) {
    const f = fs.openSync(D + all.find(x => x.toLowerCase() === pkg.toLowerCase() + '.xxx'), 'r');
    const p = await openPackage((o, n) => { const b = Buffer.alloc(n), k = fs.readSync(f, b, 0, n, o); return new Uint8Array(b.buffer, b.byteOffset, k); });
    for (const [n, sims] of Object.entries(await clothsOf(p))) {
        if (!sims.length) console.log(pkg, n, 'NOT READ');
        for (const s of sims) console.log(pkg, n, `verts ${s.verts.length} fixed ${s.verts.filter(v => v.fixed).length} tris ${s.tris.length} g ${s.gravity.toFixed(0)} damp ${s.damping.toFixed(2)} fric ${s.friction.toFixed(2)} stiff ${s.stiff.toFixed(3)} r ${Math.min(...s.verts.map(v => v.radius)).toFixed(1)}-${Math.max(...s.verts.map(v => v.radius)).toFixed(1)} bend ${Math.min(...s.verts.map(v => v.bend)).toFixed(2)}-${Math.max(...s.verts.map(v => v.bend)).toFixed(2)} caps ${s.caps.map(c => c.bone + ':' + c.ra.toFixed(0) + '/' + c.rb.toFixed(0) + (c.whom ? 'x' + c.whom.length : '')).join(' ')} moves ${s.moves.join(' ')}`);
    }
}
