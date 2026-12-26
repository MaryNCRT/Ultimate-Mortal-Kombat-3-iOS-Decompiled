/* which way a converted fighter's face looks in the game's own frames, beside the original's: node mkxgaze.mjs <res> <exported> <mods> ID [clip pattern: each frame]
 * degrees up from level (down is negative), the original's from his skeleton taking his stance as level */
import fs from 'node:fs'; import path from 'node:path';
import { loadFighter } from '../ui/src/lib/mods/assets.js'; import { framePose, quatToMat, mul3, tr3, vmul } from '../ui/src/lib/mods/rig.js';
import { readPsk } from '../ui/src/lib/mods/psk.js'; import { LOOKS } from '../ui/src/lib/mods/mkxlooks.js';
const [,,res,exp,mods,id,re]=process.argv; const src={files:fs.readdirSync(res).concat(['Textures','framelists'].flatMap(d=>fs.readdirSync(path.join(res,d)).map(n=>d+'/'+n))),read:async p=>{try{return new Uint8Array(fs.readFileSync(path.join(res,p)))}catch{return null}}};
const look=LOOKS[id], f=await loadFighter(src,{id:look.model||id,file:(look.model||id)+'_STANDARD'});
const b=fs.readFileSync(path.join(mods,'HD '+id,'HD_'+id+'.skin.hdrig')), nb=b.readUInt32LE(4), nv=b.readUInt32LE(8);
const file=fs.readdirSync(path.join(exp,look.pkg),{recursive:true}).map(String).filter(n=>/\.psk$/.test(n)).map(n=>readPsk(new Uint8Array(fs.readFileSync(path.join(exp,look.pkg,n))))).find(m=>m.bones.length===nb), name=file.bones.map(x=>x.name.toLowerCase());
const loc=o=>({R:quatToMat(...[0,4,8,12].map(i=>b.readFloatLE(o+i))),T:[16,20,24].map(i=>b.readFloatLE(o+i))});
const B=Array.from({length:nb},(_,i)=>{const o=24+i*68;return{p:b.readInt32LE(o),g:b.readInt32LE(o+4),rest:loc(o+12),rel:loc(o+40)}});
const sub=(a,c)=>a.map((x,i)=>x-c[i]), unit=v=>{const l=Math.hypot(...v);return v.map(x=>x/l)}, I=n=>name.indexOf(n);
const [l,r,cb,m]=['lefteye','righteye','centerbrow','centerlowerlip'].map(n=>B[I(n)].rest.T), s=sub(r,l), u=sub(cb,m); let g=unit([s[1]*u[2]-s[2]*u[1],s[2]*u[0]-s[0]*u[2],s[0]*u[1]-s[1]*u[0]]); const nose=sub(B[I('centernosetip')].rest.T,B[I('head')].rest.T); if(g[0]*nose[0]+g[1]*nose[1]+g[2]*nose[2]<0) g=g.map(x=>-x);
const h=I('head'), H=B[h], local=vmul(g,tr3(H.rest.R)), up=v=>+(Math.asin(Math.max(-1,Math.min(1,v[1])))*57.3).toFixed(0);
const hd=pal=>vmul(local,mul3(H.rel.R,pal[H.g].R));
console.log(id,'cabeza sigue a',f.names[H.g],'cuello a',f.names[B[I('neck')].g],'| reposo mira',up(g),g.map(x=>x.toFixed(2)).join());
const st=f.clips.find(c=>/STANCE$/i.test(c.name)&&!/\dSTANCE$/i.test(c.name)), hi=f.names.indexOf('head')>=0?f.names.indexOf('head'):H.g;
const P0=framePose(f.rig,st.from), o0=vmul(unit([1,0,0]),tr3(P0[hi].R)), nk=I('neck');
const tors=pal=>unit(sub(pal[H.g].T,pal[f.names.indexOf('hips')].T));
for(const c of f.clips){ if(re&&!new RegExp(re,'i').test(c.name)) continue; const L=[]; for(let k=c.from;k<=c.to;k++){const p=framePose(f.rig,k); L.push([up(hd(p)),up(vmul(o0,p[hi].R)),up(tors(p))]);}
 if(re) console.log(c.name,L.map((x,i)=>c.from+i+':'+x.join('/')).join('  ')); else {const w=L.reduce((a,x)=>x[0]<a[0]?x:a); console.log(c.name.padEnd(16),'HD',w[0],'orig',w[1],'torso',w[2]);} }
{ const inv=a=>({R:tr3(a.R),T:vmul(a.T,tr3(a.R)).map(x=>-x)}), mul=(a,c)=>({R:mul3(a.R,c.R),T:vmul(a.T,c.R).map((x,i)=>x+c.T[i])});
 const posed=pal=>{const W=[],base=[];B.forEach((x,i)=>{if(x.g<0||!pal){W[i]=base[i]=x.rest;return;}base[i]=mul(x.rel,pal[x.g]);W[i]=x.p<0?base[i]:mul({R:mul3(base[i].R,tr3(base[x.p].R)),T:mul(x.rest,inv(B[x.p].rest)).T},W[x.p]);});return W;};
 const seg=(W,a,b)=>{const v=unit(sub(W[I(b)].T,W[I(a)].T));return [up(v),v.map(x=>x.toFixed(2)).join()]}; for(const [n,W] of [['reposo',posed(null)],['espera',posed(P0)]]) console.log(n,'espalda',...seg(W,'spine2','neck'),'cuello',...seg(W,'neck','head'),'mira',up(vmul(local,W[h].R)),vmul(local,W[h].R).map(x=>x.toFixed(2)).join()); }
console.log('nombres',f.names.join(' '));
