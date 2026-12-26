/* the names and lengths of a package's animations: mkxseqs.mjs <pkg> [pattern] */
import fs from 'node:fs'; import { openPackage } from '../ui/src/lib/mods/mkxpkg.js';
const D = 'E:/SteamLibrary/steamapps/common/MK10/Asset/', all = fs.readdirSync(D), [,, pkg, re = '.'] = process.argv;
const f = fs.openSync(D + all.find(x => x.toLowerCase() === pkg.toLowerCase() + '.xxx'), 'r');
const p = await openPackage((o, n) => { const b = Buffer.alloc(n), k = fs.readSync(f, b, 0, n, o); return new Uint8Array(b.buffer, b.byteOffset, k); });
console.log(p.exports.filter(e => /AnimSequence/.test(e.type) && new RegExp(re, 'i').test(e.name)).map(e => e.name).join(' '));
