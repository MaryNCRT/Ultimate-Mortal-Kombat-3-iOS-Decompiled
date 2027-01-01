/* ILUMINACIÓN MKX: the fighters lit as Mortal Kombat X lights them. That game
 * lights a fighter as it draws, from a stage's lights and what the room gives
 * back, and from what each material says of itself: a normal map, a mask that
 * parts it in two (alpha: 0 the PRIMARY numbers, 255 the ALTERNATE ones), how
 * rough, how shiny, how much a metal, how much light goes under its skin. All
 * of it comes from the player's own game; the game's shader (runtime/render/
 * shaders) does the sum with this port's own code.
 *
 *   <skin>.lit (runtime/mkx_light.c)       # comments, and a line a part
 *       <block> <first> <colour.png> <sheet.png> <9 numbers>
 *           colour   its picture as light as it comes, tinted as there
 *           sheet    red, green the normal's x, y; blue the mask; alpha its shade
 *           numbers  roughness, specularity, metallic, subsurface, each the
 *                    PRIMARY's and the ALTERNATE's; the kind (0 a costume or
 *                    a skin, 1 eyes, 2 hair)
 *
 *   MKX_<STAGE>.rig                        a stage's lights, little endian
 *       'MKXL', 1, how many lights, how strong they are on a fighter,
 *       the picture's width and height (u32, u32, u32, f32, u32, u32)
 *       a light, 16 f32: place, 1 / reach; colour x strength, linear, how it
 *           falls; which way it shines, cosine of its edge; 0 a point, 1 a
 *           spot, 2 a tube along the fight, 1 / (cosine at its middle - edge),
 *           1 if it casts the shadows
 *       the picture, RGBA: what the room gives back all round, a square a
 *           roughness, eight across; the colour is (rgb * a)^2 * RANGE
 *           under it, 16 rows: that stage's table of tones, 16 squares of 16,
 *           red across, green down, blue a square; alpha 0 when it has none
 *     centimetres; x away from the camera, y along the fight, z up
 *
 * No window in here. */
import { bc6h } from './bc6h.js';
import { cloth } from './mkxlooks.js';
import { properties } from './mkxpkg.js';
import { owners } from './hdtints.js';

const LIN = Float32Array.from({ length: 256 }, (_, i) => (i / 255) ** 2.2);
const OUT = Uint8Array.from({ length: 4097 }, (_, i) => Math.round((i / 4096) ** (1 / 2.2) * 255));
export const RANGE = 16, SQUARE = 128, LEVELS = 8, MOST = 16, TONES = 16;

/* a night's moon behind the fighters: another of its stages' cold lights besides,
 * its fires' left out */
export const MOONLIT = { GRAVEYARD: 'Pit' };

/* this game's stages, and the one of that game each is lit as */
export const STAGES = {
    BALCONY: 'SnowForest', BELLTOWER: 'LinKueiTemple', BRIDGE: 'Crossroads', CAVE: 'QuanChiFortress', GRAVEYARD: 'SnowForest',
    JADESDESERT: 'OWMarketplace', LAIR: 'QuanChiFortress', NOOBSDORFEN: 'Pit', PIT: 'Pit', ROOFTOP: 'Crossroads', SCISLAC: 'SkyTemple',
    SOULCHAMBER: 'JinseiChamber', STREET: 'RefugeeCamp', SUBWAY: 'TrainingRoom', TEMPLE: 'LinKueiTemple', WATERFRONT: 'Cove', DEFAULT: 'TrainingRoom',
};

/* ------------------------------------------------------------- materials */

const at = (m, w, h, x, y) => (Math.floor(y * m.h / h) * m.w + Math.floor(x * m.w / w)) * 4;

/* one picture's materials: [{ i, kind, p: its numbers, mask, normal, detail:
 * [the PRIMARY's detail map, the ALTERNATE's] or null, eyes: an eye's mask }]. -> { colour, sheet } */
