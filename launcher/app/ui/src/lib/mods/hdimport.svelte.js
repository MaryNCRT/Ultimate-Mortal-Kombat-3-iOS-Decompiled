/* HD MODELS' import, kept here and not in the page: it goes on while the
 * player looks at another section. */
import { api } from '../platform.js';
import { app, save } from '../app.svelte.js';

export const hd = $state({
    status: null,                           /* lib/hdmodels.js status */
    canRead: false,                         /* there is a reader (hdreader.js) */
    running: false, stopping: false,
    rows: [],                               /* { id, name, state, step, part, error } */
    now: 0,                                 /* the row being made */
    last: null,                             /* convertAll's answer */
});
export const hdPart = () => (hd.rows.length ? hd.rows.reduce((a, r) => a + r.part, 0) / hd.rows.length : 0);

export async function hdRefresh() {
    try { hd.status = (await api.hdModelsStatus?.()) || null; } catch { hd.status = null; }
    hd.canRead = !!(await import('./hdreader.js')).reader;
}

export async function hdImport() {
    if (hd.running) return;
    const r = await api.hdModelsImport?.();
    if (!r || r.canceled) return;
    hd.last = null;
    hd.rows = [];
    await hdRefresh();
    /* a folder that is not the game is not kept: say so all the same */
    if (hd.status && r.result.status === 'not_mk9') hd.status = { ...hd.status, source: r.result };
    else await hdConvert();
}

/* what is ready and not made yet; then the setting turns itself on, the first
 * time there is something to show */
export async function hdConvert() {
    const todo = hd.status ? $state.snapshot(hd.status.fighters).filter(f => f.state === 'ready') : [];
    if (hd.running || !hd.canRead || !todo.length) return;
    const before = hd.status.ready;
    hd.running = true;
    hd.stopping = false;
    hd.last = null;
    hd.now = 0;
    hd.rows = todo.map(f => ({ id: f.id, name: f.name, state: 'wait', step: '', part: 0, error: '' }));
    try {
        const [{ convertAll }, { reader }] = await Promise.all([import('./hdrun.js'), import('./hdreader.js')]);
        /* the game's own fighters, no mod over them */
        const src = { files: (await api.resFiles()) || [], read: rel => api.resRead(rel, '') };
        hd.last = await convertAll(todo, {
            api, src, reader, stop: () => hd.stopping,
            on: (i, s) => { hd.now = i; Object.assign(hd.rows[i], s); },
        });
    } catch (e) {
        hd.last = { done: 0, failed: todo.length, stopped: false, error: String(e && e.message || e) };
    }
    hd.running = false;
    await hdRefresh();
    if (!before && hd.last.done && hd.status && hd.status.ready && !app.cfg.hdModels) await save({ hdModels: true });
}
export const hdStop = () => { hd.stopping = true; };
