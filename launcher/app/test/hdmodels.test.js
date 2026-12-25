'use strict';
/* lib/hdmodels.js: what a chosen PS Vita folder is taken for, and which mods
 * count as HD models. Made-up files only. */
const test = require('node:test');
const assert = require('node:assert');
const fs = require('fs');
const os = require('os');
const path = require('path');
const crypto = require('crypto');
const hd = require('../lib/hdmodels');

const tmp = () => fs.mkdtempSync(path.join(os.tmpdir(), 'umk3-hd-'));
const put = (f, b) => { fs.mkdirSync(path.dirname(f), { recursive: true }); fs.writeFileSync(f, b); };
const PKG = Buffer.from([0xc1, 0x83, 0x2a, 0x9e, 0, 0, 0, 0]);
function game(root, pkg, toc) {
    const g = path.join(root, 'app', 'PCSE00000');
    for (const n of ['Scorpion', 'SubZero', 'ShaoKahn']) put(path.join(g, 'Asset', 'CHAR_' + n + '.xxx'), pkg());
    if (toc) put(path.join(g, 'VITATOC.txt'), toc);
    return g;
}

test('a folder: readable, encrypted, unknown, another game', () => {
    const a = tmp(), b = tmp(), c = tmp(), d = tmp();
    const g = game(a, () => PKG, 'Asset\\Core.xxx 1\r\n');
    assert.deepStrictEqual(hd.inspect(a), { status: 'readable', dir: g, characters: 3 });
    assert.strictEqual(hd.inspect(g).status, 'readable');
    game(b, () => crypto.randomBytes(64), crypto.randomBytes(512));
    assert.strictEqual(hd.inspect(b).status, 'encrypted');
    game(c, () => Buffer.alloc(64, 7), 'Asset\\Core.xxx 1\r\n');
    assert.strictEqual(hd.inspect(c).status, 'unknown');
    put(path.join(d, 'Asset', 'CHAR_Other.xxx'), PKG);
    assert.strictEqual(hd.inspect(d).status, 'not_mk9');
    assert.strictEqual(hd.inspect(path.join(d, 'nowhere')).status, 'not_mk9');
});

test('import keeps the game\'s place, never another folder\'s', () => {
    const root = tmp(), v = tmp();
    assert.strictEqual(hd.importFolder(root, v).status, 'not_mk9');
    assert.strictEqual(hd.status(root).source.status, 'none');
    game(v, () => PKG, 'text');
    hd.importFolder(root, v);
    assert.strictEqual(hd.status(root).source.status, 'readable');
    assert.strictEqual(hd.status(root).ready, false);
});

test('HD models: type=skin and hd=1, off ones do not make the setting ready', () => {
    const root = tmp();
    put(path.join(root, 'mods', 'A', 'mod.ini'), 'type=skin\nhd=1\ncharacter=scorpion\n');
    put(path.join(root, 'mods', 'B', 'mod.ini'), 'type=skin\ncharacter=SONYA\n');
    assert.deepStrictEqual(hd.status(root).models, [{ folder: 'A', character: 'SCORPION', on: true }]);
    assert.strictEqual(hd.status(root).ready, true);
    put(path.join(root, 'mods', 'mods.ini'), 'off=A\n');
    assert.strictEqual(hd.status(root).ready, false);
});

test('a folder with only some packages, and the Asset folder itself', () => {
    const v = tmp(), a = tmp(), e = tmp();
    put(path.join(v, 'CHAR_Scorpion_E.xxx'), PKG);
    assert.deepStrictEqual(hd.inspect(v), { status: 'readable', dir: v, characters: 1 });
    const g = game(a, () => PKG, 'text');
    assert.strictEqual(hd.inspect(path.join(g, 'Asset')).status, 'readable');
    put(path.join(e, 'CHAR_Kano.xxx'), crypto.randomBytes(64));
    assert.strictEqual(hd.inspect(e).status, 'encrypted');
});

test('install: whole or not at all, converted once, the player\'s own things kept', () => {
    const root = tmp(), v = tmp(), pkg = path.join(v, 'CHAR_Scorpion_E.xxx');
    put(pkg, PKG);
    put(path.join(v, 'CHAR_Kano.xxx'), crypto.randomBytes(64));
    hd.importFolder(root, v);
    const row = id => hd.status(root).fighters.find(f => f.id === id);
    assert.strictEqual(row('SCORPION').state, 'ready');
    assert.strictEqual(row('KANO').state, 'encrypted');
    assert.strictEqual(row('RAIN').state, 'missing');
    assert.deepStrictEqual([...hd.readPackage(root, 'char_scorpion_e.xxx')], [...PKG]);
    for (const n of ['../umk3.ini', 'CHAR_Nobody.xxx', '..\\x.xxx', null]) assert.strictEqual(hd.readPackage(root, n), null);
    const b = n => new Uint8Array([n]), ok = n => ({ 'HD_SCORPION.skin': b(n), 'HD_SCORPION.skin.mats': b(n), 'HD_SCORPION_M1.png': b(n), 'HD_SCORPION_M1_ICE.png': b(n) });
    const dir = path.join(root, 'mods', 'HD SCORPION');
    for (const bad of [{}, { 'HD_SCORPION_M1.png': b(1) }, { ...ok(1), '../a.png': b(1) }, { ...ok(1), 'KANO.png': b(1) }, { ...ok(1), 'HD_SCORPION.skin': new Uint8Array(0) }])
        assert.strictEqual(hd.install(root, 'SCORPION', bad).ok, false);
    assert.strictEqual(hd.install(root, 'MOTARO', ok(1)).ok, false);
    assert.strictEqual(fs.existsSync(dir), false);
    /* a folder of that name the player made is not touched */
    put(path.join(dir, 'mod.ini'), 'name=mine\n');
    assert.deepStrictEqual(hd.install(root, 'SCORPION', ok(1)), { ok: true, folder: 'HD SCORPION 2' });
    assert.strictEqual(fs.readFileSync(path.join(dir, 'mod.ini'), 'utf8'), 'name=mine\n');
    assert.strictEqual(row('SCORPION').state, 'done');
    assert.strictEqual(hd.status(root).ready, true);
    /* another copy of the package: made again over the first */
    const two = path.join(root, 'mods', 'HD SCORPION 2');
    put(path.join(two, 'XMAS_HAT.ini'), 'hat');
    require('../lib/mods').save(root, [{ folder: 'HD SCORPION 2', on: false }]);
    fs.appendFileSync(pkg, 'x');
    assert.strictEqual(row('SCORPION').state, 'ready');
    const less = ok(2);
    delete less['HD_SCORPION_M1_ICE.png'];
    assert.strictEqual(hd.install(root, 'SCORPION', less).folder, 'HD SCORPION 2');
    assert.deepStrictEqual(fs.readdirSync(two).sort(), ['HD_SCORPION.skin', 'HD_SCORPION.skin.mats', 'HD_SCORPION_M1.png', 'XMAS_HAT.ini', 'mod.ini', 'mod.meta.xml']);
    assert.strictEqual(fs.readFileSync(path.join(two, 'HD_SCORPION.skin'))[0], 2);
    assert.strictEqual(hd.status(root).models[0].on, false);
    assert.deepStrictEqual(fs.readdirSync(path.join(root, 'graphics', 'hd_models_new')), []);
});
