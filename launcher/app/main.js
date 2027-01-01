/* UMK3-Launcher (Electron) main process.
 *
 * A compact, frameless arcade window that can be resized freely (corner-grip
 * scale, or maximize).  Any existing umk3.ini beside the game is read at
 * start and every change is written to it immediately, exactly like the old
 * launcher.c.  The renderer is a plain HTML/CSS/JS page; it talks to this
 * process over contextBridge (no nodeIntegration).
 *
 * Packaged unpacked (npm run dist -> dist/win-unpacked), shipped in
 * launcher\bin\ behind the stub UMK3-Launcher.exe (launcher/stub/).
 */
'use strict';

const { app, BrowserWindow, ipcMain, dialog, nativeImage, net, Notification, shell, safeStorage, screen } = require('electron');
const path = require('path');
const fs = require('fs');
const ini = require('./lib/ini');
const dlss5 = require('./lib/dlss5');
const hdmodels = require('./lib/hdmodels');
const godot = require('./lib/godot');
const rootm = require('./lib/root');
const bld = require('./lib/build');
const upd = require('./lib/update');
const prof = require('./lib/profiles');
const mods = require('./lib/mods');
const mkx = require('./lib/mkx');
const { warm } = require('./lib/warm');
const hub = require('./lib/hub');
const patrons = require('./lib/patrons');
const netlogs = require('./lib/netlogs');
const replays = require('./lib/replays');
const account = require('./lib/account');
account.setVault(safeStorage);          /* the session token sealed by the system */
const artwork = require('./lib/artwork');
const steamsync = require('./lib/steamsync');
artwork.setVault(safeStorage);          /* the SteamGridDB key, the same way */

let g_win = null;
let g_root = null;
let g_cfg = null;

/* bring up the packaged build's errors to the surface (UMK3_LAUNCHER_SHOT;
 * not UMK3_SHOT, which the game itself reads and would inherit); the
 * portable wrapper detaches, so nothing would otherwise reach the console. */
function dbg(msg) {
    const where = process.env.UMK3_LAUNCHER_SHOT;
    if (!where)
        return;
    try {
        require('fs').appendFileSync(where.replace(/\.png[^.]*$/i, '.main.log'),
            new Date().toISOString() + ' ' + msg + '\n');
    } catch (err) { /* ignore */ }
}

process.on('uncaughtException', err => {
    dbg('uncaughtException: ' + (err && err.stack || err));
});
process.on('unhandledRejection', err => {
    dbg('unhandledRejection: ' + (err && err.stack || err));
});

function getWritableExeDir() {
    if (process.env.APPIMAGE)
        return path.dirname(process.env.APPIMAGE);
    if (process.env.PORTABLE_EXECUTABLE_DIR)
        return process.env.PORTABLE_EXECUTABLE_DIR;
    return path.dirname(process.execPath);
}

function findRoot() {
    if (process.env.UMK3_ROOT)
        return path.resolve(process.env.UMK3_ROOT);
    if (app.isPackaged)
        return getWritableExeDir();
    const exeDir = getWritableExeDir();
    return rootm.findRoot([
        process.cwd(),
        exeDir,
    ]);
}

/* Started without the stub (the bin exe directly, a shortcut), its location
 * says nothing certain about where the game lives; when the heuristics above
 * still fail -- e.g. launched from a shortcut or the search box -- remember
 * the folder chosen / found once, in the roaming profile. */
function savedRoot() {
    const f = path.join(app.getPath('appData'), 'umk3-launcher', 'root.json');
    try {
        const r = JSON.parse(fs.readFileSync(f, 'utf8'));
        return r && typeof r.root === 'string' && r.root ? r.root : null;
    } catch (err) {
        return null;
    }
}

function saveRoot(root) {
    const f = path.join(app.getPath('appData'), 'umk3-launcher', 'root.json');
    try {
        fs.mkdirSync(path.dirname(f), { recursive: true });
        fs.writeFileSync(f, JSON.stringify({ root }));
    } catch (err) { /* non-fatal */ }
}

async function resolveRoot() {
    let r = findRoot();
    if (!r && savedRoot() && rootm.looksLikeRoot(savedRoot()))
        r = savedRoot();
    if (!r) {
        const picked = await dialog.showOpenDialog({
            title: 'UMK3 LAUNCHER: Select game folder',
            properties: ['openDirectory'],
            message: 'Select the folder containing the game (the folder with src or umk3-game).',
        });
        r = picked.canceled ? null : picked.filePaths[0];
        if (r && !rootm.looksLikeRoot(r)) {
            dialog.showMessageBox({
                type: 'error',
                message: 'That folder does not look like a game installation (missing src folder or game executable).',
            });
            r = null;
        }
    }
    if (r)
        saveRoot(r);
    return r;
}

function send(channel, data) {
    if (g_win && !g_win.isDestroyed())
        g_win.webContents.send(channel, data);
}

/* 0.5.5 (Mary): the window as it was when the launcher closed -- its size
 * and place, maximized, fullscreen -- in window.json beside root.json (the
 * roaming profile). A place no screen shows any more is not taken. */
function windowFile() {
    return path.join(app.getPath('appData'), 'umk3-launcher', 'window.json');
}
function savedWindow() {
    try {
        const w = JSON.parse(fs.readFileSync(windowFile(), 'utf8'));
        if (!w || !(w.width >= 640 && w.height >= 480))
            return null;
        if (Number.isFinite(w.x) && Number.isFinite(w.y)) {
            const seen = screen.getAllDisplays().some(d => {
                const a = d.workArea;
                return w.x + 100 > a.x && w.y + 40 > a.y && w.x < a.x + a.width - 100 && w.y < a.y + a.height - 40;
            });
            if (!seen) { delete w.x; delete w.y; }
        }
        return w;
    } catch (err) {
        return null;
    }
}
function saveWindow() {
    if (!g_win || g_win.isDestroyed())
        return;
    try {
        const b = g_win.getNormalBounds();
        fs.mkdirSync(path.dirname(windowFile()), { recursive: true });
        fs.writeFileSync(windowFile(), JSON.stringify({
            x: b.x, y: b.y, width: b.width, height: b.height,
            maximized: g_win.isMaximized(), fullscreen: g_win.isFullScreen(),
        }));
    } catch (err) { /* not kept */ }
}

function createWindow() {
    const sw = process.env.UMK3_LAUNCHER_SIZE ? null : savedWindow();
    g_win = new BrowserWindow({
        /* 4:3 by default; the page scales with the window (styles.css --u),
         * any size or fullscreen (F11), as it was last (window.json).
         * UMK3_LAUNCHER_SIZE=WxH: dev aid. */
        width: Number((process.env.UMK3_LAUNCHER_SIZE || '').split('x')[0]) || (sw && sw.width) || 1280,
        height: Number((process.env.UMK3_LAUNCHER_SIZE || '').split('x')[1]) || (sw && sw.height) || 768,
        ...(sw && Number.isFinite(sw.x) ? { x: sw.x, y: sw.y } : {}),
        minWidth: 640,
        minHeight: 480,
        useContentSize: true,
        resizable: true,
        maximizable: true,
        fullscreenable: true,
        frame: false,
        backgroundColor: '#050505',
        icon: path.join(__dirname, 'build', 'icon.ico'),
        show: false,
        webPreferences: {
            preload: path.join(__dirname, 'preload.js'),
            contextIsolation: true,
            nodeIntegration: false,
        },
    });
    g_win.setMenu(null);
    /* The window and taskbar icon: icon.png in the game folder if the player
     * put one there, else the launcher's own, build/icon.ico. */
    for (const f of ['icon.png']) {
        const p = g_root ? path.join(g_root, f) : null;
        if (p && fs.existsSync(p)) {
            g_win.setIcon(nativeImage.createFromPath(p));
            break;
        }
    }
    g_win.webContents.on('did-fail-load', (_e, code, desc) =>
        dbg('did-fail-load ' + code + ' ' + desc));
    g_win.webContents.on('render-process-gone', (_e, d) =>
        dbg('render-process-gone ' + d.reason));
    g_win.webContents.on('console-message', (_e, level, message) => {
        if (level >= 2)
            dbg('console<' + level + '>: ' + message);
    });
    /* UMK3_LAUNCHER_SEC=<section>: open on that page (with the shot aid);
     * UMK3_LAUNCHER_PICK=<kind>/<id>[@<clip>]: the MODS viewer opens that */
    /* the launcher is one page: a drop, a link or a back button that would
     * take the window elsewhere is refused (the page showed "500") */
    g_win.webContents.on('will-navigate', e => e.preventDefault());
    g_win.loadFile(path.join(__dirname, 'renderer', 'index.html'),
                   { query: { sec: process.env.UMK3_LAUNCHER_SEC || '', pick: process.env.UMK3_LAUNCHER_PICK || '' } });
    g_win.webContents.once('did-finish-load', () => dbg('did-finish-load'));
    /* the shot aid shows the window without taking the focus from
     * whatever the person at the computer is doing */
    g_win.once('ready-to-show', () => {
        if (sw && sw.maximized)
            g_win.maximize();
        if (sw && sw.fullscreen)
            g_win.setFullScreen(true);
        if (process.env.UMK3_LAUNCHER_SHOT)
            g_win.showInactive();
        else
            g_win.show();
    });
    g_win.on('close', saveWindow);
    g_win.on('closed', () => { g_win = null; });
}

/* ------------------------------------------------------------- ipc ---- */

