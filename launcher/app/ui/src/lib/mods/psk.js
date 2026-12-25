/* PSK and PSKX, the meshes UE Viewer (umodel) writes from Unreal packages: the
 * way a skeletal mesh gets here with its own bones and weights.  Port code, not
 * in the iOS binary.
 *
 * Written from UE Viewer's own description of the file (Exporters/Psk.h and
 * ExportPsk.cpp, Konstantin Nosov, MIT licence); none of its code is here.
 * A file is a row of chunks { id[20], type, size of one, how many }:
 *   ACTRHEAD                     nothing in it
 *   PNTS0000  12                 points
 *   VTXW0000  16                 corners: point, u, v, material
 *   FACE0000  12 / FACE3200 18   triangles of corners (16 / 32 bits)
 *   MATT0000  88                 materials
 *   REFSKELT  120                bones: name, parent, rotation, place
 *   RAWWEIGHTS 12                weight, point, bone
 *   VTXNORMS  12                 a point's normal; only some builds write it
 *                                (floxay's, spiritovod's), the public one not
 * Others (extra UVs, vertex colours) are passed over.
 *
 * No three.js here, so tools/hdmodels/psk2glb.mjs reads with the same code. */

const str = (b, at, n) => {
    let s = '';
    for (let i = 0; i < n && b[at + i]; i++) s += String.fromCharCode(b[at + i]);
    return s.trim();
};

/* a quaternion's turn, column-major */
function turn(x, y, z, w) {
    const l = Math.hypot(x, y, z, w) || 1;
    x /= l; y /= l; z /= l; w /= l;
    return [1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w),
        2 * (x * y - z * w), 1 - 2 * (x * x + z * z), 2 * (y * z + x * w),
        2 * (x * z + y * w), 2 * (y * z - x * w), 1 - 2 * (x * x + y * y)];
}
const mul3 = (a, b) => [0, 1, 2].flatMap(c => [0, 1, 2].map(r => a[r] * b[c * 3] + a[3 + r] * b[c * 3 + 1] + a[6 + r] * b[c * 3 + 2]));
const mulv = (a, v) => [0, 1, 2].map(r => a[r] * v[0] + a[3 + r] * v[1] + a[6 + r] * v[2]);

/* Unreal is Z up and faces -Y in this file; the game is Y up and faces +Z */
const UP = [1, 0, 0, 0, 0, -1, 0, 1, 0];

/* bones { parent, q, t }, parents first, each from its parent, as every bone's
 * place (rest, below).  Unreal keeps a child's rotation the other way round
 * (its conjugate); the root's as it is */
export function chain(list) {
    const world = [];
    return list.map(({ parent, q, t }, i) => {
        const own = i ? turn(-q[0], -q[1], -q[2], q[3]) : turn(...q);
        const up = i ? world[parent] : { r: UP, t: [0, 0, 0] };
        const r = mul3(up.r, own), m = mulv(up.r, t).map((v, k) => v + up.t[k]);
        world.push({ r, t: m });
        return [r[0], r[1], r[2], 0, r[3], r[4], r[5], 0, r[6], r[7], r[8], 0, m[0], m[1], m[2], 1];
    });
}

/* { bones: [{ name, parent, rest, q, t }], pos, nrm (a point's, or null), inf, tv, tuv, tm,
 *   materials: [name], flipped } */
