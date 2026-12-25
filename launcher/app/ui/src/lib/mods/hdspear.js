/* HD MODELS: Scorpion's own spear, <skin>.spear (runtime/hd_spear.c), in the
 * place of the game's two sprites: Mortal Kombat X's spear head at the end and
 * its chain, link by link, back to his hand.
 *
 *   'HDS1'  u32 the head's vertices  u32 two links' (three a triangle)
 *           f32 how far two links go  u32 his right and left hands, as the
 *           .hdrig counts the bones  char[96] picture
 *   vertices: f32 x y z u v light, the head's then the links': x along the
 *   chain, 0 where the head is tied, y up, in the model's size */
const sub = (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]];

/* a mesh's separate pieces, each its triangles */
function pieces(m) {
    const n = m.pos.length / 3, p = Array.from({ length: n }, (_, i) => i), at = new Map();
    const f = i => { while (p[i] !== i) i = p[i] = p[p[i]]; return i; };
    for (let i = 0; i < n; i++) {
        const k = [0, 1, 2].map(j => m.pos[i * 3 + j].toFixed(3)).join();
        if (at.has(k)) p[f(i)] = f(at.get(k)); else at.set(k, i);
    }
    for (let t = 0; t < m.tm.length; t++) for (const c of [1, 2]) p[f(m.tv[t * 3 + c])] = f(m.tv[t * 3]);
    const g = new Map();
    for (let t = 0; t < m.tm.length; t++) {
        const k = f(m.tv[t * 3]);
        if (!g.has(k)) g.set(k, []);
        g.get(k).push(t);
    }
    return [...g.values()];
}

/* head and chain: psk.js readPsk's; k from the file's size to the model's */
export function spearBytes(mdl, k, head, chain, hands, picture) {
    const bone = hands.map(h => mdl.bones.findIndex(b => b.name === h));
    if (bone.some(b => b < 0)) return null;
    /* the head lies along x, wide in z; the chain along z */
    const lay = (m, tris, to) => tris.flatMap(t => {
        const c = [0, 1, 2].map(i => to([0, 1, 2].map(j => m.pos[m.tv[t * 3 + i] * 3 + j]))), e = sub(c[1], c[0]), g = sub(c[2], c[0]);
        const n = [e[1] * g[2] - e[2] * g[1], e[2] * g[0] - e[0] * g[2], e[0] * g[1] - e[1] * g[0]], l = Math.hypot(...n) || 1;
        return c.flatMap((p, i) => [...p, m.tuv[t * 6 + i * 2], m.tuv[t * 6 + i * 2 + 1], 0.72 + 0.28 * Math.abs(n[1]) / l]);
    });
    const all = Array.from({ length: head.tm.length }, (_, t) => t);
    let x0 = Infinity;
    for (let i = 0; i < head.pos.length; i += 3) x0 = Math.min(x0, head.pos[i]);
    const low = ts => Math.min(...ts.flatMap(t => [0, 1, 2].map(c => chain.pos[chain.tv[t * 3 + c] * 3 + 2])));
    const links = pieces(chain).map(ts => ({ ts, z: low(ts) })).sort((a, b) => a.z - b.z);
    if (links.length < 3) return null;
    const step = links[2].z - links[0].z;
    const H = lay(head, all, p => [(p[0] - x0) * k, p[2] * k, p[1] * k]);
    const L = lay(chain, [...links[0].ts, ...links[1].ts], p => [(p[2] - links[0].z) * k, p[0] * k, p[1] * k]);

    const buf = new ArrayBuffer(24 + 96 + (H.length + L.length) * 4), d = new DataView(buf);
    [...'HDS1'].forEach((c, i) => d.setUint8(i, c.charCodeAt(0)));
    d.setUint32(4, H.length / 6, true); d.setUint32(8, L.length / 6, true); d.setFloat32(12, step * k, true);
    d.setUint32(16, bone[0], true); d.setUint32(20, bone[1], true);
    new Uint8Array(buf, 24, 95).set(new TextEncoder().encode(picture).subarray(0, 95));
    let o = 120;
    for (const x of H) { d.setFloat32(o, x, true); o += 4; }
    for (const x of L) { d.setFloat32(o, x, true); o += 4; }
    return new Uint8Array(buf);
}
