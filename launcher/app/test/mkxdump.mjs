/* an object of a package, property by property, structs and arrays of them opened: mkxdump.mjs <pkg> <type> <name re> [bytes of the rest] */
import fs from 'node:fs'; import { openPackage, properties } from '../ui/src/lib/mods/mkxpkg.js';
const D = 'E:/SteamLibrary/steamapps/common/MK10/Asset/', [pkg, type, re, more] = process.argv.slice(2);
const f = fs.openSync(D + fs.readdirSync(D).find(x => x.toLowerCase() === pkg.toLowerCase() + '.xxx'), 'r');
const p = await openPackage((o, n) => { const b = Buffer.alloc(n); const k = fs.readSync(f, b, 0, n, o); return new Uint8Array(b.buffer, b.byteOffset, k); });
const PLAIN = /^(Vector|Rotator|Color|LinearColor|Quat|Matrix|Guid|Vector2D|Vector4|Box)$/;
function show(d, q, pad) {
    for (const [k, v] of Object.entries(q.props)) {
        const b = d.subarray(v.at, v.at + v.size), dv = v.size ? new DataView(b.buffer, b.byteOffset, b.byteLength) : null; let s;
        if (v.type === 'BoolProperty') s = v.value;
        else if (v.type === 'FloatProperty') s = +dv.getFloat32(0, true).toFixed(4);
        else if (v.type === 'IntProperty') s = dv.getInt32(0, true);
        else if (v.type === 'ObjectProperty') s = p.nameOf(dv.getInt32(0, true));
        else if (v.type === 'ByteProperty' || v.type === 'NameProperty') s = v.size >= 8 ? p.names[dv.getUint32(0, true)] + (dv.getUint32(4, true) ? '_' + (dv.getUint32(4, true) - 1) : '') : b[0];
        else if (v.type === 'StructProperty') {
            try { if (PLAIN.test(v.struct)) throw 0; const i = properties(p, b); console.log(`${pad}${k} ${v.struct}`); show(b, i, pad + '  '); continue; } catch { s = v.struct + ' ' + Array.from({ length: Math.min(16, v.size >> 2) }, (_, i) => +dv.getFloat32(i * 4, true).toFixed(3)).join(' '); }
        } else if (v.type === 'ArrayProperty') {
            const n = dv.getInt32(0, true); let at = 4, ok = 0;
            console.log(`${pad}${k} [${n}] ${v.size} bytes`);
            try { for (; n && ok < n && ok < 40; ok++) { const i = properties(p, b.subarray(at)); if (!Object.keys(i.props).length) throw 0; console.log(`${pad}  - ${ok}`); show(b.subarray(at), i, pad + '    '); at += i.end; } } catch { }
            if (ok) continue;
            const e = n ? (v.size - 4) / n : 0;
            if (e === 8) s = Array.from({ length: Math.min(n, 60) }, (_, i) => p.names[dv.getUint32(4 + i * 8, true)]).join(',');
            else s = `cada uno ${e}: ` + Array.from({ length: Math.min(24, (v.size - 4) >> 2) }, (_, i) => { const w = dv.getInt32(4 + i * 4, true); return Math.abs(w) < 1e5 ? w : +dv.getFloat32(4 + i * 4, true).toFixed(3); }).join(' ');
        } else s = v.type;
        console.log(`${pad}${k} = ${s}`);
    }
}
for (const e of p.exports.filter(e => e.type === type && new RegExp(re, 'i').test(e.name))) {
    const d = await p.bytes(e.at, e.size); console.log(`## ${e.type} ${e.name} ${e.size}`);
    for (const s of [4, 0, 8, 12]) try { const q = properties(p, d.subarray(s)); show(d.subarray(s), q, '  '); console.log('  rest', d.length - s - q.end); if (more) console.log(Buffer.from(d.subarray(s + q.end, s + q.end + +more)).toString('latin1').replace(/[^\x20-\x7e]+/g, '·')); break; } catch { }
}
