'use strict';
/*
 * godot.js -- PLAY > GODOT VERSION: the game inside Godot Engine, a version
 * apart from the one compiled here (godot/README.md).
 *
 *   <game folder>/godot/         the Godot project and its library
 *   <game folder>/godot/game/    that version's own files: res, mods, saves,
 *                                profile, settings
 *
 * Its game folder starts as a copy of this version's own things, once (its
 * res/ too: colours painted over, sounds added); from then on nothing is
 * shared, so what is changed for Godot never reaches the other. What res/
 * lacks is taken from the .ipa by the project's first screen.
 */
const fs = require('fs');
const path = require('path');
const { execFile, spawn } = require('child_process');
const steam = require('./steam');
const vdf = require('./vdf');

const FILES = ['umk3.ini', 'profiles.ini', 'photo_mode.ini', 'eos.ini', 'studio_editor.txt',
               'aditional textures/custom_palettes.ini'];
/* the rest of `aditional textures` and Essentials are built into that
 * version (godot/base) */
const FOLDERS = ['res', 'photos', 'replays', 'save', 'data', 'stage edits', 'graphics', 'lighting', 'aditional textures/custom_palettes', 'mods'];
/* the mods that version has of its own, which are not copied */
const builtIn = root => ['Essentials'].filter(n => fs.existsSync(path.join(home(root), 'base', 'mods', n)));

const home = root => path.join(root, 'godot');
const gameDir = root => path.join(home(root), 'game');
const there = root => fs.existsSync(path.join(home(root), 'project.godot'))
    && fs.existsSync(path.join(home(root), 'bin', 'umk3-godot.dll'));

/* Godot 4: UMK3_GODOT, one put in the godot folder, or Steam's */
async function findGodot(root, opts = {}) {
    const env = opts.env || process.env;
    if (env.UMK3_GODOT && fs.existsSync(env.UMK3_GODOT)) return env.UMK3_GODOT;
    try {
        const own = fs.readdirSync(home(root)).find(n => /^godot.*\.exe$/i.test(n) && !/console/i.test(n));
        if (own) return path.join(home(root), own);
    } catch { /* no folder */ }
    for (const dir of opts.steamDirs || (await steam.findInstalls()).map(i => i.path)) {
        const libs = [dir];
        try {
            const t = vdf.parseText(fs.readFileSync(path.join(dir, 'steamapps', 'libraryfolders.vdf'), 'utf8'));
            for (const l of Object.values(t.libraryfolders || t.LibraryFolders || {})) {
                const p = l && typeof l === 'object' ? l.path : l;
                if (typeof p === 'string' && path.isAbsolute(p)) libs.push(p);
            }
        } catch { /* one library */ }
        for (const l of libs) {
            const at = path.join(l, 'steamapps', 'common', 'Godot Engine');
            try {
                const exe = fs.readdirSync(at).find(n => /^godot.*\.exe$/i.test(n));
                if (exe) return path.join(at, exe);
            } catch { /* not in this one */ }
        }
    }
    return null;
}

async function status(root, opts) {
    if (process.platform !== 'win32' && !opts) return { there: false };
    if (!there(root)) return { there: false };
    return { there: true, engine: !!(await findGodot(root, opts)), ready: fs.existsSync(gameDir(root)) };
}

/* A folder of mods can be gigabytes: Windows' own robocopy, several files at
 * a time. Its codes under 8 are successes. */
function copyFolder(from, to, not) {
    if (process.platform !== 'win32')
        return fs.promises.cp(from, to, { recursive: true, dereference: true, preserveTimestamps: true });
    return new Promise((resolve, reject) => {
        execFile('robocopy', [from, to, '/E', '/MT:8', '/R:2', '/W:1', '/NFL', '/NDL', '/NJH', '/NP',
                              ...(not.length ? ['/XD', ...not.map(n => path.join(from, n))] : [])],
            { windowsHide: true, maxBuffer: 1 << 26 },
            err => (err && !(err.code < 8) ? reject(new Error('robocopy ' + err.code + ': ' + from)) : resolve()));
    });
}

/* The first time: this version's things copied. Under another name until it
 * is whole, so a copy cut short goes on where it stopped. */
async function prepare(root) {
    const to = gameDir(root), part = to + '.part';
    if (fs.existsSync(to)) return false;
    fs.mkdirSync(part, { recursive: true });
    fs.writeFileSync(path.join(part, '.gdignore'), '');
    for (const n of FILES)
        if (fs.existsSync(path.join(root, n))) {
            fs.mkdirSync(path.dirname(path.join(part, n)), { recursive: true });
            fs.copyFileSync(path.join(root, n), path.join(part, n));
        }
    for (const n of FOLDERS)
        if (fs.existsSync(path.join(root, n)))
            await copyFolder(path.join(root, n), path.join(part, n), n === 'mods' ? builtIn(root) : []);
    fs.renameSync(part, to);
    return true;
}

