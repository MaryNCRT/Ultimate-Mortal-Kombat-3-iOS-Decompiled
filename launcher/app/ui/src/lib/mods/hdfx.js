/* hdfx.js -- fire, mist, lava, water and a night sky for this game's stages with MKX
 * LIGHTING on, out of the player's own Mortal Kombat X: MKX_FX.fx, read by
 * runtime/mkx_fx.c. */
import { bc7 } from './bc7.js';
import { properties } from './mkxpkg.js';

/* name here, that game's stage, its picture, the size kept */
export const FX = [
    ['FIRE', 'Cove', 'Fire_WideFlame_1_6x6_DiffA', 1024],
    ['LAVA', 'Crossroads', 'CR_LakeMagLava_Diff', 512],
    ['WATER', 'Cove', 'CV_Water1_Norm', 512],
    ['FOG', 'DestroyedCity', 'DC_Fog1_Pmsk', 512],
];

/* a BC7 picture of a package, its size of `want` by `tall` */
export async function picture(pkg, name, want, tall = want) {
    const e = pkg.exports.find(e => e.type === 'Texture2D' && e.name === name);
    if (!e) return null;
    const d = await pkg.bytes(e.at, e.size), dv = new DataView(d.buffer, d.byteOffset, d.byteLength);
    let p = 0;
    for (const s of [4, 0, 8, 12])
        try { const r = properties(pkg, d.subarray(s)); if (r.props.SizeX) { p = s + r.end; break; } } catch { /* starts elsewhere */ }
    for (const n = want * tall; p + 32 + n <= d.length; p++)
        if (dv.getUint32(p + 4, true) === n && dv.getUint32(p + 8, true) === n && dv.getUint32(p + 24 + n, true) === want && dv.getUint32(p + 28 + n, true) === tall)
            return bc7(d.subarray(p + 24, p + 24 + n), want, tall);
    return null;
}

/* a graveyard's night: the Cove's dark clouds and the Pit's stars there, in this stage's blue */
export function night(clouds, galaxy) {
    const W = 2048, H = 1024, out = new Uint8Array(W * H * 4), ease = (a, b, x) => { x = Math.max(0, Math.min(1, (x - a) / (b - a))); return x * x * (3 - 2 * x); };
    for (let y = 0, o = 0; y < H; y++) {
        const v = y / H, at = Math.max(0, Math.min(510.99, (v - 0.36) / 0.5 * 512)), row = Math.floor(at) * W, part = at - Math.floor(at), low = Math.max(0, (v - 0.84) / 0.16);
        for (let x = 0; x < W; x++, o += 4) {
            const c = k => clouds[(row + x) * 4 + k] * (1 - part) + clouds[(row + W + x) * 4 + k] * part;
            const t = Math.pow(ease(10, 62, (c(0) + c(1) + c(2)) / 3), 1.15) * ease(0.02, 0.2, at / 512 + 0.02) * ease(0.86, 0.76, v), g = ((y * 2 + 300) % 2048 * 2048 + x) * 4;
            const s = Math.max(0, galaxy[g + 1] - 95) * 1.3 * (1 - Math.min(1, t * 4)) * (1 - low), hi = Math.max(0, t - 0.6);
            out[o] = Math.min(255, 1 + 24 * t + 40 * hi + s + 44 * low * low);
            out[o + 1] = Math.min(255, 2 + 76 * t + 60 * hi + s + 18 * low * low);
            out[o + 2] = Math.min(255, 8 + 350 * t + s * 1.1 + 48 * low * low);
            out[o + 3] = 255;
        }
    }
    return out;
}

/* the moon there, where this game's own is on its picture and as large */
export function moon(px) {
    const N = 512, R = 0.2516 * N, X = 0.5 * N, Y = 0.494 * N, out = new Uint8Array(N * N * 4);
    for (let y = 0, o = 0; y < N; y++) for (let x = 0; x < N; x++, o += 4) {
        const dx = (x + 0.5 - X) / R, dy = (y + 0.5 - Y) / R, d = Math.hypot(dx, dy), in_ = Math.max(0, Math.min(1, (1 - d) * R / 2 + 0.5));
        const u = Math.max(0, Math.min(510.99, (0.518 + dx * 0.382) * N)), v = Math.max(0, Math.min(510.99, (0.492 + dy * 0.382) * N)), i = Math.floor(u), j = Math.floor(v), a = u - i, b = v - j;
        const g = k => (px[(j * N + i) * 4 + k] * (1 - a) + px[(j * N + i + 1) * 4 + k] * a) * (1 - b) + (px[((j + 1) * N + i) * 4 + k] * (1 - a) + px[((j + 1) * N + i + 1) * 4 + k] * a) * b;
        const glow = Math.max(0, 1 - Math.max(0, d - 1) / 0.95), l = Math.pow(g(1) / 255, 1.15) * 1.3;
        [0.72, 0.78, 0.5].forEach((q, k) => { out[o + k] = Math.min(255, 255 * l * q * in_ + [120, 150, 225][k] * (1 - in_)); });
        out[o + 3] = Math.round(255 * Math.max(in_, 0.3 * glow * glow * glow));
    }
    return out;
}

/* open(name): a package of that game, opened */
export async function fxBytes(open) {
    const all = [];
    for (const [name, stage, pic, size] of FX) {
        const px = await picture(await open(`BGND_${stage}_MapAssets`), pic, size);
        if (!px) return null;
        all.push([name, size, size, px]);
    }
    const pit = await open('BGND_Pit_MapAssets'), c = await picture(await open('BGND_Cove_MapAssets'), 'CV_SkydomeDark_Diff', 2048, 512), g = await picture(pit, 'PT_SkyGalaxy_Diff', 2048);
    const m = await picture(await open('BGND_RefugeeCamp_MapAssets'), 'RC_Moon_Diff', 512);
    if (!c || !g || !m) return null;
    all.push(['SKYNIGHT', 2048, 1024, night(c, g)], ['MOON', 512, 512, moon(m)]);
    const out = new Uint8Array(12 + all.reduce((n, [, , , p]) => n + 24 + p.length, 0)), dv = new DataView(out.buffer);
    out.set([0x4d, 0x4b, 0x58, 0x46]);
    dv.setUint32(4, 1, true); dv.setUint32(8, all.length, true);
    let at = 12;
    for (const [name, w, h, px] of all) {
        for (let i = 0; i < name.length; i++) out[at + i] = name.charCodeAt(i);
        dv.setUint32(at + 16, w, true); dv.setUint32(at + 20, h, true);
        out.set(px, at + 24);
        at += 24 + px.length;
    }
    return out;
}
