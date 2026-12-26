/* HD MODELS: what glows on a model from Mortal Kombat X: Kano's eye and the
 * heart on his chest, the cyborgs' lights. Its *Glow* materials draw their
 * mask's green in GLOW_Color, beating between GLOW_MinBright and MaxBright at
 * GLOW_Speed. Here each lit spot is a draw of its own that adds light, and the
 * game's DYNAMIC LIGHTS make a light of it where it is:
 *
 *   <skin>.glow (runtime/skin_mats.c)
 *       sheet <png> <r> <g> <b> <min> <max> <speed> [eyes|skin]   of the thing's own shape: eyes
 *                                    light what is right by them, skin nothing
 *       tris <block> <triangle> ...       of the sheet above, a spot a line
 *       boost <first> <last>              the fighter's frames it burns in
 *
 * No window in here. */
const SPOT = 12;                        /* centimetres: further apart, two spots */

/* the mask's green as a white picture seen through it, no larger than 1024 */
export function glowPicture(mask) {
    const k = Math.max(1, Math.ceil(Math.max(mask.w, mask.h) / 1024)), w = Math.floor(mask.w / k), h = Math.floor(mask.h / k), data = new Uint8ClampedArray(w * h * 4).fill(255);
    for (let y = 0; y < h; y++)
        for (let x = 0; x < w; x++) {
            let g = 0;
            for (let b = 0; b < k; b++) for (let a = 0; a < k; a++) g += mask.data[((y * k + b) * mask.w + x * k + a) * 4 + 1];
            data[(y * w + x) * 4 + 3] = g / (k * k);
        }
    return { w, h, data };
}

/* mdl.materials[].glow (hdreader.js): { picture, colour, min, max, speed };
 * r: buildSkin's; file(picture) its name; clips the fighter's. null: none */
export function glowText(mdl, r, file, clips = [], burns = null) {
    const lines = [];
    mdl.materials.forEach((mat, i) => {
        const g = mat.glow;
        if (!g || !file(g.picture)) return;
        const spots = [], { w, h, data } = g.picture;
        let n = 0;
        for (const m of mdl.meshes)
            for (let t = 0; t < m.tm.length; t++) {
                if (m.tm[t] !== i) continue;
                const at = n++, uv = [0, 1, 2].map(c => [m.tuv[t * 6 + c * 2], m.tuv[t * 6 + c * 2 + 1]]);
                let lit = 0;
                for (let a = 0; a <= 6; a++)
                    for (let b = 0; a + b <= 6; b++) {
                        const [x, y] = [0, 1].map(k => (uv[0][k] * a + uv[1][k] * b + uv[2][k] * (6 - a - b)) / 6);
                        lit = Math.max(lit, data[(Math.min(h - 1, Math.floor((y - Math.floor(y)) * h)) * w + Math.min(w - 1, Math.floor((x - Math.floor(x)) * w))) * 4 + 3]);
                    }
                if (lit < 24) continue;
                const p = [0, 1, 2].map(k => (m.pos[m.tv[t * 3] * 3 + k] + m.pos[m.tv[t * 3 + 1] * 3 + k] + m.pos[m.tv[t * 3 + 2] * 3 + k]) / 3);
                let s = spots.find(q => Math.hypot(q.p[0] - p[0], q.p[1] - p[1], q.p[2] - p[2]) < SPOT);
                if (!s) spots.push(s = { p, tris: [] });
                s.tris.push(at);
            }
        const block = r.parts.findIndex(ps => ps.some(p => p.mat === i));
        const part = block < 0 ? null : r.parts[block].find(p => p.mat === i);
        if (!spots.length || !part || part.count !== n) return;
        lines.push(['sheet', file(g.picture), ...g.colour, g.min, g.max, g.speed, ...g.eyes ? [spots.length > 2 ? 'skin' : 'eyes'] : []].join(' '));
        for (const s of spots)
            for (let k = 0; k < s.tris.length; k += 400) lines.push(['tris', block, ...s.tris.slice(k, k + 400).map(x => x + part.first)].join(' '));
    });
    if (!lines.length) return null;
    if (burns) for (const c of clips) if (burns.test(c.name)) lines.push(`boost ${c.from} ${c.to}`);
    return ['# HD MODELS: what glows (hdglow.js)', ...lines, ''].join('\n');
}
