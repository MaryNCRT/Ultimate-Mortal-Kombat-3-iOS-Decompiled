#!/usr/bin/env node
'use strict';
/* LEGACY: the game as it was in 0.8.6, frozen. This branch starts at that
 * release and takes nothing from the new version's (Mary, 2026-12-25).
 *
 *     node build-legacy.js <UMK3 1.2.59 .ipa> [folder]
 *
 * Compiles from the player's .ipa into game/, or the folder given (never in the repository). The
 * first screen's LEGACY plays that folder's umk3-game64.exe, with its own
 * umk3.ini, mods and save. */
const fs = require('fs');
const path = require('path');
delete process.resourcesPath;              /* run by the launcher's Electron, whose resources hold another version's sources */
const { build } = require('./launcher/app/lib/build.js');

const root = process.argv[3] ? path.resolve(process.argv[3]) : path.join(__dirname, 'game');
const ipa = process.argv[2];
if (!ipa) {
    console.error('usage: node build-legacy.js <UMK3 1.2.59 .ipa>');
    process.exit(2);
}
fs.mkdirSync(root, { recursive: true });
let last = '', pct = 0;
build(root, path.resolve(ipa), 'x64', d => {
    const t = d.phase || d.text || '';
    if (t !== last && !/^Compiling \[|\(\d+%?|res\//.test(t)) console.log(t);
    last = t;
    if (d.pct > pct) console.log((pct = d.pct) + '%');
}, {}).then(r => process.exit(r ? 1 : 0), e => { console.error(String(e && e.message || e).slice(0, 4000)); process.exit(1); });