/* The title logo ships inside the launcher (renderer/logo.png), so it is
 * there the moment the window opens; logo.png in the game folder, if the
 * player put one there, replaces it. */
/* 0.5.5: the start's pictures read without holding the main process (its
 * reads one after another, synchronous, kept the settings' answer waiting:
 * 3.1 s of a cold start) */
ipcMain.handle('logo:get', async () => {
    try {
        const p = path.join(g_root, 'logo.png');
        return 'data:image/png;base64,' + (await fs.promises.readFile(p)).toString('base64');
    } catch (err) {
        return null;
    }
});

/* The picture inside the home screen's small ring, as the console's main
 * menu shows the game: "aditional textures/image.png" -- the game folder's
 * (the compile copies it there, and the player may replace it), else the
 * one the release carries under launcher/ (Linux: in resources/), so it is
 * there before the first compile. None: an empty ring. */
ipcMain.handle('hero:get', async () => {
    const dirs = [path.join(g_root, 'aditional textures'),
                  path.join(g_root, 'launcher', 'aditional textures')];
    if (process.resourcesPath)
        dirs.push(path.join(process.resourcesPath, 'launcher', 'aditional textures'));
    dirs.push(path.join(__dirname, '..', 'aditional textures'));
    for (const d of dirs) {
        for (const n of ['image.png', 'image.jpg']) {
            try {
                return 'data:image/' + (n.endsWith('png') ? 'png' : 'jpeg') + ';base64,'
                       + (await fs.promises.readFile(path.join(d, n))).toString('base64');
            } catch (err) { /* the next */ }
        }
    }
    return null;
});

/* arch= in umk3.ini: which exe is built and played (x86 or x64). */
function arch() {
    return (g_cfg || ini.load(path.join(g_root, 'umk3.ini'))).arch;
}

/* The exe asked for its pads and monitors: the chosen one, else the other. */
function anyExe() {
    for (const a of [arch(), arch() === 'x64' ? 'x86' : 'x64']) {
        const exe = path.join(g_root, ini.gameExe(a));
        if (fs.existsSync(exe))
            return exe;
    }
    return null;
}

/* The essential mods kept up to date by themselves (Mary, 0.8.1): once the
 * game is compiled and ESSENTIAL MODS is on (umk3.ini essentials=1), every
 * start of the launcher -- the first one after an update too, which
 * apply.ps1 starts -- brings each essential mod of the MOD HUB up to its
 * version, quietly; a new game version can need a newer ESSENTIALS (0.8.0:
 * Noob Saibot's files). Not while the game runs; a failure only logs. */
let g_essBusy = false;
async function autoEssentials() {
    if (g_essBusy || g_child || !g_root)
        return;
    const cfg = g_cfg || ini.load(path.join(g_root, 'umk3.ini'));
    if (cfg.essentials === false || !anyExe())
        return;
    g_essBusy = true;
    try {
        const n = await hub.essentials(net.fetch, g_root, text => dbg(text));
        if (n > 0)
            send('hub:progress', { essentials: n, done: true });
    } catch (err) {
        dbg('essential mods: the hub could not be read (' + err.message + ')');
    } finally {
        g_essBusy = false;
    }
}

ipcMain.handle('root:get', () =>
    ({ root: g_root, ready: ini.gameReady(g_root, arch()),
       builtAt: ini.gameBuiltAt(g_root, arch()), version: app.getVersion(),
       /* both compiled: JUGAR offers the choice (Windows only) */
       both: process.platform === 'win32' && ini.gameReady(g_root, 'x86') && ini.gameReady(g_root, 'x64'),
       /* none compiled yet: the menu shows COMPILE alone */
       any: ini.gameReady(g_root, 'x64') || (process.platform === 'win32' && ini.gameReady(g_root, 'x86')) }));

/* The first compile done: the launcher opens again with the whole menu. */
ipcMain.handle('app:relaunch', () => {
    saveWindow();
    app.relaunch();
    app.exit(0);
});

/* The primary monitor's size in pixels (not Windows' scaled units). */
function screenPixels() {
    try {
        const d = screen.getPrimaryDisplay();
        const k = d.scaleFactor || 1;
        return { w: Math.round(d.size.width * k), h: Math.round(d.size.height * k) };
    } catch (_) {
        return null;
    }
}

/* The .ipa, remembered for every copy of the launcher (Mary 2026-12-24): a
 * new version unpacked in a folder of its own started with no .ipa chosen.
 * Kept beside root.json; used only while the file is still there, and never
 * over one this folder's umk3.ini names. */
const ipaFile = () => path.join(app.getPath('appData'), 'umk3-launcher', 'ipa.json');

function rememberIpa(p) {
    if (!p || !fs.existsSync(p) || savedIpa() === p)
        return;
    try {
        fs.mkdirSync(path.dirname(ipaFile()), { recursive: true });
        fs.writeFileSync(ipaFile(), JSON.stringify({ ipa: p }));
    } catch (err) { /* non-fatal */ }
}

function savedIpa() {
    try {
        const p = JSON.parse(fs.readFileSync(ipaFile(), 'utf8')).ipa;
        return typeof p === 'string' && p && fs.existsSync(p) ? p : '';
    } catch (err) {
        return '';
    }
}

/* umk3.ini did not exist when the launcher opened: the first start's
 * preset window offers no KEEP MY SETTINGS (0.4.4) */
let g_freshIni = null;

ipcMain.handle('config:load', () => {
    const p = path.join(g_root, 'umk3.ini');
    if (g_freshIni === null)
        g_freshIni = !fs.existsSync(p);
    if (!fs.existsSync(p)) {
        /* a new folder (0.4.4, Mary): the screen's largest resolution,
         * borderless, the on-screen controls hidden */
        ini.save(p, ini.fitScreen(ini.defaultConfig(), screenPixels()));
    }
    g_cfg = ini.load(p);
    if (g_cfg.ipa && fs.existsSync(g_cfg.ipa))
        rememberIpa(g_cfg.ipa);
    else if (savedIpa()) {              /* none here, or it was moved: the last one */
        g_cfg.ipa = savedIpa();
        ini.save(p, g_cfg);
    }
    return JSON.parse(JSON.stringify(g_cfg));
});

/* The first start's choice, ORIGINAL or ENHANCED (or the settings kept). */
ipcMain.handle('preset:apply', (_ev, name) => {
    const p = path.join(g_root, 'umk3.ini');
    g_cfg = ini.applyPreset(ini.load(p), String(name), screenPixels());
    ini.save(p, g_cfg);
    return JSON.parse(JSON.stringify(g_cfg));
});

/* WHAT'S NEW (0.4.4): lib/whatsnew.json, newest first; `show` when this
 * version has an entry the player has not seen yet. */
ipcMain.handle('whatsnew:get', () => {
    let entries = [];
    try {
        entries = JSON.parse(fs.readFileSync(path.join(__dirname, 'lib', 'whatsnew.json'), 'utf8')).entries || [];
    } catch (_) { entries = []; }
    const cur = app.getVersion().replace(/-beta.*$/, '');
    const seen = (g_cfg || ini.load(path.join(g_root, 'umk3.ini'))).seenVersion;
    return { entries, current: cur, fresh: !!g_freshIni,
             show: seen !== cur && entries.some(e => e.version === cur) };
});

ipcMain.handle('whatsnew:seen', () => {
    const p = path.join(g_root, 'umk3.ini');
    g_cfg = ini.load(p);
    g_cfg.seenVersion = app.getVersion().replace(/-beta.*$/, '');
    ini.save(p, g_cfg);
    return true;
});

ipcMain.handle('config:save', (_ev, delta) => {
    if (!g_cfg || typeof delta !== 'object')
        return g_cfg;
    g_cfg = ini.load(path.join(g_root, 'umk3.ini'));
    /* a delta names only the keys that changed: merge them, never replace
     * the whole set (that wrote "undefined" for every other key) */
    for (const [k, v] of Object.entries(delta)) {
        if (['keys', 'keys5', 'padKeys', 'padKeys5', 'p2Keys', 'p2Keys5',
             'p2PadKeys', 'p2PadKeys5'].includes(k)) {
            if (v && typeof v === 'object')
                Object.assign(g_cfg[k], v);
        } else {
            g_cfg[k] = v;
        }
    }
    ini.save(path.join(g_root, 'umk3.ini'), g_cfg);
    if ('ipa' in delta)
        rememberIpa(g_cfg.ipa);
    return JSON.parse(JSON.stringify(g_cfg));
});

ipcMain.handle('window:close', () => {
    if (g_win)
        g_win.close();
    return true;
});

ipcMain.handle('window:minimize', () => {
    if (g_win)
        g_win.minimize();
    return true;
});

ipcMain.handle('window:maximize', () => {
    if (!g_win)
        return false;
    if (g_win.isMaximized())
        g_win.unmaximize();
    else
        g_win.maximize();
    return g_win.isMaximized();
});

ipcMain.handle('window:fullscreen', () => {
    if (!g_win)
        return false;
    g_win.setFullScreen(!g_win.isFullScreen());
    return g_win.isFullScreen();
});

/* The file picker. On Windows a dialog owned by a fullscreen window opens
 * BEHIND it, so BUSCAR looked dead in fullscreen: leave fullscreen while the
 * picker is up and come back after, and bring it to the front. */
