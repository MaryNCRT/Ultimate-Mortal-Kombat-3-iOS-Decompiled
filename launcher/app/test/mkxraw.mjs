/* un .skin convertido con su .hdrig a triangulos sueltos, para dibujarlo fuera del juego: node mkxraw.mjs <carpeta HD X> <salida> */
import fs from 'node:fs'; import path from 'node:path'; import { parseSkin } from '../ui/src/lib/mods/formats.js';
const [,, dir, out]=process.argv, g=e=>path.join(dir,fs.readdirSync(dir).find(n=>n.endsWith(e)));
const s=parseSkin(new Uint8Array(fs.readFileSync(g('.skin'))))[0]; console.log(Object.fromEntries(Object.entries(s).map(([k,v])=>[k,v&&v.length||v])));
const h=fs.readFileSync(g('.hdrig')), nb=h.readUInt32LE(4), at=24+nb*68; const o=[];
const T=s.tris||s.idx||s.tri, U=s.triUv; for(let i=0;i<T.length;i++){const v=at+T[i]*36; o.push(h.readFloatLE(v),h.readFloatLE(v+4),h.readFloatLE(v+8),U[i*2],U[i*2+1]);}
fs.writeFileSync(out,Buffer.from(new Float32Array(o).buffer));
