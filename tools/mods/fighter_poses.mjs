// Every animation frame's skeleton of a fighter as JSON ([frame][bone] = {R,T}),
// for checking a fitted skin offline.  node fighter_poses.mjs <res> NOOBSAIBOT out.json
import fs from 'node:fs';
import path from 'node:path';
import { loadFighter } from '../../launcher/app/ui/src/lib/mods/assets.js';
import { framePose } from '../../launcher/app/ui/src/lib/mods/rig.js';
const [res, id, out] = process.argv.slice(2);
const list = [];
for (const e of fs.readdirSync(res)) list.push(e);
for (const e of fs.readdirSync(path.join(res, 'framelists'))) list.push('framelists/' + e);
const src = { files: list, read: async p => { try { return new Uint8Array(fs.readFileSync(path.join(res, p))); } catch { return null; } } };
const f = await loadFighter(src, { id, file: id + '_STANDARD' });
const all = [];
for (let i = 0; i < f.rig.anim.frames; i++) all.push(framePose(f.rig, i).map(x => [...x.R, ...x.T]));
fs.writeFileSync(out, JSON.stringify({ names: f.frameNames, poses: all }));
console.log(all.length, 'frames');
