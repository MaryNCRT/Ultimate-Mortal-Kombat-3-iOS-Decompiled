#!/usr/bin/env node
'use strict';
/*
 * build.js -- the game as the library Godot loads (bin/umk3-godot.dll).
 *
 *     node godot/build.js <UMK3 1.2.59 .ipa> [game folder]
 *
 * With a game folder, the project goes to its godot/ too, where the launcher
 * finds it (PLAY > GODOT VERSION); that version's own game/ is left alone.
 *
 * For whoever works on the source. Players never run it: the library holds
 * nothing of the .ipa (tables.js), and the project's first screen takes what
 * the game needs from theirs. Needs no npm install.
 */
const fs = require('fs');
const path = require('path');
const rootDir = path.resolve(__dirname, '..');
const lib = path.join(rootDir, 'launcher', 'app', 'lib');
const ex = f => require(path.join(lib, 'extract', f));
const { ensureToolchain } = require(path.join(lib, 'toolchain.js'));
const { compileGame } = require(path.join(lib, 'compile.js'));
const { emptyTables } = require('./tables.js');

async function main() {
    const ipa = process.argv[2];
    if (!ipa) {
        console.error('usage: node godot/build.js <UMK3 1.2.59 .ipa> [game folder]');
        process.exit(2);
    }
    const buildDir = path.join(__dirname, 'build');
    const bin = path.join(__dirname, 'bin');
    let last = '';
    const say = p => {
        const t = String(p.phase || '');
        if (t !== last && !/^Compiling \[/.test(t)) console.log(t);
        last = t;
    };
    fs.mkdirSync(buildDir, { recursive: true });
    fs.mkdirSync(bin, { recursive: true });
    fs.writeFileSync(path.join(buildDir, '.gdignore'), '');
    const zigExe = await ensureToolchain(say);

    const { WANT_UUID } = ex('ipa.js');
    const zip = ex('zip.js').openZip(path.resolve(ipa));
    let raw;
    try {
        raw = zip.read(zip.namelist().find(n => /^Payload\/[^/]+\.app\/UMK3$/.test(n)));
    } finally {
        zip.close();
    }
    const macho = ex('macho.js').loadMachO(raw);
    if (macho.m.uuid !== WANT_UUID) throw new Error('not version 1.2.59');
    /* a file of the same text is left alone, so it is not compiled again */
    const made = ['logic_tables.c', 'level_info.c', 'seq_data.c', 'gamecode_globals64.c', 'godot_tables.c'];
    const tmp = path.join(buildDir, 'new');
    fs.mkdirSync(tmp, { recursive: true });
    ex('logic_tables.js').extractLogicTables(raw, path.join(tmp, made[0]), path.join(rootDir, 'tools/build/logic_tables.map'));
    ex('level_info.js').extractLevelInfo(raw, path.join(tmp, made[1]), 'UMK3');
    ex('seq_data.js').extractSeqData(raw, path.join(tmp, made[2]), 'UMK3');
    ex('low32_static.js').transformLow32Static([path.join(rootDir, 'src/runtime/gamecode_globals.h')],
        path.join(rootDir, 'src/runtime/gamecode_globals.c'), path.join(tmp, made[3]), 'umk3_globals_fixup');
    const t = emptyTables(tmp, macho, WANT_UUID);
    console.log(`tables: ${t.arrays} arrays left empty, ${t.copies} copies, ${t.bytes} bytes`);
    for (const f of made) {
        const now = fs.readFileSync(path.join(tmp, f), 'utf8'), at = path.join(buildDir, f);
        if (!fs.existsSync(at) || fs.readFileSync(at, 'utf8') !== now) fs.writeFileSync(at, now);
        fs.rmSync(path.join(tmp, f));
    }

    const r = await compileGame({ rootDir, buildDir, destDir: bin, targetArch: 'x64', targetOs: 'windows',
                                  zigExe, godot: true, onProgress: say });
    console.log('built ' + r.exePath);

    /* what is built into the game (godot_host.h, godot_base): the added
     * pictures and the essential mods, from the repository and, over them,
     * from the game folder given */
    const base = path.join(__dirname, 'base');
    const from = [path.join(rootDir, 'launcher'), process.argv[3] && path.resolve(process.argv[3])].filter(Boolean);
    for (const f of from) {
        const t = path.join(f, 'aditional textures');
        if (fs.existsSync(t))
            fs.cpSync(t, path.join(base, 'textures'), { recursive: true, preserveTimestamps: true,
                filter: s => !/custom_palettes/.test(s) });      /* the player's list */
        const e = path.join(f, 'mods', 'Essentials');
        if (fs.existsSync(e))
            fs.cpSync(e, path.join(base, 'mods', 'Essentials'), { recursive: true, preserveTimestamps: true });
    }
    fs.writeFileSync(path.join(base, '.gdignore'), '');

    if (process.argv[3]) {
        const to = path.join(path.resolve(process.argv[3]), 'godot');
        fs.mkdirSync(path.join(to, 'bin'), { recursive: true });
        for (const f of fs.readdirSync(__dirname))
            if (/\.(gd|gd\.uid|tscn|gdshaderinc|gdshaderinc\.uid|gdshader|gdshader\.uid|gdextension|gdextension\.uid|godot|md)$/.test(f) && f !== '.godot')
                fs.copyFileSync(path.join(__dirname, f), path.join(to, f));
        for (const f of ['umk3-godot.dll', 'umk3-godot.pdb', 'EOSSDK-Win64-Shipping.dll', 'eos.ini'])
            if (fs.existsSync(path.join(bin, f)))
                fs.copyFileSync(path.join(bin, f), path.join(to, 'bin', f));
        fs.cpSync(path.join(__dirname, 'tower'), path.join(to, 'tower'), { recursive: true, preserveTimestamps: true });
        fs.cpSync(path.join(__dirname, 'ui'), path.join(to, 'ui'), { recursive: true, preserveTimestamps: true });
        fs.cpSync(base, path.join(to, 'base'), { recursive: true, preserveTimestamps: true });
        console.log('installed in ' + to);
    }
}

main().catch(e => { console.error(e.message || e); process.exit(1); });
