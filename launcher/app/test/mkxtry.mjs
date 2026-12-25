/* a fighter's HD mod made outside the window: node test/mkxtry.mjs <res> <exported> <mods> ID... */
import fs from 'node:fs'; import path from 'node:path'; import zlib from 'node:zlib';
import { loadFighter } from '../ui/src/lib/mods/assets.js';
import { readModel, boneMapStart, buildSkin, bonesText, matsText } from '../ui/src/lib/mods/modelin.js';
import { reader } from '../ui/src/lib/mods/hdreader.js'; import { openPackage } from '../ui/src/lib/mods/mkxpkg.js'; import { readSequence } from '../ui/src/lib/mods/mkxanim.js'; import { hdrigBytes, MOVES } from '../ui/src/lib/mods/hdrig.js';
import { spearBytes } from '../ui/src/lib/mods/hdspear.js'; import { hatBytes } from '../ui/src/lib/mods/hdhat.js'; import { readPsk } from '../ui/src/lib/mods/psk.js'; import { tgaPixels } from '../ui/src/lib/mods/image.js';
import { cloth as dye, LOOKS } from '../ui/src/lib/mods/mkxlooks.js';
const [,, res, exp, mods, ...ids] = process.argv;
const src = { files: fs.readdirSync(res).concat(['Textures','framelists'].flatMap(d=>fs.readdirSync(path.join(res,d)).map(n=>d+'/'+n))), read: async p=>{try{return new Uint8Array(fs.readFileSync(path.join(res,p)))}catch{return null}} };
const D='E:/SteamLibrary/steamapps/common/MK10/Asset/',all=fs.readdirSync(D);
const seq=async(n,...as)=>{const m=all.find(x=>x.toLowerCase()===n.toLowerCase()+'.xxx'); const f=fs.openSync(D+m,'r'); const p=await openPackage((o,n)=>{const b=Buffer.alloc(n);const k=fs.readSync(f,b,0,n,o);return new Uint8Array(b.buffer,b.byteOffset,k)}); const r=[]; for(const a of as){const e=p.exports.find(e=>e.type==='AnimSequence'&&e.name.toLowerCase()===a.toLowerCase()); r.push(e?await readSequence(p,e):null);} return r;};
function png(p){ const raw=Buffer.alloc(p.h*(p.w*4+1)); for(let y=0;y<p.h;y++) Buffer.from(p.data.buffer,y*p.w*4,p.w*4).copy(raw,y*(p.w*4+1)+1);
  const ch=(t,d)=>{const b=Buffer.alloc(12+d.length); b.writeUInt32BE(d.length,0); b.write(t,4); d.copy(b,8); b.writeUInt32BE(zlib.crc32(b.subarray(4,8+d.length))>>>0,8+d.length); return b;}; const h=Buffer.alloc(13); h.writeUInt32BE(p.w,0); h.writeUInt32BE(p.h,4); h[8]=8; h[9]=6;
  return Buffer.concat([Buffer.from([137,80,78,71,13,10,26,10]),ch('IHDR',h),ch('IDAT',zlib.deflateSync(raw,{level:1})),ch('IEND',Buffer.alloc(0))]); }