async function pickFile(opts, save = false) {
    const full = g_win.isFullScreen();
    if (full)
        g_win.setFullScreen(false);
    g_win.focus();
    try {
        return save ? await dialog.showSaveDialog(g_win, opts) : await dialog.showOpenDialog(g_win, opts);
    } finally {
        if (full)
            g_win.setFullScreen(true);
    }
}

ipcMain.handle('ipa:browse', async () => {
    if (!g_win)
        return null;
    const r = await pickFile({
        title: 'Choose your UMK3 .ipa',
        properties: ['openFile'],
        filters: [
            { name: 'UMK3 .ipa', extensions: ['ipa'] },
            { name: 'All files', extensions: ['*'] },
        ],
        defaultPath: g_cfg && g_cfg.ipa && fs.existsSync(path.dirname(g_cfg.ipa))
            ? g_cfg.ipa : undefined,
    });
    if (r.canceled || r.filePaths.length === 0)
        return null;
    return r.filePaths[0];
});

/* The picture behind the bars in fullscreen: any PNG the player owns. */
ipcMain.handle('frame:browse', async () => {
    if (!g_win)
        return null;
    const r = await pickFile({
        title: 'Frame picture',
        properties: ['openFile'],
        filters: [{ name: 'PNG', extensions: ['png'] }],
    });
    if (r.canceled || r.filePaths.length === 0)
        return null;
    return r.filePaths[0];
});

/* COMPILE, or REPAIR (`repair`): the broken build files removed, the
 * .ipa's files kept when they are all there, only what needs it compiled
 * (lib/build.js). A failure answers with its summary (`error`). */
ipcMain.handle('build:start', async (_ev, ipa, essential, repair) => {
    if (!ipa || typeof ipa !== 'string')
        return { ok: false, code: -2 };
    if (!fs.existsSync(ipa))
        return { ok: false, code: -3 };
    const code = await bld.build(g_root, ipa, arch(), msg => send('build:data', msg),
                                 { repair: repair === true, fetch: net.fetch });
    const ok = code === 0 && ini.gameReady(g_root, arch());
    if (ok)
        upd.builtAfterUpdate(g_root);   /* the update's game is the one now */
    /* ESSENTIAL MODS ticked: the hub's essential mods with the game */
    if (ok && essential === true) {
        send('build:data', { phase: 'ESSENTIAL MODS' });
        try {
            await hub.essentials(net.fetch, g_root, text => send('build:data', { text }));
        } catch (err) {
            send('build:data', { text: 'essential mods: the hub could not be read (' + err.message + ')' });
        }
    }
    return { ok, code, error: ok ? '' : (bld.build.lastError || '') };
});

ipcMain.handle('build:cancel', () => bld.cancelBuild());

/* VERIFY (0.5.6): the game folder checked, nothing changed; its lines go to
 * the console as a compile's do. { need, error } */
ipcMain.handle('build:verify', async () => {
    try {
        const r = await bld.verifyFolder(g_root, arch(), net.fetch, text => send('build:data', { text }));
        return { need: r.need, unchecked: !!r.srcError };
    } catch (err) {
        send('build:data', { text: 'Verify failed: ' + err.message });
        return { need: true, error: err.message };
    }
});

/* ---------------------------------------------------------- updates ---- */

/* The newest release on GitHub and its notes (lib/update.js). The page asks
 * once when it opens and again on CHECK FOR UPDATES; a newer one also
 * gets a Windows notification, once per launch. */
let g_rel = null, g_notified = false;

ipcMain.handle('update:check', async () => {
    try {
        g_rel = await upd.check(net.fetch, app.getVersion());
    } catch (err) {
        return { ok: false, error: err.message, current: app.getVersion() };
    }
    if (g_rel && g_rel.newer && !g_notified && Notification.isSupported()) {
        g_notified = true;
        new Notification({
            title: 'UMK3 — Update available',
            body: g_rel.name + ' (' + g_rel.tag + '). Open it in COMPILE YOUR .IPA.',
        }).show();
    }
    return { ok: true, rel: g_rel, current: app.getVersion() };
});

/* Download, unpack, hand over to update/apply.ps1 and quit: the script copies
 * the files once this launcher is closed and starts it again. */
ipcMain.handle('update:install', async () => {
    if (!g_rel || !g_rel.newer)
        return { ok: false, error: 'no newer version available' };
    try {
        const zip = await upd.download(net.fetch, g_rel, path.join(g_root, 'update'),
            (got, total) => send('update:progress', { got, total }));
        send('update:progress', { got: 1, total: 1, phase: 'install' });
        upd.install(g_root, zip, g_rel);
    } catch (err) {
        return { ok: false, error: err.message };
    }
    /* Mary: the update must land, so nothing may hold a file -- the game
     * is closed and the launcher exits (app.quit can be held up) */
    if (g_child) {
        try { g_child.kill(); } catch (_) { /* gone already */ }
    }
    saveWindow();
    setTimeout(() => app.exit(0), 400);
    return { ok: true };
});

/* An update installed and not yet compiled (lib/update.js needsBuild). */
ipcMain.handle('update:needsBuild', () => upd.needsBuild(g_root));

/* After apply.ps1 restarted us: what it installed, once. */
let g_updResult;
ipcMain.handle('update:result', () => {
    if (g_updResult === undefined)
        g_updResult = upd.takeResult(g_root);
    const r = g_updResult;
    g_updResult = null;
    return r;
});

/* The pads Windows has attached, by name: `umk3-game --list-pads` prints one
 * "pad=value<TAB>name" a line (the game's own search, WinMM and XInput).
 * Empty before the game is compiled. */
ipcMain.handle('pads:list', () => new Promise(resolve => {
    const exe = anyExe();
    if (!exe)
        return resolve([]);
    require('child_process').execFile(exe, ['--list-pads'],
        { cwd: g_root, timeout: 10000, windowsHide: true }, (err, out) => {
            const pads = [];
            for (const line of String(out || '').split(/\r?\n/)) {
                const tab = line.indexOf('\t');
                const value = line.slice(0, tab).trim().toLowerCase();
                if (tab > 0 && /^(xinput|[0-9a-f]{4}:[0-9a-f]{4})$/.test(value))
                    pads.push({ value, name: line.slice(tab + 1).trim() });
            }
            resolve(pads);
        });
}));

/* The monitors, as the game counts them: `umk3-game --list-monitors`
 * prints "index<TAB>name" a line (monitor= in umk3.ini). */
ipcMain.handle('monitors:list', () => new Promise(resolve => {
    const exe = anyExe();
    if (!exe)
        return resolve([]);
    require('child_process').execFile(exe, ['--list-monitors'],
        { cwd: g_root, timeout: 10000, windowsHide: true }, (err, out) => {
            const mons = [];
            for (const line of String(out || '').split(/\r?\n/)) {
                const m = line.match(/^(\d+)\t(.+)$/);
                if (m)
                    mons.push({ value: Number(m[1]), name: m[2].trim() });
            }
            resolve(mons);
        });
}));

/* The GPUs and the sound outputs, as the game sees them: `umk3-game
 * --list-gpus` / `--list-audio` print a name a line (gpu=, audio_device=). */
function listNames(flag) {
    return new Promise(resolve => {
        const exe = anyExe();
        if (!exe)
            return resolve([]);
        require('child_process').execFile(exe, [flag],
            { cwd: g_root, timeout: 10000, windowsHide: true }, (err, out) => {
                /* "gpu<TAB>name" / "audio<TAB>name": the game prints more */
                const tag = flag === '--list-gpus' ? 'gpu\t' : 'audio\t';
                resolve(String(out || '').split(/\r?\n/).filter(s => s.startsWith(tag))
                    .map(s => s.slice(tag.length).trim()).filter(Boolean));
            });
    });
}
ipcMain.handle('gpus:list', () => listNames('--list-gpus'));
ipcMain.handle('audio:list', () => listNames('--list-audio'));

/* VIDEO > DLSS 5 (lib/dlss5.js): what the game says stands in the way, the
 * player's NVIDIA files and consumer add-on imported, the folder opened */
ipcMain.handle('dlss5:status', () => dlss5.status(g_root, anyExe()));
ipcMain.handle('dlss5:import', async () => {
    const picked = await dialog.showOpenDialog(g_win, {
        title: 'DLSS 5: nvngx_dlss.dll, nvngx_dlssnr.dll, renodx-dlss5 / deep-fried-chicken .addon64',
        properties: ['openFile', 'multiSelections'],
        filters: [{ name: 'DLSS 5', extensions: ['dll', 'addon64'] }],
    });
    if (picked.canceled || !picked.filePaths.length)
        return { canceled: true, results: [] };
    return { canceled: false, results: await dlss5.importFiles(g_root, picked.filePaths) };
});
/* GRAPHICS > HD MODELS (lib/hdmodels.js): the player's PS Vita folder */
ipcMain.handle('hdmodels:status', () => hdmodels.status(g_root));
ipcMain.handle('hdmodels:import', async () => {
    const picked = g_win && await pickFile({ title: 'Mortal Kombat (PS Vita)', properties: ['openDirectory'] });
    if (!picked || picked.canceled || !picked.filePaths.length)
        return { canceled: true };
    return { canceled: false, result: hdmodels.importFolder(g_root, picked.filePaths[0]) };
});
ipcMain.handle('hdmodels:package', (_ev, name) => hdmodels.readPackage(g_root, name));
ipcMain.handle('hdmodels:install', (_ev, id, files) => hdmodels.install(g_root, id, files));
/* GRAPHICS > MORTAL KOMBAT X (lib/mkx.js): the player's own copy, from Steam */
ipcMain.handle('mkx:status', () => mkx.status(g_root));
ipcMain.handle('mkx:range', (_ev, name, at, n) => mkx.range(name, at, n));
ipcMain.handle('mkx:light', (_ev, files) => mkx.installLight(g_root, files));
ipcMain.handle('dlss5:open', () => {
    const p = path.join(g_root, dlss5.DIR);
    fs.mkdirSync(p, { recursive: true });
    shell.openPath(p);
});

