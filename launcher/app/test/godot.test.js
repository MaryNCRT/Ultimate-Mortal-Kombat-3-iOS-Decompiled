'use strict';
const test = require('node:test');
const assert = require('node:assert');
const fs = require('fs');
const os = require('os');
const path = require('path');
const godot = require('../lib/godot');

function folder() {
    const root = fs.mkdtempSync(path.join(os.tmpdir(), 'umk3-godot-'));
    const put = (f, t) => { fs.mkdirSync(path.dirname(path.join(root, f)), { recursive: true }); fs.writeFileSync(path.join(root, f), t); };
    put('umk3.ini', 'width=1\n'); put('mods/A/mod.ini', 'a'); put('save/s', '1'); put('account.ini', 'secret');
    return { root, put };
}

test('the Godot version is offered only with its project and library', async () => {
    const { root, put } = folder(), none = { env: {}, steamDirs: [] };
    assert.deepStrictEqual(await godot.status(root, none), { there: false });
    put('godot/project.godot', ''); put('godot/bin/umk3-godot.dll', '');
    assert.deepStrictEqual(await godot.status(root, none), { there: true, engine: false, ready: false });
    assert.strictEqual((await godot.start(root, '', none)).why, 'engine');
    put('Steam/steamapps/common/Godot Engine/godot.windows.opt.tools.64.exe', '');
    assert.strictEqual((await godot.status(root, { env: {}, steamDirs: [path.join(root, 'Steam')] })).engine, true);
    fs.rmSync(root, { recursive: true });
});

test('its folder is a copy made once, and apart from then on', async () => {
    const { root } = folder(), at = f => path.join(godot.gameDir(root), f);
    assert.strictEqual(await godot.prepare(root), true);
    assert.strictEqual(fs.readFileSync(at('mods/A/mod.ini'), 'utf8'), 'a');
    assert.ok(!fs.existsSync(at('account.ini')));
    fs.writeFileSync(at('mods/A/mod.ini'), 'b');
    assert.strictEqual(await godot.prepare(root), false);
    assert.strictEqual(fs.readFileSync(at('mods/A/mod.ini'), 'utf8'), 'b');
    assert.strictEqual(fs.readFileSync(path.join(root, 'mods/A/mod.ini'), 'utf8'), 'a');
    fs.rmSync(root, { recursive: true });
});
