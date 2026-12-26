'use strict';
/*
 * warm.js -- the game's files read once, quietly, while the launcher is open,
 * so the system has them in memory when PLAY is pressed. From a hard disk
 * not read since the computer started the menus took 9 s and a fight 6;
 * from memory 1.4 and 1 (Mary's logs). One file at a time, those the menus
 * and a fight ask for first; it stops when the game starts, and does nothing
 * on a computer short of memory. */
const fs = require('fs');
const os = require('os');
const path = require('path');

const MOST = 1.5 * 2 ** 30;
const FIRST = [/\.(skin|skinanim|bones)$/i, /framelists/i, /staticlighting/i, /\.(meshset|lighting|bin|txt)$/i];
const rank = f => { const i = FIRST.findIndex(r => r.test(f)); return i < 0 ? FIRST.length : i; };

async function walk(dir, out) {
    let list = [];
    try { list = await fs.promises.readdir(dir, { withFileTypes: true }); } catch { return out; }
    for (const e of list) {
        const p = path.join(dir, e.name);
        if (e.isDirectory()) await walk(p, out);
        else if (e.isFile()) out.push(p);
    }
    return out;
}

/* dirs in their order; stop() true ends it. -> { files, bytes } */
async function warm(dirs, stop = () => false, free = os.freemem()) {
    const did = { files: 0, bytes: 0 }, most = Math.min(MOST, free / 3);
    if (free < 3 * 2 ** 30) return did;
    const buf = Buffer.alloc(1 << 20);
    for (const dir of dirs) {
        const files = await walk(dir, []);
        files.sort((a, b) => rank(a) - rank(b) || (a < b ? -1 : 1));
        for (const f of files) {
            if (stop() || did.bytes > most) return did;
            let h;
            try {
                h = await fs.promises.open(f, 'r');
                for (;;) {
                    const { bytesRead } = await h.read(buf, 0, buf.length, null);
                    did.bytes += bytesRead;
                    if (bytesRead < buf.length || stop()) break;
                }
                did.files++;
            } catch { /* in use, gone: the game reads it itself */ } finally {
                if (h) await h.close();
            }
        }
    }
    return did;
}

module.exports = { warm };
