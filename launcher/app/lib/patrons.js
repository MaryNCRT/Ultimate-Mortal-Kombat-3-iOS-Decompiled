'use strict';

/*
 * patrons.js -- PLAY's Patreon box: the link to MaryNCRT Projects' Patreon
 * and the patrons who agreed to be credited. The list is SPONSORS.md of the
 * MaryNCRT/.github repository (the one GitHub shows as the account's
 * sponsors page), read at run time, so a name added there shows in every
 * launcher without a new release. Only names are in that file, and only with
 * the patron's permission (docs/funding/PATREON.md).
 *
 * Same sources and time limit as the MOD HUB (hub.js, 0.5.3): GitHub's raw
 * files, jsDelivr's copy, GitHub's API. No answer: an empty list, the link
 * still works.
 */

const PATREON_URL = 'https://www.patreon.com/cw/MaryNCRTProjects';
const REPO = 'MaryNCRT/.github';
const FILE = 'SPONSORS.md';
const SOURCES = [
    'https://raw.githubusercontent.com/' + REPO + '/main/' + FILE,
    'https://cdn.jsdelivr.net/gh/' + REPO + '@main/' + FILE,
    'https://api.github.com/repos/' + REPO + '/contents/' + FILE + '?ref=main',
];
const TIME_LIMIT = 8000;                /* ms */
const KEEP = 10 * 60 * 1000;            /* ms a list read is reused */

let g_cache = null, g_at = 0;

/* "## Founders — $25/month" sections; their "- Name" lines are the names
 * ("*No listings yet.*" and other text are not) */
function parse(md) {
    const tiers = [];
    let cur = null;
    for (const raw of String(md).split(/\r?\n/)) {
        const line = raw.trim();
        const h = /^##\s+(.+?)\s*$/.exec(line);
        if (h) {
            const m = /^(.+?)\s+[—–-]\s+(.+)$/.exec(h[1]);
            cur = m ? { name: m[1], price: m[2], names: [] } : null;
            if (cur && !/privacy/i.test(cur.name)) tiers.push(cur);
            else cur = null;
            continue;
        }
        if (/^#/.test(line) || /^---+$/.test(line)) { cur = null; continue; }
        const n = /^[-*]\s+(.+)$/.exec(line);
        if (cur && n) {
            const name = n[1].replace(/\[([^\]]*)\]\([^)]*\)/g, '$1').replace(/[*_`]/g, '').trim();
            if (name && name.length <= 60) cur.names.push(name);
        }
    }
    return tiers;
}

async function fetchText(fetchFn, url) {
    const ctl = new AbortController();
    const timer = setTimeout(() => ctl.abort(), TIME_LIMIT);
    try {
        const headers = { 'User-Agent': 'UMK3-Launcher', 'Cache-Control': 'no-cache' };
        if (url.includes('api.github.com')) headers.Accept = 'application/vnd.github.raw';
        const r = await fetchFn(url + (url.includes('?') ? '' : '?t=' + Date.now()), { headers, signal: ctl.signal });
        if (!r.ok) throw new Error(new URL(url).host + ' answered ' + r.status);
        return await r.text();
    } finally {
        clearTimeout(timer);
    }
}

/* { url, tiers: [{ name, price, names }], ok } */
async function list(fetchFn = fetch) {
    if (g_cache && Date.now() - g_at < KEEP) return g_cache;
    for (const url of SOURCES) {
        try {
            const tiers = parse(await fetchText(fetchFn, url));
            if (tiers.length) {
                g_cache = { url: PATREON_URL, tiers, ok: true };
                g_at = Date.now();
                return g_cache;
            }
        } catch { /* the next source */ }
    }
    return { url: PATREON_URL, tiers: [], ok: false };
}

/* patrons.txt beside umk3.ini, for the game's ABOUT > PC PORT page
 * (src/runtime/gamecode_stubs.c, port_patrons): one "<tier> (<price>)|<names>"
 * line a tier, its names empty while it has none -- the game shows every
 * tier as PLAY's box does (Mary, 2026-12-05: with no tier written the page
 * only said to start the game from the launcher). Written before the game
 * starts and again while it runs; offline the last list stays. */
async function writeFile(root, fetchFn = fetch) {
    const fs = require('fs'), path = require('path');
    const r = await list(fetchFn);
    if (!r.ok) return r;
    const clean = t => String(t).replace(/[^ -~]/g, '?').replace(/\|/g, '/');
    const lines = ['; UMK3 patrons: written by the launcher from SPONSORS.md'];
    for (const t of r.tiers)
        /* the game's font has no "$": "$25/month" is "25 USD/month" there */
        lines.push(`${clean(t.name)} (${clean(String(t.price).replace(/\$\s*([\d.]+)/, '$1 USD'))})|${t.names.map(clean).join(', ')}`);
    const file = path.join(root, 'patrons.txt');
    const text = lines.join('\n') + '\n';
    let old = '';
    try { old = fs.readFileSync(file, 'utf8'); } catch { /* none yet */ }
    if (old !== text) {
        fs.writeFileSync(file + '.tmp', text, 'utf8');
        try { fs.renameSync(file + '.tmp', file); } catch { fs.rmSync(file + '.tmp', { force: true }); }
    }
    return r;
}

module.exports = { PATREON_URL, parse, list, writeFile };
