/* HD MODELS: Shao Kahn's death. The game does not draw the fighter in it: its
 * scene (SK_LOOP) has him as one still mesh, "Object01", which is his own body
 * in the last frame of SHADEAD, a little moved. This is the HD model in that
 * same frame, in the still mesh's place: <skin>.statue, src/runtime/hd_statue.c
 *
 *   'HDK1', u32 vertices, 96 bytes the picture's name,
 *   vertices: f32 x y z u v light, three a triangle */
import { parseSkin } from './formats.js';
import { framePose, skinPositions, quatToMat, mul3, tr3, vmul } from './rig.js';

/* rows: b = a R k + t, the nearest there is (Horn's, by power iteration) */
function fit(pairs, same = false) {
    const n = pairs.length, mid = s => [0, 1, 2].map(i => pairs.reduce((a, p) => a + p[s][i], 0) / n), ca = mid(0), cb = mid(1);
    const S = Array(9).fill(0); let aa = 0, bb = 0;
    for (const [a, b] of pairs) for (let i = 0; i < 3; i++) {
        aa += (a[i] - ca[i]) ** 2; bb += (b[i] - cb[i]) ** 2;
        for (let j = 0; j < 3; j++) S[i * 3 + j] += (a[i] - ca[i]) * (b[j] - cb[j]);
    }
    const [xx, xy, xz, yx, yy, yz, zx, zy, zz] = S;
    const N = [[xx + yy + zz, yz - zy, zx - xz, xy - yx], [yz - zy, xx - yy - zz, xy + yx, zx + xz], [zx - xz, xy + yx, yy - xx - zz, yz + zy], [xy - yx, zx + xz, yz + zy, zz - xx - yy]];
    const lift = Math.max(...N.map(r => r.reduce((s, x) => s + Math.abs(x), 0)));
    let q = [0.5, 0.5, 0.5, 0.4];
    for (let i = 0; i < 3000; i++) { q = N.map((r, j) => r.reduce((s, x, c) => s + x * q[c], 0) + lift * q[j]); const l = Math.hypot(...q); q = q.map(x => x / l); }
    const R = quatToMat(q[1], q[2], q[3], q[0]), k = same ? 1 : Math.sqrt(bb / aa), t = vmul(ca, R).map((x, i) => cb[i] - x * k);
    const go = v => vmul(v, R).map((x, i) => x * k + t[i]);
    return { go, R, k, back: v => vmul(v.map((x, i) => (x - t[i]) / k), tr3(R)), miss: Math.sqrt(pairs.reduce((s, [a, b]) => s + go(a).reduce((r, x, i) => r + (x - b[i]) ** 2, 0), 0) / n) };
}

