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
