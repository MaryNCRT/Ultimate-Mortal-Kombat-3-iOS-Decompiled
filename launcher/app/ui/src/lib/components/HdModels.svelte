<script>
    /* GRAPHICS > MODELS, HD MODELS: the switch, the player's PS Vita game,
     * how its conversion goes (mods/hdimport.svelte.js) and each fighter. */
    import { app, tx, save } from '#lib/app.svelte.js';
    import { selectBlip, hoverBlip } from '#lib/sound.js';
    import { hd, hdPart, hdRefresh, hdImport, hdConvert, hdStop } from '#lib/mods/hdimport.svelte.js';
    import Setting from './Setting.svelte';
    import Switch from './Switch.svelte';
    import Bar from './Bar.svelte';
    import VitaGuide from './VitaGuide.svelte';

    let guide = $state(false);
    $effect(() => { hdRefresh(); });
    const st = $derived(hd.status);
    const from = $derived(st ? st.source.status : '');
    const off = $derived(!st || !st.ready);
    const list = $derived(st ? st.fighters : []);
    const ready = $derived(list.filter(f => f.state === 'ready').length);
    const pct = $derived(Math.round(hdPart() * 100));
    const failed = $derived(hd.rows.filter(r => r.state === 'fail'));
    const line = $derived(!st ? '...' : from !== 'readable' ? tx('hdSt')[from]
        : !hd.canRead ? tx('hdNoReader') : ready ? tx('hdReady').replace('%', ready) : tx('hdAll'));
</script>

<Setting k="hdmodels" id="hdmodels" toggle disabled={off} why={tx('hdNeed')}>
    <Switch id="hdmodels" checked={!!app.cfg.hdModels && !off} disabled={off} onchange={v => save({ hdModels: v })} />
</Setting>
<Setting k="hdSource">
    <button class="btn" onpointerenter={hoverBlip} onclick={() => { selectBlip(); guide = true; }}>{tx('hdGuide')}</button>
    <button class="btn" disabled={hd.running} onpointerenter={hoverBlip} onclick={() => { selectBlip(); hdImport(); }}>{tx('hdImport')}</button>
</Setting>

{#if hd.running}
    <div class="run">
        <Bar {pct} />
        <span class="pct">{pct}%</span>
        <button class="btn" disabled={hd.stopping} onpointerenter={hoverBlip} onclick={() => { selectBlip(); hdStop(); }}>{tx('hdStop')}</button>
    </div>
    <p class="note" aria-live="polite">{hd.stopping ? tx('hdStopping') : hd.rows[hd.now].name + ' (' + (hd.now + 1) + '/' + hd.rows.length + ') · ' + (tx('hdSteps')[hd.rows[hd.now].step] || '')}</p>
{:else}
    <p class="note">{line}</p>
    {#if hd.last}
        <p class="note" class:bad={hd.last.failed}>{hd.last.stopped ? tx('hdStopped') + ' ' : ''}{tx('hdMade').replace('%', hd.last.done)}{hd.last.failed ? ' · ' + tx('hdFailed').replace('%', hd.last.failed) : ''}{hd.last.error ? ' · ' + hd.last.error : ''}</p>
        {#each failed as r}<p class="note bad">✗ {r.name}: {r.error}</p>{/each}
    {/if}
    {#if from === 'readable' && hd.canRead && ready}
        <div class="run"><button class="btn hot" onpointerenter={hoverBlip} onclick={() => { selectBlip(); hdConvert(); }}>{tx('hdConvert')}</button></div>
    {/if}
{/if}
{#if list.length && (from === 'readable' || list.some(f => f.installed))}
    <ul class="who">
        {#each list as f}
            {@const r = hd.running && hd.rows.find(x => x.id === f.id)}
            {@const s = r && r.state !== 'wait' ? r.state : f.installed ? 'done' : f.state}
            <li class={s}>{f.name}<small>{tx('hdRow')[s]}</small></li>
        {/each}
    </ul>
{/if}
{#if guide}<VitaGuide close={() => guide = false} pick={hdImport} />{/if}

<style>
    .note { margin: calc(var(--u) * .4) calc(var(--u) * 1); font-size: calc(var(--t) * 1.4); line-height: 1.4; color: var(--dim); }
    .note.bad { color: var(--bad-text); }
    .run { display: flex; align-items: center; gap: calc(var(--u) * 1.2); margin: calc(var(--u) * .7) calc(var(--u) * 1); }
    .pct { min-width: 4ch; text-align: right; font-size: calc(var(--t) * 1.5); font-variant-numeric: tabular-nums; }
    .who { display: grid; grid-template-columns: repeat(auto-fill, minmax(calc(var(--u) * 15), 1fr)); gap: calc(var(--u) * .3) calc(var(--u) * 1.2); list-style: none; margin: calc(var(--u) * .7) calc(var(--u) * 1) calc(var(--u) * 1); padding: 0; }
    li { display: flex; flex-direction: column; font-size: calc(var(--t) * 1.45); line-height: 1.25; color: var(--lav); }
    small { font-size: calc(var(--t) * 1.2); color: var(--dim); }
    .done small { color: var(--ok-text); }
    .run small { color: var(--gold1); }
    li.run { margin: 0; gap: 0; align-items: flex-start; }
    .fail small, .encrypted small { color: var(--bad-text); }
</style>
