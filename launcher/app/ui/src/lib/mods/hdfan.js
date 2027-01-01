/* HD MODELS: Kitana's own fans in her hands and in the air, from the player's
 * Mortal Kombat X. The game has a flat piece for each step of a fan opening
 * (fan_l_new, fan_r_new, KTFANS*); each of them becomes that game's fan in the
 * same place, as large, turned the same way and open as far: its nine blades
 * go about the pivot, none is stretched.
 *
 * Gives <NAME>_STANDARD.meshset with those pieces changed and the rest of it
 * byte for byte: in the skin's folder it is loaded with the HD model and gone
 * with it (Players.c LoadAnimatedCharacter). */
import { parseMeshset } from './formats.js';

const FAN = /^(fan_[lr]_new|KTFANS\d+)$/i;
const BLADE = /^(?:Fan|Cloth)(\d)$/i;

/* a game's fan: its pivot (the middle of the little square its blades leave),
 * how long it is, and between what angles it is open, on its x and z */
function shapeOf(pos) {
    const p = [];
    for (let i = 0; i < pos.length; i += 3) {
        const v = [pos[i], pos[i + 1], pos[i + 2]];
        if (!p.some(q => Math.hypot(q[0] - v[0], q[2] - v[2]) < 0.2)) p.push(v);
    }
    const near = p.map(a => p.filter(b => Math.hypot(a[0] - b[0], a[2] - b[2]) < 7));
    /* the square is the farthest from all the others of what stands close */
    const mean = l => [0, 1, 2].map(k => l.reduce((s, v) => s + v[k], 0) / l.length);
    const all = mean(p);
    let best = null, far = -1;
    for (const l of near) {
        if (l.length !== 4) continue;
        const m = mean(l), d = Math.hypot(m[0] - all[0], m[2] - all[2]);
        if (d > far) { far = d; best = l; }
    }
    if (!best) return null;
    const c = mean(best), rim = p.filter(v => !best.includes(v)).map(v => [v[0] - c[0], v[2] - c[2]]);
    const s = rim.reduce((a, v) => [a[0] + v[0], a[1] + v[1]], [0, 0]), mid = Math.atan2(s[1], s[0]);
    const turn = rim.map(v => { let a = Math.atan2(v[1], v[0]) - mid; while (a > Math.PI) a -= 2 * Math.PI; while (a < -Math.PI) a += 2 * Math.PI; return a; });
    const lo = Math.min(...turn), hi = Math.max(...turn);
    return { at: c, long: Math.max(...rim.map(v => Math.hypot(...v))), mid: mid + (lo + hi) / 2, open: hi - lo };
}

/* that game's fan laid flat: x along its middle blade, y to a side, z through
 * it; right-handed, its triangles counter-clockwise from outside */
function flat(fan) {
    const n = fan.pos.length / 3, lo = [1e9, 1e9, 1e9], hi = [-1e9, -1e9, -1e9];
    for (let i = 0; i < n * 3; i++) { lo[i % 3] = Math.min(lo[i % 3], fan.pos[i]); hi[i % 3] = Math.max(hi[i % 3], fan.pos[i]); }
    const thin = [0, 1, 2].sort((a, b) => hi[a] - lo[a] - hi[b] + lo[b])[0];
    const along = [0, 1, 2].filter(k => k !== thin).sort((a, b) => Math.abs(hi[b] + lo[b]) - Math.abs(hi[a] + lo[a]))[0];
    const way = hi[along] + lo[along] > 0 ? 1 : -1, side = 3 - thin - along;
    /* x * way, y, z with the sign that keeps it right-handed */
    const even = (along + 1) % 3 === side, z = way * (even ? 1 : -1);
    const put = (a, i) => [a[i * 3 + along] * way, a[i * 3 + side], a[i * 3 + thin] * z];
    const p = Array.from({ length: n }, (_, i) => put(fan.pos, i));
    /* each blade's own angle, by where what follows it is */
    const sum = new Map();
    p.forEach((v, i) => { for (const [b, w] of fan.inf ? fan.inf[i] : []) if (BLADE.test(fan.bones[b].name)) { const s = sum.get(b) || [0, 0]; s[0] += v[0] * w; s[1] += v[1] * w; sum.set(b, s); } });
    const angle = new Map([...sum].map(([b, s]) => [b, Math.atan2(s[1], s[0])]));
    const wide = Math.max(...p.map(v => (Math.hypot(v[0], v[1]) > 20 ? Math.atan2(v[1], v[0]) : 0)));
    return { p, angle, wide, long: Math.max(...p.map(v => Math.hypot(v[0], v[1]))) };
}

export function fanMeshset(bytes, fan, picture) {
    const f = flat(fan);
    return changed(bytes, m => { const s = FAN.test(m.name) && shapeOf(m.pos); return s && piece(m.name, picture, f, fan, s); });
}

/* STRYKER's pistol and nightstick, from the player's Mortal Kombat 1: `props`
 * says which of the game's pieces, the mesh (psk.js readPsk), its picture, and
 * where it goes in the piece: three rows of a turn and size, then a place.
 * Worked out in Blender on his HD body: in his shut hand, in his holster. The
 * scene carries them as it does the game's own, round his finger too. */
