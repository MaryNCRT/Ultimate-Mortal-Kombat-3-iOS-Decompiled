/* Mortal Kombat X's costumes as the fighters' looks: which package each comes
 * from and how its materials become one colour picture each. That game works
 * a surface's colour out as it draws, from a base picture, a mask and the
 * material's own numbers; here the same is done once, on the pictures. No
 * window in here: pixels in, pixels out ({ w, h, data } RGBA). */

/* pkg the costume, anim where his moves are, psk the mesh's name when it is
 * not the package's without CHAR_. hue: [from, to, new, saturation, light]
 * moves a range of hues to another colour, on cloth and not on skin (UMK3's
 * own ninjas are one suit in several colours). set: Triborg's cyborg. */
export const LOOKS = {
    SCORPION: { pkg: 'CHAR_Scorpion_N', anim: 'Char_Scorpion_N_ScriptAssets', spear: { head: 'SC_A_SpearHead_Sk', chain: 'SC_SpearChain_CINE_Sk', picture: 'SC_A_Spear_Diff', hands: ['RightHand', 'LeftHand'] }, size: 0.98, calm: true, lift: 0.092 },  /* as tall as the game's own: at the others' size he was a sixth taller in every move */
    SUBZERO: { pkg: 'CHAR_SubZero_A', anim: 'Char_Subzero_A_ScriptAssets', eyes: true, upright: true, size: 1.06, calm: true, lift: 0.05 },
    OLDSUBZERO: { pkg: 'CHAR_SubZero_N', anim: 'Char_Subzero_N_ScriptAssets', size: 0.98, calm: true, lift: 0.101 },
    REPTILE: { pkg: 'CHAR_Reptile_N', anim: 'CHAR_Reptile_N_ScriptAssets', size: 1.0 },
    ERMAC: { pkg: 'CHAR_Ermac_N', anim: 'Char_Ermac_N_ScriptAssets', size: 0.925 },
    RAIN: { model: 'SCORPION', pkg: 'CHAR_SubZero_N', anim: 'Char_Subzero_N_ScriptAssets', hue: [170, 265, 276, 1.25, 1] },
    OLDSMOKE: { pkg: 'CHAR_SubZero_N', anim: 'Char_Subzero_N_ScriptAssets', smoke: true, hue: [170, 265, 230, 0.12, 1.25] },
    NOOBSAIBOT: { pkg: 'CHAR_SubZero_N', anim: 'Char_Subzero_N_ScriptAssets', hue: [0, 360, 230, 0.1, 0.13], all: true },
    MILEENA: { pkg: 'CHAR_Mileena_M', anim: 'Char_Mileena_M_ScriptAssets', notSpine: /^Spine\dBase$/i, strands: true, hue: [285, 360, 308, 2.6, 1.15] },
    KITANA: { pkg: 'CHAR_Kitana_M', anim: 'Char_Kitana_M_ScriptAssets', size: 1.07, fans: { mesh: 'Kitana_A_Fan_Blade_sk', picture: 'Kitana_Fan_Blade_Diff' } },  /* size: as tall as the game's own */
    JADE: { pkg: 'CHAR_Kitana_M', anim: 'Char_Kitana_M_ScriptAssets', hue: [170, 265, 128, 1.15, 1], skin: [0.62, 0.55, 0.5] },
    SONYA: { pkg: 'CHAR_Sonya_T', anim: 'Char_Sonya_T_ScriptAssets' },
    LIUKANG: { pkg: 'CHAR_LiuKang_T', anim: 'Char_LiuKang_T_ScriptAssets', size: 1.0 },
    KUNGLAO: { pkg: 'CHAR_KungLao_Y', anim: 'Char_KungLao_Y_ScriptAssets', hat: { mesh: 'KungLao_Hat_sk', picture: 'KungLao_Hat_Diff', socket: { bone: 'Head', at: [-0.127, -8.731, 0], turn: [0, -3.22, -90] } } },
    JAX: { pkg: 'CHAR_Jax_Y', anim: 'Char_Jax_Y_ScriptAssets', size: 0.96 },
    KANO: { pkg: 'CHAR_Kano_T', anim: 'Char_Kano_T_ScriptAssets', size: 1.05, calm: true, lift: 0.035, upright: 'head', metal: 0.42, glow: 'T1', burns: /LASER/i },
    SINDEL: { pkg: 'Sindel_A', anim: 'SINDEL_A_SCRIPTASSETS', plain: true, flesh: [2.4, 2.1, 1.8] },
    SEKTOR: { pkg: 'Char_Triborg_A', anim: 'Char_Triborg_A_ScriptAssets', set: 'T1' },
    CYRAX: { pkg: 'Char_Triborg_A', anim: 'Char_Triborg_A_ScriptAssets', set: 'T2' },
    SMOKE: { pkg: 'Char_Triborg_A', anim: 'Char_Triborg_A_ScriptAssets', set: 'T3', smoke: true },
};

