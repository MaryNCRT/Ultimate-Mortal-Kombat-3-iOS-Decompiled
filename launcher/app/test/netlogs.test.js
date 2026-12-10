'use strict';

const { test } = require('node:test');
const assert = require('node:assert');
const fs = require('fs');
const os = require('os');
const path = require('path');
const netlogs = require('../lib/netlogs');

const ONLINE = [
    'session log 2026-12-10 10:00:00',
    'Version 0.7.9-beta, 64-bit, built Dec 10 2026',
    'audio: no device "Speakers (Someone\'s Headset)", the system\'s',
    'online ui: button 1 pressed (touch -1,-1, last 350,94, pad 0)',
    'online: findable over the internet (umk3:X89VXBZEK7ZR)',
    'online: connected to Jay (X89V-XBZE-K7ZR) at 83.45.120.7:27560, joining',
    'extra texture: D:\\Games\\UMK3\\res/../a.png (10x10)',
    'rollback: DESYNC at frame 812 -- this side 1234abcd, the other 99aa00ff',
    'online: lobby: the fight of call 1.1 ended 1 - 0',
    'exit: the loop left',
].join('\n');

test('an offline session is not sent', () => {
    assert.equal(netlogs.digest('session log x\ntick 0: task 0\nexit: the loop left', ''), null);
});

test('an online session: its online lines, no IPs, no paths, no device names', () => {
    const d = netlogs.digest(ONLINE, 'D:\\Games\\UMK3');
    assert.equal(d.kind, 'desync');
    assert.equal(d.code, 'X89VXBZEK7ZR');
    assert.equal(d.version, '0.7.9-beta');
    assert.equal(d.summary.desyncs, 1);
    assert.equal(d.summary.fights, 1);
    assert.equal(d.summary.clean_exit, true);
    assert.match(d.body, /connected to Jay \(X89V-XBZE-K7ZR\) at <ip>:27560/);
    assert.doesNotMatch(d.body, /83\.45|Headset|button 1 pressed|Games/);
});

test('sent once: the folder remembers', async () => {
    const root = fs.mkdtempSync(path.join(os.tmpdir(), 'umk3-netlogs-'));
    fs.mkdirSync(path.join(root, 'logs'));
    fs.writeFileSync(path.join(root, 'logs', 'umk3-20261210-100000.log'), ONLINE);
    fs.writeFileSync(path.join(root, 'logs', 'crash-20261210-100500.log'), 'UMK3 crash report\nReason: x');
    fs.writeFileSync(path.join(root, 'logs', 'umk3-20261210-090000.log'), 'session log\nexit: the loop left');
    const got = [];
    const post = async (_r, b) => { got.push(b.kind); return { ok: true }; };
    assert.equal(await netlogs.sendSince(root, 0, post), 2);
    assert.deepEqual(got.sort(), ['crash', 'desync']);
    assert.equal(await netlogs.sendSince(root, 0, post), 0);
});
