/* BC6H, unsigned: the block format high range pictures come in (Microsoft's
 * public description of it). A block is 16 bytes and 4x4 pixels.
 *
 *     bc6h(bytes, w, h) -> Float32Array, w * h * 3
 *
 * No window in here. */

/* each mode: its bits, how wide the first end is and the other three's steps
 * by channel, and its fields in the order they are stored. A field is a
 * channel, which end (w x y z) and its bits, high to low or one of them; a
 * reversed one says low to high. */
const MODES = {
    0: [10, [5, 5, 5], 'gy4 by4 bz4 rw9:0 gw9:0 bw9:0 rx4:0 gz4 gy3:0 gx4:0 bz0 gz3:0 bx4:0 bz1 by3:0 ry4:0 bz2 rz4:0 bz3'],
    1: [7, [6, 6, 6], 'gy5 gz4 gz5 rw6:0 bz0 bz1 by4 gw6:0 by5 bz2 gy4 bw6:0 bz3 bz5 bz4 rx5:0 gy3:0 gx5:0 gz3:0 bx5:0 by3:0 ry5:0 rz5:0'],
    2: [11, [5, 4, 4], 'rw9:0 gw9:0 bw9:0 rx4:0 rw10 gy3:0 gx3:0 gw10 bz0 gz3:0 bx3:0 bw10 bz1 by3:0 ry4:0 bz2 rz4:0 bz3'],
    6: [11, [4, 5, 4], 'rw9:0 gw9:0 bw9:0 rx3:0 rw10 gz4 gy3:0 gx4:0 gw10 gz3:0 bx3:0 bw10 bz1 by3:0 ry3:0 bz0 bz2 rz3:0 gy4 bz3'],
    10: [11, [4, 4, 5], 'rw9:0 gw9:0 bw9:0 rx3:0 rw10 by4 gy3:0 gx3:0 gw10 bz0 gz3:0 bx4:0 bw10 by3:0 ry3:0 bz1 bz2 rz3:0 bz4 bz3'],
    14: [9, [5, 5, 5], 'rw8:0 by4 gw8:0 gy4 bw8:0 bz4 rx4:0 gz4 gy3:0 gx4:0 bz0 gz3:0 bx4:0 bz1 by3:0 ry4:0 bz2 rz4:0 bz3'],
    18: [8, [6, 5, 5], 'rw7:0 gz4 by4 gw7:0 bz2 gy4 bw7:0 bz3 bz4 rx5:0 gy3:0 gx4:0 bz0 gz3:0 bx4:0 bz1 by3:0 ry5:0 rz5:0'],
    22: [8, [5, 6, 5], 'rw7:0 bz0 by4 gw7:0 gy5 gy4 bw7:0 gz5 bz4 rx4:0 gz4 gy3:0 gx5:0 gz3:0 bx4:0 bz1 by3:0 ry4:0 bz2 rz4:0 bz3'],
    26: [8, [5, 5, 6], 'rw7:0 bz1 by4 gw7:0 by5 gy4 bw7:0 bz5 bz4 rx4:0 gz4 gy3:0 gx4:0 bz0 gz3:0 bx5:0 by3:0 ry4:0 bz2 rz4:0 bz3'],
    30: [6, null, 'rw5:0 gz4 bz0 bz1 by4 gw5:0 gy5 by5 bz2 gy4 bw5:0 gz5 bz3 bz5 bz4 rx5:0 gy3:0 gx5:0 gz3:0 bx5:0 by3:0 ry5:0 rz5:0'],
    3: [10, null, 'rw9:0 gw9:0 bw9:0 rx9:0 gx9:0 bx9:0'],
    7: [11, [9, 9, 9], 'rw9:0 gw9:0 bw9:0 rx8:0 rw10 gx8:0 gw10 bx8:0 bw10'],
    11: [12, [8, 8, 8], 'rw9:0 gw9:0 bw9:0 rx7:0 rw10:11 gx7:0 gw10:11 bx7:0 bw10:11'],
    15: [16, [4, 4, 4], 'rw9:0 gw9:0 bw9:0 rx3:0 rw10:15 gx3:0 gw10:15 bx3:0 bw10:15'],
};
/* where each bit goes: [end * 3 + channel, bit], in the order they come */
for (const m of Object.values(MODES))
    m.push(m[2].split(' ').flatMap(f => {
        const at = 'wxyz'.indexOf(f[1]) * 3 + 'rgb'.indexOf(f[0]), [a, b = a] = f.slice(2).split(':').map(Number), out = [];
        /* 9:0 is stored from bit 0 up; 10:15 from bit 15 down */
        for (let i = 0; i <= Math.abs(a - b); i++) out.push([at, b + (a >= b ? i : -i)]);
        return out;
    }));

