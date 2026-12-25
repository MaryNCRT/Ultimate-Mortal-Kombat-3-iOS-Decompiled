/* The HD MODELS conversion end to end but for the reader and the pictures:
 * `node test/hdrun.test.mjs <game>/res`. The made-up packages hold the game's
 * own fighters as PSK; the reader here only takes their tag off. */
import assert from 'node:assert/strict';
import { createRequire } from 'node:module';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { loadFighter } from '../ui/src/lib/mods/assets.js';
import { parseSkin } from '../ui/src/lib/mods/formats.js';
import { convertAll } from '../ui/src/lib/mods/hdrun.js';
import { fighterPsk } from './pskwrite.mjs';
const hd = createRequire(import.meta.url)('../lib/hdmodels.js');

const res = process.argv[2];
if (!res) { console.log('hdrun: no res folder given, nothing checked'); process.exit(0); }
const src = { files: fs.readdirSync(res).concat(['Textures', 'framelists'].flatMap(d => fs.readdirSync(path.join(res, d)).map(n => d + '/' + n))),
    read: async p => { try { return new Uint8Array(fs.readFileSync(path.join(res, p))); } catch { return null; } } };
const root = fs.mkdtempSync(path.join(os.tmpdir(), 'umk3-hdrun-')), vita = path.join(process.argv[3] || root, 'vita');
fs.mkdirSync(vita, { recursive: true });
const TAG = Buffer.from([0xc1, 0x83, 0x2a, 0x9e]);
for (const f of hd.FIGHTERS.filter(x => x.id !== 'SHAOKAHN')) {
    const { file } = fighterPsk(await loadFighter(src, { id: f.model, file: f.model + '_STANDARD' }), 'Body');
    fs.writeFileSync(path.join(vita, f.from + '.xxx'), Buffer.concat([TAG, f.id === 'KANO' ? file.subarray(0, 5000) : file]));
}
hd.importFolder(root, vita);
const api = { hdModelsPackage: async n => hd.readPackage(root, n), hdModelsInstall: async (id, files) => hd.install(root, id, files) };
const reader = async (f, { bytes }) => ({ name: f.from + '.psk', bytes: bytes.slice(4), beside: {} });
const painter = async (_src, stem) => ({ files: { [stem + '_M1.png']: new Uint8Array([1]) }, texOf: new Map([[0, stem + '_M1.png']]) });
const todo = () => hd.status(root).fighters.filter(f => f.state === 'ready');
assert.equal(todo().length, hd.FIGHTERS.length - 1);

/* stopped in the second one: the first stays, nothing half made */
let log = [];
const on = (i, s) => log.push([i, s.state, s.step, s.part]);
let r = await convertAll(todo(), { api, src, reader, painter, on, stop: () => log.some(l => l[0] === 1 && l[2] === 'fit') });
assert.deepEqual(r, { done: 1, failed: 0, stopped: true });
assert.deepEqual(log.filter(l => l[0] === 0).map(l => l[2]), ['open', 'read', 'fit', 'paint', 'install', '']);
assert.deepEqual(fs.readdirSync(path.join(root, 'mods')).filter(n => /^HD/.test(n)), ['HD SCORPION']);

/* the rest: the damaged one fails alone */
log = [];
const errors = [];
r = await convertAll(todo(), { api, src, reader, painter, on: (i, s) => { on(i, s); if (s.error) errors.push(s.error); } });
assert.deepEqual(r, { done: hd.FIGHTERS.length - 3, failed: 1, stopped: false });
assert.match(errors[0], /cut short/);
const s = hd.status(root);
assert.deepEqual(s.fighters.filter(f => f.state !== 'done').map(f => f.id + ' ' + f.state), ['KANO ready', 'SHAOKAHN missing']);
assert.equal(s.ready, true);
for (const m of s.models) assert.ok(parseSkin(new Uint8Array(fs.readFileSync(path.join(root, 'mods', m.folder, 'HD_' + m.character + '.skin')))).length, m.folder);
/* a model that follows no bone is refused, not weighted again */
r = await convertAll(todo().filter(f => f.id === 'KANO'), { api, src, painter, on: (i, x) => x.error && errors.push(x.error),
    reader: async f => { const { file } = fighterPsk(await loadFighter(src, { id: 'KANO', file: 'KANO_STANDARD' }), 'Body', i => 'zz' + i); return { name: 'x.psk', bytes: new Uint8Array(file), beside: {} }; } });
assert.equal(r.failed, 1);
console.log('hdrun: ok,', s.models.length, 'fighters;', errors.join(' | '));