/* The other colours (hdtints.js). main: which zones are a fighter's main cloth;
 * colours: what its mean is in this game's colours 3 to 6 (linear light, taken
 * from the sheets the game makes with palettes.ini) */
const COLOURS = {
    SCORPION: { main: [[/costume|leather|facemask/i, 'A']], colours: { 3: [0.11, 0.107, 0.018], 4: [0.681, 0.634, 0.022], 5: [0.476, 0.333, 0.01], 6: [0.611, 0.568, 0.386] } },
    SUBZERO: { main: [[/costume/i, 'A']], colours: { 3: [0.017, 0.339, 0.025], 4: [0.127, 0.136, 0.238], 5: [0.386, 0.019, 0.395], 6: [0.339, 0.01, 0.02] } },
    OLDSUBZERO: { main: [[/costume|leather|facemask/i, 'A']], colours: { 3: [0.047, 0.298, 0.27], 4: [0.16, 0.306, 0.369], 5: [0.078, 0.024, 0.291], 6: [0.005, 0.007, 0.034] } },
    ERMAC: { main: [[/costume|leather|facemask/i, 'A']], colours: { 3: [0.535, 0.182, 0.139], 4: [0.379, 0.011, 0.093], 5: [0.251, 0.093, 0.094], 6: [0.06, 0.003, 0.004] } },
    RAIN: { main: [[/costume|leather|facemask/i, 'A']] },
    OLDSMOKE: { main: [[/costume|leather|facemask/i, 'A']], colours: { 3: [0.526, 0.52, 0.519], 4: [0.137, 0.204, 0.398], 5: [0.276, 0.124, 0.37], 6: [0.179, 0.439, 0.291] } },
    NOOBSAIBOT: { main: [[/costume|leather|facemask/i, 'A']] },
    /* his costume's own picture is what he wears under it, black in every colour */
    REPTILE: { bare: true, main: [[/leather|facemask/i, 'PA']], colours: { 3: [0.092, 0.437, 0.018], 4: [0.039, 0.436, 0.376], 5: [0.356, 0.589, 0.423], 6: [0.173, 0.246, 0.17] } },
    MILEENA: { main: [[/facemask|leather2/i, 'P']], colours: { 3: [0.074, 0.01, 0.023], 4: [0.369, 0.014, 0.024], 5: [0.461, 0.171, 0.348], 6: [0.085, 0.084, 0.084] } },
    KITANA: { main: [[/facemask|leather1/i, 'PA']], colours: { 3: [0.009, 0.022, 0.029], 4: [0.186, 0.126, 0.432], 5: [0.035, 0.298, 0.266], 6: [0.469, 0.554, 0.596] } },
    JADE: { main: [[/facemask|leather1/i, 'PA']], colours: { 3: [0.064, 0.367, 0.261], 4: [0.479, 0.614, 0.543], 5: [0.004, 0.029, 0.004], 6: [0.144, 0.445, 0.032] } },
    SONYA: { main: [[/_cloth_/i, 'W']], colours: { 3: [0.17, 0.084, 0.308], 4: [0.267, 0.045, 0.052], 5: [0.042, 0.196, 0.246], 6: [0.354, 0.353, 0.353] } },
    LIUKANG: { main: [[/sash|headband/i, 'W']], colours: { 3: [0.136, 0.02, 0.197], 4: [0.241, 0.228, 0.017], 5: [0.015, 0.048, 0.197], 6: [0.2, 0.198, 0.197] } },
    KUNGLAO: { main: [[/_cloth_/i, 'P']], colours: { 3: [0.004, 0.326, 0.001], 4: [0.327, 0.005, 0.008], 5: [0.208, 0.002, 0.359], 6: [0.11, 0.109, 0.109] } },
    JAX: { main: [[/cloth|leather/i, 'A']], colours: { 3: [0.006, 0.014, 0.078], 4: [0.078, 0.006, 0.013], 5: [0.16, 0.061, 0.015], 6: [0.057, 0.057, 0.057] } },
    KANO: { main: [[/cloth1/i, 'P']], colours: { 3: [0.014, 0.073, 0.244], 4: [0.06, 0.057, 0.056], 5: [0.343, 0.071, 0.009], 6: [0.016, 0.204, 0.025] } },
    SINDEL: { main: [[/leather/i, 'W']], colours: { 2: [0.02, 0.2, 0.23], 3: [0.23, 0.007, 0.012], 4: [0.01, 0.029, 0.225], 5: [0.274, 0.226, 0.008], 6: [0.511, 0.505, 0.505] } },
    SEKTOR: { main: [[/metalglow|head/i, 'P']], colours: { 3: [0.176, 0.014, 0.045], 4: [0.627, 0.009, 0.005], 5: [0.584, 0.237, 0.26], 6: [0.26, 0.007, 0.1] } },
    CYRAX: { main: [[/metalglow|head/i, 'P']], colours: { 3: [0.624, 0.561, 0.013], 4: [0.107, 0.255, 0.012], 5: [0.467, 0.108, 0.011], 6: [0.515, 0.456, 0.202] } },
    SMOKE: { main: [[/metalglow|head/i, 'P']], colours: { 3: [0.03, 0.031, 0.034], 4: [0.072, 0.292, 0.223], 5: [0.265, 0.054, 0.338], 6: [0.451, 0.455, 0.46] } },
};
for (const [id, c] of Object.entries(COLOURS)) Object.assign(LOOKS[id], c);

