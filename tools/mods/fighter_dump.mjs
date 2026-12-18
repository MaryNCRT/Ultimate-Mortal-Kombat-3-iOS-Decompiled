// Dumps a fighter's rig (bones, bind pose, a frame's pose, posed vertices with
// their strongest bone; the same in the launcher's T-pose, vertsT) as JSON,
// with the launcher's own readers.
//   node tools/mods/fighter_dump.mjs <res dir> NOOBSAIBOT <frame> out.json
import fs from 'node:fs';
import path from 'node:path';
import { loadFighter } from '../../launcher/app/ui/src/lib/mods/assets.js';
import { framePose, skinPositions } from '../../launcher/app/ui/src/lib/mods/rig.js';

const [res, id, frameArg, out] = process.argv.slice(2);
const list = [];
const walk = (d, rel) => { for (const e of fs.readdirSync(d, { withFileTypes: true })) {
    const r = rel ? rel + '/' + e.name : e.name;
    if (e.isDirectory()) { if (rel === '' && ['Textures', 'framelists'].includes(e.name)) walk(path.join(d, e.name), r); }
    else list.push(r);
} };
walk(res, '');
const src = { files: list, read: async p => { try { return new Uint8Array(fs.readFileSync(path.join(res, p))); } catch { return null; } } };
/* TPOSE_RIGID=1: the T-pose without Mary's joint shifts, the one
 * tools/mods/gold_skin.py fits Noob Saibot's outfits on (rig.js tPose) */
const f = await loadFighter(src, { id, file: id + '_STANDARD', rigid: !!process.env.TPOSE_RIGID });
const rig = f.rig;
const frame = +frameArg;
const poseOut = p => p.map(x => ({ R: Array.from(x.R), T: Array.from(x.T) }));
const strongest = new Int32Array(rig.numVerts).fill(-1), sw = new Float32Array(rig.numVerts);
for (let i = 0; i < rig.inf.v.length; i++) { const v = rig.inf.v[i]; if (rig.inf.w[i] > sw[v]) { sw[v] = rig.inf.w[i]; strongest[v] = rig.inf.b[i]; } }
const fp = framePose(rig, frame);
const infB = Array.from({ length: rig.numVerts }, () => []), infW = Array.from({ length: rig.numVerts }, () => []);
for (let i = 0; i < rig.inf.v.length; i++) { infB[rig.inf.v[i]].push(rig.inf.b[i]); infW[rig.inf.v[i]].push(rig.inf.w[i]); }
const dump = {
    names: f.names, parent: Array.from(rig.bones.parent), root: rig.bones.root, frames: rig.anim.frames,
    blocks: rig.skin.map(b => ({ verts: b.numVerts, tris: b.numTris })), blockTex: f.blockTex, counted: rig.skin.counted !== false,
    bind: poseOut(f.bind.pose), bindFrame: f.bind.frame, tpose: f.tpose ? poseOut(f.tpose) : null,
    frame, pose: poseOut(fp),
    vertsBind: Array.from(skinPositions(rig, f.bind.pose)), vertsPose: Array.from(skinPositions(rig, fp)),
    vertsT: f.tpose ? Array.from(skinPositions(rig, f.tpose)) : null,
    strongest: Array.from(strongest), infB, infW, frameNames: f.frameNames.slice(0, 400),
};
fs.writeFileSync(out, JSON.stringify(dump));
console.log('bones', f.names.length, 'verts', rig.numVerts, 'blocks', dump.blocks, 'bind frame', f.bind.frame, 'frames', rig.anim.frames);
console.log(f.names.map((n, i) => i + ':' + n + '<' + rig.bones.parent[i]).join(' '));