export function litPictures(mdl, mats, d, look) {
    const { w, h } = d, own = mats.length > 1 ? owners(mdl, mats.map(m => m.i), w, h) : null;
    const tinted = new Uint8ClampedArray(w * h * 4), sheet = new Uint8ClampedArray(w * h * 4);
    const of = mats.map(m => {
        const { p } = m, shade = ['PRIMARY', 'ALTERNATE'].map((z, n) => {
            const t = m.detail && m.detail[n], k = p[z + '_DetailAO_Blend'] || 0;
            if (!t || !k) return 1;
            let sum = 0, all = 0;
            for (let i = 3; i < t.data.length; i += 4) { sum += t.data[i]; all += 255; }
            return 1 + k * (sum / all - 1);
        });
        return { ...m, shade, ball: m.eyes ? eyeball(m.eyes) : null, tint: ['PRIMARY', 'ALTERNATE'].map(z => ({ t: p[z + '_AlbedoTint'] || [1, 1, 1], gone: p[z + '_AlbedoTintDesaturate'] || 0 })) };
    });
    for (let y = 0; y < h; y++)
        for (let x = 0; x < w; x++) {
            const i = (y * w + x) * 4, m = of[own ? Math.max(0, own[i >> 2] - 1) : 0];
            const k = m.mask ? at(m.mask, w, h, x, y) : 0, b = m.mask ? m.mask.data[k + 2] / 255 : 0.5, a = m.mask ? m.mask.data[k + 3] / 255 : 0;
            const c = [LIN[d.data[i]], LIN[d.data[i + 1]], LIN[d.data[i + 2]]], l = 0.3 * c[0] + 0.59 * c[1] + 0.11 * c[2];
            const u = [1 - Math.min(1, 2 * b), Math.max(0, 2 * b - 1)];
            for (let n = 0; n < 3; n++) {
                let v = c[n];
                for (let z = 0; z < 2; z++) if (u[z]) { const q = m.tint[z]; v += ((c[n] + (l - c[n]) * q.gone) * q.t[n] - v) * u[z]; }
                tinted[i + n] = OUT[Math.round(Math.max(0, Math.min(1, v)) * 4096)];
            }
            tinted[i + 3] = 255;
            const n = m.normal ? at(m.normal, w, h, x, y) : 0;
            sheet[i] = m.normal ? m.normal.data[n] : 128;
            sheet[i + 1] = m.normal ? m.normal.data[n + 1] : 128;
            if (m.ball) {
                sheet[i + 2] = m.ball(x / w, y / h) ? 255 : 0;
                sheet[i + 3] = 255;
                continue;
            }
            sheet[i + 2] = a * 255;
            sheet[i + 3] = Math.max(1, Math.min(1, d.data[i + 3] / 255 + (m.p.AO_Lighten || 0)) * (m.shade[0] + (m.shade[1] - m.shade[0]) * a) * 255);
            /* look.strands: the hollows between her strands, the hair mask's green (StrandAO_Blend) */
            if (m.strands) sheet[i + 3] = Math.max(1, sheet[i + 3] * (1 - m.strands.k * (1 - m.strands.mask.data[at(m.strands.mask, w, h, x, y) + 1] / 255)));
        }
    /* the port's own changes of colour: Rain's suit, Jade's */
    const kinds = [...new Set(mats.map(m => m.kind))], pics = new Map(kinds.map(k => [k, cloth({ w, h, data: tinted }, k, { ...look, armour: null, raw: true })]));
    let colour = pics.get(kinds[0]);
    if (own && kinds.length > 1)
        for (let i = 0; i < own.length; i++) {
            const s = pics.get(mats[Math.max(0, own[i] - 1)].kind).data;
            for (let n = 0; n < 3; n++) colour.data[i * 4 + n] = s[i * 4 + n];
        }
    return { colour, sheet: { w, h, data: sheet } };
}

/* what that game's materials say when a fighter's own does not: roughness,
 * specularity, metallic, subsurface, the PRIMARY's and the ALTERNATE's */
const BASE = {
    Skin: [0.625, 0.4, 0.2, 0.6, 0, 0, 1, 0.25],
    Metal: [0.4, 0.5, 1, 0.5, 0.95, 0, 0, 0.25],
    Costume: [0.55, 0.5, 0.2, 0.5, 0, 0, 0.25, 0.25],
};

/* a material's eight numbers and its kind; parent the material it is made of.
 * Eyes: the PRIMARY is the mouth, the ALTERNATE the eye. */
