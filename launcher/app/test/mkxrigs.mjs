/* the stages' lights made outside the window: node test/mkxrigs.mjs <Asset> <mods> */
import fs from 'node:fs'; import path from 'node:path';
import { openPackage } from '../ui/src/lib/mods/mkxpkg.js'; import { MOONLIT, STAGES, rigBytes } from '../ui/src/lib/mods/hdlight.js'; import { fxBytes } from '../ui/src/lib/mods/hdfx.js';
const [,, D, mods] = process.argv, d = path.join(mods, 'MKX LIGHTING'), made = new Map();
const open = async n => { const f = fs.openSync(path.join(D, n + '.xxx'), 'r'); return openPackage((o, n) => { const b = Buffer.alloc(n), k = fs.readSync(f, b, 0, n, o); return new Uint8Array(b.buffer, b.byteOffset, k); }); };
fs.mkdirSync(d, { recursive: true });
for (const [id, s] of Object.entries(STAGES)) {
    const t = Date.now(), key = s + (MOONLIT[id] || "");
    if (!made.has(key)) { made.set(key, await rigBytes(await open('BGND_' + s), await open(`BGND_${s}_MapAssets`), MOONLIT[id] && await open("BGND_" + MOONLIT[id]))); const b = made.get(key); console.log(s, b ? `${b[8]} lights, x${new DataView(b.buffer).getFloat32(12, true).toFixed(2)}` : 'NOTHING', Date.now() - t, 'ms'); }
    if (made.get(key)) fs.writeFileSync(path.join(d, `MKX_${id}.rig`), made.get(key));
}
const fx = await fxBytes(open); console.log('fx', fx && fx.length); if (fx) fs.writeFileSync(path.join(d, 'MKX_FX.fx'), fx);
fs.writeFileSync(path.join(d, 'mod.ini'), 'name=MKX LIGHTING\n');
