import fs from 'node:fs'; import path from 'node:path';
import { loadFighter } from '../ui/src/lib/mods/assets.js'; import { readModel } from '../ui/src/lib/mods/modelin.js'; import { mapBones } from '../ui/src/lib/mods/retarget.js';
const [,,res,dir]=process.argv; const src={files:fs.readdirSync(res).concat(['Textures','framelists'].flatMap(d=>fs.readdirSync(path.join(res,d)).map(n=>d+'/'+n))),read:async p=>{try{return new Uint8Array(fs.readFileSync(path.join(res,p)))}catch{return null}}};
const psk=fs.readdirSync(dir,{recursive:true}).map(String).find(n=>/Scorpion_N\.psk$/.test(n));
const mdl=await readModel({name:'a.psk',bytes:new Uint8Array(fs.readFileSync(path.join(dir,psk))),beside:{}});
const f=await loadFighter(src,{id:'SCORPION',file:'SCORPION_STANDARD'}); const m=mapBones(f,mdl);
console.log('mapa',m&&m.kind,'luchador',f.names.join(' ')); let none=0,lost=0; const w={};
for(const x of mdl.meshes) for(const inf of x.inf||[]){ if(!inf.length)none++; else if(m&&!inf.some(([b])=>m.byFile[b]>=0)){lost++;} for(const [b,k] of inf){const n=mdl.bones[b]?.name; w[n]=(w[n]||0)+k;} }
console.log('vertices',mdl.meshes.map(x=>x.pos.length/3+'/'+(x.inf?.length)),'sin pesos',none,'sin hueso',lost);
console.log(Object.entries(w).sort((a,b)=>b[1]-a[1]).slice(0,40).map(([n,k])=>n+' '+k.toFixed(0)+' ->'+(m?f.names[m.byFile[mdl.bones.findIndex(b=>b.name===n)]]:'?')).join('\n'));
if(m) console.log([...m.prim].map(([g,i])=>f.names[g]+'='+mdl.bones[i].name).join(' '));
console.log('DEDOS', Object.keys(f.bind||{}).slice(0,5), JSON.stringify(f.rig.bones).slice(0,300));
const T=i=>{const r=f.bind.rest?f.bind.rest[i]:f.bind[i]; return r&&(r.T||[r[12],r[13],r[14]])}; f.names.forEach((n,i)=>{ if(/finger.*L|hand.L|toe.L|spine|chest|hips|pelvis|neck|head|bone_|root/.test(n)) console.log(n,(T(i)||[]).map(x=>+(+x).toFixed(2)).join(','))});
mdl.bones.forEach(b=>{ if(/^(Reference|Hips|Spine\d?|Neck|Head|LeftHand\w*1|LeftHand|LeftToeBase|LeftShoulder)$/.test(b.name)) console.log('  mkx',b.name,b.rest.slice(12,15).map(x=>x.toFixed(1)).join(','))});
