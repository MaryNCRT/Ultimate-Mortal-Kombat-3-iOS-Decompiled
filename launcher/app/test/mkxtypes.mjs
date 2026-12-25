/* what a package of Mortal Kombat X holds, by type: mkxtypes.mjs <pkg> [type re] */
import fs from 'node:fs'; import { openPackage } from '../ui/src/lib/mods/mkxpkg.js';
const D = 'E:/SteamLibrary/steamapps/common/MK10/Asset/', [pkg, re] = process.argv.slice(2);
const f = fs.openSync(D + fs.readdirSync(D).find(x => x.toLowerCase() === pkg.toLowerCase() + '.xxx'), 'r');
const p = await openPackage((o, n) => { const b = Buffer.alloc(n); const k = fs.readSync(f, b, 0, n, o); return new Uint8Array(b.buffer, b.byteOffset, k); });
const by = {};
for (const e of p.exports) (by[e.type] ||= []).push(`${e.name}:${e.size}`);
for (const [t, n] of Object.entries(by)) if (re ? new RegExp(re, 'i').test(t) : 1) console.log(t, n.length, re ? n.slice(0, 40).join(' ') : n.slice(0, 2).join(' '));