const LIN = Float32Array.from({ length: 256 }, (_, i) => (i / 255) ** 2.2);
const OUT = Uint8Array.from({ length: 4097 }, (_, i) => Math.round((i / 4096) ** (1 / 2.2) * 255));
/* what goes over white bends towards it instead of being cut */
const soft = x => (x <= 0 ? 0 : x < 0.6 ? x : 0.6 + 0.4 * Math.tanh((x - 0.6) / 0.4));
const put = (o, i, r, g, b, sat, a = 255) => {
    const y = 0.2126 * r + 0.7152 * g + 0.0722 * b;
    o[i] = OUT[Math.round(soft(y + (r - y) * sat) * 4096)];
    o[i + 1] = OUT[Math.round(soft(y + (g - y) * sat) * 4096)];
    o[i + 2] = OUT[Math.round(soft(y + (b - y) * sat) * 4096)];
    o[i + 3] = a;
};

/* a picture no larger than `max`, halved as many times as it takes */
export function fit(p, max) {
    while (Math.max(p.w, p.h) > max) {
        const w = p.w >> 1, h = p.h >> 1, data = new Uint8ClampedArray(w * h * 4);
        for (let y = 0; y < h; y++)
            for (let x = 0; x < w; x++)
                for (let c = 0, i = (y * w + x) * 4, a = (y * 2 * p.w + x * 2) * 4, b = a + p.w * 4; c < 4; c++)
                    data[i + c] = (p.data[a + c] + p.data[a + 4 + c] + p.data[b + c] + p.data[b + 4 + c] + 2) >> 2;
        p = { w, h, data };
    }
    return p;
}

/* UE Viewer's <material>.props.txt: its numbers and colours by name */
export function params(text) {
    const out = {};
    const re = /ParameterValue = (\{[^}]*\}|[-\d.e]+|Texture2D'[^']*')\s+ParameterName = (\w+)/g;
    for (let m; (m = re.exec(text));)
        out[m[2]] = m[1][0] === 'T' ? m[1].slice(10, -1).split('.').pop() : m[1][0] === '{' ? [...m[1].matchAll(/[RGB]=([-\d.e]+)/g)].map(x => +x[1]) : +m[1];
    return out;
}

/* Hair: a grey picture times the material's own colour, its strands lit from
 * the mask's red, their shade in its green and what shows through in its
 * blue. solid: the layer under it, which sees nothing through. */
