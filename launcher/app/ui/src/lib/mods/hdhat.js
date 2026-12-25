/* HD MODELS: Kung Lao's own hat, <skin>.hat (runtime/hd_hat.c), drawn wherever
 * the game shows its own: worn, in a hand, thrown.
 *
 * Mortal Kombat X hangs it on his Head bone at a socket of his mesh,
 * Hat_Attach, and his stance does not move it from there; the same is done
 * here with the socket's own numbers. The game's hangs on the neck, so the
 * worn one is put by the head of his skeleton (<skin>.hdrig), not by it.
 *
 *   'HDH2'  u32 vertices (three a triangle)  u32 the bone it is worn on, as
 *           the .hdrig counts them  u32 the fighter's bone the game's hangs on
 *           f32x12 from a vertex to that bone  f32x12 from the fighter's bone
 *           to the space of the game's hat mesh  char[96] picture
 *   vertices: f32 x y z u v light -- in the space of the game's hat mesh
 * The two placements are three rows and a place, row vectors as rig.js. */
import { mul3, tr3, vmul } from './rig.js';

const sub = (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]];
const add = (a, b) => [a[0] + b[0], a[1] + b[1], a[2] + b[2]];
const size3 = (m, k) => m.map(x => x * k);
function inv3(m) {
    const [a, b, c, d, e, f, g, h, i] = m, t = a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g);
    return [e * i - f * h, c * h - b * i, b * f - c * e, f * g - d * i, a * i - c * g, c * d - a * f, d * h - e * g, b * g - a * h, a * e - b * d].map(x => x / t);
}

/* Unreal's FRotator in degrees (pitch, yaw, roll) as row vectors, seen in the
 * file's space, where Y is the other way */
export function socketTurn([pitch, yaw, roll]) {
    const [p, y, r] = [pitch, yaw, roll].map(x => x * Math.PI / 180), S = Math.sin, C = Math.cos;
    const m = [C(p) * C(y), C(p) * S(y), S(p),
        S(r) * S(p) * C(y) - C(r) * S(y), S(r) * S(p) * S(y) + C(r) * C(y), -S(r) * C(p),
        -(C(r) * S(p) * C(y) + S(r) * S(y)), C(y) * S(r) - C(r) * S(p) * S(y), C(r) * C(p)];
    return m.map((x, i) => (i === 1 || i === 3 || i === 5 || i === 7 ? -x : x));
}

/* f the fighter, mdl his model, r what buildSkin answered with o.apart, hat
 * the hat's file (psk.js readPsk), socket { bone, at, turn } */
export function hatBytes(f, mdl, r, hat, socket, picture) {
    const a = f.attach.find(x => x.name.startsWith('hat_head'));
    const key = a && a.keys.find(k => k.alpha > 0.03 && k.bone);
    const bone = mdl.bones.findIndex(b => b.name === socket.bone);
    if (!key || bone < 0) return null;
    const P = a.pal[key.pal], B = r.rest[key.bone], M = r.toGame;
    const k = r.scale * Math.cbrt(Math.abs(M[0] * (M[5] * M[10] - M[6] * M[9]) - M[1] * (M[4] * M[10] - M[6] * M[8]) + M[2] * (M[4] * M[9] - M[5] * M[8])));
    /* from the fighter's bone to the game's hat mesh */
    const intoR = tr3(P.R).map((x, i) => x / P.s[i % 3]), intoT = vmul(P.t.map(x => -x), intoR);

    /* the hat (upright, as readPsk turns it), its middle at 0 in x z and its
     * brim at 0 in y: what spins when it is thrown */
    const v = [];
    for (let i = 0; i < hat.pos.length; i += 3) v.push([hat.pos[i] * k, hat.pos[i + 1] * k, hat.pos[i + 2] * k]);
    const range = (l, i) => [Math.min(...l.map(p => p[i])), Math.max(...l.map(p => p[i]))];
    const mid = ([p, q]) => (p + q) / 2, tall = range(v, 1)[1] - range(v, 1)[0];
    const c0 = [mid(range(v, 0)), range(v, 1)[0], mid(range(v, 2))];
    const T = mul3(tr3(B.R), intoR);
    const gm = [0, 1, 2].map(i => mid(range(Array.from({ length: a.pos.length / 3 }, (_, n) => [a.pos[n * 3], a.pos[n * 3 + 1], a.pos[n * 3 + 2]]), i)));
    const off = sub(gm, vmul([0, tall / 2, 0], T));

    /* a vertex back to the hat's own file (Z up again), then the socket */
    const back = mul3(inv3(T), [1, 0, 0, 0, 0, 1, 0, -1, 0]), S = socketTurn(socket.turn);
    const wornR = mul3(back, S), start = vmul(c0, [1, 0, 0, 0, 0, 1, 0, -1, 0]);
    const wornT = add(sub(vmul(start, S), vmul(off, wornR)), size3([socket.at[0], -socket.at[1], socket.at[2]], k));

    const n = hat.tm.length * 3, buf = new ArrayBuffer(16 + 96 + 96 + n * 24), d = new DataView(buf);
    let o = 0;
    for (const c of 'HDH2') d.setUint8(o++, c.charCodeAt(0));
    for (const x of [n, bone, key.bone]) { d.setUint32(o, x, true); o += 4; }
    for (const x of [...wornR, ...wornT, ...intoR, ...intoT]) { d.setFloat32(o, x, true); o += 4; }
    new Uint8Array(buf, o, 95).set(new TextEncoder().encode(picture).subarray(0, 95)); o += 96;
    for (let t = 0; t < hat.tm.length; t++) {
        const c = [0, 1, 2].map(i => sub(v[hat.tv[t * 3 + i]], c0)), e = sub(c[1], c[0]), g = sub(c[2], c[0]);
        const m = [e[1] * g[2] - e[2] * g[1], e[2] * g[0] - e[0] * g[2], e[0] * g[1] - e[1] * g[0]], l = Math.hypot(...m) || 1;
        for (let i = 0; i < 3; i++)
            for (const x of [...add(vmul(c[i], T), off), hat.tuv[t * 6 + i * 2], hat.tuv[t * 6 + i * 2 + 1], 0.86 + 0.14 * Math.abs(m[1]) / l]) { d.setFloat32(o, x, true); o += 4; }
    }
    return new Uint8Array(buf);
}
