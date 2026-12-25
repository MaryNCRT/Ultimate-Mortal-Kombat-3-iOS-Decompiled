import fs from 'node:fs'; import { openPackage, properties } from '../ui/src/lib/mods/mkxpkg.js'; import { readSequence } from '../ui/src/lib/mods/mkxanim.js';
const D='E:/SteamLibrary/steamapps/common/MK10/Asset/',all=fs.readdirSync(D);
const open=async n=>{ const m=all.find(x=>x.toLowerCase()===n.toLowerCase()+'.xxx'); const f=fs.openSync(D+m,'r'); return openPackage((o,n)=>{const b=Buffer.alloc(n);const k=fs.readSync(f,b,0,n,o);return new Uint8Array(b.buffer,b.byteOffset,k)}); };
const p=await open('CHAR_KungLao_Y');
for(const e of p.exports.filter(e=>e.type==='SkeletalMeshSocket')){ const d=await p.bytes(e.at,e.size),v=new DataView(d.buffer,d.byteOffset,d.byteLength),{props}=properties(p,d),o={de:p.exports[e.outer-1]?.name};
 for(const [k,x] of Object.entries(props)) if(x.type==='NameProperty')o[k]=p.names[v.getInt32(x.at,true)]+(v.getInt32(x.at+4,true)||''); else if(x.type==='StructProperty')o[k]=x.struct+' '+[0,4,8].map(i=>x.struct==='FRotator'?(v.getInt32(x.at+i,true)*360/65536).toFixed(2):v.getFloat32(x.at+i,true).toFixed(3)); console.log(JSON.stringify(o)); }
for(const n of ['CHAR_KungLao_Y','Char_KungLao_Y_ScriptAssets']){const q=await open(n); console.log(n,q.exports.filter(e=>/hat/i.test(e.name)).map(e=>e.type+':'+e.name).join('  '));}
const q=await open('Char_KungLao_Y_ScriptAssets'); const s=await readSequence(q,q.exports.find(e=>e.name==='Stance_Hat')); console.log('Stance_Hat',s&&s.frames,s&&[...s.tracks].map(([b,t])=>b+' rot '+JSON.stringify(t.rot).slice(0,200)+' pos '+JSON.stringify(t.pos).slice(0,200)));
