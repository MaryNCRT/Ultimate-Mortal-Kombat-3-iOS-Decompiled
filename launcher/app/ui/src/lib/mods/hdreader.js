/* HD MODELS: a fighter's costume from the player's own Mortal Kombat X, as
 * REPLACE MODEL takes one (modelin.js readModel).
 *
 *     reader(look, files) -> { name, bytes, beside, dress }
 *
 *   look   his row of mkxlooks.js LOOKS
 *   files  what UE Viewer took out of that package (lib/mkx.js), as
 *          { names: [...], read: async name -> bytes }
 *   dress  async (mdl, picture) => {}: the materials' pictures, made as that
 *          game colours them, and the parts not drawn here taken away; and
 *          what ILUMINACIÓN MKX lights them by (hdlight.js), their `lit`.
 *          picture turns { w, h, data } into what a material's image is */
import { tgaPixels } from './image.js';
import { matDiffuse } from './psk.js';
import { MKX_BONES } from './mkxbones.js';
import { glowPicture } from './hdglow.js';
import { tints } from './hdtints.js';
import { litPictures, numbers } from './hdlight.js';
import { UNSEEN, cloth, eyes, fit, hair, material, params, plates } from './mkxlooks.js';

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
        if (look.notSpine) mdl.notSpine = look.notSpine;
        const names = mdl.materials.map(m => (UNSEEN.test(m.name) ? null : material(m.name, look)));
        for (const m of mdl.meshes) without(m, k => !names[k]);
        const made = new Map(), sheets = new Map(), lit = new Map();
        for (const [i, m] of mdl.materials.entries()) {
            const n = names[i];
            if (!n) continue;
            const mat = await text(n + '.mat') || await text(m.name + '.mat');
            const d = await picture(matDiffuse(mat)), props = await text(n + '.props.txt') || '', p = params(props);
            const maskName = (/=\s*(\w+_P[ms]{2}k)\s*$/mi.exec(mat) || [])[1], mask = await picture(maskName);
            if (/beard/i.test(n) && p.Diffuse_Tint && !p.Highlight_Tint) p.Highlight_Tint = p.Diffuse_Tint.map(c => c * 2);     /* as his hair's is */
            m.alpha = false;
            if (!d) { m.image = null; continue; }
            const isHair = /hair|beard/i.test(n), solid = /opaque/i.test(n), isEyes = /eyes/i.test(n);
            const kind = /skin|head|face(?!mask)|body/i.test(n) && !look.armour ? 'skin' : /metal/i.test(n) && !look.armour ? 'metal' : 'cloth';
            /* two materials of one picture and one kind share it */
            const key = isHair || isEyes || look.set ? n : matDiffuse(mat) + kind;
            if (!made.has(key)) {
                const pic = isHair && mask ? hair(d, mask, p, solid) : isEyes && mask ? eyes(d, mask, p) : look.set ? plates(d, mask, p) : cloth(d, kind, look);
                made.set(key, await image(pic));
                if (!isHair && !isEyes) sheets.set(key, { d, pic, mats: [] });
            }
            m.image = made.get(key);
            /* its light: the normal map and the details' shade with it */
            const normal = await picture((/^Normal=(\w+)/mi.exec(mat) || [])[1] || p.NormalMap);
            const detail = await Promise.all(['PRIMARY', 'ALTERNATE'].map(z => (p[z + '_DetailAO_Blend'] ? picture(p[z + '_DetailNormalMap']) : null)));
            const group = isHair || isEyes ? n : matDiffuse(mat);
            if (!lit.has(group)) lit.set(group, { d, own: isHair || isEyes ? m.image : null, mats: [] });
            lit.get(group).mats.push({ i, kind, p: isHair || isEyes ? {} : p, mask: isHair || isEyes ? null : mask, eyes: isEyes ? mask : null, normal: isHair && look.strands && p.Normal_Blend === 0 ? null : normal, detail,
                strands: isHair && look.strands && mask && p.StrandAO_Blend ? { mask, k: Math.min(1, p.StrandAO_Blend) } : null,
                numbers: numbers(p, isEyes ? 1 : isHair ? 2 : 0, (/Parent = .*\.(\w+)'/.exec(props) || [])[1]) });
            if (/glow/i.test(n) && mask) {
                /* Kano's comes in four colours: look.glow says which */
                const g = params(await text((look.glow ? n.replace(/_MIC$/i, `_${look.glow}_MIC`) : n) + '.props.txt'));
                if (g.GLOW_Color) m.glow = { picture: glowPicture(mask), colour: g.GLOW_Color, min: g.GLOW_MinBright ?? 1, max: g.GLOW_MaxBright ?? 1, speed: g.GLOW_Speed ?? 0 };
            }
            /* eyes that shine: the mask's green in EmissiveColor */
            if (isEyes && mask && p.EmissiveColor) m.glow = { picture: glowPicture(mask), colour: p.EmissiveColor, min: 1, max: 1, speed: 0, eyes: true };
            /* and what shines on any other: Ermac's hands, Jax's arms, Sindel's veins */
            if (!m.glow && !isEyes && !isHair && mask && p.GLOW_Color) m.glow = { picture: glowPicture(mask), colour: p.GLOW_Color, min: p.GLOW_MinBright ?? 0, max: p.GLOW_MaxBright ?? 1, speed: p.GLOW_Speed ?? 0, eyes: true };
            const second = await text(n.replace(/_MIC$/i, '_AP_MIC') + '.props.txt');
            if (sheets.has(key)) sheets.get(key).mats.push({ i, name: n, mask, ap: second ? params(second) : null, own: look.set ? p : null });
            m.alpha = isHair && !solid && !!mask;
            pixels.clear();
        }
        /* a picture's other colours: [{ image, zones, lines }] */
        mdl.tints = [];
        for (const [key, s] of sheets) {
            const t = tints(mdl, s.mats, s.d, s.pic, look);
            if (t) mdl.tints.push({ image: made.get(key), zones: await image(t.zones), lines: t.lines });
        }
        for (const s of lit.values()) {
            const pics = litPictures(mdl, s.mats, s.d, look), sheet = await image(pics.sheet), colour = s.own || await image(pics.colour);
            for (const m of s.mats) mdl.materials[m.i].lit = { colour, sheet, numbers: m.numbers };
            if (s.own) continue;
            const same = [...sheets.values()].flatMap(q => q.mats).filter(q => s.mats.some(m => m.i === q.i));
            const own = q => { const p = s.mats.find(m => m.i === q.i).p; return p.PRIMARY_AlbedoTint || p.ALTERNATE_AlbedoTint ? p : null; };
            const t = tints(mdl, same.map(q => ({ ...q, own: own(q) })), s.d, pics.colour, look);
            if (t) mdl.tints.push({ image: colour, zones: await image(t.zones), lines: t.lines });
        }
    }
    return { name: stem + '.psk', bytes: await files.read(mesh), beside: { 'skeleton.bones.txt': new TextEncoder().encode(MKX_BONES) }, dress };
}
