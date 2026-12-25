/* HD MODELS: a fighter's costume from the player's own Mortal Kombat X, as
 * REPLACE MODEL takes one (modelin.js readModel).
 *
 *     reader(look, files) -> { name, bytes, beside, dress }
 *
 *   look   his row of mkxlooks.js LOOKS
 *   files  what UE Viewer took out of that package (lib/mkx.js), as
 *          { names: [...], read: async name -> bytes }
 *   dress  async (mdl, picture) => {}: the materials' pictures, made as that
 *          game colours them, and the parts not drawn here taken away.
 *          picture turns { w, h, data } into what a material's image is */
import { tgaPixels } from './image.js';
import { matDiffuse } from './psk.js';
import { MKX_BONES } from './mkxbones.js';
import { UNSEEN, cloth, eyes, fit, hair, material, params } from './mkxlooks.js';

const base = n => n.split(/[\\/]/).pop();
const LARGE = 2048;

/* a mesh without the triangles of some materials */
export function without(m, drop) {
    const keep = [];
    m.tm.forEach((k, t) => { if (!drop(k)) keep.push(t); });
    if (keep.length === m.tm.length) return;
    const take = (a, n, T) => { const o = new T(keep.length * n); keep.forEach((t, i) => o.set(a.subarray(t * n, t * n + n), i * n)); return o; };
    m.tv = take(m.tv, 3, Int32Array);
    m.tuv = take(m.tuv, 6, Float32Array);
    if (m.tn) m.tn = take(m.tn, 9, Float32Array);
    m.tm = take(m.tm, 1, Int32Array);
}

export async function reader(look, files) {
    const at = new Map(files.names.map(n => [base(n).toLowerCase(), n]));
    const text = async n => { const f = at.get(n.toLowerCase()); return f ? new TextDecoder().decode(await files.read(f)) : ''; };
    const stem = look.pkg.replace(/^char_/i, '');
    const mesh = at.get(stem.toLowerCase() + '.psk');
    if (!mesh) throw new Error('no ' + stem + ' in ' + look.pkg);
    const pixels = new Map();
    const picture = async n => {
        const f = n && at.get(n.toLowerCase() + '.tga');
        if (!f) return null;
        if (!pixels.has(n)) { const p = tgaPixels(await files.read(f)); pixels.set(n, p && fit(p, LARGE)); }
        return pixels.get(n);
    };

    async function dress(mdl, image) {
        const names = mdl.materials.map(m => (UNSEEN.test(m.name) ? null : material(m.name, look)));
        for (const m of mdl.meshes) without(m, k => !names[k]);
        const made = new Map();
        for (const [i, m] of mdl.materials.entries()) {
            const n = names[i];
            if (!n) continue;
            const mat = await text(n + '.mat') || await text(m.name + '.mat');
            const d = await picture(matDiffuse(mat)), p = params(await text(n + '.props.txt'));
            const maskName = (/=\s*(\w+_P[ms]{2}k)\s*$/mi.exec(mat) || [])[1], mask = await picture(maskName);
            m.alpha = false;
            if (!d) { m.image = null; continue; }
            const isHair = /hair/i.test(n), solid = /opaque/i.test(n), isEyes = /eyes/i.test(n);
            const kind = /skin|head|face(?!mask)|body/i.test(n) && !look.armour ? 'skin' : /metal/i.test(n) && !look.armour ? 'metal' : 'cloth';
            /* two materials of one picture and one kind share it */
            const key = isHair || isEyes ? n : matDiffuse(mat) + kind;
            if (!made.has(key)) made.set(key, await image(isHair && mask ? hair(d, mask, p, solid) : isEyes && mask ? eyes(d, mask, p) : cloth(d, kind, look)));
            m.image = made.get(key);
            m.alpha = isHair && !solid && !!mask;
            pixels.clear();
        }
    }
    return { name: stem + '.psk', bytes: await files.read(mesh), beside: { 'skeleton.bones.txt': new TextEncoder().encode(MKX_BONES) }, dress };
}
