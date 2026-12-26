/* Mortal Kombat X's animations: every AnimSequence of a package, frame by
 * frame, for the bones it names. The layout is the one the game's own reader
 * uses (FMKAnimDataHeader, FMKAnimTrackHeader and its FMKAnimFrame* kinds, by
 * the names in the MK10.pdb that comes with the game). */
import { properties } from './mkxpkg.js';

const s = (v, hi, lo) => (v << (31 - hi)) >> (31 - hi + lo);

function norm(q) {
    const l = Math.hypot(q[0], q[1], q[2], q[3]) || 1;
    return q.map(x => x / l);
}
/* the largest of the four is left out; which one, `skip` says */
function three(skip, a, b, c) {
    const k = 1 / 2048;
    a *= k; b *= k; c *= k;
    const d = Math.sqrt(Math.max(0, 1 - a * a - b * b - c * c));
    return skip === 0 ? [d, a, b, c] : skip === 1 ? [a, d, b, c] : skip === 2 ? [a, b, d, c] : [a, b, c, d];
}

/* A track's keys: { size (bytes it takes), keys: [[frame, values]] }. kind 0
 * moves, 1 turns (x y z w), 2 scales; pack is how its numbers are kept. */
function track(v, p, kind, pack, n) {
    const f = q => v.getFloat32(q, true), i = q => v.getInt32(q, true), h = q => v.getInt16(q, true), keys = [];
    if (pack === 2 && kind < 2) {
        /* two frames in twelve bytes */
        for (let k = 0; k < n; k++) {
            const q = p + (k >> 1) * 12, a = i(q), b = i(q + 4), c = i(q + 8), odd = k & 1;
            if (kind === 1) {
                keys.push(odd
                    ? [(b >> 16) & 1023, norm(three((b >> 26) & 3, ((b >> 20) & ~255) | (c & 255), s(c, 19, 8), c >> 20))]
                    : [(b >> 6) & 1023, norm(three((b >> 4) & 3, s(a, 11, 0), s(a, 23, 12), ((a >> 20) & ~15) | (b & 15)))]);
            } else {
                const w = odd ? c : a;
                keys.push([odd ? b & 0xffff : b >>> 16, [s(w, 10, 0) / 32, s(w, 20, 11) / 32, (w >> 21) / 32]]);
            }
        }
        return { size: ((n + 1) >> 1) * 12, keys };
    }
    if (pack === 1) {
        for (let k = 0; k < n; k++) {
            const q = p + k * 8;
            if (kind === 1) {
                const a = i(q), b = i(q + 4);
                keys.push([b >>> 16, norm([s(a, 11, 0), s(a, 23, 12), ((a >> 20) & ~15) | (b & 15), s(b, 15, 4)])]);
            } else {
                const m = kind === 0 ? 1 / 32 : 1 / 4096;
                keys.push([v.getUint16(q, true), [h(q + 2) * m, h(q + 4) * m, h(q + 6) * m]]);
            }
        }
        return { size: n * 8, keys };
    }
    if (pack) throw new Error(`an animation track kept in a way this reader does not know (${kind}, ${pack})`);
    const w = kind === 1 ? 4 : 3, step = (w + 1) * 4;
    for (let k = 0; k < n; k++) {
        const q = p + k * step, x = [];
        for (let j = 0; j < w; j++) x.push(f(q + j * 4));
        keys.push([i(q + w * 4), kind === 1 ? norm(x) : x]);
    }
    return { size: n * step, keys };
}

/* { name, frames, length (seconds), tracks: Map(bone name -> { pos, rot,
 *   scale }: keys as above) }, or null for one without data of its own */
export async function readSequence(pkg, e) {
    const d = await pkg.bytes(e.at, e.size), v = new DataView(d.buffer, d.byteOffset, d.byteLength);
    const { props, end } = properties(pkg, d);
    if (!props.m_nVersion || v.getInt32(props.m_nVersion.at, true) !== 3) return null;
    const version = v.getFloat32(end, true), size = v.getInt32(end + 4, true), frames = v.getInt32(end + 8, true);
    if (version < 0.355) throw new Error(`animation data version ${version.toFixed(2)}`);
    const length = v.getFloat32(end + 12, true), anims = v.getInt32(end + 16, true);
    const names = await trackNames(pkg, v.getInt32(props.SharedAnimData.at, true));
    let p = end + 20, heads = 0, bones = 0;
    for (let a = 0; a < anims; a++, p += 4) {
        const w = v.getUint32(p, true);
        if (!a) bones = w & 511;
        heads += (w & 511) + ((w >> 9) & 127) + ((w >> 16) & 255);
    }
    const tracks = new Map();
    let q = p + heads * 8;
    for (let t = 0; t < heads; t++, p += 8) {
        const w = v.getUint32(p, true), kind = (w >> 9) & 3, pack = (w >> 11) & 31, n = (w >> 16) & 0x7fff;
        /* after the bones' come the game's own extras (its IK), not needed */
        if (t >= bones || kind === 3) break;
        const r = track(v, q, kind, pack, n), name = names[w & 511];
        q += r.size;
        if (!tracks.has(name)) tracks.set(name, {});
        tracks.get(name)[['pos', 'rot', 'scale'][kind]] = r.keys;
    }
    return { name: e.name, frames, length, tracks, left: end + 20 + anims * 4 + heads * 8 + 0 * size - q + (d.length - (end + 20)), used: q, total: d.length };
}

const known = new WeakMap();
async function trackNames(pkg, ref) {
    if (!known.has(pkg)) known.set(pkg, new Map());
    const m = known.get(pkg);
    if (m.has(ref)) return m.get(ref);
    if (ref <= 0) throw new Error('the animation takes its bones from another package');
    const e = pkg.exports[ref - 1], d = await pkg.bytes(e.at, e.size), v = new DataView(d.buffer, d.byteOffset, d.byteLength);
    const t = properties(pkg, d).props.TrackBoneNames, out = [];
    for (let i = 0, n = v.getInt32(t.at, true); i < n; i++) out.push(pkg.names[v.getUint32(t.at + 4 + i * 8, true)]);
    m.set(ref, out);
    return out;
}

/* a track's value at a frame, between its keys */
export function sample(keys, frame, turn) {
    let i = 0, j = keys.length - 1;
    while (i < j) { const m = (i + j + 1) >> 1; if (keys[m][0] <= frame) i = m; else j = m - 1; }
    const a = keys[i], b = keys[Math.min(i + 1, keys.length - 1)];
    const t = b[0] > a[0] ? Math.max(0, (frame - a[0]) / (b[0] - a[0])) : 0;
    if (!t) return a[1];
    const near = turn && a[1].reduce((x, y, k) => x + y * b[1][k], 0) < 0 ? -1 : 1;
    const r = a[1].map((x, k) => x + (b[1][k] * near - x) * t);
    return turn ? norm(r) : r;
}
