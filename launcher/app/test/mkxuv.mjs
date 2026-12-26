import fs from 'node:fs'; import { parseSkin } from '../ui/src/lib/mods/formats.js';
const s=parseSkin(new Uint8Array(fs.readFileSync(process.argv[2])))[0]; let count=s.numVerts; const uv=new Float32Array(65536*2), idx=new Int32Array(s.numTris*3); let bad=0;
for(let f=0;f<s.numTris;f++)for(let c=0;c<3;c++){const v=s.tri[f*3+c],a=s.triUv[(f*3+c)*2],b=s.triUv[(f*3+c)*2+1];let o=v; if(!((uv[v*2]===0&&uv[v*2+1]===0)||(uv[v*2]===a&&uv[v*2+1]===b))){o=count&65535;count++;} idx[f*3+c]=o; uv[o*2]=a;uv[o*2+1]=b;}
for(let f=0;f<s.numTris*3;f++) if(Math.abs(uv[idx[f]*2]-s.triUv[f*2])>1e-6||Math.abs(uv[idx[f]*2+1]-s.triUv[f*2+1])>1e-6)bad++; console.log('vertices',s.numVerts,'->',count,'esquinas mal',bad,'de',s.numTris*3);
