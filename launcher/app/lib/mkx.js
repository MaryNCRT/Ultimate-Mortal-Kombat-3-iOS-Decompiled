'use strict';
/*
 * mkx.js -- GRAPHICS > MORTAL KOMBAT X: the player's own copy of that game,
 * found where Steam installed it (nothing is asked, nothing in it is written),
 * and what the launcher has made from it (docs/mods/HD-MODELS.md):
 *
 *   HD MODELS      mods with type=skin and hd=1, a fighter each
 *   MKX LIGHTING   the stages' lights and effects, made here by the window
 *                  (ui/src/lib/mods/hdlight.js, hdfx.js) from its packages
 *
 * Without that game installed neither can be turned on. */
const fs = require('fs');
const path = require('path');
const mods = require('./mods');
const steam = require('./steam');
const vdf = require('./vdf');
const { installed } = require('./hdmodels');

const LIGHT = 'MKX LIGHTING';
/* raised when hdlight.js or hdfx.js make something else: made again */
const PIPELINE = 1;
const PROOF = 'BGND_Pit_MapAssets.xxx';
const FIGHTERS = [
    ['SCORPION', 'Scorpion'], ['SUBZERO', 'Sub-Zero'], ['OLDSUBZERO', 'Classic Sub-Zero'], ['REPTILE', 'Reptile'], ['ERMAC', 'Ermac'],
    ['RAIN', 'Rain'], ['OLDSMOKE', 'Human Smoke'], ['NOOBSAIBOT', 'Noob Saibot'], ['MILEENA', 'Mileena'], ['KITANA', 'Kitana'],
    ['JADE', 'Jade'], ['SONYA', 'Sonya'], ['LIUKANG', 'Liu Kang'], ['KUNGLAO', 'Kung Lao'], ['JAX', 'Jax'], ['KANO', 'Kano'],
    ['SINDEL', 'Sindel'], ['SEKTOR', 'Sektor'], ['CYRAX', 'Cyrax'], ['SMOKE', 'Smoke'],
];

/* its Asset folder in any of Steam's libraries, or null */
function assetIn(steamDirs) {
    for (const dir of steamDirs) {
        const libs = [dir];
        try {
            const t = vdf.parseText(fs.readFileSync(path.join(dir, 'steamapps', 'libraryfolders.vdf'), 'utf8'));
            for (const l of Object.values(t.libraryfolders || t.LibraryFolders || {})) {
                const p = l && typeof l === 'object' ? l.path : l;
                if (typeof p === 'string' && path.isAbsolute(p)) libs.push(p);
            }
        } catch { /* one library, Steam's own */ }
        for (const l of libs) {
            const a = path.join(l, 'steamapps', 'common', 'MK10', 'Asset');
            if (fs.existsSync(path.join(a, PROOF))) return a;
        }
    }
    return null;
}

let g_dir = null;
async function find(opts = {}) {
    if (!opts.steamDirs && g_dir && fs.existsSync(path.join(g_dir, PROOF))) return g_dir;
    g_dir = assetIn(opts.steamDirs || (await steam.findInstalls()).map(i => i.path));
    return g_dir;
}

/* n bytes of one of its packages, from `at`; read only */
async function range(name, at, n) {
    const dir = await find();
    if (!dir || typeof name !== 'string' || !/^\w+$/.test(name) || !(at >= 0) || !(n > 0) || n > 1 << 28) return null;
    let h;
    try {
        h = await fs.promises.open(path.join(dir, name + '.xxx'), 'r');
        const b = Buffer.alloc(n), r = await h.read(b, 0, n, at);
        return new Uint8Array(b.buffer, b.byteOffset, r.bytesRead);
    } catch {
        return null;
    } finally {
        if (h) await h.close();
    }
}

function mark(dir) {
    const s = fs.statSync(path.join(dir, PROOF));
    return [PIPELINE, s.size, Math.round(s.mtimeMs)].join(' ');
}
const lightInfo = root => mods.readIni(path.join(root, 'mods', LIGHT, 'mod.ini'));

async function status(root, opts) {
    const dir = await find(opts), models = installed(root), info = lightInfo(root);
    const has = fs.existsSync(path.join(root, 'mods', LIGHT, 'MKX_DEFAULT.rig'));
    return {
        game: !!dir, dir: dir || '', models,
        ready: !!dir && models.some(m => m.on),
        light: has, lightDone: has && !!dir && info.mkx_source === mark(dir),
        fighters: FIGHTERS.map(([id, name]) => ({ id, name, installed: models.some(m => m.character === id) })),
    };
}

/* the stages' files, { name: bytes }, whole or not at all: written aside, then
 * put in the old ones' place. Anything else in that folder stays. */
async function installLight(root, files) {
    const dir = await find(), list = Object.entries(files || {});
    if (!dir) return { ok: false, error: 'game' };
    if (!files || !files['MKX_DEFAULT.rig'] || !list.every(([n, b]) => /^MKX_[A-Z]+\.(rig|fx)$/.test(n) && b instanceof Uint8Array && b.length))
        return { ok: false, error: 'files' };
    const dest = path.join(root, 'mods', LIGHT);
    try {
        fs.mkdirSync(dest, { recursive: true });
        for (const [n, b] of list) fs.writeFileSync(path.join(dest, n + '.new'), b);
        for (const [n] of list) fs.renameSync(path.join(dest, n + '.new'), path.join(dest, n));
        fs.writeFileSync(path.join(dest, 'mod.ini'), ['name=MKX LIGHTING', 'version=1.0', 'author=',
            'description=Made by the launcher from your own Mortal Kombat X (GRAPHICS)', 'mkx_source=' + mark(dir), ''].join('\n'));
    } catch (e) {
        return { ok: false, error: String(e && e.message || e) };
    }
    const order = mods.readOrder(root);
    if (!order.some(m => m.folder === LIGHT)) mods.save(root, [{ folder: LIGHT, on: true }, ...order]);
    return { ok: true };
}

module.exports = { find, assetIn, range, status, installLight, FIGHTERS, LIGHT };
