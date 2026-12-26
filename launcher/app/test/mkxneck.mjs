/* how a converted fighter's neck and shoulders come out in every clip of his, next to his own stance: node mkxneck.mjs <res> <mods> ID */
import fs from 'node:fs'; import path from 'node:path';
import { loadFighter } from '../ui/src/lib/mods/assets.js'; import { framePose, quatToMat, mul3, tr3, vmul } from '../ui/src/lib/mods/rig.js';
import { readPsk } from '../ui/src/lib/mods/psk.js'; import { LOOKS } from '../ui/src/lib/mods/mkxlooks.js';
const [,,res,exp,mods,id]=process.argv; const src={files:fs.readdirSync(res).concat(['Textures','framelists'].flatMap(d=>fs.readdirSync(path.join(res,d)).map(n=>d+'/'+n))),read:async p=>{try{return new Uint8Array(fs.readFileSync(path.join(res,p)))}catch{return null}}};
const look=LOOKS[id], f=await loadFighter(src,{id:look.model||id,file:(look.model||id)+'_STANDARD'});
const psk=fs.readdirSync(path.join(exp,look.pkg),{recursive:true}).map(String).filter(n=>/\.psk$/.test(n)); 
const b=fs.readFileSync(path.join(mods,'HD '+id,'HD_'+id+'.skin.hdrig')), nb=b.readUInt32LE(4), nv=b.readUInt32LE(8), rootY=b.readFloatLE(20);
const file=psk.map(n=>readPsk(new Uint8Array(fs.readFileSync(path.join(exp,look.pkg,n))))).find(m=>m.bones.length===nb); const name=file.bones.map(x=>x.name);
const loc=o=>({R:quatToMat(...[0,4,8,12].map(i=>b.readFloatLE(o+i))),T:[16,20,24].map(i=>b.readFloatLE(o+i))});
const mul=(a,c)=>({R:mul3(a.R,c.R),T:vmul(a.T,c.R).map((x,i)=>x+c.T[i])}), inv=a=>({R:tr3(a.R),T:vmul(a.T,tr3(a.R)).map(x=>-x)});
const B=Array.from({length:nb},(_,i)=>{const o=24+i*68;return{p:b.readInt32LE(o),g:b.readInt32LE(o+4),rest:loc(o+12),rel:loc(o+40)}});
const local=B.map(x=>x.p<0?x.rest:mul(x.rest,inv(B[x.p].rest)));
const clip=(()=>{let o=24+nb*68+nv*36;const l=[];for(let c=0;c<b.readUInt32LE(12);c++){const k=b.readUInt32LE(o),fr=b.readUInt32LE(o+4),n=b.readUInt32LE(o+8);l.push({k,fr,bones:Array.from({length:n},(_,i)=>b.readUInt32LE(o+16+i*4)),at:o+16+n*4});o+=16+n*4+fr*n*28;}return l;})();
const posed=(pal,own)=>{const W=[],base=[];B.forEach((x,i)=>{if(x.g<0){W[i]=base[i]=x.rest;return;} base[i]=pal?mul(x.rel,pal[x.g]):null; let l=pal?(x.p<0?base[i]:{R:mul3(base[i].R,tr3(base[x.p].R)),T:local[i].T}):local[i];
 for(const c of clip) if(c.k===1||own){const j=c.bones.indexOf(i); if(j>=0) l=loc(c.at+j*28);} W[i]=x.p<0?l:mul(l,W[x.p]);});return W;};
