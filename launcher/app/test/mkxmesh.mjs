/* node mkxmesh.mjs <psk>...: size, bones and materials of a mesh */
import fs from 'node:fs'; import { readPsk } from '../ui/src/lib/mods/psk.js';
for(const p of process.argv.slice(2)){ const m=readPsk(new Uint8Array(fs.readFileSync(p))); const r=[0,1,2].map(i=>{let a=1e9,b=-1e9;for(let k=i;k<m.pos.length;k+=3){a=Math.min(a,m.pos[k]);b=Math.max(b,m.pos[k]);}return a.toFixed(1)+'..'+b.toFixed(1)});
 console.log(p.split(/[\\/]/).pop(),'verts',m.pos.length/3,'tris',m.tm.length,'x y z',r.join('  '),'mats',(m.materials||m.mats||[]).map(x=>x.name||x).join(','),'huesos',(m.bones||[]).length,(m.bones||[]).slice(0,6).map(b=>b.name).join(' ')); }
