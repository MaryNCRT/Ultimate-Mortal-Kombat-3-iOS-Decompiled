/* bc7.js -- a BC7 picture's pixels, as Mortal Kombat X keeps most of its own.
 * Written from the format's description; checked against another decoder
 * (test/bc7.test.mjs). */
const TWO = [0xcccc, 0x8888, 0xeeee, 0xecc8, 0xc880, 0xfeec, 0xfec8, 0xec80, 0xc800, 0xffec, 0xfe80, 0xe800, 0xffe8, 0xff00, 0xfff0, 0xf000, 0xf710, 0x8e, 0x7100, 0x8ce, 0x8c, 0x7310, 0x3100, 0x8cce, 0x88c, 0x3110, 0x6666, 0x366c, 0x17e8, 0xff0, 0x718e, 0x399c, 0xaaaa, 0xf0f0, 0x5a5a, 0x33cc, 0x3c3c, 0x55aa, 0x9696, 0xa55a, 0x73ce, 0x13c8, 0x324c, 0x3bdc, 0x6996, 0xc33c, 0x9966, 0x660, 0x272, 0x4e4, 0x4e40, 0x2720, 0xc936, 0x936c, 0x39c6, 0x639c, 0x9336, 0x9cc6, 0x817e, 0xe718, 0xccf0, 0xfcc, 0x7744, 0xee22];
const THREE = [0xaa685050, 0x6a5a5040, 0x5a5a4200, 0x5450a0a8, 0xa5a50000, 0xa0a05050, 0x5555a0a0, 0x5a5a5050, 0xaa550000, 0xaa555500, 0xaaaa5500, 0x90909090, 0x94949494, 0xa4a4a4a4, 0xa9a59450, 0x2a0a4250, 0xa5945040, 0xa425054, 0xa5a5a500, 0x55a0a0a0, 0xa8a85454, 0x6a6a4040, 0xa4a45000, 0x1a1a0500, 0x50a4a4, 0xaaa59090, 0x14696914, 0x69691400, 0xa08585a0, 0xaa821414, 0x50a4a450, 0x6a5a0200, 0xa9a58000, 0x5090a0a8, 0xa8a09050, 0x24242424, 0xaa5500, 0x24924924, 0x24499224, 0x50a50a50, 0x500aa550, 0xaaaa4444, 0x66660000, 0xa5a0a5a0, 0x50a050a0, 0x69286928, 0x44aaaa44, 0x66666600, 0xaa444444, 0x54a854a8, 0x95809580, 0x96969600, 0xa85454a8, 0x80959580, 0xaa141414, 0x96960000, 0xaaaa1414, 0xa05050a0, 0xa0a5a5a0, 0x96000000, 0x40804080, 0xa9a8a9a8, 0xaaaaaa44, 0x2a4a5254];
/* where each part's first pixel has a bit less */
const A2 = '15 15 15 15 15 15 15 15 15 15 15 15 15 15 15 15 15 2 8 2 2 8 8 15 2 8 2 2 8 8 2 2 15 15 6 8 2 8 15 15 2 8 2 2 2 15 15 6 6 2 6 8 15 15 2 2 15 15 15 15 15 2 2 15'.split(' ').map(Number);
const A3 = '3 3 15 15 8 3 15 15 8 8 6 6 6 5 3 3 3 3 8 15 3 3 6 10 5 8 8 6 8 5 15 15 8 15 3 5 6 10 8 15 15 3 15 5 15 15 15 15 3 15 5 5 5 8 5 10 5 10 8 13 15 12 3 3'.split(' ').map(Number);
const B3 = '15 8 8 3 15 15 3 8 15 15 15 15 15 15 15 8 15 8 15 3 15 8 15 8 3 15 6 10 15 15 10 8 15 3 15 10 10 8 9 10 6 15 8 15 3 6 6 8 15 3 15 15 15 15 15 15 15 15 15 15 3 15 15 8'.split(' ').map(Number);
const W = { 2: [0, 21, 43, 64], 3: [0, 9, 18, 27, 37, 46, 55, 64], 4: [0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64] };
/* parts, bits of: partition, turn, choice, colour, alpha, p an end, p a part, index, second index */
const MODES = [[3, 4, 0, 0, 4, 0, 1, 0, 3, 0], [2, 6, 0, 0, 6, 0, 0, 1, 3, 0], [3, 6, 0, 0, 5, 0, 0, 0, 2, 0], [2, 6, 0, 0, 7, 0, 1, 0, 2, 0],
    [1, 0, 2, 1, 5, 6, 0, 0, 2, 3], [1, 0, 2, 0, 7, 8, 0, 0, 2, 2], [1, 0, 0, 0, 7, 7, 1, 0, 4, 0], [2, 6, 0, 0, 5, 5, 1, 0, 2, 0]];

