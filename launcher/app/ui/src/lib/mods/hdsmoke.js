/* HD MODELS: the smoke Mortal Kombat X has rising off its cyborg Smoke
 * (Char_Triborg_A_ScriptAssets, TB_SM_AmbientSmoke_Spline_FX): puffs all over
 * the body, each going through a sheet of sixteen drawings once.
 *
 *   <skin>.smoke (runtime/hd_smoke.c)
 *       sheet <png> <across> <down>
 *       unit <mesh units a centimetre>
 *       still / moving <puffs> <life> <life> <alpha, 21 over its life>
 *           puffs: a second standing; a centimetre gone while he moves
 *       size <cm> <cm>     grow <times by its end>     rise <cm/s> <cm/s>
 *       off <cm from the body>     colour <r g b>
 *
 * The numbers are the system's own modules', read with test/mkxfx.mjs. Its
 * emitters say no material (the game gives it as it starts it): these are the
 * two sheets the package brings for this cyborg. Puffs a centimetre is this
 * port's reading of its SpawnPerUnit. No window in here. */
export const SMOKE_FROM = 'Char_Triborg_A_ScriptAssets';
export const SMOKE_SHEETS = ['TB_Smoke_Swirl_2_4x4_DiffA', 'TB_Smoke_Swirl_3_4x4_DiffA'];
const STILL = [0, 0.027, 0.056, 0.078, 0.085, 0.084, 0.081, 0.076, 0.071, 0.064, 0.057, 0.05, 0.042, 0.034, 0.026, 0.019, 0.013, 0.008, 0.004, 0.001, 0];
const MOVING = [0, 0.021, 0.039, 0.049, 0.052, 0.051, 0.049, 0.046, 0.043, 0.039, 0.035, 0.03, 0.025, 0.02, 0.016, 0.012, 0.008, 0.005, 0.002, 0.001, 0];

/* that game mixes its smoke in linear light, brighter than white can be; this
 * one mixes the picture as it is shown, where so thin a puff is not seen */
const SEEN = 4;
const seen = a => a.map(x => +(x * SEEN).toFixed(3)).join(' ');

export function smokeText(files, unit) {
    return ['# HD MODELS: the smoke that rises off him (hdsmoke.js)', ...files.map(f => `sheet ${f} 4 4`), `unit ${unit}`,
        `still 60 1 1.5 ${seen(STILL)}`, `moving 1 0.25 0.5 ${seen(MOVING)}`,
        'size 30 40', 'grow 2', 'rise 7 14', 'off 9', 'colour 0.6 0.6 0.6', ''].join('\n');
}
