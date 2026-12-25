/* a particle system of Mortal Kombat X, module by module: mkxfx.mjs <pkg> <system> */
import fs from 'node:fs'; import { openPackage, properties } from '../ui/src/lib/mods/mkxpkg.js';
const D = 'E:/SteamLibrary/steamapps/common/MK10/Asset/', [pkg, sys] = process.argv.slice(2);
const f = fs.openSync(D + fs.readdirSync(D).find(x => x.toLowerCase() === pkg.toLowerCase() + '.xxx'), 'r');
const p = await openPackage((o, n) => { const b = Buffer.alloc(n); const k = fs.readSync(f, b, 0, n, o); return new Uint8Array(b.buffer, b.byteOffset, k); });
const seen = new Set();
function show(d, q, pad, refs) {
    for (const [k, v] of Object.entries(q.props)) {
        if (/Editor|Peak|LOD(Valid|Dist)|b3DDraw|CurveOffset/i.test(k)) continue;
        const b = d.subarray(v.at, v.at + v.size), dv = v.size ? new DataView(b.buffer, b.byteOffset, b.byteLength) : null;
        let s;
        if (v.type === 'BoolProperty') s = v.value;
        else if (v.type === 'FloatProperty') s = +dv.getFloat32(0, true).toFixed(4);
        else if (v.type === 'IntProperty') s = dv.getInt32(0, true);
        else if (v.type === 'ObjectProperty') { const r = dv.getInt32(0, true); s = p.nameOf(r); if (r > 0) refs.push(r); }
        else if (v.type === 'ByteProperty' || v.type === 'NameProperty') s = v.size >= 4 ? p.names[dv.getUint32(0, true)] : b[0];
        else if (v.type === 'ArrayProperty') {
            const n = dv.getInt32(0, true), e = n ? (v.size - 4) / n : 0;
            if (e === 4) { const w = Array.from({ length: n }, (_, i) => dv.getInt32(4 + i * 4, true)); if (w.every(r => r > 0 && r <= p.exports.length)) { refs.push(...w); s = w.map(r => p.nameOf(r)).join(','); } else s = Array.from({ length: Math.min(n, 64) }, (_, i) => +dv.getFloat32(4 + i * 4, true).toFixed(3)).join(' '); }
            else s = `[${n}] ${e}`;
        } else if (v.type === 'StructProperty' && /RawDist|InterpCurve|Dist/.test(v.struct || '')) { try { console.log(pad + k + ' ' + v.struct); show(b, properties(p, b), pad + '    ', refs); continue; } catch { s = '?'; } }
        else if (v.type === 'StructProperty') s = v.struct + ' ' + Array.from({ length: Math.min(4, v.size >> 2) }, (_, i) => +dv.getFloat32(i * 4, true).toFixed(3)).join(' ');
        else s = v.type;
        console.log(pad + k + ' = ' + s);
    }
}
async function walk(i, pad) {
    const e = p.exports[i - 1];
    if (seen.has(i) || !/Particle|Distribution/.test(e.type)) return;
    seen.add(i); console.log(`${pad}## ${e.type} ${e.name}`);
    const d = await p.bytes(e.at, e.size), refs = [];
    for (const s of [4, 0, 8, 12]) try { show(d.subarray(s), properties(p, d.subarray(s)), pad + '  ', refs); break; } catch {}
    for (const r of refs) await walk(r, pad + '  ');
}
for (let i = 0; i < p.exports.length; i++) if (p.exports[i].type === 'ParticleSystem' && p.exports[i].name === sys) await walk(i + 1, '');