export function bc7(b, w, h) {
    const out = new Uint8ClampedArray(w * h * 4), e = new Int32Array(24), i1 = new Uint8Array(16), i2 = new Uint8Array(16);
    let at = 0, bit = 0;
    const get = n => { let v = 0; for (let k = 0; k < n; k++, bit++) v |= (b[at + (bit >> 3)] >> (bit & 7) & 1) << k; return v; };
    for (let by = 0; by < h; by += 4)
        for (let bx = 0; bx < w; bx += 4, at += 16) {
            let m = 0;
            while (m < 8 && !(b[at] >> m & 1)) m++;
            if (m > 7) continue;                /* kept for later: nothing */
            bit = m + 1;
            const [parts, pb, rb, sb, cb, ab, pe, pp, ib, jb] = MODES[m];
            const part = get(pb), turn = get(rb), pick = get(sb), ends = parts * 2;
            for (let c = 0; c < 3; c++) for (let k = 0; k < ends; k++) e[k * 4 + c] = get(cb);
            for (let k = 0; k < ends; k++) e[k * 4 + 3] = ab ? get(ab) : 255;
            let cp = cb, ap = ab;
            if (pe || pp) {
                const p = [];
                for (let k = 0; k < (pe ? ends : parts); k++) p.push(get(1));
                for (let k = 0; k < ends; k++) for (let c = 0; c < (ab ? 4 : 3); c++) e[k * 4 + c] = e[k * 4 + c] << 1 | p[pe ? k : k >> 1];
                cp++; if (ab) ap++;
            }
            for (let k = 0; k < ends; k++) {
                for (let c = 0; c < 3; c++) { const v = e[k * 4 + c] << (8 - cp); e[k * 4 + c] = v | v >> cp; }
                if (ab) { const v = e[k * 4 + 3] << (8 - ap); e[k * 4 + 3] = v | v >> ap; }
            }
            const of = k => parts === 1 ? 0 : parts === 2 ? TWO[part] >>> k & 1 : THREE[part] >>> (k * 2) & 3;
            const first = k => k === 0 || (parts === 2 && k === A2[part]) || (parts === 3 && (k === A3[part] || k === B3[part]));
            for (let k = 0; k < 16; k++) i1[k] = get(first(k) ? ib - 1 : ib);
            if (jb) for (let k = 0; k < 16; k++) i2[k] = get(k === 0 ? jb - 1 : jb);
            for (let k = 0; k < 16 && by + (k >> 2) < h; k++) {
                const x = bx + (k & 3);
                if (x >= w) continue;
                const o = ((by + (k >> 2)) * w + x) * 4, s = of(k) * 8;
                let wc = W[ib][i1[k]], wa = wc;
                if (jb) { wa = W[jb][i2[k]]; if (pick) [wc, wa] = [wa, wc]; }
                for (let c = 0; c < 4; c++) { const q = c === 3 ? wa : wc; out[o + c] = ((64 - q) * e[s + c] + q * e[s + 4 + c] + 32) >> 6; }
                if (turn) { const t = out[o + 3]; out[o + 3] = out[o + turn - 1]; out[o + turn - 1] = t; }
            }
        }
    return out;
}