for (const id of ids) try { const look=LOOKS[id], dir=path.join(exp,look.pkg); const names=fs.readdirSync(dir,{recursive:true}).map(String).filter(n=>/\.\w+$/.test(n));
  const got=await reader(look,{names,read:async n=>new Uint8Array(fs.readFileSync(path.join(dir,n)))}); const mdl=await readModel(got); await got.dress(mdl,async p=>p);
  const f=await loadFighter(src,{id:look.model||id,file:(look.model||id)+'_STANDARD'}); const map=boneMapStart(f,mdl)||{}; const r=buildSkin(f,mdl,{keep:true,joints:map.joints,turns:map.turns,size:1.1,apart:true,blockOf:mdl.materials.map(()=>0)});
  const d=path.join(mods,'HD '+id), st='HD_'+id; fs.mkdirSync(d,{recursive:true}); for(const n of fs.readdirSync(d)) fs.rmSync(path.join(d,n));
  const file=new Map(), names2=new Map(); mdl.materials.forEach((m,i)=>{ if(!m.image) return; if(!file.has(m.image)){const n=`${st}_M${file.size+1}.png`; file.set(m.image,n); fs.writeFileSync(path.join(d,n),png(m.image));} names2.set(i,file.get(m.image)); });
  fs.writeFileSync(path.join(d,st+'.skin'),r.bytes); fs.writeFileSync(path.join(d,st+'.skin.mats'),matsText(r.parts,mdl,i=>names2.get(i)||'-')); if(r.bones)fs.writeFileSync(path.join(d,st+'.skin.bones'),bonesText(r.bones));
  const [stance,wf,wf2,wb,wb2,run]=await seq(look.anim,'Stance','WalkFwd_Loop','WalkFwd','WalkBwd_Loop','WalkBwd','RunFwd'), [face,cloth]=await seq(look.pkg,'Idle','Cloth_Stance'); if(cloth) for(const n of [...cloth.tracks.keys()]) if(!/^c_/i.test(n)) cloth.tracks.delete(n);
  const moves={}; for(const m of MOVES) if(!m.who||m.who===id){ const n=[].concat(m.seq).filter(x=>!(x in moves)); if(n.length) (await seq(m.from||look.anim,...n)).forEach((x,i)=>{moves[n[i]]=x;}); }
  fs.writeFileSync(path.join(d,st+'.skin.hdrig'),hdrigBytes(f,mdl,r,{stance,face,cloth,ahead:wf||wf2,back:wb||wb2,run,moves}));
  if(look.hat){ const hd=path.join(exp,look.anim), hn=fs.readdirSync(hd,{recursive:true}).map(String), g=n=>new Uint8Array(fs.readFileSync(path.join(hd,hn.find(x=>path.basename(x)===n)))); 
    fs.writeFileSync(path.join(d,st+'.skin.hat'),hatBytes(f,mdl,r,readPsk(g(look.hat.mesh+'.psk')),look.hat.socket,st+'_HAT.png')); fs.writeFileSync(path.join(d,st+'_HAT.png'),png(dye(tgaPixels(g(look.hat.picture+'.tga')),'cloth'))); }
  if(look.spear){ const hd=path.join(exp,look.anim), hn=fs.readdirSync(hd,{recursive:true}).map(String), g=n=>new Uint8Array(fs.readFileSync(path.join(hd,hn.find(x=>path.basename(x)===n)))), M=r.toGame, k=r.scale*Math.cbrt(Math.abs(M[0]*(M[5]*M[10]-M[6]*M[9])-M[1]*(M[4]*M[10]-M[6]*M[8])+M[2]*(M[4]*M[9]-M[5]*M[8])));
    const b=spearBytes(mdl,k,readPsk(g(look.spear.head+'.psk')),readPsk(g(look.spear.chain+'.psk')),look.spear.hands,st+'_SPEAR.png'); if(!b) console.log('ARPON: huesos',mdl.bones.filter(b=>/hand/i.test(b.name)).map(b=>b.name).join()); else fs.writeFileSync(path.join(d,st+'.skin.spear'),b); fs.writeFileSync(path.join(d,st+'_SPEAR.png'),png(tgaPixels(g(look.spear.picture+'.tga')))); }
  fs.writeFileSync(path.join(d,'mod.ini'),`name=HD ${id}\ntype=skin\nhd=1\nskin=HD ${id}\ncharacter=${id}\nmodel=${st}.skin\n`);
  console.log(id,look.pkg,'escala',r.scale.toFixed(3),'auto',r.auto,'verts',r.verts,'tris',r.tris,'materiales',names2.size,'sin foto',mdl.materials.filter((m,i)=>!m.image&&r.parts.some(p=>p.some(x=>x.mat===i))).map(m=>m.name).join());
} catch(e){ console.log(id,'FALLO',e.stack.split('\n').slice(0,4).join(' | ')); }
