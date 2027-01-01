/* HD MODELS: the other colours of a costume from Mortal Kombat X, made the way
 * that game makes its second one. A costume there has one picture, a mask that
 * parts it in two zones a material (blue 0 the primary, 255 the alternate, the
 * middle neither) and, for the second player, a set of materials (*_AP_MIC)
 * which draw each zone with its colour taken away by so much and multiplied by
 * a tint. COLOR 2 is that set as it comes; 3 to 6 tint the fighter's main
 * cloth to what this game's colours 3 to 6 turn his to.
 *
 * The recolouring is done by the game as it loads the sheet (runtime/
 * hd_tints.c), so no picture is written more than once:
 *
 *   <picture>.tints       # comments, and a line a tint
 *       zones <zones.png>       red the zone (0 none), green how much of it
 *       main <zone>             one the player's own palettes turn
 *       tint <zone> <colour> <r> <g> <b> <colour taken away, 0..1>
 *   light is linear, the numbers are over the picture as it is written
 *
 * No window in here. */

const LIN = Float32Array.from({ length: 256 }, (_, i) => (i / 255) ** 2.2);
const lum = c => 0.2126 * c[0] + 0.7152 * c[1] + 0.0722 * c[2];
/* no cloth is left lighter than this, on the whole */
const TOP = 0.45;

/* whose texels are whose: a material's triangles on their picture, and a few
 * texels round them, for the sheet's smaller copies */
export function owners(mdl, mats, w, h) {
    const own = new Uint8Array(w * h);
    for (const m of mdl.meshes)
        for (let t = 0; t < m.tm.length; t++) {
            const k = mats.indexOf(m.tm[t]) + 1;
            if (!k) continue;
            const p = [0, 1, 2].map(c => [m.tuv[t * 6 + c * 2] * w - 0.5, m.tuv[t * 6 + c * 2 + 1] * h - 0.5]);
            const ar = (p[1][0] - p[0][0]) * (p[2][1] - p[0][1]) - (p[2][0] - p[0][0]) * (p[1][1] - p[0][1]);
            if (!ar) continue;
            const x0 = Math.floor(Math.min(p[0][0], p[1][0], p[2][0])), x1 = Math.ceil(Math.max(p[0][0], p[1][0], p[2][0]));
            const y0 = Math.floor(Math.min(p[0][1], p[1][1], p[2][1])), y1 = Math.ceil(Math.max(p[0][1], p[1][1], p[2][1]));
            for (let y = y0; y <= y1; y++)
                for (let x = x0; x <= x1; x++) {
                    const u = ((x - p[0][0]) * (p[2][1] - p[0][1]) - (p[2][0] - p[0][0]) * (y - p[0][1])) / ar;
                    const v = ((p[1][0] - p[0][0]) * (y - p[0][1]) - (x - p[0][0]) * (p[1][1] - p[0][1])) / ar;
                    if (u < 0 || v < 0 || u + v > 1) continue;
                    const i = ((y % h) + h) % h * w + ((x % w) + w) % w;
                    if (!own[i]) own[i] = k;
                }
        }
    for (let n = 0; n < 6; n++) {
        const was = own.slice();
        for (let y = 1; y < h - 1; y++)
            for (let x = 1, i = y * w + 1; x < w - 1; x++, i++)
                if (!was[i]) own[i] = was[i - 1] || was[i + 1] || was[i - w] || was[i + w];
    }
    return own;
}

/* mats: the picture's materials, [{ i: its number in mdl, name, mask, ap: the
 * second set's numbers (mkxlooks.js params) or null }]; d the picture before
 * and p as it is written. look.colours: { 2: [r, g, b], 3: ... } the main
 * cloth's mean in each colour; look.main: [[material, 'P' 'A' or 'W' whole]].
 * -> { zones: { w, h, data }, lines: [...] }, or null */