export function numbers(p, kind, parent = '') {
    if (kind === 1) return [0.4, p.Eyes_Roughness ?? 0.1, 0.25, p.Eyes_Specularity ?? 1, 0, 0, 0.5, p.Eyes_Subsurface ?? 1, 1];
    if (kind === 2) {
        const r = Math.max(0.35, Math.min(1, 0.45 + 0.35 * (p.RoughnessIntensity ?? 0.3))), s = Math.min(1, p.SpecularIntensity ?? 0.2);
        return [r, r, s, s, 0, 0, 0, 0, 2];
    }
    const base = BASE[(/Skin|Metal/.exec(parent) || ['Costume'])[0]];
    return [...['Roughness', 'Specularity', 'Metallic', 'Subsurface'].flatMap((n, i) => [p['PRIMARY_' + n] ?? base[i * 2], p['ALTERNATE_' + n] ?? base[i * 2 + 1]]), 0];
}

/* Mortal Kombat Mobile's _P sheet (roughness, metal, shade) and Mortal Kombat
 * 1's _ART (shade, roughness) on a sheet of ours: that light says how rough
 * and how metal by its first number, 2 (godot/fighter.gdshaderinc). The blue
 * holds both: up to half what is not metal, its roughness doubled; past it
 * metal, the other way round, so that between the two all is dull.
 * -> the material's numbers */
export function masked(sheet, m, mk1 = false) {
    for (let y = 0; y < sheet.h; y++)
        for (let x = 0; x < sheet.w; x++) {
            const i = (y * sheet.w + x) * 4, j = at(m, sheet.w, sheet.h, x, y), rough = m.data[j + (mk1 ? 1 : 0)], metal = !mk1 && m.data[j + 1] > 127;
            sheet.data[i + 2] = metal ? Math.max(130, 255 - rough / 2) : Math.min(125, rough / 2);
            sheet.data[i + 3] = Math.max(1, m.data[j + (mk1 ? 0 : 2)]);
        }
    return [2, 2, 0.6, 0.6, 0, 0, mk1 ? 1 : 0.25, mk1 ? 1 : 0.25, 0];
}

/* the eye's own part of a picture with the mouth in it: the iris, by the
 * mask's red, and the white as far again and a half round it */
function eyeball(m) {
    const n = 64, on = [], out = new Uint8Array(n * n);
    for (let y = 0; y < n; y++)
        for (let x = 0; x < n; x++) if (m.data[(Math.floor((y + 0.5) * m.h / n) * m.w + Math.floor((x + 0.5) * m.w / n)) * 4] > 80) on.push([x, y]);
    const r = Math.sqrt(on.length / Math.PI) * 1.5 + 1;
    for (const [x, y] of on)
        for (let b = -Math.ceil(r); b <= r; b++)
            for (let a = -Math.ceil(r); a <= r; a++) if (a * a + b * b <= r * r && x + a >= 0 && x + a < n && y + b >= 0 && y + b < n) out[(y + b) * n + x + a] = 1;
    return (u, v) => out[Math.floor(v * n) * n + Math.floor(u * n)];
}

/* parts: buildSkin's; mdl.materials[].lit: { colour, sheet, numbers };
 * file(picture) its name */
export function litText(parts, mdl, file) {
    const lines = ['# ILUMINACIÓN MKX (hdlight.js): block first colour sheet, numbers'];
    parts.forEach((ps, b) => {
        for (const p of ps) {
            const l = mdl.materials[p.mat].lit;
            if (l) lines.push([b, p.first, file(l.colour), file(l.sheet), ...l.numbers.map(x => +x.toFixed(4))].join(' '));
        }
    });
    return lines.length > 1 ? lines.join('\n') + '\n' : null;
}

/* ---------------------------------------------------------------- lights */

async function object(pkg, e) {
    const d = await pkg.bytes(e.at, e.size);
    for (const s of [4, 0, 8, 12])
        try {
            const x = d.subarray(s), r = properties(pkg, x);
            if (Object.keys(r.props).length > 1) return { x, dv: new DataView(x.buffer, x.byteOffset, x.byteLength), ...r };
        } catch { /* starts elsewhere */ }
    return null;
}