export function readPsk(bytes) {
    const b = bytes instanceof Uint8Array ? bytes : new Uint8Array(bytes);
    const d = new DataView(b.buffer, b.byteOffset, b.byteLength);
    const found = {};
    for (let at = 0; at < b.length;) {
        if (at + 32 > b.length) throw new Error('PSK: a chunk header is cut short');
        const id = str(b, at, 20), size = d.getInt32(at + 24, true), n = d.getInt32(at + 28, true);
        if (!at && id !== 'ACTRHEAD') throw new Error('not a PSK file');
        if (size < 0 || n < 0 || at + 32 + size * n > b.length) throw new Error(`PSK: chunk ${id} is cut short`);
        found[id] = { at: at + 32, size, n };
        at += 32 + size * n;
    }
    const need = (id, size, must) => {
        const c = found[id];
        if (!c) { if (must) throw new Error(`PSK: no ${id} chunk`); return { at: 0, size, n: 0 }; }
        if (c.n && c.size !== size) throw new Error(`PSK: ${id} has records of ${c.size} bytes, not ${size}`);
        return c;
    };
    const f = at => {
        const v = d.getFloat32(at, true);
        if (!Number.isFinite(v)) throw new Error('PSK: a number that is not one');
        return v;
    };

    const P = need('PNTS0000', 12, true), W = need('VTXW0000', 16, true);
    const wide = !!found.FACE3200;
    const F = wide ? need('FACE3200', 18, true) : need('FACE0000', 12, true);
    const M = need('MATT0000', 88), B = need('REFSKELT', 120), R = need(found.RAWW0000 ? 'RAWW0000' : 'RAWWEIGHTS', 12);

    const pos = new Array(P.n * 3);
    for (let i = 0; i < P.n; i++) {
        const v = mulv(UP, [f(P.at + i * 12), f(P.at + i * 12 + 4), f(P.at + i * 12 + 8)]);
        pos[i * 3] = v[0]; pos[i * 3 + 1] = v[1]; pos[i * 3 + 2] = v[2];
    }

    const corner = i => {
        if (i >= W.n) throw new Error('PSK: a triangle names a corner that is not there');
        const at = W.at + i * 16;
        /* small files can have rubbish in the point's upper half */
        const p = P.n <= 65536 ? d.getUint16(at, true) : d.getUint32(at, true);
        if (p >= P.n) throw new Error('PSK: a corner names a point that is not there');
        return [p, f(at + 4), f(at + 8)];
    };
    const tv = [], tuv = [], tm = [];
    let volume = 0;
    for (let i = 0; i < F.n; i++) {
        const at = F.at + i * F.size;
        const c = [0, 1, 2].map(k => corner(wide ? d.getUint32(at + k * 4, true) : d.getUint16(at + k * 2, true)));
        for (const [p, u, v] of c) { tv.push(p); tuv.push(u, v); }
        tm.push(b[at + (wide ? 12 : 6)]);
        const [a, e, g] = c.map(x => pos.slice(x[0] * 3, x[0] * 3 + 3));
        volume += a[0] * (e[1] * g[2] - e[2] * g[1]) + a[1] * (e[2] * g[0] - e[0] * g[2]) + a[2] * (e[0] * g[1] - e[1] * g[0]);
    }
    /* the triangles' order is not the same from every exporter: the one that
     * has the body's inside in is taken */
    const flipped = volume < 0;
    if (flipped)
        for (let t = 0; t < tm.length; t++) {
            [tv[t * 3 + 1], tv[t * 3 + 2]] = [tv[t * 3 + 2], tv[t * 3 + 1]];
            for (const k of [0, 1]) [tuv[t * 6 + 2 + k], tuv[t * 6 + 4 + k]] = [tuv[t * 6 + 4 + k], tuv[t * 6 + 2 + k]];
        }

    /* the file's normals, if every point has one and they look out of the body
     * as its faces do; else none, and the faces make them */
    let nrm = null;
    const N = found.VTXNORMS;
    if (N && N.size === 12 && N.n === P.n && P.n) {
        nrm = new Array(P.n * 3);
        for (let i = 0; i < P.n; i++) {
            const v = mulv(UP, [f(N.at + i * 12), f(N.at + i * 12 + 4), f(N.at + i * 12 + 8)]);
            const l = Math.hypot(...v) || 1;
            for (let k = 0; k < 3; k++) nrm[i * 3 + k] = v[k] / l;
        }
        let agree = 0;
        for (let t = 0; t < tm.length; t++) {
            const [a, e, g] = [0, 1, 2].map(k => tv[t * 3 + k] * 3);
            const u = [0, 1, 2].map(k => pos[e + k] - pos[a + k]), w = [0, 1, 2].map(k => pos[g + k] - pos[a + k]);
            agree += nrm[a] * (u[1] * w[2] - u[2] * w[1]) + nrm[a + 1] * (u[2] * w[0] - u[0] * w[2]) + nrm[a + 2] * (u[0] * w[1] - u[1] * w[0]);
        }
        if (agree <= 0) nrm = null;
    }

    const materials = Array.from({ length: M.n }, (_, i) => str(b, M.at + i * 88, 64) || 'material' + i);
    for (const m of tm) while (materials.length <= m) materials.push('material' + materials.length);

    const bones = [];
    for (let i = 0; i < B.n; i++) {
        const at = B.at + i * 120, parent = i ? d.getInt32(at + 72, true) : -1;
        if (i && (parent < 0 || parent >= i)) throw new Error('PSK: a bone comes before its parent');
        const q = [0, 1, 2, 3].map(k => f(at + 76 + k * 4)), t = [0, 1, 2].map(k => f(at + 92 + k * 4));
        bones.push({ name: str(b, at, 64) || 'bone' + i, parent, q, t });
    }
    chain(bones).forEach((rest, i) => { bones[i].rest = rest; });

    let inf = null;
    if (B.n && R.n) {
        inf = Array.from({ length: P.n }, () => []);
        for (let i = 0; i < R.n; i++) {
            const at = R.at + i * 12, w = f(at), p = d.getInt32(at + 4, true), k = d.getInt32(at + 8, true);
            if (p < 0 || p >= P.n || k < 0 || k >= B.n) throw new Error('PSK: a weight names a point or bone that is not there');
            if (w > 0) inf[p].push([k, w]);
        }
        for (const l of inf) {
            const s = l.reduce((a, x) => a + x[1], 0);
            for (const x of l) x[1] /= s;
        }
    }
    return { bones, pos, nrm, inf, tv, tuv, tm, materials, flipped };
}

/* UE Viewer's <material>.mat (lines `Diffuse=Name`): the colour picture's name */
export function matDiffuse(text) {
    const m = /^\s*Diffuse\s*=\s*(\S.*?)\s*$/mi.exec(text);
    return m ? m[1] : '';
}