const I=n=>name.findIndex(x=>x.toLowerCase()===n.toLowerCase()); const d=(a,c)=>Math.hypot(...a.T.map((x,i)=>x-c.T[i]));
const keys=['Spine','Spine1','Spine2','Spine3','Neck','Neck1','Neck2','Head','LeftShoulder','RightShoulder','LeftArm','RightArm'].filter(n=>I(n)>=0);
console.log(keys.map(n=>n+'->'+f.names[B[I(n)].g]+' p:'+name[B[I(n)].p]).join('  '));
const ang=(a,c)=>{const m=mul3(a.R,tr3(c.R));return +(Math.acos(Math.max(-1,Math.min(1,(m[0]+m[4]+m[8]-1)/2)))*57.3).toFixed(0)};
const RW=B.map(x=>x.rest), S=posed(null,true);
const top=keys.filter(n=>/Spine/.test(n)).pop(), nk=keys.filter(n=>/Neck/.test(n));
const row=(W)=>({cabHombros:+((d(W[I('Head')],W[I('LeftArm')])+d(W[I('Head')],W[I('RightArm')]))/2).toFixed(2),cabPecho:+d(W[I('Head')],W[I(top)]).toFixed(2),giros:[...nk,'Head','LeftShoulder','RightShoulder'].map(n=>n+':'+(()=>{const i=I(n);const q=(W_,r)=>mul3(W_[i].R,tr3(W_[B[i].p].R));const m=mul3(q(W),tr3(q(RW)));return +(Math.acos(Math.max(-1,Math.min(1,(m[0]+m[4]+m[8]-1)/2)))*57.3).toFixed(0)})()).join(' ')});
console.log('reposo',JSON.stringify(row(RW))); console.log('espera MKX',JSON.stringify(row(S)));
for(const c of f.clips.filter(c=>/STANCE$|WIN|VICT|INTRO|HIGHPUNCH|HIT|BLOCK|WALK|DUCK|JUMP/i.test(c.name)).slice(0,24)){const m=(c.from+c.to)>>1;console.log(c.name,m,JSON.stringify(row(posed(framePose(f.rig,m),false))));}
/* and drawn: OUT=<dir> FR=a,b,c -> <dir>/f<frame>_<variant>.raw (x y z u v a corner) */
if(process.env.OUT){ const {parseSkin}=await import('../ui/src/lib/mods/formats.js'); const sk=parseSkin(new Uint8Array(fs.readFileSync(path.join(mods,'HD '+id,'HD_'+id+'.skin'))))[0];
 const vo=24+nb*68; const inv0=B.map(x=>inv(x.rest)); const slerp=(R,t)=>{ /* t of a turn */ const a=Math.acos(Math.max(-1,Math.min(1,(R[0]+R[4]+R[8]-1)/2))); if(a<1e-4)return R; const s=2*Math.sin(a),k=[(R[5]-R[7])/s,(R[6]-R[2])/s,(R[1]-R[3])/s],h=a*t/2; return quatToMat(...k.map(x=>x*Math.sin(h)),Math.cos(h)); };
 const pose2=(pal,v)=>{ if(pal===null) return posed(null,true); const W=[],base=[]; const rl=B.map((x,i)=>x.p<0?null:mul3(x.rest.R,tr3(B[x.p].rest.R)));
  B.forEach((x,i)=>{if(x.g<0){W[i]=base[i]=x.rest;return;} base[i]=mul(x.rel,pal[x.g]); let l=x.p<0?base[i]:{R:mul3(base[i].R,tr3(base[x.p].R)),T:local[i].T};
   if(v>0&&i===I('Neck')){ l={R:mul3(rl[i],slerp(mul3(tr3(rl[i]),l.R),0.5)),T:l.T}; }
   if(v>0&&i===I('Head')){ l={R:mul3(base[i].R,tr3(W[x.p].R)),T:l.T}; }
   if(v>1&&/^(Left|Right)Shoulder$/.test(name[i])){ l={R:mul3(rl[i],slerp(mul3(tr3(rl[i]),l.R),0.35)),T:l.T}; }
   if(v>1&&/^(Left|Right)Arm$/.test(name[i])){ l={R:mul3(base[i].R,tr3(W[x.p].R)),T:l.T}; }
   for(const c of clip) if(c.k===1){const j=c.bones.indexOf(i); if(j>=0) l=loc(c.at+j*28);} W[i]=x.p<0?l:mul(l,W[x.p]);}); return W; };
 const dump=(W,fn)=>{const M=W.map((w,i)=>mul(inv0[i],w)); const P=[]; for(let v=0;v<nv;v++){const o=vo+v*36,p=[0,4,8].map(i=>b.readFloatLE(o+i)),s=[0,0,0]; for(let k=0;k<4;k++){const bi=b.readUInt16LE(o+12+k*2); if(bi===65535)break; const w=b.readFloatLE(o+20+k*4),q=vmul(p,M[bi].R); for(let i=0;i<3;i++)s[i]+=w*(q[i]+M[bi].T[i]);} P.push(s);}
  const out=new Float32Array(sk.numTris*15); for(let t=0;t<sk.numTris*3;t++){out.set(P[sk.tri[t]],t*5);out[t*5+3]=sk.triUv[t*2];out[t*5+4]=sk.triUv[t*2+1];} fs.writeFileSync(path.join(process.env.OUT,fn),Buffer.from(out.buffer));};
 dump(pose2(null,0),'fS_0.raw'); for(const fr of process.env.FR.split(',')) for(const v of [0,1,2]) dump(pose2(framePose(f.rig,+fr),v),`f${fr}_${v}.raw`);
 console.log('peso cuello traje'); }
if(process.env.SCAN){ const L=[]; for(const c of f.clips) for(let m=c.from;m<=c.to;m++){const r=row(posed(framePose(f.rig,m),false)); L.push([r.cabHombros,m,c.name,r.giros]);} L.sort((a,c)=>c[0]-a[0]); const seen={}; for(const x of L){seen[x[2]]=(seen[x[2]]||0)+1; if(seen[x[2]]===1)console.log(x.join('  '));} }
