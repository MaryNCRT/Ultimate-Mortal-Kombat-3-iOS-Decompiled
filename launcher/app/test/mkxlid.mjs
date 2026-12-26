/* do a converted fighter's lids move? <psk> <hdrig>: vertices hung on lid bones, and how far they go in the face clip */
import fs from 'node:fs'; import {readPsk} from '../ui/src/lib/mods/psk.js';
const m=readPsk(new Uint8Array(fs.readFileSync(process.argv[2]))),h=fs.readFileSync(process.argv[3]); const nb=h.readUInt32LE(4),nv=h.readUInt32LE(8),nc=h.readUInt32LE(12);
let o=24+nb*68; const w=new Map(); for(let v=0;v<nv;v++,o+=36) for(let j=0;j<4;j++){const b=h.readUInt16LE(o+12+j*2); if(b!==0xffff) w.set(b,[...(w.get(b)||[0,0]).slice(0,1),(w.get(b)||[0,0])[1]].map((x,i)=>x+(i?h.readFloatLE(o+20+j*4):1)));}
for(let c=0;c<nc;c++){ const k=h.readUInt32LE(o),f=h.readUInt32LE(o+4),n=h.readUInt32LE(o+8),fps=h.readFloatLE(o+12),bs=o+16,ds=bs+n*4; if(k===1){ console.log('cara',f,'fotogramas',fps.toFixed(1),'fps, huesos',n);
 for(const nm of ['LeftUpperEyelid','RightUpperEyelid','LeftLowerEyelid','LeftInUpperEyelid','LeftOutUpperEyelid','Jaw']){ const i=m.bones.findIndex(b=>b.name===nm); let j=-1; for(let q=0;q<n;q++) if(h.readUInt32LE(bs+q*4)===i) j=q; if(j<0){console.log(nm,'NO ESTA');continue;}
  const q=t=>[0,1,2,3].map(z=>h.readFloatLE(ds+(t*n+j)*28+z*4)),a=q(0); const v=[]; for(let t=0;t<f;t+=1) v.push(2*Math.acos(Math.min(1,Math.abs(q(t).reduce((s,x,z)=>s+x*a[z],0))))*57.3); const pk=v.indexOf(Math.max(...v)); console.log(nm,'vert/peso',(w.get(i)||[0,0]).map(x=>x.toFixed(0)).join('/'),'max',v[pk].toFixed(0),'en',pk,'| 30-60:',v.slice(30,60).filter((_,i)=>i%3===0).map(x=>x.toFixed(0)).join(' ')); } }
 o=ds+f*n*28; }
