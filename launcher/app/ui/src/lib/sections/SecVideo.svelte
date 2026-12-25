<script>
    /* SETTINGS, laid out as the game's own (Esc): the same categories, the
     * same blocks in the same order, a setting a row, what it does at the
     * page's foot (Mary 2026-12-24). The tabs and the help stay put, the
     * rows scroll between them. Every change writes umk3.ini at once. */
    import { app, tx, GFX_TABS, RES, ASPECT, AA, TEXQ, UISIZE, RENDERERS, save } from '#lib/app.svelte.js';
    import { api } from '#lib/platform.js';
    import { selectBlip, hoverBlip } from '#lib/sound.js';
    import Page from '#lib/components/Page.svelte';
    import SubNav from '#lib/components/SubNav.svelte';
    import Setting from '#lib/components/Setting.svelte';
    import Switch from '#lib/components/Switch.svelte';
    import { help } from '#lib/help.svelte.js';
    import SharpSliders from '#lib/components/SharpSliders.svelte';
    import AudioSliders from '#lib/components/AudioSliders.svelte';
    import SecControls from '#lib/sections/SecControls.svelte';

    const c = $derived(app.cfg);
    const label = (r, i) => r.w + ' × ' + r.h + (i === 0 ? '  ' + tx('original') : '');
    const idx = (list, v, d) => Math.max(0, list.indexOf(v === undefined || v === null || v === '' ? d : v));

    /* the monitors the game reports, and one chosen that is gone */
    const monitors = $derived.by(() => {
        const out = [{ value: '0', name: tx('monitorAuto') }];
        for (const m of app.monitors)
            out.push({ value: String(m.value), name: tx('monitorLbl') + ' ' + m.name.replace(' *', '  (' + tx('monitorMain') + ')') });
        if (c.monitor && !app.monitors.some(m => m.value === c.monitor))
            out.push({ value: String(c.monitor), name: tx('monitorLbl') + ' ' + c.monitor });
        return out;
    });

    /* the GPUs and sound outputs the game reports, and one chosen that is gone */
    const named = (list, cur, auto) => {
        const out = [{ value: 'auto', name: auto }];
        for (const n of list) out.push({ value: n, name: n });
        if (cur && cur !== 'auto' && !list.includes(cur)) out.push({ value: cur, name: cur });
        return out;
    };
    const gpus = $derived(named(app.gpus, c.gpu, tx('gpuAuto')));
    const audios = $derived(named(app.audios, c.audioDevice, tx('audioAuto')));

    /* GRAPHICS QUALITY, as lib/ini.js graphicsPreset / setGraphicsPreset
     * (and the game's gfx_preset.c): the preset is what the switches match */
    const BLOOMS = [0, 15, 30, 50];
    const GQ = {
        original: { rtShadows: false, ao: 0, contactShadows: false, bloom: 0, tonemap: false },
        enhanced: { rtShadows: true, ao: 2, contactShadows: true, bloom: 30, tonemap: true },
    };
    const gq = $derived(!c.rtShadows && !c.bloom && !c.tonemap ? 'original'
        : c.rtShadows && c.ao && c.contactShadows && c.bloom === 30 && c.tonemap ? 'enhanced' : 'custom');
    const bloomIdx = $derived(BLOOMS.reduce((b, v, i) => Math.abs(v - (c.bloom || 0)) < Math.abs(BLOOMS[b] - (c.bloom || 0)) ? i : b, 0));

    /* DLSS 5 (lib/dlss5.js, the game's neural_mod.c): what the game says
     * stands in the way, asked when the GRAPHICS page opens and after an
     * import; the player's NVIDIA files and consumer add-on imported */
    let dl = $state(null);
    let dlMsgs = $state([]);
    async function dlRefresh() {
        try { dl = (await api.dlss5Status?.()) || null; } catch { dl = null; }
    }
    $effect(() => { if (app.gfxTab === 'gfx') { dlRefresh(); hdRefresh(); } });

    /* HD MODELS (lib/hdmodels.js): on only with models installed */
    let hd = $state(null);
    async function hdRefresh() {
        try { hd = (await api.hdModelsStatus?.()) || null; } catch { hd = null; }
    }
    const hdOff = $derived(!hd || !hd.ready);
    async function hdImport() {
        selectBlip();
        const r = await api.hdModelsImport?.();
        if (!r || r.canceled) return;
        await hdRefresh();
        /* a folder that is not the game is not kept: say so all the same */
        if (hd && r.result.status === 'not_mk9') hd = { ...hd, source: r.result };
    }
    const dlOff = $derived(!!dl && (dl.status === 'need_nvidia_gpu' || dl.status === 'not_installed'));
    async function dlImport() {
        selectBlip();
        const r = await api.dlss5Import?.();
        if (r && !r.canceled) {
            dlMsgs = r.results;
            await dlRefresh();
        }
    }

    /* another page: its first words of help, not the last page's */
    $effect(() => { app.gfxTab; help.text = ''; });

    async function frame() {
        const p = await api.browseFrame();
        if (p) await save({ marco: p });
    }