/* LEGACY, the first screen's other version, is a program of its own: its
 * sources come in godot/legacy-src and are compiled from the player's .ipa
 * into godot/legacy, in another process (this one's Electron, as Node). Done
 * again only when the sources are of another build. */
const legacyExe = root => path.join(home(root), 'legacy', 'umk3-game64.exe');
function legacyNeeded(root) {
    const read = f => { try { return fs.readFileSync(f, 'utf8').trim(); } catch { return ''; } };
    const now = read(path.join(home(root), 'legacy-src', 'BUILD'));
    return !!now && (!fs.existsSync(legacyExe(root)) || read(path.join(home(root), 'legacy', 'built-from.txt')) !== now);
}

function buildLegacy(root, ipa, onStep = () => {}) {
    const src = path.join(home(root), 'legacy-src'), to = path.join(home(root), 'legacy');
    fs.mkdirSync(to, { recursive: true });
    fs.writeFileSync(path.join(to, '.gdignore'), '');
    return new Promise(resolve => {
        const child = spawn(process.execPath, [path.join(src, 'build-legacy.js'), ipa, to],
            { cwd: src, windowsHide: true, env: { ...process.env, ELECTRON_RUN_AS_NODE: '1' }, stdio: ['ignore', 'pipe', 'pipe'] });
        let said = '';
        const hear = d => {
            said = (said + d).slice(-8000);
            const m = [...String(d).matchAll(/^(\d+)%/gm)].pop();
            if (m) onStep(Number(m[1]));
        };
        child.stdout.on('data', hear);
        child.stderr.on('data', hear);
        child.once('error', e => resolve({ ok: false, error: e.message }));
        child.once('exit', code => {
            const ok = code === 0 && fs.existsSync(legacyExe(root));
            if (ok) fs.copyFileSync(path.join(src, 'BUILD'), path.join(to, 'built-from.txt'));
            resolve({ ok, error: ok ? '' : said });
        });
    });
}

/* The stages the game has no picture for: the launcher's (main.js stagepics),
 * where GOLD and LEGACY look for them. One already there is kept. */
const STAGES = path.join('aditional textures', 'stages');
function stagePictures(root) {
    let names = [];
    try { names = fs.readdirSync(path.join(root, STAGES)).filter(n => /\.png$/i.test(n)); } catch { return; }
    for (const to of [gameDir(root), path.join(home(root), 'legacy')]) {
        if (!fs.existsSync(to)) continue;
        try {
            fs.mkdirSync(path.join(to, STAGES), { recursive: true });
            for (const n of names)
                if (!fs.existsSync(path.join(to, STAGES, n)))
                    fs.copyFileSync(path.join(root, STAGES, n), path.join(to, STAGES, n));
        } catch (err) { console.error('stage pictures: ' + err.message); }   /* never stops the game */
    }
}

/* Godot reads a project's library from .godot/, which it makes itself */
function importProject(root, exe) {
    if (fs.existsSync(path.join(home(root), '.godot', 'extension_list.cfg'))) return Promise.resolve();
    return new Promise(resolve => {
        execFile(exe, ['--headless', '--path', home(root), '--import'], { timeout: 120000, windowsHide: true }, () => resolve());
    });
}

/* { ok, child } or { ok: false, why: 'missing' | 'engine' | 'copy' } */
async function start(root, ipa, opts = {}) {
    if (!there(root)) return { ok: false, why: 'missing' };
    const exe = await findGodot(root, opts);
    if (!exe) return { ok: false, why: 'engine' };
    try {
        await prepare(root);
    } catch (err) {
        return { ok: false, why: 'copy', error: err.message };
    }
    /* LEGACY not compiled never stops the other: the first screen says so */
    if (ipa && fs.existsSync(ipa) && legacyNeeded(root)) {
        const r = await buildLegacy(root, ipa, opts.onLegacy);
        if (!r.ok) console.error('legacy: ' + r.error);
    }
    stagePictures(root);
    await importProject(root, exe);
    const env = { ...process.env, UMK3_GAME_DIR: gameDir(root) };
    if (ipa && fs.existsSync(ipa)) env.UMK3_GODOT_IPA = ipa;    /* the one chosen in COMPILE */
    const child = spawn(exe, ['--path', home(root)], { cwd: home(root), env, detached: true, stdio: 'ignore' });
    return { ok: true, child };
}

module.exports = { status, start, prepare, legacyNeeded, buildLegacy, stagePictures, findGodot, gameDir };
