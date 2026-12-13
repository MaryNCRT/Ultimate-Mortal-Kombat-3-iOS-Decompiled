'use strict';

/*
 * netlogs.js -- the online sessions' logs, sent to the account server so the
 * online side's bugs can be found from real fights (Mary, 2026-12-10). The
 * server keeps them a week (umk3-accounts, src/netlogs.js: POST /v1/logs,
 * deleted by a weekly cron).
 *
 * When the game closes, the session logs it wrote (logs/umk3-*.log) are
 * read. Only a session that connected to another player is sent, and only
 * its start (version, system, renderer) and the online lines: online,
 * rollback, eos, the screens it went through, the exit. Every crash report
 * goes too, online or not (Mary, 2026-12-10), its addresses named from the
 * player's own build (lib/crashmap.js) and the session log's last lines
 * after it. Paths are cut out: the game's folder becomes
 * "<game>", a user folder "<user>", an IP address "<ip>" (127.0.0.1 is
 * kept: two games on one PC). Off with PLAY's box (umk3.ini
 * net_logs=0). What was sent is remembered in logs/netlogs_sent.txt.
 */

const fs = require('fs');
const path = require('path');

const BODY_MAX = 180 * 1024;            /* characters; the server takes 192 KB */
const HEAD_LINES = 40;                  /* the start, for the version lines */
const KEEP_NAMES = 200;                 /* the sent list's length */

