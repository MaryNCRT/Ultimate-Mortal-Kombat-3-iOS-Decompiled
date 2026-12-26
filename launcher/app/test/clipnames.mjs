/* a fighter's own animations and how many frames: clipnames.mjs <res> <pattern> ID... */
import fs from 'node:fs'; import path from 'node:path'; import { loadFighter } from '../ui/src/lib/mods/assets.js';
const [,, res, re, ...ids] = process.argv;
const src = { files: fs.readdirSync(res).concat(['Textures','framelists'].flatMap(d => fs.readdirSync(path.join(res, d)).map(n => d + '/' + n))), read: async p => { try { return new Uint8Array(fs.readFileSync(path.join(res, p))); } catch { return null; } } };
for (const id of ids) try { const f = await loadFighter(src, { id, file: id + '_STANDARD' }); console.log(id, f.clips.filter(c => new RegExp(re, 'i').test(c.name)).map(c => `${c.name}:${c.from}-${c.to}`).join(' ')); } catch (e) { console.log(id, e.message); }