/* f: the game's fighter; statue: SK_LOOP's "Object01"; rig, skin: the HD model's files */
export function statueBytes(f, statue, rig, skin, picture) {
    const end = f.clips.find(c => c.name === 'SHADEAD').to, pal = framePose(f.rig, end).slice(), own = skinPositions(f.rig, pal);
    /* the two bodies' points, told by their place in the sheet */
    const key = (u, v) => u.toFixed(3) + ',' + v.toFixed(3), at = new Map(), b0 = f.rig.skin[0];
    for (let i = 0; i < statue.uv.length / 2; i++) { const k = key(statue.uv[i * 2], statue.uv[i * 2 + 1]); at.set(k, at.has(k) ? -1 : i); }
    const pairs = new Map();
    for (let i = 0; i < b0.tri.length; i++) {
        const s = at.get(key(b0.triUv[i * 2], b0.triUv[i * 2 + 1])), v = b0.tri[i];
        if (s >= 0) pairs.set(v, [[0, 1, 2].map(a => own[v * 3 + a]), [0, 1, 2].map(a => statue.pos[s * 3 + a])]);
    }
    if (pairs.size < 100) throw new Error('the death scene has another body');
    const put = fit([...pairs.values()]);
    /* the still body is that frame a little moved (head up straight, arms
     * higher): each bone goes where its own points are */
    const mine = new Map();
    for (const [v, [a, b]] of pairs) {
        let top = 0;
        for (let k = 1; k < 4; k++) if (b0.bones[v * 4 + k] !== 0xff && b0.weights[v * 4 + k] > b0.weights[v * 4 + top]) top = k;
        const g = b0.bones[v * 4 + top];
        if (b0.weights[v * 4 + top] > 0.6) mine.set(g, [...(mine.get(g) || []), [a, put.back(b)]]);
    }
    const moved = new Map([...mine].filter(([, l]) => l.length >= 12).map(([g, l]) => [g, fit(l, true)]));
    const own_ = g => { for (; g >= 0 && !moved.has(g); g = f.rig.bones.parent[g]); return moved.get(g); };
    pal.forEach((w, g) => { const m = own_(g); if (m) pal[g] = { R: mul3(w.R, m.R), T: m.go(w.T) }; });

    /* the HD model in that frame, as hd_rig.c has it */
    const d = new DataView(rig.buffer, rig.byteOffset, rig.byteLength), fl = o => d.getFloat32(o, true), nb = d.getUint32(4, true), nv = d.getUint32(8, true), rooty = fl(20);
    const loc = o => ({ R: quatToMat(fl(o), fl(o + 4), fl(o + 8), fl(o + 12)), T: [fl(o + 16), fl(o + 20), fl(o + 24)] });
    const mul = (a, c) => ({ R: mul3(a.R, c.R), T: vmul(a.T, c.R).map((x, i) => x + c.T[i]) }), inv = a => ({ R: tr3(a.R), T: vmul(a.T, tr3(a.R)).map(x => -x) });
    const bones = Array.from({ length: nb }, (_, i) => { const o = 24 + i * 68; return { p: d.getInt32(o, true), g: d.getInt32(o + 4, true), rest: loc(o + 12), rel: loc(o + 40) }; });
    const W = [], base = [];
    bones.forEach((x, i) => {
        if (x.g < 0) { W[i] = base[i] = x.rest; return; }
        base[i] = mul(x.rel, pal[x.g]); base[i].T[1] += pal[0].T[1] * (rooty - 1);
        W[i] = x.p < 0 ? base[i] : mul({ R: mul3(base[i].R, tr3(base[x.p].R)), T: mul(x.rest, inv(bones[x.p].rest)).T }, W[x.p]);
    });
    const M = W.map((w, i) => mul(inv(bones[i].rest), w)), pos = [], shaded = rig.length - nv;
    for (let v = 0; v < nv; v++) {
        const o = 24 + nb * 68 + v * 36, p = [fl(o), fl(o + 4), fl(o + 8)], x = [0, 0, 0];
        for (let k = 0; k < 4; k++) { const b = d.getUint16(o + 12 + k * 2, true), w = fl(o + 20 + k * 4); if (b === 0xffff) continue; vmul(p, M[b].R).forEach((y, a) => { x[a] += w * (y + M[b].T[a]); }); }
        pos.push(put.go(x));
    }
    const s = parseSkin(skin)[0], n = s.tri.length, out = new Uint8Array(104 + n * 24), e = new DataView(out.buffer);
    'HDK1'.split('').forEach((c, i) => { out[i] = c.charCodeAt(0); });
    e.setUint32(4, n, true); out.set(new TextEncoder().encode(picture).subarray(0, 95), 8);
    for (let i = 0; i < n; i++) [...pos[s.tri[i]], s.triUv[i * 2], s.triUv[i * 2 + 1], 0.55 + 0.45 * rig[shaded + s.tri[i]] / 255].forEach((x, k) => e.setFloat32(104 + i * 24 + k * 4, x, true));
    return { bytes: out, bones: moved.size, pairs: pairs.size, miss: put.miss, size: put.k };
}
