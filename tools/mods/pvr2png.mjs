// A game .pvr as a PNG, with the launcher's decoder:  node pvr2png.mjs in.pvr out.png
import fs from 'node:fs';
import { decodePvr } from '../../launcher/app/ui/src/lib/mods/formats.js';
import { encodePng } from '../../launcher/app/ui/src/lib/mods/export.js';
const [inp, out] = process.argv.slice(2);
const img = decodePvr(new Uint8Array(fs.readFileSync(inp)));
fs.writeFileSync(out, await encodePng(img.width, img.height, img.rgba));
console.log(img.width, img.height);