export function hair(d, m, p, solid) {
    const t = p.Diffuse_Tint || [0.06, 0.05, 0.045], l = p.Highlight_Tint || [0.15, 0.14, 0.14];
    const out = new Uint8ClampedArray(d.w * d.h * 4);
    for (let y = 0; y < d.h; y++)
        for (let x = 0; x < d.w; x++) {
            const i = (y * d.w + x) * 4, j = (Math.floor(y * m.h / d.h) * m.w + Math.floor(x * m.w / d.w)) * 4;
            const g = m.data[j + 1] / 255 * 2.6, s = m.data[j] / 255 * 0.3;
            put(out, i, LIN[d.data[i]] * t[0] * g + s * l[0], LIN[d.data[i + 1]] * t[1] * g + s * l[1], LIN[d.data[i + 2]] * t[2] * g + s * l[2], 1.1,
                solid ? 255 : Math.max(0, Math.min(255, (m.data[j + 2] - 30) * 2)));
        }
    return { w: d.w, h: d.h, data: out };
}

/* Eyes, teeth and tongue: the iris is kept grey and takes its colour from the
 * material, by the mask's red (half: the iris; more: its light threads). The
 * whole iris of a fighter whose own colour is white (Scorpion) stays white. */
export function eyes(d, m, p) {
    const a = p.IrisColor || [0.09, 0.043, 0.004], b = p.IrisDetailColor || [0.282, 0.169, 0.031];
    const white = a[0] >= 1 && a[1] >= 1;
    const out = new Uint8ClampedArray(d.w * d.h * 4);
    for (let y = 0; y < d.h; y++)
        for (let x = 0; x < d.w; x++) {
            const i = (y * d.w + x) * 4, j = (Math.floor(y * m.h / d.h) * m.w + Math.floor(x * m.w / d.w)) * 4;
            const r = m.data[j] / 255, k = white ? 0 : Math.min(1, r * 2.2), f = Math.max(0, r * 2 - 1);
            const c = [0, 1, 2].map(n => {
                const v = LIN[d.data[i + n]];
                return v * (1 - k) + k * v * (a[n] * 1.6 + b[n] * (0.35 + f)) * 1.6;
            });
            put(out, i, c[0], c[1], c[2], 1);
        }
    return { w: d.w, h: d.h, data: out };
}

/* how light a picture's light parts are: the ninth tenth of its pixels */
function lights(d) {
    const n = new Uint32Array(256);
    let all = 0, k = 255;
    for (let i = 0; i < d.data.length; i += 64) { const v = Math.max(d.data[i], d.data[i + 1], d.data[i + 2]); if (v > 8) { n[v]++; all++; } }
    for (let left = all / 10; k > 1 && (left -= n[k]) > 0;) k--;
    return LIN[k];
}
/* Everything else, lit up as far as its own light parts leave room. kind
 * 'skin', 'metal' or 'cloth'. look.raw: only what the look changes of it, as
 * light as it comes (ILUMINACIÓN MKX lights it itself, hdlight.js). */
