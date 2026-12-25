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
 *   readable    Unreal packages
 *
 * Nothing is copied: the folder's place is kept (graphics/hd_models.json).
 * The setting itself is umk3.ini's hd_models, and what the game loads are
 * mods with type=skin and hd=1 (src/runtime/mods.c mods_skin_hd). */

const fs = require('fs');
const path = require('path');
const mods = require('./mods');

const SOURCE = path.join('graphics', 'hd_models.json');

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
    if (asset && names(path.join(dir, asset.name)).some(e => /^char_.*\.xxx$/i.test(e.name)))
        return { dir, asset: path.join(dir, asset.name) };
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
    const chars = names(at.asset).map(e => e.name).filter(n => /^char_.*\.xxx$/i.test(n)).sort();
    /* the ninjas make it this game, whatever the region's id is */
    if (!['scorpion', 'subzero', 'shaokahn'].every(w => chars.some(n => n.toLowerCase() === 'char_' + w + '.xxx')))
        return { status: 'not_mk9', dir: at.dir };
    const heads = chars.map(n => head(path.join(at.asset, n), 16));
    let status = 'unknown';
    if (heads.every(isPackage)) status = 'readable';
    else if (!heads.some(isPackage)) {
        const toc = head(path.join(at.dir, 'VITATOC.txt'), 512);
        const pfs = names(at.dir).some(e => e.isDirectory() && e.name.toLowerCase() === 'sce_pfs');
        if (toc.length ? !isText(toc) : pfs) status = 'encrypted';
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

/* what the page shows: the folder kept, looked at again, and the models */
function status(root) {
    const s = source(root), models = installed(root);
    return { source: s && s.dir ? inspect(s.dir) : { status: 'none', dir: '' }, models, ready: models.some(m => m.on) };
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

module.exports = { inspect, installed, status, importFolder, SOURCE };
