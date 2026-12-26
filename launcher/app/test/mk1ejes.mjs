import fs from 'node:fs'; import { chain, readPsk } from '../ui/src/lib/mods/psk.js';
const [,, a, b] = process.argv, A = readPsk(new Uint8Array(fs.readFileSync(a))), B = readPsk(new Uint8Array(fs.readFileSync(b)));
const wa = chain(A.bones), wb = chain(B.bones), at = new Map(B.bones.map((x, i) => [x.name, i]));
const R = w => [w[0], w[1], w[2], w[4], w[5], w[6], w[8], w[9], w[10]], T = w => [w[12], w[13], w[14]], r = v => v.map(x => (Math.abs(x) < .005 ? 0 : x).toFixed(2)).join(' ');
for (const n of (process.argv[4] || 'Reference,Hips,Spine,Spine3,Neck,Head,LeftShoulder,LeftArm,LeftForeArm,LeftHand,RightArm,LeftUpLeg,LeftLeg,LeftFoot,LeftToeBase,RightUpLeg,LeftHandIndex1,LeftHandThumb1').split(',')) { const i = A.bones.findIndex(x => x.name === n), j = at.get(n); if (i < 0 || j === undefined) { console.log(n, i, j); continue; } console.log(n.padEnd(15), 'T', r(T(wa[i])), '|', r(T(wb[j])), ' R', r(R(wa[i])), '|', r(R(wb[j]))); }
