/* the mesh a character's face loops were made on, and how far its face bones are from his own: <pkg>... */
import fs from 'node:fs'; import {openPackage,properties} from '../ui/src/lib/mods/mkxpkg.js'; import {readSequence,sample} from '../ui/src/lib/mods/mkxanim.js'; import {readPsk} from '../ui/src/lib/mods/psk.js';
const D='E:/SteamLibrary/steamapps/common/MK10/Asset/',X='D:/MK3 PROJECT/WORK/claude-tests/mkx/exp/',all=fs.readdirSync(D),dirs=fs.readdirSync(X);
const mesh=n=>{const d=dirs.find(x=>x.toLowerCase()===('char_'+n).toLowerCase()||x.toLowerCase()===n.toLowerCase()); if(!d) return null; const f=fs.readdirSync(X+d,{recursive:true}).map(String).find(x=>x.toLowerCase().split(/[\\/]/).pop()===n.toLowerCase()+'.psk'); return f?readPsk(new Uint8Array(fs.readFileSync(X+d+'/'+f))):null;};
const ang=(a,b)=>2*Math.acos(Math.min(1,Math.abs(a.reduce((x,y,j)=>x+y*b[j],0))))*57.3, far=(a,b)=>Math.hypot(...a.map((x,i)=>x-b[i]));
for(const pkg of process.argv.slice(2)) try{const f=fs.openSync(D+all.find(x=>x.toLowerCase()===pkg.toLowerCase()+'.xxx'),'r');
 const p=await openPackage((o,n)=>{const b=Buffer.alloc(n);const k=fs.readSync(f,b,0,n,o);return new Uint8Array(b.buffer,b.byteOffset,k)});
 const i=p.exports.find(e=>e.type==='AnimSequence'&&e.name==='Idle'),id=await p.bytes(i.at,i.size),iv=new DataView(id.buffer,id.byteOffset,id.byteLength); const e=p.exports[iv.getInt32(properties(p,id).props.SharedAnimData.at,true)-1];
 const d=await p.bytes(e.at,e.size),q=properties(p,d).props,v=new DataView(d.buffer,d.byteOffset,d.byteLength),src=p.names[v.getUint32(q.SourceSkeletalMeshFName.at,true)];
 const me=mesh(pkg.replace(/^char_/i,'')),of=mesh(src); let line=`${pkg} cara hecha en ${src}${of?'':' (no exportada)'}:`; const o=[];
 const s=await readSequence(p,i); const mean=[0,0,0,0,0]; let n=0;
 for(const [k,t] of s.tracks){const a=me.bones.find(b=>b.name.toLowerCase()===k.toLowerCase()),b=of&&of.bones.find(b=>b.name.toLowerCase()===k.toLowerCase()); if(!a||/^(reference|hips|spine\d?|neck|head)$/i.test(k)) continue;
  const P=t.pos&&t.pos.length?sample(t.pos,0).map((x,j)=>j===1?-x:x):a.t,Q=t.rot&&t.rot.length?sample(t.rot,0,true).map((x,j)=>j===1?-x:x):a.q; n++; mean[0]+=far(P,a.t);mean[2]+=ang(Q,a.q); if(b){mean[1]+=far(P,b.t);mean[3]+=ang(Q,b.q);o.push([far(a.t,b.t),`${k} propio-origen ${far(a.t,b.t).toFixed(2)}cm/${ang(a.q,b.q).toFixed(0)}g, anim-propio ${far(P,a.t).toFixed(2)}/${ang(Q,a.q).toFixed(0)}, anim-origen ${far(P,b.t).toFixed(2)}/${ang(Q,b.q).toFixed(0)}`]);}}
 console.log(line,'huesos',n,'media anim-propio',(mean[0]/n).toFixed(3)+'cm',(mean[2]/n).toFixed(1)+'g','anim-origen',(mean[1]/n).toFixed(3)+'cm',(mean[3]/n).toFixed(1)+'g'); if(process.env.V) console.log('   '+o.sort((a,b)=>b[0]-a[0]).slice(0,12).map(x=>x[1]).join('\n   '));
}catch(x){console.log(pkg,String(x).slice(0,120))}
