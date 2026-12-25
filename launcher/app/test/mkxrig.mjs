import fs from 'node:fs'; import path from 'node:path';
import { loadFighter } from '../ui/src/lib/mods/assets.js';
const [,,res,...ids]=process.argv; const src={files:fs.readdirSync(res).concat(['Textures','framelists'].flatMap(d=>fs.readdirSync(path.join(res,d)).map(n=>d+'/'+n))),read:async p=>{try{return new Uint8Array(fs.readFileSync(path.join(res,p)))}catch{return null}}};
for(const id of ids){const f=await loadFighter(src,{id,file:id+'_STANDARD'}); console.log(id,Object.keys(f).join(),'rig',Object.keys(f.rig||{}).join(),'bind',Object.keys(f.bind||{}).slice(0,8).join()); if(ids.length<3)console.log(JSON.stringify(f.rig,(k,v)=>ArrayBuffer.isView(v)?Array.from(v).slice(0,12):v).slice(0,3500));
 const c={};f.names.forEach(n=>c[n]=(c[n]||0)+1); console.log('  repetidos',Object.keys(c).filter(k=>c[k]>1).join(' '),'faltan',['head','neck','upperarm.R','upperarm.L','hand.R','thigh.R','thigh.L','foot.R'].filter(k=>!c[k]).join(' '));}
if(process.env.H){const f=await loadFighter(src,{id:'KUNGLAO',file:'KUNGLAO_STANDARD'}); const P=f.tpose||f.bind.pose; const p=f.tpose.pose||f.tpose; f.names.forEach((n,i)=>console.log(i,n,(p[i]?.T||[]).map(x=>x.toFixed(1)).join()));
 console.log(f.attach.map(a=>({...Object.fromEntries(Object.entries(a).map(([k,v])=>[k,v&&v.length>20?'['+v.length+']':v]))})));}
