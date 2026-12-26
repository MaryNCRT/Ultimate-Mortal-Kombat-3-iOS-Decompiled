<script>
    /* GRAPHICS > MORTAL KOMBAT X: only with the player's own copy installed
     * (lib/mkx.js finds it). The two switches, and each fighter. */
    import { app, tx, save } from '#lib/app.svelte.js';
    import { hd, hdLight } from '#lib/mods/hdimport.svelte.js';
    import Setting from './Setting.svelte';
    import Switch from './Switch.svelte';
    import Bar from './Bar.svelte';

    $effect(() => { hdLight(); });
    const st = $derived(hd.status);
    const off = $derived(!st || !st.ready);
    const dark = $derived(off || !app.cfg.hdModels || !st.light);
    const list = $derived(st && st.game ? st.fighters : []);
    const pct = $derived(Math.round(hd.part * 100));
</script>

<p class="note">{!st ? '...' : st.game ? tx('mkxFound').replace('%', st.dir) : tx('mkxNone')}</p>
<Setting k="hdmodels" id="hdmodels" toggle disabled={off} why={st && st.game ? tx('mkxNoModels') : tx('mkxNeed')}>
    <Switch id="hdmodels" checked={!!app.cfg.hdModels && !off} disabled={off} onchange={v => save({ hdModels: v })} />
</Setting>
<Setting k="mkxlight" id="mkxlight" toggle disabled={dark} why={off ? tx('mkxNeed') : tx('mkxNeedHd')}>
    <Switch id="mkxlight" checked={!!app.cfg.mkxLight && !dark} disabled={dark} onchange={v => save({ mkxLight: v })} />
</Setting>
{#if hd.running}
    <div class="run"><Bar {pct} /><span class="pct">{pct}%</span></div>
    <p class="note" aria-live="polite">{tx('mkxMaking')}</p>
{:else if hd.error}
    <p class="note bad">{tx('mkxFail')} {hd.error}</p>
{/if}
{#if list.length}
    <ul class="who">
        {#each list as f}
            <li class:done={f.installed}>{f.name}<small>{tx(f.installed ? 'mkxIn' : 'mkxOut')}</small></li>
        {/each}
    </ul>
{/if}

<style>
    .note { margin: calc(var(--u) * .4) calc(var(--u) * 1); font-size: calc(var(--t) * 1.4); line-height: 1.4; color: var(--dim); overflow-wrap: anywhere; }
    .note.bad { color: var(--bad-text); }
    .run { display: flex; align-items: center; gap: calc(var(--u) * 1.2); margin: calc(var(--u) * .7) calc(var(--u) * 1); }
    .pct { min-width: 4ch; text-align: right; font-size: calc(var(--t) * 1.5); font-variant-numeric: tabular-nums; }
    .who { display: grid; grid-template-columns: repeat(auto-fill, minmax(calc(var(--u) * 15), 1fr)); gap: calc(var(--u) * .3) calc(var(--u) * 1.2); list-style: none; margin: calc(var(--u) * .7) calc(var(--u) * 1) calc(var(--u) * 1); padding: 0; }
    li { display: flex; flex-direction: column; font-size: calc(var(--t) * 1.45); line-height: 1.25; color: var(--lav); }
    small { font-size: calc(var(--t) * 1.2); color: var(--dim); }
    .done small { color: var(--ok-text); }
</style>
