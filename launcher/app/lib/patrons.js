'use strict';

/*
 * patrons.js -- PLAY's Patreon box: the link to MaryNCRT Projects' Patreon,
 * its patrons and its newest posts, live.
 *
 * First the account server's GET /v1/patreon (umk3-accounts, patreon.js):
 * the server reads Patreon's API with the creator's token -- which never
 * leaves the server -- and keeps the answer 3 minutes. Active patrons of a
 * paid tier under their tier, and the five newest public posts.
 *
 * When the server has no Patreon token yet, or cannot be reached: SPONSORS.md
 * of the MaryNCRT/.github repository, by hand, as before (same sources and
 * time limit as the MOD HUB, hub.js). No answer at all: an empty list, the
 * link still works.
 */

const account = require('./account');

const PATREON_URL = 'https://www.patreon.com/cw/MaryNCRTProjects';
const REPO = 'MaryNCRT/.github';
const FILE = 'SPONSORS.md';
const SOURCES = [
    'https://raw.githubusercontent.com/' + REPO + '/main/' + FILE,
    'https://cdn.jsdelivr.net/gh/' + REPO + '@main/' + FILE,
    'https://api.github.com/repos/' + REPO + '/contents/' + FILE + '?ref=main',
];
const TIME_LIMIT = 8000;                /* ms */
const KEEP = 2 * 60 * 1000;             /* ms a list read is reused */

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

/* a post's link, only on patreon.com */
function postUrl(u) {
    try {
        const url = new URL(String(u || ''));
        return url.protocol === 'https:' && /(^|\.)patreon\.com$/.test(url.hostname) ? url.href : '';
    } catch { return ''; }
}

/* the server's answer, checked */
function fromServer(j) {
    if (!j || !j.ok || !Array.isArray(j.tiers)) return null;
    /* a list with no names is no list: SPONSORS.md's, typed by Mary, wins
     * (2026-12-10: an empty answer from the server hid them) */
    if (!j.tiers.some(t => t && Array.isArray(t.names) && t.names.length)) return null;
    const str = (s, n) => String(s || '').slice(0, n);
    return {
        url: PATREON_URL, ok: true, live: true,
        tiers: j.tiers.slice(0, 8).map(t => ({ name: str(t.name, 32), price: str(t.price, 20),
                                               names: (Array.isArray(t.names) ? t.names : []).map(n => str(n, 40)) })),
        posts: (Array.isArray(j.posts) ? j.posts : []).slice(0, 5)
            .map(p => ({ title: str(p.title, 90), url: postUrl(p.url), date: str(p.date, 10),
                         image: /^https:\/\//.test(String(p.image || '')) ? str(p.image, 2000) : '',
                         excerpt: str(p.excerpt, 300) })),
    };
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

/* { url, tiers: [{ name, price, names }], posts: [{ title, url, date, image,
 * excerpt }], ok, live } */
async function list(root, fetchFn = fetch) {
    if (g_cache && Date.now() - g_at < KEEP) return g_cache;
    if (root) {
        const live = fromServer(await account.patreon(root).catch(() => null));
        if (live) {
            g_cache = live;
            g_at = Date.now();
            return g_cache;
        }
    }
    /* all three at once, the one with the most names kept: a CDN can serve
     * a copy minutes old (raw.githubusercontent.com did, 2026-12-10, after
     * the first patrons were added) */
    const got = await Promise.all(SOURCES.map(url => fetchText(fetchFn, url).then(parse).catch(() => [])));
    const count = t => t.reduce((n, x) => n + x.names.length, 0);
    const tiers = got.filter(t => t.length).sort((a, b) => count(b) - count(a))[0];
    if (tiers) {
        g_cache = { url: PATREON_URL, tiers, posts: [], ok: true, live: false };
        g_at = Date.now();
        return g_cache;
    }
    return g_cache || { url: PATREON_URL, tiers: [], posts: [], ok: false };
}

/* the game's font: ASCII, accents dropped ("José" is "Jose"), no "|" */
const clean = t => String(t).normalize('NFD').replace(/[̀-ͯ]/g, '')
    .replace(/[^ -~]/g, '?').replace(/\|/g, '/');

/* patrons.txt beside umk3.ini, for the game's ABOUT > PC PORT page
 * (src/runtime/gamecode_stubs.c, port_patrons / port_patreon_post): one
 * "<tier> (<price>)|<names>" line a tier, its names empty while it has none
 * (Mary, 2026-12-05), then one "post|<date>|<title>|<link>" line a post.
 * Written before the game starts and again while it runs (main.js, every
 * ten seconds, the list renewed every KEEP); the game reads it again when it
 * changes. Offline the last file stays. */
async function writeFile(root, fetchFn = fetch) {
    const fs = require('fs'), path = require('path');
    const r = await list(root, fetchFn);
    if (!r.ok) return r;
    const lines = ['; UMK3 patrons: written by the launcher from ' + (r.live ? 'Patreon' : 'SPONSORS.md')];
    for (const t of r.tiers)
        /* the game's font has no "$": "$25/month" is "25 USD/month" there */
        lines.push(`${clean(t.name)} (${clean(String(t.price).replace(/\$\s*([\d.]+)/, '$1 USD'))})|${t.names.map(clean).join(', ')}`);
    for (const p of r.posts || [])
        lines.push(`post|${clean(p.date)}|${clean(p.title)}|${clean(p.url)}`);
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

module.exports = { PATREON_URL, parse, list, writeFile, postUrl, fromServer };
