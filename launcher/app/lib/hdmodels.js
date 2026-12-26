'use strict';
/*
 * hdmodels.js -- GRAPHICS > HD MODELS: the player's own Mortal Kombat (2011)
 * for PS Vita, looked at, and the models already made from it
 * (docs/mods/HD-MODELS.md).
 *
 * inspect says what a chosen folder is, from its bytes and not its name:
 *
 *   not_mk9     no Asset folder with CHAR_*.xxx in it, or another game's
 *   encrypted   the game, still under the console's file protection (PFS):
 *               not even its text files read. Nothing here undoes that; the
 *               player's own console gives the files readable
 *   unknown     text files read, the packages are no Unreal package known
 *   readable    Unreal packages, all of them or some
 *
 * The game's folder, its Asset folder or any folder with some of its
 * CHAR_*.xxx in it will do: a player short of space copies only those.
 *
 * Nothing is copied: the folder's place is kept (graphics/hd_models.json).
 * The setting itself is umk3.ini's hd_models, and what the game loads are
 * mods with type=skin and hd=1 (src/runtime/mods.c mods_skin_hd).
 *
 * The conversion runs in the window (ui/src/lib/mods/hdrun.js), which asks
 * here for the packages and hands back each fighter's finished files; install
 * puts them in as one mod, whole or not at all. */

const fs = require('fs');
const path = require('path');
const mods = require('./mods');

const SOURCE = path.join('graphics', 'hd_models.json');
const STAGE = path.join('graphics', 'hd_models_new');
/* raised when the conversion changes: models made before are made again */
const PIPELINE = 1;

/* Which package a fighter's default look comes from: the costume equal to
 * UMK3's or the one most like it (docs/mods/HD-MODELS.md). `id` his sheets'
 * name, `model` whose bones he stands on. The rest wait until their variants
 * can be opened and looked at. No Motaro: that game has none. */
const FIGHTERS = [
    { id: 'SCORPION', name: 'Scorpion', from: 'CHAR_Scorpion_E' },
    { id: 'SUBZERO', name: 'Sub-Zero', from: 'CHAR_SubZero_E' },
    { id: 'REPTILE', name: 'Reptile', from: 'CHAR_Reptile_E' },
    { id: 'ERMAC', name: 'Ermac', from: 'CHAR_Ermac_E' },
    { id: 'RAIN', name: 'Rain', from: 'CHAR_Rain_E', model: 'SCORPION' },
    { id: 'NOOBSAIBOT', name: 'Noob Saibot', from: 'CHAR_Noob_E' },
    { id: 'OLDSMOKE', name: 'Smoke', from: 'CHAR_Smoke_E' },
    { id: 'MILEENA', name: 'Mileena', from: 'CHAR_Mileena_E' },
    { id: 'KANO', name: 'Kano', from: 'CHAR_Kano' },
    { id: 'SHAOKAHN', name: 'Shao Kahn', from: 'CHAR_ShaoKahn' },
].map(f => ({ model: f.id, ...f }));
const PACKAGE = /^char_.*\.xxx$/i;

function head(file, n) {
    let fd;
    try {
        fd = fs.openSync(file, 'r');
        const b = Buffer.alloc(n);
        return b.subarray(0, fs.readSync(fd, b, 0, n, 0));
    } catch {
        return Buffer.alloc(0);
    } finally {
        if (fd !== undefined) fs.closeSync(fd);
    }
}

const names = dir => { try { return fs.readdirSync(dir, { withFileTypes: true }); } catch { return []; } };

/* the game's folder (the one with Asset in it), the chosen one or up to
 * three below it: "PS VITA", "app" and "PCSE00023" all do */
function gameDir(dir, depth = 0) {
    const list = names(dir).filter(e => e.isDirectory());
    const asset = list.find(e => e.name.toLowerCase() === 'asset');
    if (asset && names(path.join(dir, asset.name)).some(e => PACKAGE.test(e.name)))
        return { dir, asset: path.join(dir, asset.name) };
    if (names(dir).some(e => e.isFile() && PACKAGE.test(e.name)))
        return { dir, asset: dir };
    if (depth < 3)
        for (const e of list.slice(0, 64)) {
            const hit = gameDir(path.join(dir, e.name), depth + 1);
            if (hit) return hit;
        }
    return null;
}

