/* an object's properties and what is left after them: <pkg> <type> <name re> */
import fs from 'node:fs'; import {openPackage,properties} from '../ui/src/lib/mods/mkxpkg.js';
const D='E:/SteamLibrary/steamapps/common/MK10/Asset/',[pkg,type,re]=process.argv.slice(2); const f=fs.openSync(D+fs.readdirSync(D).find(x=>x.toLowerCase()===pkg.toLowerCase()+'.xxx'),'r');
const p=await openPackage((o,n)=>{const b=Buffer.alloc(n);const k=fs.readSync(f,b,0,n,o);return new Uint8Array(b.buffer,b.byteOffset,k)}); console.log(Object.keys(p).join(' '));
const names=p.names||[]; console.log(names.map(n=>n.name||n).filter(n=>/prelight|occlu|vertexcol|colorvert|ambient|_AO\b/i.test(n)).join(' '));
for(const e of p.exports.filter(e=>e.type===type&&new RegExp(re,'i').test(e.name))) console.log(e.name,JSON.stringify(Object.fromEntries(Object.entries(e).filter(([k,v])=>typeof v!=='object'))));
for(const e of p.exports.filter(e=>e.type===type&&new RegExp(re,'i').test(e.name))){ const d=await p.bytes(e.at,e.size).catch(()=>p.bytes(e)); for(const s of [4,0,8]) try{const q=properties(p,d.subarray(s)); console.log(e.name,'props',Object.entries(q.props).map(([k,v])=>k+':'+(v.struct||v.type)+':'+(v.value??v.size)).join(' '),'resto',d.length-q.end-s); break;}catch(x){} }
console.log('light:',names.map(n=>n.name||n).filter(n=>/light|bake|shadow|SH[A-Z0-9]|diffuse|irrad/i.test(n)).join(' ').slice(0,3000));
