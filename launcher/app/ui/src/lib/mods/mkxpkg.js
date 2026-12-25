/* Reads a Mortal Kombat X (PC) package, Unreal Engine 3 version 677, from the
 * player's own installed copy. Only what the models' animations need: the
 * tables and any object's bytes. Its data is kept in chunks packed with LZO;
 * only the ones asked for are unpacked. Nothing is written. */

/* LZO1X, as its public format description has it */
export function lzo1x(src, size) {
    const out = new Uint8Array(size);
    let ip = 0, op = 0, t = src[ip], state = 0;
    const lits = n => { while (n-- > 0) out[op++] = src[ip++]; };
    const copy = (dist, n) => {
        let m = op - dist;
        if (m < 0) throw new Error('LZO: a match before the start');
        while (n-- > 0) out[op++] = out[m++];
    };
    const long = base => { let n = base; while (src[ip] === 0) { n += 255; ip++; } return n + src[ip++]; };
    if (t > 17) { ip++; lits(t - 17); state = t - 17 < 4 ? t - 17 : 4; }
    for (;;) {
        if (ip >= src.length) throw new Error('LZO: the data ends early');
        t = src[ip++];
        let next;
        if (t < 16) {
            if (state === 0) {
                lits(t === 0 ? long(15) + 3 : t + 3);
                state = 4;
                continue;
            }
            next = t & 3;
            const h = src[ip++];
            if (state === 4) copy((h << 2) + (t >> 2) + 2049, 3);
            else copy((h << 2) + (t >> 2) + 1, 2);
        } else if (t < 32) {
            let n = t & 7;
            n = (n === 0 ? long(7) : n) + 2;
            const d = src[ip] | (src[ip + 1] << 8);
            ip += 2;
            const dist = 16384 + ((t & 8) << 11) + (d >> 2);
            if (dist === 16384) break;
            next = d & 3;
            copy(dist, n);
        } else if (t < 64) {
            let n = t & 31;
            n = (n === 0 ? long(31) : n) + 2;
            const d = src[ip] | (src[ip + 1] << 8);
            ip += 2;
            next = d & 3;
            copy((d >> 2) + 1, n);
        } else {
            const h = src[ip++];
            next = t & 3;
            if (t < 128) copy((h << 3) + ((t >> 2) & 7) + 1, 3 + ((t >> 5) & 1));
            else copy((h << 3) + ((t >> 2) & 7) + 1, 5 + ((t >> 5) & 3));
        }
        state = next;
        lits(next);
    }
    if (op !== size) throw new Error(`LZO: ${op} bytes, not ${size}`);
    return out;
}

const TAG = 0x9e2a83c1;

