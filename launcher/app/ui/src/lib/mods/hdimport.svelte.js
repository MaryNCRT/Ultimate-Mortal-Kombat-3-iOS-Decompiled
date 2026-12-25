/* GRAPHICS > MORTAL KOMBAT X, kept here and not in the page: what there is
 * (lib/mkx.js), and the stages' lights made from the player's own game by
 * themselves, once, while the launcher is open. */
import { api } from '../platform.js';

export const hd = $state({
    status: null,                           /* lib/mkx.js status */
    running: false, part: 0,                /* the lights being made, 0..1 */
    error: '',
});

export async function hdRefresh() {
    try { hd.status = (await api.mkxStatus?.()) || null; } catch { hd.status = null; }
}

/* the lights, when that game is here and they are not made from it yet */
export async function hdLight() {
    await hdRefresh();
    if (hd.running || !hd.status?.game || hd.status.lightDone) return;
    hd.running = true;
    hd.part = 0;
    hd.error = '';
    try {
        const [{ openPackage }, { STAGES, MOONLIT, rigBytes }, { fxBytes }] = await Promise.all([import('./mkxpkg.js'), import('./hdlight.js'), import('./hdfx.js')]);
        const open = name => openPackage(async (at, n) => {
            const b = await api.mkxRange(name, at, n);
            if (!b) throw new Error(name);
            return b;
        });
        const files = {}, made = new Map(), all = Object.entries(STAGES);
        for (const [i, [id, s]] of all.entries()) {
            const moon = MOONLIT[id], key = s + (moon || '');
            if (!made.has(key)) made.set(key, await rigBytes(await open('BGND_' + s), await open(`BGND_${s}_MapAssets`), moon && await open('BGND_' + moon)));
            if (made.get(key)) files[`MKX_${id}.rig`] = made.get(key);
            hd.part = (i + 1) / (all.length + 4);
            await new Promise(r => setTimeout(r, 0));   /* the window draws */
        }
        const fx = await fxBytes(open);
        if (fx) files['MKX_FX.fx'] = fx;
        const r = await api.mkxLight(files);
        if (!r || !r.ok) throw new Error(r && r.error || 'install');
    } catch (e) {
        hd.error = String(e && e.message || e);
    }
    hd.running = false;
    await hdRefresh();
}