</script>

{#snippet tabs()}<SubNav tabs={GFX_TABS} current={app.gfxTab} pick={v => app.gfxTab = v} />{/snippet}
{#snippet foot()}<p class="help" aria-live="polite">{help.text || tx('helpIdle')}</p>{/snippet}

<Page head={tabs} foot={app.gfxTab === 'ctl' ? null : foot}>
    {#if app.gfxTab === 'video'}
        <h3 class="first">{tx('secDisplay')}</h3>
        <Setting k="mode" id="mode">
            <select id="mode" class="sel" value={c.fullscreen ? 1 : c.borderless ? 2 : 0}
                    onchange={e => { const m = e.currentTarget.selectedIndex; save({ fullscreen: m === 1, borderless: m === 2 }); }}>
                {#each tx('modes') as m, i}<option value={i}>{m}</option>{/each}
            </select>
        </Setting>
        <Setting k="monitor" id="monitor">
            <select id="monitor" class="sel" value={String(c.monitor || 0)}
                    onchange={e => { selectBlip(); save({ monitor: Number(e.currentTarget.value) || 0 }); }}>
                {#each monitors as m}<option value={m.value}>{m.name}</option>{/each}
            </select>
        </Setting>
        <Setting k="res" id="res">
            <select id="res" class="sel" value={c.res >= 0 ? c.res : 1}
                    onchange={e => save({ res: e.currentTarget.selectedIndex })}>
                {#each RES as r, i}<option value={i}>{label(r, i)}</option>{/each}
            </select>
        </Setting>
        <Setting k="rres" id="rres">
            <select id="rres" class="sel" value={c.rres > 0 ? c.rres : 0}
                    onchange={e => save({ rres: e.currentTarget.selectedIndex })}>
                <option value={0}>{tx('sameRes')}</option>
                {#each RES as r, i}<option value={i + 1}>{label(r, i)}</option>{/each}
            </select>
        </Setting>
        <Setting k="frame" id="frame">
            <input id="frame" class="edt" readonly spellcheck="false" value={c.marco || ''}>
            <button class="btn" onpointerenter={hoverBlip} onclick={frame}>{tx('browse')}</button>
            {#if c.marco}<button class="btn" onpointerenter={hoverBlip} onclick={() => save({ marco: '' })}>{tx('clear')}</button>{/if}
        </Setting>
        <h3>{tx('secPerf')}</h3>
        <Setting k="rend" id="rend">
            <select id="rend" class="sel" value={idx(RENDERERS, c.renderer, 'opengl')}
                    onchange={e => save({ renderer: RENDERERS[e.currentTarget.selectedIndex] })}>
                {#each RENDERERS as r, i}<option value={i}>{tx('rends')[r]}</option>{/each}
            </select>
        </Setting>
        <Setting k="gpu" id="gpu">
            <select id="gpu" class="sel" value={c.gpu || 'auto'}
                    onchange={e => { selectBlip(); save({ gpu: e.currentTarget.value }); }}>
                {#each gpus as g}<option value={g.value}>{g.name}</option>{/each}
            </select>
        </Setting>
        <Setting k="vsync" id="vsync" toggle>
            <Switch id="vsync" checked={c.vsync !== false} onchange={v => save({ vsync: v })} />
        </Setting>
        <Setting k="lowLatency" id="lowLatency" toggle>
            <Switch id="lowLatency" checked={c.lowLatency !== false} onchange={v => save({ lowLatency: v })} />
        </Setting>
    {:else if app.gfxTab === 'gfx'}
        <h3 class="first">{tx('secQual')}</h3>
        <Setting k="gq" id="gq">
            <select id="gq" class="sel" value={gq}
                    onchange={e => { selectBlip(); const v = e.currentTarget.value; if (GQ[v]) save(GQ[v]); }}>
                <option value="original">{tx('gqs')[0]}</option>
                <option value="enhanced">{tx('gqs')[1]}</option>
                {#if gq === 'custom'}<option value="custom" disabled>{tx('gqs')[2]}</option>{/if}
            </select>
        </Setting>
        <Setting k="aa" id="aa">
            <select id="aa" class="sel" value={idx(AA, c.antialiasing, 0)}
                    onchange={e => save({ antialiasing: AA[e.currentTarget.selectedIndex] })}>
                {#each AA as n, i}<option value={i}>{n ? 'x' + n : tx('aaOff')}</option>{/each}
            </select>
        </Setting>
        <Setting k="smooth" id="smooth" toggle>
            <Switch id="smooth" checked={!!c.smoothAnims} onchange={v => save({ smoothAnims: v })} />
        </Setting>
        <h3>{tx('secModel')}</h3>
        <Setting k="hdmodels" id="hdmodels" toggle disabled={hdOff} why={tx('hdNeed')}>
            <Switch id="hdmodels" checked={!!c.hdModels && !hdOff} disabled={hdOff} onchange={v => save({ hdModels: v })} />
        </Setting>
        <Setting k="hdSource">
            <button class="btn" onpointerenter={hoverBlip} onclick={hdImport}>{tx('hdImport')}</button>
        </Setting>
        <p class="dlst">{hd ? tx('hdSt')[hd.source.status] : '...'}</p>
        {#if hd && hd.models.length}<p class="dlst">{tx('hdHave')}: {hd.models.filter(m => m.on).map(m => m.character).join(', ') || '-'}</p>{/if}
        <Setting k="smodel" id="smodel">
            <select id="smodel" class="sel" value={c.smoothModels || 0}
                    onchange={e => save({ smoothModels: e.currentTarget.selectedIndex })}>
                {#each tx('smodels') as m, i}<option value={i}>{m}</option>{/each}
            </select>
        </Setting>
        <SharpSliders disabled={!c.smoothModels} />
        <h3>{tx('secLight')}</h3>
        <Setting k="rtshadow" id="rtshadow" toggle>
            <Switch id="rtshadow" checked={!!c.rtShadows} onchange={v => save({ rtShadows: v })} />
        </Setting>
        <Setting k="ao" id="ao" toggle disabled={!c.rtShadows} why={tx('needLight')}>
            <Switch id="ao" checked={(c.ao ?? 2) !== 0} disabled={!c.rtShadows} onchange={v => save({ ao: v ? 2 : 0 })} />
        </Setting>
        <Setting k="contact" id="contact" toggle disabled={!c.rtShadows || !(c.ao ?? 2)} why={tx('needAo')}>
            <Switch id="contact" checked={!!c.contactShadows} disabled={!c.rtShadows || !(c.ao ?? 2)} onchange={v => save({ contactShadows: v })} />
        </Setting>
        <h3>{tx('secFx')}</h3>
        <Setting k="bloom" id="bloom">
            <select id="bloom" class="sel" value={bloomIdx}
                    onchange={e => save({ bloom: BLOOMS[e.currentTarget.selectedIndex] })}>
                {#each tx('blooms') as b, i}<option value={i}>{b}</option>{/each}
            </select>
        </Setting>
        <Setting k="tonemap" id="tonemap" toggle>
            <Switch id="tonemap" checked={!!c.tonemap} onchange={v => save({ tonemap: v })} />
        </Setting>
        <h3>DLSS 5</h3>
        <Setting k="dlss5" id="dlss5" toggle disabled={dlOff} why={dl ? (tx('dlss5St')[dl.status] || dl.text) : ''}>
            <Switch id="dlss5" checked={!!c.dlss5} disabled={dlOff} onchange={v => save({ dlss5: v })} />
        </Setting>
        <Setting k="dlss5State">
            <button class="btn" onpointerenter={hoverBlip} onclick={dlImport}>{tx('dlss5Add')}</button>
            <button class="btn" onpointerenter={hoverBlip} onclick={() => { selectBlip(); api.dlss5Open?.(); }}>{tx('dlss5Folder')}</button>
        </Setting>
        <p class="dlst">{tx('dlss5State')}: {dl ? (tx('dlss5St')[dl.status] || dl.text) : '...'}</p>
        {#if dl && dl.files}
            <p class="dlst">nvngx_dlss.dll: {dl.files.dlss ? '✓' : '✗'} &nbsp; nvngx_dlssnr.dll: {dl.files.dlssnr ? '✓' : '✗'} &nbsp; {tx('dlss5Consumer')}: {dl.files.consumer || '✗'}</p>
        {/if}
        {#each dlMsgs as m}
            <p class="dlst">{m.ok ? '✓' : '✗'} {m.name}: {m.why}</p>
        {/each}
    {:else if app.gfxTab === 'tex'}
        <h3 class="first">{tx('secTex')}</h3>
        <Setting k="texq" id="texq">
            <select id="texq" class="sel" value={idx(TEXQ, c.textureQuality, 'iphone')}
                    onchange={e => save({ textureQuality: TEXQ[e.currentTarget.selectedIndex] })}>
                {#each tx('texqs') as n, i}<option value={i}>{n}</option>{/each}
            </select>
        </Setting>
    {:else if app.gfxTab === 'audio'}
        <h3 class="first">{tx('secVol')}</h3>
        <AudioSliders />
        <h3>{tx('secSound')}</h3>
        <Setting k="audioDev" id="audioDev">
            <select id="audioDev" class="sel" value={c.audioDevice || 'auto'}
                    onchange={e => { selectBlip(); save({ audioDevice: e.currentTarget.value }); }}>
                {#each audios as a}<option value={a.value}>{a.name}</option>{/each}
            </select>
        </Setting>
    {:else if app.gfxTab === 'ctl'}
        <SecControls embedded />
    {:else}
        <h3 class="first">{tx('secUi')}</h3>
        <Setting k="aspect" id="aspect">
            <select id="aspect" class="sel" value={idx(ASPECT, c.aspect, '3:2')}
                    onchange={e => save({ aspect: ASPECT[e.currentTarget.selectedIndex] })}>
                {#each tx('aspects') as a, i}<option value={i}>{a}</option>{/each}
            </select>
        </Setting>
        <Setting k="uisize" id="uisize">
            <select id="uisize" class="sel" value={idx(UISIZE, c.uiSize, 'iphone')}
                    onchange={e => save({ uiSize: UISIZE[e.currentTarget.selectedIndex] })}>
                {#each tx('uisizes') as n, i}<option value={i}>{n}</option>{/each}
            </select>
        </Setting>
        <Setting k="showctl" id="showctl" toggle>
            <Switch id="showctl" checked={!c.hideControls} onchange={v => save({ hideControls: !v })} />
        </Setting>
        <Setting k="corner" id="corner" toggle>
            <Switch id="corner" checked={c.cornerButtons !== false} onchange={v => save({ cornerButtons: v })} />
        </Setting>
        <h3>{tx('secGame')}</h3>
        <Setting k="hsmoke" id="hsmoke">
            <select id="hsmoke" class="sel" value={c.humanSmokeCell === false ? 1 : 0}
                    onchange={e => save({ humanSmokeCell: e.currentTarget.selectedIndex === 0 })}>
                <option value={0}>{tx('smokeCell')}</option>
                <option value={1}>{tx('smokeSecret')}</option>
            </select>
        </Setting>
        <Setting k="slide" id="slide" toggle>
            <Switch id="slide" checked={c.komboSlide !== false} onchange={v => save({ komboSlide: v })} />
        </Setting>
        <Setting k="xmas" id="xmas">
            <select id="xmas" class="sel" value={c.xmasHat ?? 2}
                    onchange={e => save({ xmasHat: e.currentTarget.selectedIndex })}>
                <option value={0}>{tx('hatOff')}</option>
                <option value={1}>{tx('hatOn')}</option>
                <option value={2}>{tx('hatDate')}</option>
            </select>
        </Setting>
    {/if}
</Page>

<style>
    .help { margin: 0; min-height: 2.6em; max-width: 100ch; font-size: calc(var(--t) * 1.45); line-height: 1.3; color: var(--lav); }
    .dlst { margin: calc(var(--u) * .4) calc(var(--u) * 1); font-size: calc(var(--t) * 1.4); color: var(--dim); }
</style>