export const propMeshset = (bytes, props) => changed(bytes, m => {
    const o = props.find(x => x.pieces.test(m.name)), a = o && o.at;
    if (!o) return null;
    const p = o.mesh.pos, pos = [];
    for (let i = 0; i + 2 < p.length; i += 3) pos.push([0, 1, 2].map(k => p[i] * a[k] + p[i + 1] * a[3 + k] + p[i + 2] * a[6 + k] + a[9 + k]));
    return written(m.name, o.picture, pos, o.mesh);
});

function changed(bytes, by) {
    const meshes = parseMeshset(bytes), d = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
    const parts = [bytes.slice(0, 4)], done = [];
    let o = 4;
    for (const m of meshes) {
        const nv = d.getInt32(o + 128, true), nf = d.getInt32(o + 132, true), end = o + 140 + nf * 6 + nv * 26;
        if (m.variant !== 'A') throw new Error('meshset ' + m.variant);
        const s = by(m);
        parts.push(s || bytes.slice(o, end));
        if (s) done.push(m.name);
        o = end;
    }
    parts.push(bytes.slice(o));
    const out = new Uint8Array(parts.reduce((a, x) => a + x.length, 0));
    let at = 0;
    for (const x of parts) { out.set(x, at); at += x.length; }
    return { bytes: out, done };
}

function piece(name, picture, f, fan, s) {
    const k = s.long / f.long, close = Math.min(1.05, s.open / (2 * f.wide)), cm = Math.cos(s.mid), sm = Math.sin(s.mid);
    const pos = f.p.map((v, i) => {
        let a = 0, lift = 0;
        for (const [b, w] of fan.inf ? fan.inf[i] : []) if (f.angle.has(b)) { a += w * f.angle.get(b) * (close - 1); lift += w * f.angle.get(b); }
        const c = Math.cos(a), n = Math.sin(a), x = (v[0] * c - v[1] * n) * k, y = (v[0] * n + v[1] * c) * k;
        /* shut, the blades lie one on another */
        const z = v[2] * k + lift * 0.9 * (1 - close);
        /* x along the middle, y to its side on x and z; -y is through it, right-handed */
        return [s.at[0] + x * cm - y * sm, s.at[1] - z, s.at[2] + x * sm + y * cm];
    });
    return written(name, picture, pos, fan);
}

function written(name, picture, pos, fan) {
    const nt = fan.tm.length, fn = [], sum = pos.map(() => [0, 0, 0]);
    for (let t = 0; t < nt; t++) {
        const [a, b, c] = [0, 1, 2].map(j => pos[fan.tv[t * 3 + j]]), u = b.map((x, j) => x - a[j]), w = c.map((x, j) => x - a[j]);
        fn.push([u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]]);
        for (let j = 0; j < 3; j++) for (let q = 0; q < 3; q++) sum[fan.tv[t * 3 + j]][q] += fn[t][q];
    }
    const seen = new Map(), verts = [], order = [];
    for (let t = 0; t < nt; t++) for (let j = 0; j < 3; j++) {
        const p = fan.tv[t * 3 + j], u = fan.tuv[t * 6 + j * 2], v = fan.tuv[t * 6 + j * 2 + 1];
        const l = Math.hypot(...fn[t]) || 1, g = Math.hypot(...sum[p]) || 1;
        const soft = (sum[p][0] * fn[t][0] + sum[p][1] * fn[t][1] + sum[p][2] * fn[t][2]) / l / g > 0.6;
        const n = soft ? sum[p].map(x => x / g) : fn[t].map(x => x / l), key = [p, u, v, soft ? '' : n.map(x => x.toFixed(2))].join();
        if (!seen.has(key)) { seen.set(key, verts.length); verts.push([pos[p], u, v, n]); }
        order.push(seen.get(key));
    }
    if (verts.length > 65535) throw new Error('the piece has too many corners');
    const most = Math.max(...pos.flat().map(Math.abs)), div = 32700 / most;
    const b = new Uint8Array(140 + nt * 6 + verts.length * 26), d = new DataView(b.buffer);
    [...name].forEach((c, i) => { b[i] = c.charCodeAt(0); });
    [...(picture + '.???')].forEach((c, i) => { b[64 + i] = c.charCodeAt(0); });
    d.setInt32(128, verts.length, true); d.setInt32(132, nt, true); d.setFloat32(136, div, true);
    order.forEach((x, i) => d.setUint16(140 + i * 2, x, true));
    verts.forEach(([p, u, v, n], i) => {
        const o = 140 + nt * 6 + i * 26;
        p.forEach((x, j) => d.setInt16(o + j * 2, Math.round(x * div), true));
        d.setFloat32(o + 6, u, true); d.setFloat32(o + 10, v, true);
        n.forEach((x, j) => d.setFloat32(o + 14 + j * 4, x, true));
    });
    return b;
}

/* its colour with the relief of its normal map in it, a little darker: the game
 * draws what a fighter holds without one. Both are image.js tgaPixels' { w, h, data } */
export function fanPicture(colour, relief) {
    const { w, h, data: d } = colour, n = relief && relief.data;
    const out = new Uint8Array(d);
    for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
        const i = (y * w + x) * 4;
        let k = 0.7;
        if (n) {
            const j = ((Math.floor(y * relief.h / h)) * relief.w + Math.floor(x * relief.w / w)) * 4;
            k *= 1 + 0.4 * ((n[j + 1] - n[j]) / 127.5);
        }
        for (let c = 0; c < 3; c++) out[i + c] = Math.max(0, Math.min(255, d[i + c] * k));
        out[i + 3] = 255;
    }
    return { ...colour, data: out };
}
