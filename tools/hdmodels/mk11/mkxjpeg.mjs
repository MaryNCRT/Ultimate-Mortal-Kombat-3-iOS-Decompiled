import fs from 'node:fs'; import {openPackage} from '../../../launcher/app/ui/src/lib/mods/mkxpkg.js';
const D=process.env.MKX+'/Asset/'; // node mkxjpeg.mjs, with MKX the game's folder; writes into ./ui
for(const [x,re] of [['ui_i_UniversalUnlock_Jpegs.xxx',/Kitana/],['ui_ps_Single_Jpegs.xxx',/^Kitana$/],['ui_ps_Versus_Jpegs.xxx',/^Kitana_P/]]){
 const f=fs.openSync(D+x,'r');const p=await openPackage((o,n)=>{const b=Buffer.alloc(n);const k=fs.readSync(f,b,0,n,o);return new Uint8Array(b.buffer,b.byteOffset,k)});
 const last=Math.max(...p.exports.map(e=>e.at+e.size)); const all=Buffer.from(await p.bytes(0,24e6)); const J=[]; for(let i=all.indexOf(Buffer.from([255,216,255]));i>=0;i=all.indexOf(Buffer.from([255,216,255]),i+3)) J.push(i); console.log(x,'fin',last,'jpegs',J.length,J.slice(0,4));
 for(const e of p.exports.filter(e=>/JPEG/.test(e.type)&&re.test(e.name))){ const d=Buffer.from(await p.bytes(e.at,e.size)), off=d.readUInt32LE(d.length-8); const i=J.filter(j=>j>=e.at)[0], z=J.find(j=>j>i)||i+4e6; console.log(e.name,'obj',e.at,e.size,'dice',off,'jpeg',i,z-i); fs.writeFileSync('ui/'+x.slice(0,8)+e.name+'.jpg',all.subarray(i,z)); } }
