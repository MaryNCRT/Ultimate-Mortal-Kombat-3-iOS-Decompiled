/* node mkxhas.mjs <package> <regexp>: the things of that name */
import fs from 'node:fs'; import { openPackage } from '../ui/src/lib/mods/mkxpkg.js';
const D='E:/SteamLibrary/steamapps/common/MK10/Asset/',[n,re]=process.argv.slice(2); const f=fs.openSync(D+fs.readdirSync(D).find(x=>x.toLowerCase()===n.toLowerCase()+'.xxx'),'r');
const p=await openPackage((o,n)=>{const b=Buffer.alloc(n);const k=fs.readSync(f,b,0,n,o);return new Uint8Array(b.buffer,b.byteOffset,k)}); for(const e of p.exports) if(new RegExp(re,'i').test(e.name)) console.log(e.type,e.name,e.size,'en',p.exports[e.outer-1]?.name);