/* which of a block's pixels are the second pair's, and that one's first pixel */
const PARTS = [0xcccc, 0x8888, 0xeeee, 0xecc8, 0xc880, 0xfeec, 0xfec8, 0xec80, 0xc800, 0xffec, 0xfe80, 0xe800, 0xffe8, 0xff00, 0xfff0, 0xf000,
    0xf710, 0x008e, 0x7100, 0x08ce, 0x008c, 0x7310, 0x3100, 0x8cce, 0x088c, 0x3110, 0x6666, 0x366c, 0x17e8, 0x0ff0, 0x718e, 0x399c];
const ANCHOR = [15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 2, 8, 2, 2, 8, 8, 15, 2, 8, 2, 2, 8, 8, 2, 2];
const W3 = [0, 9, 18, 27, 37, 46, 55, 64], W4 = [0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64];

const HALF = Float32Array.from({ length: 0x7c00 }, (_, h) => {
    const e = h >> 10, m = h & 1023;
    return e ? 2 ** (e - 15) * (1 + m / 1024) : m * 2 ** -24;
});

export function bc6h(b, w, h) {
    const out = new Float32Array(w * h * 3), ep = new Int32Array(12);
    for (let by = 0, at = 0; by < h; by += 4)
        for (let bx = 0; bx < w; bx += 4, at += 16) {
            let pos = 0;
            const bit = () => { const v = (b[at + (pos >> 3)] >> (pos & 7)) & 1; pos++; return v; };
            const bits = n => { let v = 0; for (let i = 0; i < n; i++) v |= bit() << i; return v; };
            let mode = bits(2);
            if (mode > 1) mode |= bits(3) << 2;
            const M = MODES[mode];
            if (!M) continue;           /* a reserved one: black */
            const [wide, step, , fields] = M, two = (mode & 3) !== 3, ends = two ? 4 : 2, top = 2 ** wide - 1;
            ep.fill(0);
            for (const [k, n] of fields) ep[k] |= bit() << n;
            if (step)
                for (let k = 3; k < ends * 3; k++) {
                    const s = step[k % 3], v = ep[k] & (1 << (s - 1)) ? ep[k] - 2 ** s : ep[k];
                    ep[k] = (ep[k % 3] + v) & top;
                }
            for (let k = 0; k < ends * 3; k++)
                if (wide < 15) ep[k] = !ep[k] ? 0 : ep[k] === top ? 0xffff : ((ep[k] * 65536 + 0x8000) / 2 ** wide) | 0;
            const part = two ? bits(5) : 0, n = two ? 3 : 4, ws = two ? W3 : W4;
            for (let i = 0; i < 16; i++) {
                const second = two && (PARTS[part] >> i) & 1, first = i === 0 || (two && i === ANCHOR[part]);
                const q = ws[bits(first ? n - 1 : n)], e = second ? 6 : 0, x = bx + (i & 3), y = by + (i >> 2);
                if (x >= w || y >= h) continue;
                for (let c = 0; c < 3; c++) {
                    const v = (ep[e + c] * (64 - q) + ep[e + 3 + c] * q + 32) >> 6;
                    out[(y * w + x) * 3 + c] = HALF[Math.min(0x7bff, (v * 31) >> 6)];
                }
            }
        }
    return out;
}
