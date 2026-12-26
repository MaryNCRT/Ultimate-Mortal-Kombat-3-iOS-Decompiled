/* PSK files for the tests, as UE Viewer writes them (psk.test.mjs). */
import { skinPositions } from '../ui/src/lib/mods/rig.js';

const chunk = (id, size, rows, put) => {
    const b = Buffer.alloc(32 + size * rows.length);
    b.write(id, 0, 'latin1'); b.writeUInt32LE(20100422, 20); b.writeInt32LE(size, 24); b.writeInt32LE(rows.length, 28);
    rows.forEach((r, i) => put(b, 32 + i * size, r));
    return b;
};
/* what ExportPsk.cpp writes; points, bones and faces already mirrored */
export function writePsk({ points, corners, faces, materials, bones, weights, normals }, wide = false) {
    const floats = (b, at, l) => l.forEach((v, k) => b.writeFloatLE(v, at + k * 4));
    return Buffer.concat([chunk('ACTRHEAD', 0, [], null), chunk('PNTS0000', 12, points, floats),
        chunk('VTXW0000', 16, corners, (b, at, [p, u, v, m]) => { b.writeInt32LE(p, at); floats(b, at + 4, [u, v]); b[at + 12] = m; }),
        wide ? chunk('FACE3200', 18, faces, (b, at, [i, j, k, m]) => { [i, j, k].forEach((x, n) => b.writeInt32LE(x, at + n * 4)); b[at + 12] = m; b.writeUInt32LE(1, at + 14); })
            : chunk('FACE0000', 12, faces, (b, at, [i, j, k, m]) => { [i, j, k].forEach((x, n) => b.writeUInt16LE(x, at + n * 2)); b[at + 6] = m; b.writeUInt32LE(1, at + 8); }),
        chunk('MATT0000', 88, materials, (b, at, n) => b.write(n, at, 63, 'latin1')),
        ...(normals ? [chunk('VTXNORMS', 12, normals, floats)] : []),
        chunk('EXTRAUVS0', 8, [[0, 0]], floats),
        chunk('REFSKELT', 120, bones, (b, at, o) => { b.write(o.name, at, 63, 'latin1'); b.writeInt32LE(o.parent, at + 72); floats(b, at + 76, [...o.q, ...o.t]); }),
        chunk('RAWWEIGHTS', 12, weights, (b, at, [w, p, k]) => { b.writeFloatLE(w, at); b.writeInt32LE(p, at + 4); b.writeInt32LE(k, at + 8); })]);
}

const down = v => [v[0], -v[2], v[1]];                               /* the game's space to the file's */
/* rows of a 3x3 to a quaternion */
const quat = m => {
    const c = [1 + m[0][0] - m[1][1] - m[2][2], 1 - m[0][0] + m[1][1] - m[2][2], 1 - m[0][0] - m[1][1] + m[2][2], 1 + m[0][0] + m[1][1] + m[2][2]];
    const k = c.indexOf(Math.max(...c)), s = 2 * Math.sqrt(c[k]);
    const a = m[2][1] - m[1][2], b = m[0][2] - m[2][0], d = m[1][0] - m[0][1], e = m[0][1] + m[1][0], f = m[0][2] + m[2][0], g = m[1][2] + m[2][1];
    return [[s / 4, e / s, f / s, a / s], [e / s, s / 4, g / s, b / s], [f / s, g / s, s / 4, d / s], [a / s, b / s, d / s, s / 4]][k];
};
/* a fighter's own mesh, skeleton, weights and UVs: { file, order: the bones as
 * written after the root, P: its points } */
export function fighterPsk(f, material, name = i => f.names[i]) {
    const rest = f.tpose || f.bind.pose, rig = f.rig;
    /* parents first, as Unreal keeps them, under one root */
    const order = [], par = rig.bones.parent;
    while (order.length < rest.length) for (let i = 0; i < rest.length; i++) if (!order.includes(i) && (par[i] < 0 || order.includes(par[i]))) order.push(i);
    const col = (R, k) => [R[k * 3], R[k * 3 + 1], R[k * 3 + 2]];
    const W = [{ ax: [[1, 0, 0], [0, 1, 0], [0, 0, 1]], o: [0, 0, 0] }, ...order.map(i => ({ ax: [0, 1, 2].map(k => down(col(rest[i].R, k))), o: down(rest[i].T) }))];
    const bones = W.map((w, i) => {
        if (!i) return { name: 'psk_root', parent: 0, q: [0, 0, 0, 1], t: [0, 0, 0] };
        const o = order[i - 1], parent = par[o] < 0 ? 0 : order.indexOf(par[o]) + 1, p = W[parent];
        const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
        const own = [0, 1, 2].map(r => [0, 1, 2].map(c => dot(p.ax[r], w.ax[c]))), q = quat(own);
        return { name: name(o), parent, q: [-q[0], -q[1], -q[2], q[3]], t: p.ax.map(a => dot(a, w.o.map((v, k) => v - p.o[k]))) };
    });
    const P = skinPositions(rig, rest), points = [], weights = [];
    for (let v = 0; v < rig.numVerts; v++) points.push(down([P[v * 3], P[v * 3 + 1], P[v * 3 + 2]]));
    rig.inf.v.forEach((v, i) => weights.push([rig.inf.w[i], v, order.indexOf(rig.inf.b[i]) + 1]));
    const tv = [...f.topo.faces].map(o => f.topo.src[o]);
    const uv = o => (f.topo.uv ? [f.topo.uv[o * 2], f.topo.uv[o * 2 + 1]] : [0, 0]);
    const corners = [...f.topo.faces].map((o, i) => [tv[i], ...uv(o), 0]);
    const faces = Array.from({ length: tv.length / 3 }, (_, t) => [t * 3, t * 3 + 1, t * 3 + 2, 0]);
    return { order, P, file: writePsk({ points, corners, faces, materials: [material], bones, weights }, corners.length > 65536) };
}
