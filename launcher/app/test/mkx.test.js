'use strict';
/* lib/mkx.js and lib/warm.js, with made-up folders only. */
const test = require('node:test');
const assert = require('node:assert');
const fs = require('fs');
const os = require('os');
const path = require('path');
const mkx = require('../lib/mkx');
const mods = require('../lib/mods');
const { warm } = require('../lib/warm');

const tmp = () => fs.mkdtempSync(path.join(os.tmpdir(), 'umk3-mkx-'));
const put = (f, b) => { fs.mkdirSync(path.dirname(f), { recursive: true }); fs.writeFileSync(f, b); };
function steamWith(library) {
    const s = tmp();
    put(path.join(s, 'steamapps', 'libraryfolders.vdf'), '"libraryfolders"\n{\n "0"\n {\n  "path" "' + library.replace(/\\/g, '\\\\') + '"\n }\n}\n');
    return s;
}

test('that game is found in another of Steam\'s libraries, and only when it is there', async () => {
    const lib = tmp(), s = steamWith(lib), a = path.join(lib, 'steamapps', 'common', 'MK10', 'Asset');
    assert.strictEqual(mkx.assetIn([s]), null);
    put(path.join(a, 'BGND_Pit_MapAssets.xxx'), Buffer.from('0123456789'));
    assert.strictEqual(mkx.assetIn([s]), a);
    await mkx.find({ steamDirs: [s] });
    assert.deepStrictEqual([...await mkx.range('BGND_Pit_MapAssets', 2, 3)], [50, 51, 52]);
    assert.strictEqual(await mkx.range('../x', 0, 3), null);
    assert.strictEqual(await mkx.range('NOT_THERE', 0, 3), null);
});

test('the lights: whole or not at all, on in the list, made again when the game changes', async () => {
    const root = tmp(), lib = tmp(), s = steamWith(lib), p = path.join(lib, 'steamapps', 'common', 'MK10', 'Asset', 'BGND_Pit_MapAssets.xxx');
    put(p, 'x');
    await mkx.find({ steamDirs: [s] });
    put(path.join(root, 'mods', 'mods.ini'), 'on=Essentials\noff=Rain\n');
    fs.mkdirSync(path.join(root, 'mods', 'Essentials')); fs.mkdirSync(path.join(root, 'mods', 'Rain'));
    assert.strictEqual((await mkx.installLight(root, { 'MKX_PIT.rig': new Uint8Array([1]) })).ok, false);
    assert.strictEqual((await mkx.installLight(root, { 'MKX_DEFAULT.rig': new Uint8Array([1]), '../a.rig': new Uint8Array([1]) })).ok, false);
    assert.strictEqual((await mkx.status(root)).light, false);
    assert.deepStrictEqual(await mkx.installLight(root, { 'MKX_DEFAULT.rig': new Uint8Array([1]), 'MKX_FX.fx': new Uint8Array([2]) }), { ok: true });
    const o = mods.readOrder(root);
    assert.ok(o.some(m => m.folder === mkx.LIGHT && m.on));
    assert.ok(o.some(m => m.folder === 'Rain' && !m.on));
    let st = await mkx.status(root);
    assert.deepStrictEqual([st.game, st.light, st.lightDone, st.ready], [true, true, true, false]);
    put(p, 'xyz');
    assert.strictEqual((await mkx.status(root)).lightDone, false);
});

test('warm: every file once, stopped when asked, nothing when short of memory', async () => {
    const d = tmp(), G = 2 ** 30;
    put(path.join(d, 'a.png'), Buffer.alloc(3000000)); put(path.join(d, 'sub', 'b.skin'), Buffer.alloc(10));
    assert.deepStrictEqual(await warm([d], () => false, 16 * G), { files: 2, bytes: 3000010 });
    assert.strictEqual((await warm([d], () => true, 16 * G)).files, 0);
    assert.strictEqual((await warm([d], () => false, G)).files, 0);
});