/* the stage's lights as they fall on the fight, the strongest there first */
export async function lightsOf(pkg) {
    const out = [];
    let boost = 1;
    for (const e of pkg.exports) {
        const kind = /^(Point|Spot|Tube)LightComponent$/.exec(e.type);
        if (!kind && !/WorldInfo|PostProcess/i.test(e.type)) continue;
        const o = await object(pkg, e);
        if (!o) continue;
        const f = (n, v) => (o.props[n]?.type === 'FloatProperty' ? o.dv.getFloat32(o.props[n].at, true) : v);
        if (!kind) { boost = f('LightingScaleBoost_Fighters', boost); continue; }
        const m = o.props.CachedParentToWorld, c = o.props.LightColor, b = f('Brightness', 1);
        if (!m || !b || (o.props.bEnabled && !o.props.bEnabled.value)) continue;
        /* its axes a row each, the odd number of each row first */
        const v = n => [1, 2, 3].map(k => o.dv.getFloat32(m.at + (n * 4 + k) * 4, true)), to = v(0), l = Math.hypot(...to) || 1;
        const type = 'PST'.indexOf(kind[1][0]), wide = type ? f('OuterConeAngle', type === 1 ? 44 : 90) : 0, inner = Math.min(f('InnerConeAngle', 0), wide);
        const cos = a => Math.cos(a * Math.PI / 180), col = c ? [0, 1, 2].map(k => LIN[o.x[c.at + k]] * b) : [b, b, b];
        out.push({ type, at: v(3), reach: f('Radius', 1024), colour: col, fall: f('FalloffExponent', 2), to: to.map(x => x / l), edge: type ? cos(wide) : -2, range: type ? 1 / Math.max(1e-3, cos(inner) - cos(wide)) : 1, casts: +!!o.props.CastDynamicShadows?.value });
    }
    const falls = q => [-250, 0, 250].reduce((most, y) => {
        const p = [0, y, 110], d = q.at.map((c, k) => (q.type === 2 && k === 1 ? 0 : c - p[k])), r = Math.hypot(...d);
        const cone = q.type ? Math.max(0, Math.min(1, (-(d[0] * q.to[0] + d[1] * q.to[1] + d[2] * q.to[2]) / r - q.edge) * q.range)) ** 2 : 1;
        return Math.max(most, Math.max(0, 1 - (r / q.reach) ** 2) ** q.fall * cone * Math.max(...q.colour));
    }, 0);
    const near = out.map(q => [falls(q), q]).filter(x => x[0] > 0.002).sort((a, b) => b[0] - a[0]).slice(0, MOST).map(x => x[1]);
    return { boost, lights: near };
}

/* a picture's sizes as they are kept: a head of 24 bytes, its bytes, w, h */
function sizes(o) {
    const n = o.props.SizeY ? o.dv.getInt32(o.props.SizeY.at, true) : 0, out = [];
    let p = o.end;
    while (p + 12 < o.x.length && !(o.dv.getUint32(p + 4, true) === n * n && o.dv.getUint32(p + 8, true) === n * n)) p++;
    for (let s = n; s >= 4 && p + 24 + s * s <= o.x.length && o.dv.getUint32(p + 8, true) === s * s; s >>= 1) {
        out.push({ s, data: bc6h(o.x.subarray(p + 24, p + 24 + s * s), s, s) });
        p += 32 + s * s;
    }
    return out;
}

/* what the room gives back, its cube laid flat: each of its eight sizes is
 * one roughness, on the two halves of an octahedron folded into a square */
