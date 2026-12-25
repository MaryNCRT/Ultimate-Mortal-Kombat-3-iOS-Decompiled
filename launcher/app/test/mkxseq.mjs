import fs from 'node:fs'; import {openPackage} from '../ui/src/lib/mods/mkxpkg.js';
const D='E:/SteamLibrary/steamapps/common/MK10/Asset/',all=fs.readdirSync(D);
for (const n of process.argv.slice(2)) { const m=all.find(x=>x.toLowerCase()===n.toLowerCase()+'.xxx'); if(!m){console.log('NO',n);continue} const f=fs.openSync(D+m,'r'); const p=await openPackage((o,n)=>{const b=Buffer.alloc(n);const k=fs.readSync(f,b,0,n,o);return new Uint8Array(b.buffer,b.byteOffset,k)}); console.log('##',n,p.exports.filter(e=>e.type==='AnimSequence').map(e=>e.name).join(' ')); }