/* a line worth keeping from an online session */
const KEEP = /^(online(?! ui: button)|rollback|eos|exit|Version |System|Renderer|GPU|Video|Language|session log|tick \d+:|#{5,} \(FE_Task|Reason|Exception|Address|Tick |memory access|crash|pad: )|DESYNC|desync|assert|error|failed/i;

function scrub(text, root) {
    let t = String(text);
    if (root) {
        const variants = new Set([root, root.replace(/\\/g, '/'), root.replace(/\//g, '\\')]);
        for (const v of variants)
            if (v.length > 3) t = t.split(v).join('<game>');
    }
    return t.replace(/([A-Za-z]:[\\/](?:Users|Documents and Settings)[\\/])[^\\/\r\n:*?"<>|]+/gi, '$1<user>')
            .replace(/(\/home\/|\/Users\/)[^/\s]+/g, '$1<user>')
            .replace(/\b(?!127\.0\.0\.1\b)(?:\d{1,3}\.){3}\d{1,3}\b/g, '<ip>')
            .replace(/\b(?:[0-9a-f]{1,4}:){4,7}[0-9a-f]{1,4}\b/gi, '<ip>');
}

/* what an online session's log says, and its lines to send; null when it
 * never connected to another player */
function digest(text, root) {
    if (!/^online: connected to /m.test(text)) return null;
    const lines = String(text).split(/\r?\n/);
    const keep = [];
    for (let i = 0; i < lines.length; i++)
        if (i < HEAD_LINES ? KEEP.test(lines[i]) || /^[A-Z][a-z]+: /.test(lines[i]) : KEEP.test(lines[i]))
            keep.push(lines[i]);
    let body = scrub(keep.join('\n'), root);
    if (body.length > BODY_MAX)             /* the start and the end, the middle out */
        body = body.slice(0, BODY_MAX / 2) + '\n... (' + (body.length - BODY_MAX) + ' characters cut) ...\n'
             + body.slice(-BODY_MAX / 2);
    const count = re => (text.match(re) || []).length;
    const code = (/^online: findable over the internet \(umk3:([0-9A-Z]{4,16})\)/m.exec(text) || [])[1] || '';
    const summary = {
        connects: count(/^online: connected to /gm),
        fights: count(/^online: (?:lobby: the fight of call .*|friend: the fight) ended/gm),   /* a friend's invite too (2026-12-13) */
        desyncs: count(/^rollback: DESYNC/gm),
        sync_failed: count(/SYNC TEST FAILED/g),
        gone: count(/^online: the other player is gone/gm),
        send_full: count(/^online: send window full/gm),
        eos_errors: count(/^online: EOS [a-z ]+: (?!ok)/gim),
        clean_exit: /^exit: the loop left/m.test(text),
        internet: /over the internet/.test(text),
    };
    const started = (/^session log (.+)$/m.exec(text) || [])[1] || '';
    const version = (/^Version ([^\s,]+)/m.exec(text) || [])[1] || '';
    return { kind: summary.desyncs || summary.sync_failed ? 'desync' : 'match', code, started, version, summary, body };
}

/* A crash report, to send: its addresses named from the player's own build
 * when the exe that wrote it is still the one there (lib/crashmap.js), then
 * the last lines of its session's log. `when` the report's time (ms). */
const TAIL_LINES = 80;
function crash(text, when, root, session, online) {
    const wide = /64-bit/.test(text);
    let report = String(text), named = 0;
    try {
        const exe = path.join(root, wide ? 'umk3-game64.exe' : 'umk3-game.exe');
        const build = path.join(root, 'build');
        const rsp = fs.readFileSync(path.join(build, 'link.rsp'), 'utf8');
        if (fs.statSync(exe).mtimeMs < when && rsp.includes(path.basename(exe))) {
            const r = require('./crashmap').symbolize(report, build);
            report = r.text;
            named = r.named;
        }
    } catch { /* no build here: the bare addresses */ }
    const tail = session ? String(session).split(/\r?\n/).filter(l => !/^online ui: button/.test(l)).slice(-TAIL_LINES).join('\n') : '';
    const body = scrub(report + (tail ? '\n\n--- the session log\'s last lines ---\n' + tail : ''), root).slice(0, BODY_MAX);
    const line = re => ((re.exec(report) || [])[1] || '').trim().slice(0, 160);
    return {
        kind: 'crash', code: online ? online.code : '',
        started: (/^session log (.+)$/m.exec(session || '') || [])[1] || '',
        version: line(/^Version ([^\s,]+)/m),
        summary: { reason: line(/^Reason: (.+)$/m), where: line(/ = (\S+)/), state: line(/^(Tick .+)$/m),
                   named, online: !!online },
        body,
    };
}

function readSent(dir) {
    try { return fs.readFileSync(path.join(dir, 'netlogs_sent.txt'), 'utf8').split(/\r?\n/).filter(Boolean); }
    catch { return []; }
}

/* The logs the game wrote since `since` (ms), sent. `post` is account.netlog
 * (root, body) -> {ok}. Returns how many were sent. */
async function sendSince(root, since, post) {
    const dir = path.join(root, 'logs');
    let files;
    try { files = fs.readdirSync(dir); } catch { return 0; }
    const sent = readSent(dir);
    const fresh = files.filter(f => /^(umk3|crash)-\d{8}-\d{6}\.log$/.test(f) && !sent.includes(f))
        .map(f => ({ f, t: (() => { try { return fs.statSync(path.join(dir, f)).mtimeMs; } catch { return 0; } })() }))
        .filter(x => x.t >= since - 5000)
        /* the session logs first: a crash report is sent when the run had
         * an online session (they are written in the same moment) */
        .sort((a, b) => (a.f[0] === 'c') - (b.f[0] === 'c') || a.t - b.t);
    let n = 0, online = null, session = '';
    for (const { f, t } of fresh) {
        let text;
        try { text = fs.readFileSync(path.join(dir, f), 'utf8'); } catch { continue; }
        let d = null;
        if (f.startsWith('umk3-')) {
            session = text;
            d = digest(text, root);
            if (d) online = d;
        } else                                  /* every crash, online or not */
            d = crash(text, t, root, session, online);
        if (!d) { sent.push(f); continue; }     /* offline: never looked at again */
        const r = await post(root, d).catch(() => null);
        if (r && r.ok) { sent.push(f); n++; }
    }
    try { fs.writeFileSync(path.join(dir, 'netlogs_sent.txt'), sent.slice(-KEEP_NAMES).join('\n') + '\n'); }
    catch { /* a read-only folder: they are tried again next time */ }
    return n;
}

module.exports = { digest, scrub, sendSince, KEEP };
