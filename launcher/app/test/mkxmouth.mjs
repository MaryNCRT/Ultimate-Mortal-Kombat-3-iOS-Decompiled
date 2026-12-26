/* what moves in a face: node mkxmouth.mjs <psk> <pkg> <seq>...: jaw, lids and lips against the bind pose */
import fs from 'node:fs'; import {readPsk} from '../ui/src/lib/mods/psk.js'; import {openPackage} from '../ui/src/lib/mods/mkxpkg.js'; import {readSequence,sample} from '../ui/src/lib/mods/mkxanim.js';
const [psk,pkg,...sq]=process.argv.slice(2),D='E:/SteamLibrary/steamapps/common/MK10/Asset/'; const f=fs.openSync(D+fs.readdirSync(D).find(x=>x.toLowerCase()===pkg.toLowerCase()+'.xxx'),'r');
const p=await openPackage((o,n)=>{const b=Buffer.alloc(n);const k=fs.readSync(f,b,0,n,o);return new Uint8Array(b.buffer,b.byteOffset,k)}); const m=readPsk(new Uint8Array(fs.readFileSync(psk)));
const kinds={}; for(const e of p.exports) kinds[e.type]=(kinds[e.type]||0)+1; console.log(JSON.stringify(kinds));
const face=m.bones.filter(b=>/jaw|lid|lip|eye|brow|mouth|tongue|teeth/i.test(b.name)); console.log(face.map(b=>b.name).join(' '));
for(const n of sq){ const s=await readSequence(p,p.exports.find(e=>e.type==='AnimSequence'&&e.name===n)); if(!s){console.log(n,'no');continue;} const o=[];
 for(const b of face){ const t=[...s.tracks].find(([k])=>k.toLowerCase()===b.name.toLowerCase()); if(!t) continue; const v=[]; for(const i of [0,s.frames>>1]){ let a=0,d=0; if(t[1].rot){const q=sample(t[1].rot,i,true),r=[q[0],-q[1],q[2],q[3]]; a=2*Math.acos(Math.min(1,Math.abs(r.reduce((x,y,j)=>x+y*b.q[j],0))))*57.3;} if(t[1].pos){const q=sample(t[1].pos,i); d=Math.hypot(q[0]-b.t[0],-q[1]-b.t[1],q[2]-b.t[2]);} v.push(a.toFixed(0)+'g'+d.toFixed(1)); } if(/jaw|lid|lip.*(mid|cent)|lowerlip/i.test(b.name)) o.push(b.name+' '+v.join('>')); }
 console.log(n,s.frames,o.join(' | ')); }