/* an Unreal package's tag, in either byte order */
const isPackage = b => b.length >= 4 && (b.readUInt32LE(0) === 0x9e2a83c1 || b.readUInt32BE(0) === 0x9e2a83c1);
/* plain text, UTF-8 or UTF-16 */
function isText(b) {
    if (!b.length) return false;
    if ((b[0] === 0xff && b[1] === 0xfe) || (b[0] === 0xfe && b[1] === 0xff)) return true;
    let odd = 0;
    for (const c of b) if (c < 9 || (c > 13 && c < 32) || c > 126) odd++;
    return odd / b.length < 0.05;
}

function inspect(dir) {
    const at = gameDir(dir);
    if (!at) return { status: 'not_mk9', dir };
    const chars = names(at.asset).map(e => e.name).filter(n => PACKAGE.test(n)).sort();
    /* its fighters make it this game, whatever the region's id is */
    if (!chars.some(n => FIGHTERS.some(f => n.toLowerCase().startsWith(f.from.toLowerCase().replace(/_e$/, '')))))
        return { status: 'not_mk9', dir: at.dir };
    const heads = chars.map(n => head(path.join(at.asset, n), 16));
    let status = 'unknown';
    if (heads.some(isPackage)) status = 'readable';
    else {
        const toc = head(path.join(at.dir, 'VITATOC.txt'), 512);
        /* a loose encrypted file says nothing of itself: it is random bytes */
        const loose = at.dir === at.asset && !heads.some(isText);
        const pfs = names(at.dir).some(e => e.isDirectory() && e.name.toLowerCase() === 'sce_pfs');
        if (toc.length ? !isText(toc) : pfs || loose) status = 'encrypted';
    }
    return { status, dir: at.dir, characters: chars.length };
}

/* the HD models installed: mods with type=skin and hd=1, on or not */
function installed(root) {
    const off = new Set(mods.readOrder(root).filter(m => !m.on).map(m => m.folder));
    const base = path.join(root, 'mods');
    return names(base).filter(e => e.isDirectory()).map(e => ({ folder: e.name, info: mods.readIni(path.join(base, e.name, 'mod.ini')) }))
        .filter(m => String(m.info.type || '').toLowerCase() === 'skin' && Number(m.info.hd) === 1)
        .map(m => ({ folder: m.folder, character: String(m.info.character || '').toUpperCase(), on: !off.has(m.folder) }));
}

function source(root) {
    try { return JSON.parse(fs.readFileSync(path.join(root, SOURCE), 'utf8')); } catch { return null; }
}

/* a package beside the chosen game's, by name, any case; null when there is none */
function packageFile(root, name) {
    const s = source(root), at = s && s.dir && gameDir(s.dir);
    if (!at || typeof name !== 'string' || !/^\w+\.(xxx|tfc)$/i.test(name)) return null;
    const hit = names(at.asset).find(e => e.isFile() && e.name.toLowerCase() === name.toLowerCase());
    return hit ? path.join(at.asset, hit.name) : null;
}
function readPackage(root, name) {
    const p = packageFile(root, name);
    return p ? new Uint8Array(fs.readFileSync(p)) : null;
}
/* what a model was made from, so the same file is not converted twice */
function mark(file) {
    const s = fs.statSync(file);
    return [PIPELINE, path.basename(file), s.size, Math.round(s.mtimeMs)].join(' ');
}

const ours = (root, folder) => readIni(root, folder).hd_auto === '1';
const readIni = (root, folder) => mods.readIni(path.join(root, 'mods', folder, 'mod.ini'));

/* each fighter of the list: `done` made from this very file; `ready` to be
 * made; `encrypted`; `missing` from the folder */
function fighters(root, from) {
    const made = installed(root).filter(m => ours(root, m.folder));
    return FIGHTERS.map(f => {
        const has = made.find(m => m.character === f.id);
        const file = from.status === 'none' || from.status === 'not_mk9' ? null : packageFile(root, f.from + '.xxx');
        let state = 'missing';
        if (file) state = !isPackage(head(file, 16)) ? 'encrypted' : has && readIni(root, has.folder).hd_source === mark(file) ? 'done' : 'ready';
        return { ...f, state, installed: !!has };
    });
}