/* The player's profile (lib/profiles.js): profiles.ini beside the game,
 * which the game's settings menu edits too. One per installation; its id is
 * given the first time and never changes. */
/* ------------------------------------------------------------ account --
 * ACCOUNT (lib/account.js): log in, and the progress kept in the cloud. */

ipcMain.handle('account:status', () => account.status(g_root));
ipcMain.handle('account:register', (_ev, f) => account.register(g_root, f || {}));
ipcMain.handle('account:login', (_ev, f) => account.login(g_root, f || {}));
ipcMain.handle('account:recover', (_ev, f) => account.recover(g_root, f || {}));
ipcMain.handle('account:logout', () => account.logout(g_root));
ipcMain.handle('account:me', () => account.me(g_root));
ipcMain.handle('account:email', (_ev, e) => account.setEmail(g_root, e));
ipcMain.handle('account:password', (_ev, p, n) => account.setPassword(g_root, p, n));
ipcMain.handle('account:delete', (_ev, p) => account.remove(g_root, p));
ipcMain.handle('account:sync', () => account.pull(g_root));
ipcMain.handle('account:resolve', (_ev, which) => account.resolve(g_root, which));
ipcMain.handle('account:scores', (_ev, board) => account.scores(g_root, board));
ipcMain.handle('account:rename', (_ev, name) => account.rename(g_root, String(name || '')));
ipcMain.handle('account:friends', () => account.friends(g_root));
ipcMain.handle('account:find', (_ev, q) => account.findPlayers(g_root, q));
ipcMain.handle('account:addFriend', (_ev, code) => account.addFriend(g_root, String(code || '')));
ipcMain.handle('account:removeFriend', (_ev, code) => account.removeFriend(g_root, String(code || '')));

/* The recovery code, in a window of its own: the stored one, or -- with the
 * password -- a new one. t: the page's texts {title, note, close}. */
ipcMain.handle('account:showRecovery', async (_ev, t, password) => {
    const r = password ? await account.newRecovery(g_root, password) : await account.recovery(g_root);
    if (!r.ok) return r;
    if (!r.recovery) return { ok: true, none: true };
    recoveryWindow(r.recovery, t || {});
    return { ok: true };
});