/* read(offset, length) -> bytes of the .xxx, or a Promise of them */
export async function openPackage(read) {
    const head = await read(0, 0x8000), dv = new DataView(head.buffer, head.byteOffset, head.byteLength);
    if (dv.getUint32(0, true) !== TAG || dv.getUint16(4, true) !== 677) throw new Error('not a Mortal Kombat X package');
    let o = 0x28;
    o += 4 + dv.getInt32(o, true) + 4;
    const u64 = p => dv.getUint32(p, true) + dv.getUint32(p + 4, true) * 4294967296;
    const table = p => ({ count: dv.getUint32(p, true), at: u64(p + 4) });
    const N = table(o), X = table(o + 12), I = table(o + 24);
    /* the chunk list: after the engine version, how it is packed (2 LZO),
     * how many, and the first one starting at the name table */
    const chunks = [];
    for (let p = o + 36; p < 0x400; p++) {
        if (dv.getUint32(p, true) !== 2 || u64(p + 8) !== N.at) continue;
        const n = dv.getUint32(p + 4, true);
        if (n > 20000) continue;
        const list = await read(p + 8, n * 24), l = new DataView(list.buffer, list.byteOffset, list.byteLength);
        for (let i = 0; i < n; i++) {
            const q = i * 24, w = k => l.getUint32(q + k, true) + l.getUint32(q + k + 4, true) * 4294967296;
            chunks.push({ at: w(0), size: l.getUint32(q + 8, true), from: w(12), packed: l.getUint32(q + 20, true) });
        }
        break;
    }
    if (!chunks.length) throw new Error('the package is packed in a way this reader does not know');
    const cache = new Map();
    async function chunk(c) {
        if (cache.has(c)) return cache.get(c);
        const b = await read(c.from, c.packed), v = new DataView(b.buffer, b.byteOffset, b.byteLength);
        if (v.getUint32(0, true) !== TAG) throw new Error('a chunk without its mark');
        /* its sizes take eight bytes each */
        const bs = v.getUint32(8, true), total = v.getUint32(24, true), n = Math.ceil(total / bs);
        const out = new Uint8Array(total);
        let p = 32 + n * 16, q = 0;
        for (let i = 0; i < n; i++) {
            const cs = v.getUint32(32 + i * 16, true), us = v.getUint32(40 + i * 16, true);
            out.set(lzo1x(b.subarray(p, p + cs), us), q);
            p += cs; q += us;
        }
        if (cache.size > 24) cache.delete(cache.keys().next().value);
        cache.set(c, out);
        return out;
    }
    /* bytes by their place in the unpacked package */
    async function bytes(at, size) {
        const out = new Uint8Array(size);
        for (const c of chunks) {
            const a = Math.max(at, c.at), z = Math.min(at + size, c.at + c.size);
            if (a < z) out.set((await chunk(c)).subarray(a - c.at, z - c.at), a - at);
        }
        return out;
    }
    const all = await bytes(N.at, Math.max(N.at, X.at + X.count * 88, I.at + I.count * 44) - N.at), av = new DataView(all.buffer);
    const names = [];
    let p = 0;
    for (let i = 0; i < N.count; i++) {
        const n = av.getInt32(p, true);
        p += 4;
        names.push(new TextDecoder('latin1').decode(all.subarray(p, p + n - 1)));
        p += n;
    }
    const nameAt = q => {
        const n = names[av.getUint32(q, true)], k = av.getUint32(q + 4, true);
        return k ? `${n}_${k - 1}` : n;
    };
    const imports = [], exports = [];
    for (let i = 0, q = I.at - N.at; i < I.count; i++, q += 44) imports.push(nameAt(q + 20));
    /* one entry: class, super, outer, name, a 16-byte id, archetype, flags,
     * then the object's size and place */
    for (let i = 0, q = X.at - N.at; i < X.count; i++, q += 88)
        exports.push({ cls: av.getInt32(q, true), outer: av.getInt32(q + 8, true), name: nameAt(q + 12), size: av.getUint32(q + 52, true), at: av.getUint32(q + 56, true) });
    const nameOf = r => (r > 0 ? exports[r - 1].name : r < 0 ? imports[-r - 1] : '');
    for (const e of exports) e.type = nameOf(e.cls);
    return { names, imports, exports, nameOf, bytes };
}

/* An object's tagged properties: { name: { type, struct, at, size } } and
 * where what follows them starts. d is the object's bytes. */
export function properties(pkg, d) {
    const v = new DataView(d.buffer, d.byteOffset, d.byteLength), out = {};
    const nm = q => pkg.names[v.getUint32(q, true)];
    for (let p = 0; ;) {
        const name = nm(p);
        p += 8;
        if (name === 'None') return { props: out, end: p };
        if (name === undefined || p + 16 > d.length) throw new Error('properties this reader does not know');
        const type = nm(p), size = v.getUint32(p + 8, true);
        p += 16;
        let struct;
        if (type === 'StructProperty') { struct = nm(p); p += 8; }
        if (type === 'ByteProperty') { struct = nm(p); p += 8; }
        if (type === 'BoolProperty') { out[name] = { type, value: d[p] }; p += 4; continue; }
        out[name] = { type, struct, at: p, size };
        p += size;
    }
}