export function tints(mdl, mats, d, p, look) {
    const zone = [], lines = [];
    mats.forEach((m, k) => {
        const main = (look.main || []).filter(([re]) => re.test(m.name)).map(x => x[1]).join('');
        const ap = m.ap || {};
        if (/W/.test(main)) zone.push({ k, part: 'W', main: true, ap: null });
        /* no mask: the whole of it is the primary (Reptile's scales, greener) */
        if (look.bare && !m.mask && ap.PRIMARY_AlbedoTint) zone.push({ k, part: 'W', main: false, ap: { t: ap.PRIMARY_AlbedoTint, gone: ap.PRIMARY_AlbedoTintDesaturate || 0 } });
        for (const [part, side] of [['P', 'PRIMARY'], ['A', 'ALTERNATE']]) {
            const t = ap[side + '_AlbedoTint'], gone = ap[side + '_AlbedoTintDesaturate'];
            const his = main.includes(part) || /W/.test(main);
            if (m.mask && (t || gone || his)) zone.push({ k, part, main: his, ap: t || gone ? { t: t || [1, 1, 1], gone: gone || 0 } : null, own: m.own && m.own[side + '_AlbedoTint'] });
        }
    });
    if (!zone.length || (!look.colours && !zone.some(z => z.ap))) return null;
    const { w, h } = p, own = owners(mdl, mats.map(m => m.i), w, h), data = new Uint8ClampedArray(w * h * 4);
    const of = mats.map((_, k) => ({ W: 0, P: 0, A: 0, ...Object.fromEntries(zone.map((z, n) => [z.part, n + 1]).filter((x, n) => zone[n].k === k)) }));
    const sum = zone.map(() => [0, 0, 0, 0]), was = zone.map(() => [0, 0, 0]);
    for (let y = 0; y < h; y++)
        for (let x = 0; x < w; x++) {
            const i = y * w + x, k = own[i] - 1;
            data[i * 4 + 3] = 255;
            if (k < 0) continue;
            const m = mats[k].mask, b = m ? m.data[(Math.floor(y * m.h / h) * m.w + Math.floor(x * m.w / w)) * 4 + 2] : 128;
            /* a zone of his own first: a whole one takes what is left */
            let z = b < 128 ? of[k].P : of[k].A, u = Math.min(1, Math.abs(b - 128) / 120);
            if (!z || u < 0.1) { z = of[k].W; u = 1; }
            if (!z) continue;
            data[i * 4] = z; data[i * 4 + 1] = u * 255;
            if (u > 0.9) {
                for (let c = 0; c < 3; c++) { sum[z - 1][c] += LIN[p.data[i * 4 + c]]; was[z - 1][c] += LIN[d.data[(Math.floor(y * d.h / h) * d.w + Math.floor(x * d.w / w)) * 4 + c]]; }
                sum[z - 1][3]++;
            }
        }
    const n = x => +x.toPrecision(4);
    for (const [i, z] of zone.entries()) {
        if (sum[i][3] < 50) continue;
        const mean = sum[i].slice(0, 3).map(x => x / sum[i][3]), y = lum(mean) || 1e-4, gain = Math.max(0.05, y / ((lum(was[i]) / sum[i][3]) || y));
        if (z.main) lines.push(`main ${i + 1}`);
        if (z.ap) {
            /* over what this port's own lift of the picture leaves, and the
             * same lift for what comes out as long as it does not burn */
            const { t, gone } = z.ap;
            if (z.own) {                 /* tinted as it comes: that one taken off */
                const k = lum(z.own) || 1;
                lines.push(`tint ${i + 1} 2 ${t.map(c => n(c / k)).join(' ')} 1`);
            } else {
                const base = mean.map(c => (c + (y - c) * gone) / gain), out = Math.max(...base.map((c, j) => c * t[j]));
                const lift = Math.min(gain, Math.max(TOP / (out || 1), out > TOP ? 0 : 1)) / gain;
                lines.push(`tint ${i + 1} 2 ${t.map(c => n(c * lift)).join(' ')} ${gone}`);
            }
        }
        if (z.main)
            for (const [c, rgb] of Object.entries(look.colours || {})) {
                if (+c === 2 && z.ap) continue;
                lines.push(`tint ${i + 1} ${c} ${rgb.map(v => n(v / y)).join(' ')} 1`);
            }
    }
    return lines.length ? { zones: { w, h, data }, lines } : null;
}
