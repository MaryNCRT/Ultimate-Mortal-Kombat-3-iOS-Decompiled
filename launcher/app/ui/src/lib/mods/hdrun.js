/* HD MODELS: the player's own packages made into the fighters' models, one
 * after another, with nothing asked. No window in here, so the test runs it
 * as it is (test/hdrun.test.mjs); the page's side is hdimport.svelte.js.
 *
 *   package -> reader (hdreader.js) -> readModel -> buildSkin -> checks ->
 *   pictures -> lib/hdmodels.js install, whole or not at all
 *
 * A fighter that fails keeps the look he had and the rest go on. */
import { loadFighter } from './assets.js';
import { readModel, boneMapStart, buildSkin, matsText, bonesText, solidPicture, sheetPng } from './modelin.js';
import { putTexture } from './image.js';

/* the steps of one fighter, and how far along each one starts */
export const STEPS = { open: 0, read: 0.1, fit: 0.45, paint: 0.65, install: 0.9 };

/* the materials' pictures as his own textures, with their frozen copies */
async function paint(src, stem, mdl, used) {
    const files = {}, texOf = new Map();
    const into = { modsPut: async (_mod, name, bytes) => { files[name] = bytes; } };
    for (const [i, m] of mdl.materials.entries()) {
        if (!used(i)) continue;
        const name = stem + '_M' + (i + 1);
        await putTexture(into, src, '', name, await sheetPng(m.image || solidPicture(m.color)), false, '', true);
        texOf.set(i, name + '.png');
    }
    return { files, texOf };
}

/* one fighter: his mod's files, { name: bytes } */
export async function convert(fighter, { api, src, reader, step = async () => {}, painter = paint }) {
    await step('open');
    const open = async name => api.hdModelsPackage(name);
    const bytes = await open(fighter.from + '.xxx');
    if (!bytes) throw new Error(fighter.from + '.xxx');
    await step('read');
    const mdl = await readModel(await reader(fighter, { bytes, open }));
    const f = await loadFighter(src, { id: fighter.model, file: fighter.model + '_STANDARD' });
    await step('fit');
    if (!mdl.bones || !mdl.bones.length || !mdl.meshes.some(m => m.inf)) throw new Error('the model has no bones or weights');
    const map = boneMapStart(f, mdl) || {};
    const r = buildSkin(f, mdl, { keep: map.keep !== false, joints: map.joints, turns: map.turns, scale: map.scale || 1 });
    /* the weights are the file's: a model whose bones were not understood
     * would be weighted again by distance, and that is not the same model */
    if (r.auto) throw new Error(r.auto + ' of its vertices follow no bone of ' + fighter.name);
    await step('paint');
    const stem = 'HD_' + fighter.id;
    const { files, texOf } = await painter(src, stem, mdl, i => r.parts.some(ps => ps.some(p => p.mat === i)));
    files[stem + '.skin'] = r.bytes;
    files[stem + '.skin.mats'] = matsText(r.parts, mdl, i => texOf.get(i) || '-');
    if (r.bones) files[stem + '.skin.bones'] = bonesText(r.bones);
    return files;
}

/* Every fighter in `list`. on(i, { state, step, part, error }) as each moves:
 * state 'run', 'done' or 'fail', part 0..1. stop() true ends it before the
 * next step; what is installed stays. Answers { done, failed, stopped }. */
export async function convertAll(list, { api, src, reader, on = () => {}, stop = () => false, rest = () => new Promise(r => setTimeout(r, 0)), painter }) {
    const out = { done: 0, failed: 0, stopped: false };
    const STOP = {};
    for (const [i, fighter] of list.entries()) {
        const step = async s => {
            if (stop()) throw STOP;
            on(i, { state: 'run', step: s, part: STEPS[s] });
            await rest();                   /* the window draws */
        };
        try {
            const files = await convert(fighter, { api, src, reader, step, painter });
            await step('install');
            const r = await api.hdModelsInstall(fighter.id, files);
            if (!r || !r.ok) throw new Error(r && r.error || 'install');
            out.done++;
            on(i, { state: 'done', step: '', part: 1 });
        } catch (e) {
            if (e === STOP) { out.stopped = true; on(i, { state: 'wait', step: '', part: 0 }); break; }
            out.failed++;
            on(i, { state: 'fail', step: '', part: 1, error: String(e && e.message || e) });
        }
    }
    return out;
}