export function cloth(d, kind, look = {}) {
    const out = new Uint8ClampedArray(d.w * d.h * 4), h = look.hue, arm = look.armour;
    const most = kind === 'skin' ? 1.55 : kind === 'metal' ? look.metal || 1.15 : 2.1, sat = kind === 'skin' ? 1.12 : look.metal && kind === 'metal' ? 1 : 1.3;
    const raw = look.raw, gain = raw ? 1 : arm ? 1.1 : look.metal && kind === 'metal' ? look.metal : Math.max(kind === 'skin' ? 1 : 0.7, Math.min(most, 0.42 / lights(d)));
    for (let i = 0; i < out.length; i += 4) {
        let r = LIN[d.data[i]], g = LIN[d.data[i + 1]], b = LIN[d.data[i + 2]];
        if (kind === 'metal' && !raw) { r *= 0.35 + r; g *= 0.35 + g; b *= 0.35 + b; }
        const hi = Math.max(r, g, b), lo = Math.min(r, g, b), c = hi - lo;
        if (arm) {
            /* the painted plates are the light, colourless ones */
            const k = Math.max(0, Math.min(1, (hi - 0.12) / 0.14)) * Math.max(0, Math.min(1, 1.6 - 3 * c / (hi || 1)));
            const v = 0.45 + 0.75 * hi / (0.75 + hi * 0.25);
            r += (arm[0] * v - r) * k; g += (arm[1] * v - g) * k; b += (arm[2] * v - b) * k;
        }
        let skin = kind === 'skin';
        if (h) {
            const s = hi ? c / hi : 0;
            let u = !c ? 0 : hi === r ? ((g - b) / c + 6) % 6 : hi === g ? (b - r) / c + 2 : (r - g) / c + 4;
            u *= 60;
            /* warm and well coloured: the face and hands on the cloth's own
             * picture */
            if (u < 45 && !look.all && s > 0.3 && hi > 0.08) skin = true;
            const k = look.all ? (skin ? 0 : 1) : u > h[0] && u < h[1] ? Math.min(1, s * 5) : 0;
            if (k) {
                const n = Math.min(1, s * h[3]), v = hi * h[4], f = h[2] / 60, x = q => { const z = (q + f) % 6; return v * (1 - n * Math.max(0, Math.min(1, z, 4 - z))); };
                r += (x(5) - r) * k; g += (x(3) - g) * k; b += (x(1) - b) * k;
            }
        }
        if (look.flesh && kind === 'skin' && r > g && g > b * 0.75) {
            /* a skin painted nearly grey: its warm parts brought to life */
            const k = Math.max(0, Math.min(1, (c / hi - 0.04) / 0.2)) * Math.min(1, (g / b - 0.75) / 0.22);
            r *= 1 + (look.flesh[0] - 1) * k; g *= 1 + (look.flesh[1] - 1) * k; b *= 1 + (look.flesh[2] - 1) * k;
        }
        if (skin && look.skin) { r *= look.skin[0]; g *= look.skin[1]; b *= look.skin[2]; }
        if (raw) {
            out[i] = OUT[Math.round(Math.min(1, r) * 4096)]; out[i + 1] = OUT[Math.round(Math.min(1, g) * 4096)]; out[i + 2] = OUT[Math.round(Math.min(1, b) * 4096)]; out[i + 3] = 255;
            continue;
        }
        put(out, i, r * gain, g * gain, b * gain, arm ? 1.05 : sat);
    }
    return { w: d.w, h: d.h, data: out };
}

/* Triborg's plates and rubber as that game tints them for each cyborg: the
 * mask's blue parts the picture in two zones (hdtints.js), each with its own
 * tint. A metal gives back the room and not its own colour whole, so it is
 * darker than its picture by METAL. */
const METAL = 0.3;
export function plates(d, m, p) {
    const out = new Uint8ClampedArray(d.w * d.h * 4);
    const zone = ['PRIMARY', 'ALTERNATE'].map(n => ({ t: p[n + '_AlbedoTint'] || [1, 1, 1], gone: p[n + '_AlbedoTintDesaturate'] || 0, k: (p[n + '_Metallic'] ?? 0) > 0.5 ? METAL : 0.8 }));
    for (let y = 0; y < d.h; y++)
        for (let x = 0; x < d.w; x++) {
            const i = (y * d.w + x) * 4, b = m ? m.data[(Math.floor(y * m.h / d.h) * m.w + Math.floor(x * m.w / d.w)) * 4 + 2] : 128;
            const z = zone[b < 128 ? 0 : 1], u = Math.min(1, Math.abs(b - 128) / 120), c = [0, 1, 2].map(n => LIN[d.data[i + n]]);
            const l = 0.2126 * c[0] + 0.7152 * c[1] + 0.0722 * c[2], q = c.map((v, n) => (v + ((v + (l - v) * z.gone) * z.t[n] - v) * u) * (z.k * u + 0.6 * (1 - u)));
            put(out, i, q[0], q[1], q[2], 1);
        }
    return { w: d.w, h: d.h, data: out };
}

/* the materials that are only light over the eye, not drawn here */
export const UNSEEN = /EyeFilm|EyeLash/i;
/* Triborg's three heads are one mesh: which of them is this cyborg's, and the
 * colours his body wears */
export function material(name, look) {
    if (!look.set) return name;
    const head = /^TR_A_Head(?:_(T\d))?_MIC$/.exec(name);
    if (head) {
        /* Smoke's is the plain one, in his own colours */
        if ((head[1] || 'T3') !== look.set) return null;
        return `TR_A_Head_${look.set}_MIC`;
    }
    return name.replace(/^(TR_A1_\w+?)_MIC$/, `$1_${look.set}_MIC`);
}
