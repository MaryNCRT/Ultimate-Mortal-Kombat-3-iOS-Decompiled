/* what kinds of light and colour things a package holds: node mkxlight.mjs <package>... */
import fs from 'node:fs'; import { openPackage } from '../ui/src/lib/mods/mkxpkg.js';
const D='E:/SteamLibrary/steamapps/common/MK10/Asset/',l=fs.readdirSync(D);
for(const n of process.argv.slice(2)){ const x=l.find(x=>x.toLowerCase()===n.toLowerCase()+'.xxx'); if(!x){console.log(n,'no existe');continue;}
 const f=fs.openSync(D+x,'r'); const p=await openPackage((o,n)=>{const b=Buffer.alloc(n);const k=fs.readSync(f,b,0,n,o);return new Uint8Array(b.buffer,b.byteOffset,k)}); const c={}; for(const e of p.exports) (c[e.type]??=[]).push(e.name);
 console.log('==',x,p.exports.length); for(const [k,v] of Object.entries(c)) if(/light|post|color|lut|tone|fog|environment|cube|exposure|sky|scenario|world/i.test(k)||v.some(q=>/lut|colorgrad|tonemap/i.test(q))) console.log('  ',k,v.length,v.slice(0,4).join(' ')); fs.closeSync(f);}