function recoveryWindow(code, t) {
    const esc = s => String(s || '').replace(/[&<>"']/g, c => '&#' + c.charCodeAt(0) + ';');
    const html = '<!doctype html><html><head><meta charset="utf-8">'
        + '<meta http-equiv="Content-Security-Policy" content="default-src \'none\'; style-src \'unsafe-inline\'; script-src \'unsafe-inline\'">'
        + '<title>' + esc(t.title) + '</title><style>'
        + 'body{margin:0;background:#050505;color:#dfe5ff;font:15px/1.4 Arial,sans-serif;display:flex;flex-direction:column;'
        + 'align-items:center;justify-content:center;height:100vh;padding:0 24px;box-sizing:border-box;text-align:center;user-select:none}'
        + 'h1{font-size:17px;letter-spacing:.06em;margin:0 0 14px}'
        + '.c{font:bold 26px Consolas,monospace;letter-spacing:.12em;color:#7fd4ff;user-select:all;margin:0 0 14px}'
        + 'p{margin:0 0 18px;font-size:13px;color:#ffb347}'
        + 'button{background:#1a2340;color:#fff;border:1px solid #7fd4ff;padding:8px 22px;font:bold 14px Arial;cursor:pointer}'
        + '</style></head><body><h1>' + esc(t.title) + '</h1><div class="c">' + esc(code) + '</div>'
        + '<p>' + esc(t.note) + '</p><button onclick="window.close()">' + esc(t.close) + '</button></body></html>';
    const w = new BrowserWindow({
        width: 560, height: 300, resizable: false, minimizable: false, maximizable: false,
        parent: g_win || undefined, backgroundColor: '#050505', autoHideMenuBar: true,
        icon: path.join(__dirname, 'build', 'icon.ico'),
        webPreferences: { contextIsolation: true, nodeIntegration: false, sandbox: true },
    });
    w.setMenu(null);
    w.webContents.setWindowOpenHandler(() => ({ action: 'deny' }));
    w.webContents.on('will-navigate', e => e.preventDefault());
    w.loadURL('data:text/html;charset=utf-8,' + encodeURIComponent(html));
}

/* Friend requests and invites: asked for every 15 seconds while logged in. A new one gets a
 * Windows notification (a click opens PROFILE > FRIENDS); the count goes to
 * the page, the red dot on PROFILE and FRIENDS. */
const g_frSeen = new Set(), g_invSeen = new Set();

/* The game's ONLINE screen has PROFILE too (FrontEnd.c, gamecode_stubs.c):
 * friends.txt is the account's friends, fight invites and friend requests
 * (received, sent), written with every answer, removed for a guest;
 * online_invite.txt is what the player pressed there, one order a line,
 * sent on and removed:
 *   invite CODE / join CODE / drop CODE    an online fight
 *   add CODE / accept CODE                 a friend request (sent, taken)
 *   reject CODE / cancel CODE / remove CODE   turned down, withdrawn, unfriended
 *   find CODE                              who has this player ID: online_find.txt
 *   rename NAME                            the profile's new name, checked:
 *                                          online_result.txt "rename|ok|NAME",
 *                                          "rename|taken|NAME" or "rename|error|WHY"
 * friends.txt also has "online|N", the players online now (seen by the
 * server in the last minute), and after each friend's line, when that friend
 * has sent a record, "stats|CODE|fights|wins|losses|draws|best_streak|
 * koth_crowns|koth_best|koth_respect|on|message" (on: 1 online now). */
function writeGameFriends(r) {
    const f = g_root && path.join(g_root, 'friends.txt');
    if (!f) return;
    try {
        if (!r) {
            if (fs.existsSync(f)) fs.unlinkSync(f);
            return;
        }
        const clean = s => String(s || '').replace(/[|\r\n]/g, ' ');
        const look = p => String(p.look || '').replace(/[^0-9A-Za-z|-]/g, '');
        const lines = (r.invites || []).map(p => `invite|${p.code}|${clean(p.name)}|${look(p)}`)
            .concat(r.friends.map(p => `friend|${p.code}|${clean(p.name)}|${look(p)}`))
            .concat((r.incoming || []).map(p => `incoming|${p.code}|${clean(p.name)}|${look(p)}`))
            .concat((r.outgoing || []).map(p => `outgoing|${p.code}|${clean(p.name)}|${look(p)}`))
            .concat(r.friends.filter(p => p.stats).map(p => statsLine(p)))
            .concat(Number.isInteger(r.online) ? [`online|${r.online}`] : []);
        const text = lines.join('\n') + '\n';
        if (!fs.existsSync(f) || fs.readFileSync(f, 'utf8') !== text) {
            fs.writeFileSync(f + '.tmp', text);
            fs.renameSync(f + '.tmp', f);
        }
    } catch (_) { /* the next answer writes it */ }
}

/* a player's record as the game reads it (friends.txt, online_player.txt) */
function statsLine(p) {
    const s = p.stats || {};
    const n = k => Math.max(0, s[k] | 0);
    return ['stats', p.code, n('fights'), n('wins'), n('losses'), n('draws'), n('best_streak'),
            n('koth_crowns'), n('koth_best'), n('koth_respect'), p.on ? 1 : 0,
            String(s.msg || '').replace(/[|\r\n]/g, ' ')].join('|');
}

/* The game's record (profiles_record.ini, beside profiles.ini: MY RECORD),
 * sent to the account when it changed, for friends to see on the profile */
let g_statsSent = '';
async function pushStats() {
    let text = '';
    try { text = fs.readFileSync(path.join(g_root, 'profiles_record.ini'), 'utf8'); } catch (_) { return; }
    const get = k => (text.match(new RegExp('^' + k + '=(.*)$', 'm')) || [, ''])[1].trim();
    const c = get('counts').split('|').map(x => parseInt(x, 10) || 0);
    const k = get('koth').split('|').map(x => parseInt(x, 10) || 0);
    const body = { fights: c[0] || 0, wins: c[1] || 0, losses: c[2] || 0, draws: c[3] || 0,
                   best_streak: c[5] || 0, koth_crowns: k[1] || 0, koth_best: k[2] || 0,
                   koth_respect: k[3] || 0, msg: get('msg') };
    const key = JSON.stringify(body);
    if (key === g_statsSent) return;
    const r = await account.putStats(g_root, body).catch(() => null);
    if (r && r.ok) g_statsSent = key;
}

async function gameAsked() {
    const f = g_root && path.join(g_root, 'online_invite.txt');
    if (!f || !fs.existsSync(f)) return;
    let text = '';
    try {
        text = fs.readFileSync(f, 'utf8');
        fs.unlinkSync(f);
    } catch (_) { return; }
    for (const line of text.split(/\r?\n/)) {
        const t = line.trim(), sp = t.indexOf(' ');
        if (sp < 0) continue;
        const what = t.slice(0, sp), arg = t.slice(sp + 1).trim();
        if (what === 'rename') {
            await gameRename(arg);
            continue;
        }
        const code = arg;
        if (!/^[0-9A-Z]{4}-[0-9A-Z]{4}-[0-9A-Z]{4}$/.test(code)) continue;
        if (what === 'invite') await account.invite(g_root, code).catch(() => {});
        /* join: taken; drop: turned down on the game's PROFILE */
        else if (what === 'join' || what === 'drop') await account.dropInvite(g_root, code).catch(() => {});
        else if (what === 'add' || what === 'accept') await account.addFriend(g_root, code).catch(() => {});
        else if (what === 'reject' || what === 'cancel' || what === 'remove')
            await account.removeFriend(g_root, code).catch(() => {});
        else if (what === 'find') await gameFind(code);
        else if (what === 'player') await gamePlayer(code);
    }
    pollFriends();
}

/* the game's results, one line a file, for it to read and remove */
function gameResult(file, line) {
    try {
        const f = path.join(g_root, file);
        fs.writeFileSync(f + '.tmp', line + '\n');
        fs.renameSync(f + '.tmp', f);
    } catch (_) { /* the game asks again */ }
}

/* FIND on the game's PROFILE: the player with this ID, and what they are to
 * this one -- "CODE|name|look|state", state friend, incoming, outgoing, self
 * or none; "-|||notfound", "-|||guest" or "-|||error" */
async function gameFind(code) {
    if (!account.status(g_root).user)
        return gameResult('online_find.txt', '-|||guest');
    const r = await account.findPlayers(g_root, code).catch(() => null);
    if (!r || !r.ok)
        return gameResult('online_find.txt', '-|||error');
    const p = (r.rows || []).find(x => x.code === code);
    if (!p)
        return gameResult('online_find.txt', '-|||notfound');
    const f = await account.friends(g_root).catch(() => null);
    const has = list => !!(f && f.ok && (f[list] || []).some(x => x.code === code));
    const me = prof.load(g_root);
    const state = me && me.id === code ? 'self' : has('friends') ? 'friend'
        : has('incoming') ? 'incoming' : has('outgoing') ? 'outgoing' : 'none';
    const clean = s => String(s || '').replace(/[|\r\n]/g, ' ');
    const look = String(p.look || '').replace(/[^0-9A-Za-z|-]/g, '');
    gameResult('online_find.txt', `${p.code}|${clean(p.name)}|${look}|${state}`);
}

/* A player's profile on the game's PROFILE (a friend, or one FIND found):
 * online_player.txt "player|CODE|name|look" then their "stats|..." line
 * (none if they never sent one); "-|guest", "-|notfound" or "-|error" */
async function gamePlayer(code) {
    if (!account.status(g_root).user)
        return gameResult('online_player.txt', '-|guest');
    const r = await account.player(g_root, code).catch(() => null);
    if (!r || !r.ok)
        return gameResult('online_player.txt', r && r.error === 'no_player' ? '-|notfound' : '-|error');
    const clean = s => String(s || '').replace(/[|\r\n]/g, ' ');
    const look = String(r.look || '').replace(/[^0-9A-Za-z|-]/g, '');
    gameResult('online_player.txt', `player|${r.code}|${clean(r.name)}|${look}`
        + (r.stats ? '\n' + statsLine(r) : ''));
}

/* RENAME on the game's PROFILE: the game saved the name in profiles.ini;
 * with an account the server must take it (one name per player) */
async function gameRename(name) {
    if (!account.status(g_root).user)
        return gameResult('online_result.txt', 'rename|ok|' + name);
    const r = await account.rename(g_root, name).catch(e => ({ ok: false, error: String(e && e.message || e) }));
    if (r.ok)
        gameResult('online_result.txt', 'rename|ok|' + (r.name || name));
    else if (r.error === 'name_taken')
        gameResult('online_result.txt', 'rename|taken|' + (r.name || ''));
    else
        gameResult('online_result.txt', 'rename|error|' + String(r.error || 'error').replace(/[|\r\n]/g, ' '));
}

async function pollFriends() {
    if (!g_root || !g_win) return;
    if (!account.status(g_root).user) {
        writeGameFriends(null);
        return;
    }
    await pushStats().catch(() => {});
    const r = await account.friends(g_root).catch(() => null);
    if (!r || !r.ok || !g_win) return;
    writeGameFriends(r);
    g_win.webContents.send('account:requests', r.incoming.length + (r.invites || []).length, r);
    for (const p of r.invites || []) {
        if (g_invSeen.has(p.code) || !Notification.isSupported())
            continue;
        g_invSeen.add(p.code);
        const n = new Notification({
            title: 'UMK3 — Online fight',
            body: (p.name || p.code) + ' invites you to an online fight. Open PROFILE > FRIENDS to join.',
        });
        n.on('click', () => {
            if (!g_win) return;
            g_win.show();
            g_win.focus();
            g_win.webContents.send('account:openFriends');
        });
        n.show();
    }
    const fresh = r.incoming.filter(p => !g_frSeen.has(p.code));
    r.incoming.forEach(p => g_frSeen.add(p.code));
    if (!fresh.length || !Notification.isSupported())
        return;
    const n = new Notification({
        title: 'UMK3 — Friend request',
        body: (fresh.length === 1 ? (fresh[0].name || fresh[0].code) + ' wants to be your friend.'
                                  : fresh.length + ' new friend requests.') + ' Open PROFILE > FRIENDS.',
    });
    n.on('click', () => {
        if (!g_win) return;
        g_win.show();
        g_win.focus();
        g_win.webContents.send('account:openFriends');
    });
    n.show();
}
ipcMain.handle('account:pollFriends', () => pollFriends());

ipcMain.handle('profile:load', (_ev, name) => prof.load(g_root, name));
ipcMain.handle('profile:update', (_ev, fields) => prof.update(g_root, fields || {}));
ipcMain.handle('profile:reset', (_ev, name) => prof.reset(g_root, name));
ipcMain.handle('profile:icon', (_ev, i) => prof.iconData(g_root, Number(i)));
ipcMain.handle('profile:iconAlt', (_ev, i) => prof.iconAltData(g_root, Number(i)));
ipcMain.handle('profile:iconCol', (_ev, i, n) => prof.iconColData(g_root, Number(i), Number(n)));

/* The key and button pictures (Julio Cacko's Free Input Prompts, CC0), the
 * same the game's menus draw: "aditional textures/glyphs/<set>/<file>.png"
 * beside the game, or the launcher's own copy before the first compile.
 * Every one at once, as data: URLs by "<set>/<file>". */
ipcMain.handle('glyphs:all', async () => {
    const dirs = [path.join(g_root || '', 'aditional textures', 'glyphs'),
                  path.join(g_root || '', 'launcher', 'aditional textures', 'glyphs'),
                  process.resourcesPath ? path.join(process.resourcesPath, 'launcher', 'aditional textures', 'glyphs') : '',
                  path.join(__dirname, '..', 'aditional textures', 'glyphs')].filter(Boolean);
    const out = {};
    for (const d of dirs) {
        let sets;
        try { sets = await fs.promises.readdir(d); } catch (err) { continue; }
        const jobs = [];
        for (const set of sets) {
            let files;
            try { files = await fs.promises.readdir(path.join(d, set)); } catch (err) { continue; }
            for (const f of files) {
                const key = set + '/' + f.slice(0, -4);
                if (f.toLowerCase().endsWith('.png') && !out[key]) {
                    out[key] = '';
                    jobs.push(fs.promises.readFile(path.join(d, set, f)).then(
                        b => { out[key] = 'data:image/png;base64,' + b.toString('base64'); },
                        () => { delete out[key]; }));
                }
            }
        }
        await Promise.all(jobs);        /* every file at once */
        if (Object.keys(out).length) break;
    }
    return out;
});

/* COMPILE SHADERS BEFORE PLAYING: `umk3-game --compile-shaders` opens the
 * renderer umk3.ini names, makes every pipeline it knows (the game's list and
 * what it met before, render/rgl.h), keeps them on disk for the game, and
 * closes; then the game starts. Nothing to do for OpenGL, which says so. */
function compileShaders(exe) {
    return new Promise(resolve => {
        require('child_process').execFile(exe, ['--compile-shaders'],
            { cwd: g_root, timeout: 120000 }, (_err, out) => resolve(String(out || '')));
    });
}

/* While the game runs the launcher steps aside -- its window hidden, once
 * the answer has reached the page -- and when the game closes it comes back
 * as it was, on the page it was on (a replay: REPLAYS). */
function stepAside(child) {
    if (!child || !g_win)
        return;
    const hide = setTimeout(() => g_win && g_win.hide(), 800);
    const started = Date.now();
    /* the leaderboards both ways every ten seconds while it runs */
    let busy = false;
    const tick = setInterval(() => {
        if (busy) return;
        busy = true;
        account.live(g_root).catch(() => {})
            .then(() => patrons.writeFile(g_root)).catch(() => {})   /* ABOUT > PC PORT's list */
            .then(() => { busy = false; });
    }, 10000);
    /* FRIENDS on the game's ONLINE screen: its presses, every two seconds */
    const asks = setInterval(() => gameAsked().catch(() => {}), 2000);
    pollFriends();
    child.once('error', () => { clearTimeout(hide); clearInterval(tick); clearInterval(asks); });
    child.once('exit', () => {
        clearTimeout(hide);
        clearInterval(tick);
        clearInterval(asks);
        /* the game's scores and the progress up to the account
         * (lib/account.js), not waited for */
        account.flushScores(g_root).catch(() => {})
            .then(() => account.claim(g_root)).catch(() => {})
            .then(() => account.push(g_root))
            .then(r => g_win && g_win.webContents.send('account:synced', r), () => {});
        /* an online session's log to the server, kept there a week
         * (lib/netlogs.js); PLAY's box turns it off */
        if (ini.load(path.join(g_root, 'umk3.ini')).netLogs !== false)
            netlogs.sendSince(g_root, started, account.netlog).catch(() => {});
        if (!g_win)
            return;
        g_win.show();
        g_win.focus();
        g_win.webContents.send('game:closed');
    });
}

/* PLAY, or an online fight with a friend (FRIENDS' INVITE and JOIN): the
 * game opens on its ONLINE screen (--screen 51), the one who joins with the
 * friend's code to find (UMK3_ONLINE_FIND). A game already running is told
 * through online_join.txt (gamecode_stubs.c), and the player goes to ONLINE. */
/* The menus' and loading screens' wide pictures (FrontEnd.c, PortWideBG):
 * the game reads PNG only, so `aditional textures/menu.jpg` and `load.jpg`
 * become menu.png and load.png when they are newer (and the 16:9
 * pictures, menu 16.9.jpg and load 16.9.jpg). */
function wideBackgrounds(root) {
    const dir = path.join(root, 'aditional textures');
    for (const n of ['menu', 'load', 'menu 16.9', 'load 16.9']) {
        const jpg = path.join(dir, n + '.jpg'), png = path.join(dir, n + '.png');
        try {
            const js = fs.statSync(jpg);
            let ps = null;
            try { ps = fs.statSync(png); } catch { /* none yet */ }
            if (ps && ps.mtimeMs >= js.mtimeMs) continue;
            const img = nativeImage.createFromPath(jpg);
            if (!img.isEmpty()) fs.writeFileSync(png, img.toPNG());
        } catch { /* no jpg */ }
    }
}

let g_child = null;
/* the game's files into memory while the player is still here (lib/warm.js) */
function warmGame() {
    const on = mods.readOrder(g_root).filter(m => m.on).map(m => path.join(g_root, 'mods', m.folder));
    warm([path.join(g_root, 'res'), path.join(g_root, 'aditional textures'), ...on], () => !!g_child)
        .then(r => dbg('warm: ' + r.files + ' files, ' + Math.round(r.bytes / 1048576) + ' MB'))
        .catch(e => dbg('warm: ' + e));
}
async function startGame(online) {
    if (!ini.gameReady(g_root, arch()))
        return { ok: false };
    if (upd.needsBuild(g_root))         /* an update not yet compiled: that first */
        return { ok: false, rebuild: true };
    if (g_child && online) {
        if (online.join)
            fs.writeFileSync(path.join(g_root, 'online_join.txt'), online.join + '\n');
        return { ok: true, running: true };
    }
    /* the account's progress down first; a conflict is the player's to
     * settle, offline plays on */
    const sync = await account.pull(g_root);
    if (sync.error === 'conflict')
        return { ok: false, conflict: true };
    /* the leaderboards for the game; offline, the last ones stay */
    await account.boards(g_root).catch(() => {});
    wideBackgrounds(g_root);
    /* the patrons for ABOUT > PC PORT (lib/patrons.js); offline, the last list */
    await patrons.writeFile(g_root).catch(() => {});
    if (ini.load(path.join(g_root, 'umk3.ini')).compileShaders)
        await compileShaders(path.join(g_root, ini.gameExe(arch())));
    const child = online
        ? bld.play(g_root, ini.gameExe(arch()), ['--screen', '51'], online.join ? { UMK3_ONLINE_FIND: online.join } : null)
        : bld.play(g_root, ini.gameExe(arch()));
    if (child) {
        g_child = child;
        child.once('exit', () => { if (g_child === child) g_child = null; });
        child.once('error', () => { if (g_child === child) g_child = null; });
    }
    stepAside(child);
    return { ok: true };
}
ipcMain.handle('play', () => startGame(null));

/* PLAY > GODOT VERSION (lib/godot.js): a version apart, with its own folder;
 * the account and the leaderboards stay with this one. */
ipcMain.handle('godot:status', () => godot.status(g_root));
let g_godotStarting = false;
ipcMain.handle('godot:play', async () => {
    if (g_child || g_godotStarting)
        return { ok: false, why: 'running' };
    g_godotStarting = true;
    try {
        let ipa = ini.load(path.join(g_root, 'umk3.ini')).ipa;
        if (godot.legacyNeeded(g_root) && !(ipa && fs.existsSync(ipa))) {     /* LEGACY is made from it */
            const p = await pickFile({ title: 'UMK3 1.2.59 .ipa', properties: ['openFile'], filters: [{ name: 'UMK3 .ipa', extensions: ['ipa'] }] });
            ipa = p.canceled ? '' : p.filePaths[0];
        }
        const r = await godot.start(g_root, ipa, { onLegacy: pct => send('godot:legacy', pct) });
        if (!r.ok)
            return r;
        const child = g_child = r.child;
        const hide = setTimeout(() => g_win && g_win.hide(), 800);
        const back = () => {
            clearTimeout(hide);
            if (g_child !== child)
                return;
            g_child = null;
            if (g_win) {
                g_win.show();
                g_win.focus();
                g_win.webContents.send('game:closed');
            }
        };
        child.once('exit', back);
        child.once('error', back);
        return { ok: true };
    } finally {
        g_godotStarting = false;
    }
});
ipcMain.handle('account:invite', async (_ev, code) => {
    const r = await account.invite(g_root, String(code || ''));
    return r.ok ? { ...(await startGame({})), ok: true } : r;
});
ipcMain.handle('account:joinInvite', async (_ev, code) => {
    code = String(code || '');
    await account.dropInvite(g_root, code).catch(() => {});
    if (!/^[0-9A-Z]{4}-[0-9A-Z]{4}-[0-9A-Z]{4}$/.test(code))
        return { ok: false, error: 'no_player' };
    return startGame({ join: code });
});
ipcMain.handle('account:dropInvite', (_ev, code) => account.dropInvite(g_root, String(code || '')));

/* ------------------------------------------------------------ replays --
 * REPLAYS (lib/replays.js): the last fights the game kept, the ones kept for
 * good, and watching one (the game with --replay). */

const REPLAY_FILTER = [{ name: 'UMK3 replay', extensions: ['umkr'] }];

ipcMain.handle('replays:list', () => replays.list(g_root));
ipcMain.handle('replays:keep', (_ev, name) => replays.keep(g_root, name));
ipcMain.handle('replays:delete', (_ev, folder, name) => replays.remove(g_root, folder, name));
ipcMain.handle('replays:import', async () => {
    if (!g_win)
        return 0;
    const r = await pickFile({ title: 'Replays', properties: ['openFile', 'multiSelections'], filters: REPLAY_FILTER });
    return r.canceled ? 0 : replays.importFiles(g_root, r.filePaths);
});
ipcMain.handle('replays:export', async (_ev, folder, name) => {
    const from = replays.filePath(g_root, folder, name);
    if (!g_win || !from || !fs.existsSync(from))
        return false;
    const r = await pickFile({ title: 'Export replay', defaultPath: name, filters: REPLAY_FILTER }, true);
    if (r.canceled || !r.filePath)
        return false;
    fs.copyFileSync(from, r.filePath);
    return true;
});
ipcMain.handle('replays:open', () => {
    const p = replays.dir(g_root, 'saved');
    fs.mkdirSync(p, { recursive: true });
    shell.openPath(p);
    return true;
});
ipcMain.handle('replays:play', (_ev, folder, name) => {
    if (!ini.gameReady(g_root, arch()) || !replays.filePath(g_root, folder, name))
        return { ok: false };
    if (upd.needsBuild(g_root))
        return { ok: false, rebuild: true };
    stepAside(bld.play(g_root, ini.gameExe(arch()), ['--replay', `replays/${folder}/${name}`]));
    return { ok: true };
});

/* -------------------------------------------------------------- steam --
 * STEAM (lib/steamsync.js, lib/steam.js, lib/artwork.js): the launcher as a
 * non-Steam game, and SteamGridDB's artwork for it downloaded into the game
 * folder and copied into Steam.  A local image goes to the page as a file://
 * URL (the page is a file:// page itself). */

const { pathToFileURL } = require('url');
const withUrl = lib => Object.assign(lib, { items: lib.items.map(i => Object.assign(i, { src: pathToFileURL(i.path).href })) });
/* a choice changed: Steam gets it when the shortcut is there */
async function artChanged(r) {
    if (r && r.ok) {
        try { r.sync = await steamsync.syncIfAdded(g_root); } catch (e) { r.sync = { synced: false, error: String(e.message || e) }; }
    }
    return r;
}

ipcMain.handle('steam:status', () => steamsync.status(g_root));
ipcMain.handle('steam:account', (_ev, ref) => steamsync.chooseAccount(g_root, ref));
/* the button closes Steam itself when it is open, and opens it again after */
ipcMain.handle('steam:add', (_ev, ref) => steamsync.add(g_root, ref, { closeSteam: true }));
ipcMain.handle('steam:remove', (_ev, ref) => steamsync.remove(g_root, ref, { closeSteam: true }));
ipcMain.handle('steam:apply', (_ev, ref) => steamsync.apply(g_root, ref));
ipcMain.handle('steam:auto', () => steamsync.autoAll(g_root));
ipcMain.handle('art:setKey', (_ev, key) => artwork.setApiKey(g_root, key));
ipcMain.handle('art:browse', (_ev, kind, page, shape) => artwork.browse(g_root, kind, Number(page) || 0, shape));
ipcMain.handle('art:download', async (_ev, item) => artwork.download(g_root, item));
ipcMain.handle('art:select', async (_ev, item) => artChanged(await artwork.select(g_root, item)));
ipcMain.handle('art:unselect', (_ev, slot) => artChanged(artwork.unselect(g_root, slot)));
ipcMain.handle('art:remove', (_ev, key, confirm) => artChanged(artwork.remove(g_root, key, !!confirm)));
ipcMain.handle('art:library', () => withUrl(artwork.library(g_root)));
ipcMain.handle('art:open', () => {
    const p = artwork.base(g_root);
    fs.mkdirSync(p, { recursive: true });
    shell.openPath(p);
    return true;
});
/* PLAY's Patreon box: the patrons and posts (lib/patrons.js) and the page itself,
 * the one fixed address and nothing else */
ipcMain.handle('patrons:list', () => patrons.list(g_root));
/* a post of that list, in the launcher's own small browser: a window of its
 * own (no preload, sandboxed, its own session) that stays on patreon.com --
 * a link anywhere else goes to the system's browser. Only a patreon.com
 * address opens it (patrons.postUrl). */
let g_postWin = null;
const onPatreon = u => { try { const h = new URL(u).hostname; return new URL(u).protocol === 'https:' && /(^|\.)patreon\.com$/.test(h); } catch { return false; } };
const elsewhere = u => { if (/^https?:\/\//i.test(u)) shell.openExternal(u); };
function openPost(u) {
    if (g_postWin && !g_postWin.isDestroyed()) {
        g_postWin.loadURL(u);
        g_postWin.show();
        g_postWin.focus();
        return;
    }
    const b = g_win ? g_win.getBounds() : { width: 1280, height: 800 };
    g_postWin = new BrowserWindow({
        width: Math.min(1100, Math.round(b.width * 0.85)), height: Math.min(860, Math.round(b.height * 0.9)),
        minWidth: 480, minHeight: 360, parent: g_win || undefined, title: 'Patreon -- MaryNCRT Projects',
        backgroundColor: '#050505', autoHideMenuBar: true, icon: path.join(__dirname, 'build', 'icon.ico'),
        webPreferences: { partition: 'persist:patreon', contextIsolation: true, nodeIntegration: false, sandbox: true },
    });
    g_postWin.setMenu(null);
    const wc = g_postWin.webContents;
    wc.setWindowOpenHandler(({ url }) => {
        if (onPatreon(url)) wc.loadURL(url); else elsewhere(url);
        return { action: 'deny' };
    });
    wc.on('will-navigate', (e, url) => { if (!onPatreon(url)) { e.preventDefault(); elsewhere(url); } });
    wc.on('will-redirect', (e, url) => { if (!onPatreon(url)) { e.preventDefault(); elsewhere(url); } });
    g_postWin.on('closed', () => { g_postWin = null; });
    g_postWin.loadURL(u);
}
ipcMain.handle('patrons:post', (_ev, url) => {
    const u = patrons.postUrl(url);
    if (u) openPost(u);
    return !!u;
});
/* a post's picture for PLAY's cards, as a data: address (the page allows no
 * other sites' pictures); https only, a picture, 4 MB at most, kept */
const g_postImg = new Map();
ipcMain.handle('patrons:image', async (_ev, url) => {
    let u;
    try { u = new URL(String(url)); } catch { return ''; }
    if (u.protocol !== 'https:') return '';
    if (g_postImg.has(u.href)) return g_postImg.get(u.href);
    try {
        const r = await fetch(u.href, { signal: AbortSignal.timeout(15000), headers: { 'User-Agent': 'UMK3-Launcher' } });
        const type = (r.headers.get('content-type') || '').split(';')[0].trim();
        if (!r.ok || !/^image\/(png|jpeg|gif|webp|avif)$/.test(type)) return '';
        const buf = Buffer.from(await r.arrayBuffer());
        if (buf.length > 4 * 1024 * 1024) return '';
        const data = 'data:' + type + ';base64,' + buf.toString('base64');
        if (g_postImg.size > 20) g_postImg.clear();
        g_postImg.set(u.href, data);
        return data;
    } catch { return ''; }
});
ipcMain.handle('patrons:open', () => { shell.openExternal(patrons.PATREON_URL); return true; });
/* SteamGridDB's own pages, nothing else */
ipcMain.handle('art:site', (_ev, which) => {
    const url = which === 'key' ? 'https://www.steamgriddb.com/profile/preferences/api'
              : `https://www.steamgriddb.com/game/${artwork.GAME_ID}`;
    shell.openExternal(url);
    return true;
});

/* --------------------------------------------------------------- mods --
 * The MODS section (lib/mods.js): the mod list and its order, the game's
 * files for the viewer, the exports. */

ipcMain.handle('mods:list', () => mods.list(g_root));
ipcMain.handle('mods:save', (_ev, order) => mods.save(g_root, order));
ipcMain.handle('mods:create', (_ev, fields) => mods.create(g_root, fields));
ipcMain.handle('mods:info', (_ev, folder, fields) => mods.setInfo(g_root, folder, fields));
ipcMain.handle('mods:skinCreate', (_ev, fields) => mods.skinCreate(g_root, fields));
ipcMain.handle('mods:put', (_ev, folder, file, bytes) => mods.putFile(g_root, folder, file, bytes));
ipcMain.handle('mods:add', async (_ev, folder) => {
    if (!g_win)
        return 0;
    const r = await pickFile({
        title: 'Files for the mod',
        properties: ['openFile', 'multiSelections'],
        filters: [
            { name: 'Game files', extensions: ['png', 'pvr', 'wav', 'mp3', 'meshset', 'skin', 'bones', 'skinanim', 'scene', 'events'] },
            { name: 'All files', extensions: ['*'] },
        ],
    });
    if (r.canceled)
        return 0;
    return mods.addFiles(g_root, folder, r.filePaths);
});
ipcMain.handle('mods:open', (_ev, folder) => {
    const p = mods.modPath(g_root, folder);
    if (!p)
        return false;
    fs.mkdirSync(p, { recursive: true });
    shell.openPath(p);
    return true;
});
/* to the recycle bin, not deleted: the player can get it back */
ipcMain.handle('mods:trash', async (_ev, folder) => {
    const p = folder && mods.modPath(g_root, folder);
    if (!p || !fs.existsSync(p))
        return false;
    await shell.trashItem(p);
    return true;
});
/* the cover, as the PNG the window made of the picture picked */
ipcMain.handle('mods:cover', (_ev, folder, png) => mods.setCover(g_root, folder, png));
ipcMain.handle('mods:dataRead', (_ev, folder) => mods.dataRead(g_root, folder));
ipcMain.handle('mods:dataWrite', (_ev, folder, entries) => mods.dataWrite(g_root, folder, entries));
ipcMain.handle('res:files', () => mods.resFiles(g_root));

/* The MOD HUB (lib/hub.js): the mods published in the hub repository, with
 * what this folder has of each, and one installed or updated (only the files
 * that differ, for one already here) by its id --
 * from the list fetched last, never from what the page sends. */
let g_hub = [];
ipcMain.handle('hub:list', async () => {
    try {
        g_hub = await hub.fetchIndex(net.fetch);
    } catch (err) {
        return { ok: false, error: err.message, mods: hub.status(g_root, g_hub) };
    }
    return { ok: true, mods: await hub.check(net.fetch, g_root, g_hub) };
});
ipcMain.handle('hub:install', async (_ev, id) => {
    const m = g_hub.find(x => x.id === id);
    if (!m)
        return { ok: false, error: 'not in the hub' };
    try {
        const r = await hub.get(net.fetch, g_root, m, (got, total) => send('hub:progress', { id, got, total }));
        return Object.assign(r, { mods: await hub.check(net.fetch, g_root, g_hub) });
    } catch (err) {
        return { ok: false, error: err.message };
    }
});
/* The stage pictures the launcher renders for STAGE SELECT (a stage the
 * game has no CS_BG picture for), in "aditional textures/stages/<ID>.png",
 * where the game looks for them (debug_menu.c st_thumb). */
const stagePicDir = () => path.join(g_root, 'aditional textures', 'stages');
/* The pictures there: the player's own and the launcher's current ones
 * (an `<ID>.auto4` beside it: as the engine draws it, effects and all,
 * mods/stagerun.js). Until the folder has `.v4`, a picture without a mark is
 * an older render, made again. */
ipcMain.handle('stagepics:list', () => {
    try {
        const d = stagePicDir(), names = fs.readdirSync(d), v4 = names.includes('.v4');
        const auto = new Set(names.filter(n => /\.auto4$/i.test(n)).map(n => n.slice(0, -6).toUpperCase()));
        return names.filter(n => /\.png$/i.test(n)).map(n => n.slice(0, -4).toUpperCase()).filter(id => v4 || auto.has(id));
    } catch { return []; }
});
ipcMain.handle('stagepics:put', (_ev, id, bytes) => {
    if (!g_root || !/^[A-Z0-9_]+$/.test(String(id)) || !(bytes instanceof Uint8Array)) return false;
    fs.mkdirSync(stagePicDir(), { recursive: true });
    fs.writeFileSync(path.join(stagePicDir(), id + '.png'), bytes);
    fs.writeFileSync(path.join(stagePicDir(), id + '.auto4'), '');
    fs.writeFileSync(path.join(stagePicDir(), '.v4'), '');
    return true;
});
/* The select screen's portraits (ui mods/portraits.js), in "aditional
 * textures/portraits/<NAME>.png", where the game looks for them (FrontEnd.c
 * cs_portrait). The list: the player's own pictures and the launcher's
 * renders of this version (a `.p<version>` mark beside each); older renders
 * are made again. */
const PORTRAIT_VERSION = 5;
const portraitDir = () => path.join(g_root, 'aditional textures', 'portraits');
/* `sig` names the mods that were on (ui portraits.js): a render made
 * with others -- a pack switched on or off -- is made again */
ipcMain.handle('portraits:list', (_ev, sig) => {
    try {
        const d = portraitDir(), names = fs.readdirSync(d), mark = '.p' + PORTRAIT_VERSION;
        const read = f => { try { return fs.readFileSync(path.join(d, f), 'utf8'); } catch { return null; } };
        return names.filter(n => /\.png$/i.test(n)).map(n => n.slice(0, -4))
            .filter(id => !fs.existsSync(path.join(d, id + '.auto')) || read(id + mark) === String(sig || ''));
    } catch { return []; }
});
ipcMain.handle('portraits:put', (_ev, name, bytes, sig) => {
    if (!g_root || !/^[A-Za-z0-9_@-]+$/.test(String(name)) || !(bytes instanceof Uint8Array)) return false;
    const d = portraitDir();
    fs.mkdirSync(d, { recursive: true });
    for (const n of fs.readdirSync(d))
        if (n.toUpperCase().startsWith(name.toUpperCase() + '.P') && /\.p\d+$/i.test(n)) fs.rmSync(path.join(d, n), { force: true });
    fs.writeFileSync(path.join(d, name + '.png'), bytes);
    fs.writeFileSync(path.join(d, name + '.auto'), '');
    fs.writeFileSync(path.join(d, name + '.p' + PORTRAIT_VERSION), String(sig || ''));
    return true;
});
/* STAGE VIEWER's edits (stageedit.js): one JSON a stage, beside the game */
const stageEditFile = id => path.join(g_root, 'stage edits', id + '.json');
ipcMain.handle('stageedits:load', (_ev, id) => {
    if (!g_root || !/^[A-Z0-9_]+$/.test(String(id))) return null;
    try { return JSON.parse(fs.readFileSync(stageEditFile(id), 'utf8')); } catch { return null; }
});
ipcMain.handle('stageedits:save', (_ev, id, json) => {
    if (!g_root || !/^[A-Z0-9_]+$/.test(String(id)) || typeof json !== 'string') return false;
    fs.mkdirSync(path.dirname(stageEditFile(id)), { recursive: true });
    fs.writeFileSync(stageEditFile(id), json);
    return true;
});
ipcMain.handle('res:read', (_ev, rel, layer) => mods.resRead(g_root, rel, layer));
ipcMain.handle('game:tables', () => mods.gameTables(g_root));
/* a model or an animation from Blender, for the viewer to bring in */
const PICTURES = ['png', 'jpg', 'jpeg', 'jfif', 'webp', 'gif', 'bmp', 'ico', 'avif', 'svg', 'tga'];

/* A model's textures, .mtl and bone maps, from its own folder and a textures folder
 * beside it, for the importer to find by name: { name: bytes }, 40 files
 * and 128 MB at most. */
/* UE Viewer puts a package's meshes, materials and pictures each in a folder of
 * its own, side by side: for a PSK those are looked in too, the materials first
 * so the pictures' limit does not leave them out */
function besideFolders(file) {
    const own = ['', 'textures', 'Textures', 'tex', 'images'];
    if (!/\.pskx?$/i.test(file) || !/^(SkeletalMesh|StaticMesh)/i.test(path.basename(path.dirname(file))))
        return own;
    return [...own, '../Material3', '../MaterialInstanceConstant', '../Texture2D'];
}
function besideModel(file) {
    const out = {};
    let n = 0, size = 0;
    const dir = path.dirname(file);
    for (const sub of besideFolders(file)) {
        let names = [];
        try { names = fs.readdirSync(path.join(dir, sub)); } catch (_) { continue; }
        for (const nm of names) {
            const ext = path.extname(nm).slice(1).toLowerCase();
            const p = path.join(dir, sub, nm);
            /* a bone map (ui/src/lib/mods/bonemap.js): small, and never
             * left out for the pictures' limits */
            if (!sub && /\.bones\.txt$/i.test(nm)) {
                try { if (fs.statSync(p).size <= 1 << 20) out[nm] = new Uint8Array(fs.readFileSync(p)); } catch (_) { /* unreadable */ }
                continue;
            }
            /* .mat: UE Viewer's list of a material's pictures (psk.js) */
            if (ext !== 'mtl' && ext !== 'mat' && !PICTURES.includes(ext))
                continue;
            let st;
            try { st = fs.statSync(p); } catch (_) { continue; }
            if (!st.isFile() || n >= 40 || size + st.size > 128 << 20 || out[nm])
                continue;
            out[nm] = new Uint8Array(fs.readFileSync(p));
            n++;
            size += st.size;
        }
    }
    return out;
}

ipcMain.handle('file:pick', async (_ev, kind) => {
    const r = g_win && await pickFile({
        title: kind === 'picture' ? 'Picture' : kind === 'model' ? 'Model' : 'FBX from Blender',
        properties: ['openFile'],
        /* pictures: whatever the window decodes, and TGA (ui/src/lib/mods/image.js) */
        filters: kind === 'picture'
            ? [{ name: 'Pictures', extensions: PICTURES }, { name: 'All files', extensions: ['*'] }]
            : kind === 'model'
                ? [{ name: 'Models (FBX, GLB, OBJ, PSK)', extensions: ['fbx', 'glb', 'obj', 'psk', 'pskx'] }]
                : [{ name: 'FBX', extensions: ['fbx'] }],
    });
    if (!r || r.canceled)
        return null;
    const file = r.filePaths[0];
    const got = { name: path.basename(file), bytes: new Uint8Array(fs.readFileSync(file)) };
    if (kind === 'model')
        got.beside = besideModel(file);
    return got;
});
ipcMain.handle('export:save', (_ev, sub, files) => mods.exportSave(g_root, sub, files));
ipcMain.handle('export:open', (_ev, sub) => {
    const p = path.join(g_root, 'exports', sub && /^[\w .()'-]+(\/[\w .()'-]+)*$/.test(sub) && !sub.includes('..') ? sub : '');
    fs.mkdirSync(p, { recursive: true });
    shell.openPath(p);
    return true;
});

/* ------------------------------------------------------------- splash -- */

/* A development aid: UMK3_LAUNCHER_SHOT=<png> starts, waits for the renderer's
 * "shot:ready" handshake, captures a PNG and exits.  Used to eyeball the
 * design without a real .ipa. */
ipcMain.handle('shot:capture', async () => {
    const where = process.env.UMK3_LAUNCHER_SHOT;
    if (!where || !g_win)
        return false;
    try {
        await new Promise(r => setTimeout(r, 1200));
        const img = await g_win.webContents.capturePage();
        require('fs').writeFileSync(where, img.toPNG());
        dbg('captured ok');
        app.quit();
        return true;
    } catch (err) {
        dbg('capture failed: ' + err.message);
        app.quit();
        return false;
    }
});

/* Development aid together with UMK3_SHOT: dumps the renderer's geometry so
 * the layout can be validated without looking at the PNG. */
ipcMain.handle('debug:layout', (_ev, payload) => {
    const where = process.env.UMK3_LAUNCHER_SHOT;
    if (!where || !payload)
        return false;
    const json = where.replace(/\.png[^.]*$/i, '.json');
    require('fs').writeFileSync(json, JSON.stringify(payload, null, 2));
    return true;
});

/* -------------------------------------------------------------- app ---- */

/* the capture aid (UMK3_LAUNCHER_SHOT) runs beside a launcher already open,
 * and so does UMK3_LAUNCHER_SECOND=1 (a development aid: the background
 * work -- stage pictures, portraits -- tried while the player's is open) */
const gotLock = process.env.UMK3_LAUNCHER_SHOT || process.env.UMK3_LAUNCHER_SECOND === '1'
    ? true : app.requestSingleInstanceLock();
if (!gotLock) {
    app.quit();
} else {
    app.on('second-instance', () => {
        if (g_win) {
            g_win.show();
            if (g_win.isMinimized())
                g_win.restore();
            g_win.focus();
        }
    });
    app.whenReady().then(async () => {
        g_root = await resolveRoot();
        if (!g_root) {
            app.quit();
            return;                     /* nothing below may run without a root */
        }
        g_cfg = ini.load(path.join(g_root, 'umk3.ini'));
        dbg('ready root=' + g_root);
        createWindow();
        setTimeout(autoEssentials, 4000);
        setTimeout(warmGame, 1500);
        setTimeout(pollFriends, 5000);
        setInterval(pollFriends, 15000);
        app.on('activate', () => {
            if (BrowserWindow.getAllWindows().length === 0)
                createWindow();
        });
    });
    app.on('window-all-closed', () => {
        if (process.platform !== 'darwin')
            app.quit();
    });
}