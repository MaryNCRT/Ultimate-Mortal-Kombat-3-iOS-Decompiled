/* node mkxparts.mjs <psk>: its separate pieces, by position */
import fs from 'node:fs'; import { readPsk } from '../ui/src/lib/mods/psk.js';
const m=readPsk(new Uint8Array(fs.readFileSync(process.argv[2]))),n=m.pos.length/3; const p=Array.from({length:n},(_,i)=>i),f=i=>{while(p[i]!==i)i=p[i]=p[p[i]];return i;}; const key=new Map(); for(let i=0;i<n;i++){const k=[0,1,2].map(j=>m.pos[i*3+j].toFixed(3)).join();key.has(k)?p[f(i)]=f(key.get(k)):key.set(k,i);}
for(let t=0;t<m.tm.length;t++){p[f(m.tv[t*3])]=f(m.tv[t*3+1]);p[f(m.tv[t*3+2])]=f(m.tv[t*3+1]);}
const g=new Map(); for(let t=0;t<m.tm.length;t++){const k=f(m.tv[t*3]);(g.get(k)??g.set(k,[]).get(k)).push(t);}
const o=[...g.values()].map(ts=>{const r=[0,1,2].map(i=>{let a=1e9,b=-1e9;for(const t of ts)for(let c=0;c<3;c++){const x=m.pos[m.tv[t*3+c]*3+i];a=Math.min(a,x);b=Math.max(b,x);}return[a,b]});let u=[1e9,-1e9,1e9,-1e9];for(const t of ts)for(let c=0;c<3;c++){u=[Math.min(u[0],m.tuv[t*6+c*2]),Math.max(u[1],m.tuv[t*6+c*2]),Math.min(u[2],m.tuv[t*6+c*2+1]),Math.max(u[3],m.tuv[t*6+c*2+1])];}return{n:ts.length,r,u};}).sort((a,b)=>a.r[2][0]-b.r[2][0]||a.r[0][0]-b.r[0][0]);
console.log(o.length,'piezas'); for(const x of o.slice(0,14).concat(o.slice(-6))) console.log(x.n,'tri',x.r.map(q=>q.map(v=>v.toFixed(2)).join('..')).join('  '),'uv',x.u.map(v=>v.toFixed(2)).join(' '));