export async function roomOf(pkg) {
    const side = {};
    for (const e of pkg.exports) {
        const m = /_Cubemap(?:GEN|s)0_((?:Pos|Neg)[XYZ])$/i.exec(e.name);
        if (m && e.type === 'Texture2D' && !side[m[1]]) { const o = await object(pkg, e); if (o) side[m[1]] = sizes(o); }
    }
    const faces = ['PosX', 'NegX', 'PosY', 'NegY', 'PosZ', 'NegZ'].map(n => side[n]);
    if (faces.some(f => !f || f.length < LEVELS)) return null;
    const w = SQUARE * LEVELS, data = new Uint8ClampedArray(w * SQUARE * 4);
    for (let l = 0; l < LEVELS; l++) {
        const s = faces[0][l].s, many = Math.max(1, Math.min(4, Math.round(s / SQUARE)));
        for (let y = 0; y < SQUARE; y++)
            for (let x = 0; x < SQUARE; x++) {
                const c = [0, 0, 0];
                for (let a = 0; a < many * many; a++) {
                    /* the square's edge falls on its last pixels' middles */
                    let u = Math.max(-1, Math.min(1, (x + (many > 1 ? ((a % many) + 0.5) / many - 0.5 : 0)) / (SQUARE - 1) * 2 - 1)), v = Math.max(-1, Math.min(1, (y + (many > 1 ? (Math.floor(a / many) + 0.5) / many - 0.5 : 0)) / (SQUARE - 1) * 2 - 1));
                    const z = 1 - Math.abs(u) - Math.abs(v);
                    if (z < 0) { const t = u; u = (1 - Math.abs(v)) * (t < 0 ? -1 : 1); v = (1 - Math.abs(t)) * (v < 0 ? -1 : 1); }
                    const ax = Math.abs(u), ay = Math.abs(v), az = Math.abs(z), k = ax >= ay && ax >= az ? (u > 0 ? 0 : 1) : ay >= az ? (v > 0 ? 2 : 3) : z > 0 ? 4 : 5;
                    const [sc, tc, ma] = [[-z, -v, ax], [z, -v, ax], [u, z, ay], [u, -z, ay], [u, -v, az], [-u, -v, az]][k];
                    const px = Math.max(0, Math.min(s - 1, (sc / ma + 1) / 2 * s - 0.5)), py = Math.max(0, Math.min(s - 1, (tc / ma + 1) / 2 * s - 0.5));
                    const x0 = Math.floor(px), y0 = Math.floor(py), x1 = Math.min(s - 1, x0 + 1), y1 = Math.min(s - 1, y0 + 1), fx = px - x0, fy = py - y0, f = faces[k][l].data;
                    for (let n = 0; n < 3; n++)
                        c[n] += (f[(y0 * s + x0) * 3 + n] * (1 - fx) + f[(y0 * s + x1) * 3 + n] * fx) * (1 - fy) + (f[(y1 * s + x0) * 3 + n] * (1 - fx) + f[(y1 * s + x1) * 3 + n] * fx) * fy;
                }
                const q = c.map(n => Math.sqrt(Math.min(1, n / (many * many) / RANGE))), top = Math.max(1 / 255, Math.ceil(Math.max(...q) * 255) / 255), i = (y * w + l * SQUARE + x) * 4;
                for (let n = 0; n < 3; n++) data[i + n] = Math.round(q[n] / top * 255);
                data[i + 3] = Math.round(top * 255);
            }
    }
    return { w, h: SQUARE, data };
}

/* the stage's own table of tones, as it is kept: 16 x 16 x 16 colours, red
 * the quickest (not its story mode's nor its lightning's) */
export async function tonesOf(pkg) {
    const e = pkg.exports.find(e => e.type === 'Lut' && !/Story|Lightning/i.test(e.name)), o = e && await object(pkg, e), c = o?.props.ColorBuffer;
    if (!c || c.size < 16388) return null;
    const out = new Uint8Array(1024 * TONES * 4), from = o.x.subarray(c.at + 4, c.at + 16388);
    for (let b = 0; b < 16; b++)
        for (let g = 0; g < 16; g++)
            for (let r = 0; r < 16; r++) {
                const i = (b * 256 + g * 16 + r) * 4, k = (g * 1024 + b * 16 + r) * 4;
                out[k] = from[i]; out[k + 1] = from[i + 1]; out[k + 2] = from[i + 2]; out[k + 3] = 255;
            }
    return out;
}

/* stage, assets: BGND_<name> and BGND_<name>_MapAssets, opened */
export async function rigBytes(stage, assets, moonlit = null) {
    const { boost, lights: all } = await lightsOf(stage), moon = moonlit ? (await lightsOf(moonlit)).lights.filter(q => q.colour[2] >= q.colour[0]) : [];
    const lights = [...all.slice(0, MOST - moon.length), ...moon], room = await roomOf(assets), tones = await tonesOf(assets) || new Uint8Array(1024 * TONES * 4);
    if (!lights.length || !room) return null;
    const out = new Uint8Array(24 + lights.length * 64 + room.data.length + tones.length), dv = new DataView(out.buffer);
    out.set([0x4d, 0x4b, 0x58, 0x4c]);
    dv.setUint32(4, 1, true); dv.setUint32(8, lights.length, true); dv.setFloat32(12, boost, true); dv.setUint32(16, room.w, true); dv.setUint32(20, room.h + TONES, true);
    lights.forEach((q, i) => [...q.at, 1 / q.reach, ...q.colour, q.fall, ...q.to, q.edge, q.type, q.range, q.casts, 0].forEach((v, k) => dv.setFloat32(24 + i * 64 + k * 4, v, true)));
    out.set(room.data, 24 + lights.length * 64);
    out.set(tones, 24 + lights.length * 64 + room.data.length);
    return out;
}
