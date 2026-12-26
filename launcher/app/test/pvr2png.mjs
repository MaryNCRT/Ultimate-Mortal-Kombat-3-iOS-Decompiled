/* a sheet of the game's as raw pixels to look at: node pvr2png.mjs <file.pvr> <out.rgba> (prints its size) */
import fs from 'node:fs'; import { decodePvr } from '../ui/src/lib/mods/formats.js';
const p=decodePvr(new Uint8Array(fs.readFileSync(process.argv[2]))); fs.writeFileSync(process.argv[3],Buffer.from(p.rgba||p.data||p.pixels)); console.log(p.w||p.width,p.h||p.height,Object.keys(p).join());