/* One fighter's finished files, { name: bytes }, as the mod "HD <ID>". All is
 * written aside first and then takes the old one's place in one move, so a
 * failure half way leaves the game as it was. What the player added to that
 * mod stays, and so does whether it is on. A folder of that name the launcher
 * did not make is never touched. */
function install(root, id, files) {
    const f = FIGHTERS.find(x => x.id === id);
    const list = f && files && typeof files === 'object' ? Object.entries(files) : [];
    const stem = 'HD_' + id;
    const good = ([n, b]) => b instanceof Uint8Array && b.length > 0 && n.startsWith(stem) && /^\w+(\.skin(\.(mats|bones))?|\.png)$/.test(n);
    if (!list.length || !list.every(good) || !files[stem + '.skin']) return { ok: false, error: 'files' };
    const pkg = packageFile(root, f.from + '.xxx');
    if (!pkg) return { ok: false, error: 'package' };
    const base = path.join(root, 'mods');
    let folder = 'HD ' + id;
    for (let i = 2; fs.existsSync(path.join(base, folder)) && !ours(root, folder); i++) folder = 'HD ' + id + ' ' + i;
    const dest = path.join(base, folder), next = path.join(root, STAGE, id), old = path.join(root, STAGE, id + '.old');
    try {
        /* a crash between the two moves left the player's mod aside */
        if (fs.existsSync(old) && !fs.existsSync(dest)) { fs.mkdirSync(base, { recursive: true }); fs.renameSync(old, dest); }
        fs.rmSync(next, { recursive: true, force: true });
        fs.rmSync(old, { recursive: true, force: true });
        fs.mkdirSync(next, { recursive: true });
        fs.mkdirSync(base, { recursive: true });
        for (const [n, b] of list) fs.writeFileSync(path.join(next, n), b);
        fs.writeFileSync(path.join(next, 'mod.ini'), ['name=HD ' + f.name, 'type=skin', 'hd=1', 'hd_auto=1', 'skin=HD ' + f.name,
            'character=' + id, 'model=' + stem + '.skin', 'category=skin', 'version=1.0', 'author=',
            'description=Made by the launcher from your own copy (GRAPHICS > HD MODELS)', 'hd_source=' + mark(pkg), ''].join('\n'));
        if (fs.existsSync(dest)) {
            const made = new RegExp('^(' + stem + '(_M\\d+(_ICE)?)?\\.(skin|skin\\.mats|skin\\.bones|png)|mod\\.ini|mod\\.meta\\.xml)$', 'i');
            for (const e of names(dest)) if (!made.test(e.name)) fs.cpSync(path.join(dest, e.name), path.join(next, e.name), { recursive: true });
            fs.renameSync(dest, old);
        }
        try { fs.renameSync(next, dest); } catch (err) {
            if (fs.existsSync(old)) fs.renameSync(old, dest);
            throw err;
        }
        fs.rmSync(old, { recursive: true, force: true });
    } catch (err) {
        try { fs.rmSync(next, { recursive: true, force: true }); } catch { /* the next install clears it */ }
        return { ok: false, error: String(err && err.message || err) };
    }
    const order = mods.readOrder(root);
    if (!order.some(m => m.folder === folder)) mods.save(root, [{ folder, on: true }, ...order]);
    mods.setInfo(root, folder, {});         /* its mod.meta.xml */
    return { ok: true, folder };
}

/* what the page shows: the folder kept, looked at again, and the models */
function status(root) {
    const s = source(root), models = installed(root);
    const from = s && s.dir ? inspect(s.dir) : { status: 'none', dir: '' };
    return { source: from, models, ready: models.some(m => m.on), fighters: fighters(root, from) };
}

/* a folder chosen: kept when it is the game, readable or not yet, so a
 * readable copy put in the same place is seen at once */
function importFolder(root, dir) {
    const r = inspect(dir);
    if (r.status !== 'not_mk9') {
        fs.mkdirSync(path.join(root, path.dirname(SOURCE)), { recursive: true });
        fs.writeFileSync(path.join(root, SOURCE), JSON.stringify({ dir: r.dir }, null, 2) + '\n');
    }
    return r;
}

module.exports = { inspect, installed, status, importFolder, readPackage, install, FIGHTERS, SOURCE };
