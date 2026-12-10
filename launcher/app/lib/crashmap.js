'use strict';

/*
 * crashmap.js -- names for a crash report's addresses (Mary, 2026-12-10:
 * crashes sent with the logs, so they can be fixed at once).
 *
 * The game is built on the player's PC (lib/compile.js) by zig, which writes
 * no map and leaves no symbols in the exe. But the objects stay in
 * build/obj64 (build/obj for 32-bit), and lld lays their .text sections out
 * one after the other, in link.rsp's order, each on its own alignment,
 * from the start of the exe's .text. Each object's COFF symbol table names
 * its functions; so an exe offset is "<object>:<function>+0x<n>".
 *
 * Only for a report the current exe wrote: the caller checks the exe is
 * older than the report (a rebuild since then moves everything).
 */

const fs = require('fs');
const path = require('path');

/* an object's .text sections: [{ size, align, funcs: [[offset, name]] }] */
function coffText(buf) {
    if (buf.length < 20 || buf.readUInt16LE(0) !== 0x8664 && buf.readUInt16LE(0) !== 0x14c) return [];
    const ns = buf.readUInt16LE(2), sp = buf.readUInt32LE(8), nsym = buf.readUInt32LE(12), oh = buf.readUInt16LE(16);
    const strt = sp + 18 * nsym;
    const secs = [];
    for (let i = 0; i < ns; i++) {
        const o = 20 + oh + 40 * i;
        const name = buf.toString('latin1', o, o + 8).replace(/\0.*$/, '');
        const flags = buf.readUInt32LE(o + 36), a = (flags >> 20) & 15;
        secs.push({ name, size: buf.readUInt32LE(o + 16), align: a ? 1 << (a - 1) : 16, funcs: [] });
    }
    for (let i = 0; i < nsym; i++) {
        const o = sp + 18 * i;
        const sec = buf.readInt16LE(o + 12), type = buf.readUInt16LE(o + 14), aux = buf[o + 17];
        if (sec > 0 && sec <= ns && (type >> 4) === 2) {
            let name;
            if (buf.readUInt32LE(o) === 0) {
                const s = strt + buf.readUInt32LE(o + 4);
                name = buf.toString('latin1', s, buf.indexOf(0, s));
            } else name = buf.toString('latin1', o, o + 8).replace(/\0.*$/, '');
            secs[sec - 1].funcs.push([buf.readUInt32LE(o + 8), name.replace(/^_/, '')]);
        }
        i += aux;
    }
    return secs.filter(s => s.name === '.text' && s.size);
}

/* the build's ranges: [{ start, end, obj, funcs }] in exe offsets (RVA) */
function layout(buildDir, textRva = 0x1000) {
    const rsp = fs.readFileSync(path.join(buildDir, 'link.rsp'), 'utf8');
    const objs = rsp.split(/\r?\n/).map(l => l.trim().replace(/^"|"$/g, '')).filter(l => /\.o$/i.test(l));
    const out = [];
    let pos = textRva;
    for (const o of objs) {
        let buf;
        try { buf = fs.readFileSync(o); } catch { return null; }       /* a build moved or cleaned */
        for (const s of coffText(buf)) {
            pos = Math.ceil(pos / s.align) * s.align;
            s.funcs.sort((a, b) => a[0] - b[0]);
            out.push({ start: pos, end: pos + s.size, obj: path.basename(o).replace(/^\d+_/, '').replace(/\.o$/, ''), funcs: s.funcs });
            pos += s.size;
        }
    }
    return out;
}

function nameOf(map, off) {
    for (const r of map)
        if (off >= r.start && off < r.end) {
            const rel = off - r.start;
            let f = null;
            for (const fn of r.funcs) { if (fn[0] <= rel) f = fn; else break; }
            return f ? `${r.obj}:${f[1]}+0x${(rel - f[0]).toString(16)}` : `${r.obj}+0x${rel.toString(16)}`;
        }
    return '';
}

/* the report with "<name>" after each "exe offset 0x..." it can name; the
 * report as it was when the build's objects are not there */
function symbolize(report, buildDir) {
    let map;
    try { map = layout(buildDir); } catch { map = null; }
    if (!map || !map.length) return { text: report, named: 0 };
    let named = 0;
    const text = String(report).replace(/exe offset 0x([0-9a-f]+)\)?/gi, (m, h) => {
        const n = nameOf(map, parseInt(h, 16));
        if (!n) return m;
        named++;
        return m + ' = ' + n;
    });
    return { text, named };
}

module.exports = { coffText, layout, nameOf, symbolize };
