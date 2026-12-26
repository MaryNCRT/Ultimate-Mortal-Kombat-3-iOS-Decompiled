/* a move of the game beside one of Mortal Kombat X: how far each hand is out,
 * node mkxmove.mjs <FIGHTER> <clip regexp> <package> <sequence>... */
import fs from 'node:fs'; import path from 'node:path'; import { loadFighter } from '../ui/src/lib/mods/assets.js'; import { framePose } from '../ui/src/lib/mods/rig.js'; import { openPackage } from '../ui/src/lib/mods/mkxpkg.js'; import { readSequence, sample } from '../ui/src/lib/mods/mkxanim.js';
const [id,re,pkg,...sq]=process.argv.slice(2), res='D:/MK3 PROJECT/WORK/release-0.1.12/Test/res',src={files:fs.readdirSync(res).concat(['Textures','framelists'].flatMap(d=>fs.readdirSync(path.join(res,d)).map(n=>d+'/'+n))),read:async p=>{try{return new Uint8Array(fs.readFileSync(path.join(res,p)))}catch{return null}}};
const f=await loadFighter(src,{id,file:id+'_STANDARD'}); console.log(f.names.filter(n=>/hand|wrist|fore/i.test(n)).join());
const L=f.names.findIndex(n=>/^hand\.?L|wrist\.?L/i.test(n)),R=f.names.findIndex(n=>/^hand\.?R|wrist\.?R/i.test(n));
for(const c of f.clips.filter(c=>new RegExp(re,'i').test(c.name))){ console.log(c.name,c.from,c.to); console.log('  L/R x,alto:',Array.from({length:c.to-c.from+1},(_,i)=>{const p=framePose(f.rig,c.from+i);return (c.from+i)+' '+[L,R].map(k=>k<0?'-':p[k].T[0].toFixed(0)+','+p[k].T[1].toFixed(0)).join(' / ')}).join(' | ')); }
