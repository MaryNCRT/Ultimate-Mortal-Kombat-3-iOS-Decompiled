<script>
    /* HD MODELS' guide: how a player gets a readable copy of their own game
     * from their own console, a step a page, each with the console's screen
     * drawn as it will look (VitaShell's names, from its source; tried on no
     * console yet). The last page imports the folder. */
    import { onMount, onDestroy } from 'svelte';
    import { app, tx } from '#lib/app.svelte.js';
    import { selectBlip, hoverBlip } from '#lib/sound.js';
    import { portal } from '#lib/portal.js';
    let { close, pick } = $props();

    /* the screens: the path, its rows ([name, folder]), the row lit, the menu
     * open over it and its entry lit, the button to press */
    const MENU = ['Open decrypted', 'Mark all', 'Move', 'Copy', 'Paste', 'Delete', 'Rename'];
    const APP = [['PCSB00000', 1], ['PCSE00023', 1], ['VITASHELL', 1]];
    const GAME = [['Asset', 1], ['Config', 1], ['Localization', 1], ['Movies', 1]];
    const DATA = [['tai', 1], ['VitaShell', 1]];
    const SCREENS = [
        null,
        { path: 'ux0:app/', rows: APP, at: 1, key: '△' },
        { path: 'ux0:app/', rows: APP, at: 1, menu: MENU, on: 0, key: '✕' },
        { path: 'ux0:app/PCSE00023/', rows: GAME, at: 0, menu: MENU.slice(1).filter(m => m !== 'Move' && m !== 'Delete' && m !== 'Rename' && m !== 'Paste'), on: 1, key: '✕' },
        { path: 'ux0:data/', rows: DATA, at: 0, menu: MENU.slice(1), on: 3, key: '✕' },
        { path: 'ux0:data/', rows: [['Asset', 1], ...DATA], at: 0, key: 'SELECT', usb: true },
        null,
    ];
    let i = $state(0);
    const steps = $derived(tx('vgSteps'));
    const sc = $derived(SCREENS[i]);
    const last = $derived(i === steps.length - 1);
    let win = $state();

    function go(d) {
        const n = Math.max(0, Math.min(steps.length - 1, i + d));
        if (n !== i) { selectBlip(); i = n; }
    }
    const end = () => { selectBlip(); close(); };
    function onKey(e) {
        if (!['Escape', 'ArrowLeft', 'ArrowRight'].includes(e.key)) return;
        e.stopPropagation();
        e.preventDefault();
        if (e.key === 'Escape') end(); else go(e.key === 'ArrowRight' ? 1 : -1);
    }
    let back;
    onMount(() => { back = document.activeElement; app.overlay++; window.addEventListener('keydown', onKey, true); win?.focus(); });
    onDestroy(() => { app.overlay--; window.removeEventListener('keydown', onKey, true); back?.focus?.(); });
</script>

<div class="veil" role="presentation" use:portal onclick={e => { if (e.target === e.currentTarget) end(); }}>
    <div class="win" role="dialog" aria-modal="true" aria-label={tx('vgTitle')} tabindex="-1" bind:this={win}>
        <i class="orn tl"></i><i class="orn tr"></i><i class="orn bl"></i><i class="orn br"></i>
        <h2>{tx('vgTitle')}</h2>
        <div class="page">
            <div class="pic" aria-hidden="true">
                <div class="vita">
                    <i class="pad"></i>
                    <div class="scr">
                        {#if sc}
                            <div class="path">{sc.path}</div>
                            {#each sc.rows as [name], r}<div class="row" class:lit={r === sc.at}><i class="fold"></i>{name}</div>{/each}
                            {#if sc.menu}<div class="menu">{#each sc.menu as m, k}<span class:lit={k === sc.on}>{m}</span>{/each}</div>{/if}
                            {#if sc.usb}<div class="usb">USB</div>{/if}
                        {:else}
                            <div class="big">{i === 0 ? 'VITASHELL' : 'PC'}</div>
                            <div class="cap">{i === 0 ? 'ux0:' : 'Asset \\ CHAR_*.xxx'}</div>
                        {/if}
                    </div>
                    <i class="keys"></i>
                </div>
                {#if sc}<div class="press"><kbd>{sc.key}</kbd></div>{/if}
            </div>
            <div class="txt" aria-live="polite">
                <h3>{i + 1}. {steps[i][0]}</h3>
                {#each steps[i].slice(1) as p}<p>{p}</p>{/each}
            </div>
        </div>
        <div class="foot">
            <button class="btn" onpointerenter={hoverBlip} onclick={end}>{tx('vgClose')}</button>
            <span class="dots" aria-hidden="true">{#each steps as _, k}<i class:on={k === i}></i>{/each}</span>
            <span class="nav">
                <button class="btn" disabled={i === 0} onpointerenter={hoverBlip} onclick={() => go(-1)}>{tx('vgBack')}</button>
                {#if last}
                    <button class="btn hot" onpointerenter={hoverBlip} onclick={() => { close(); pick(); }}>{tx('hdImport')}</button>
                {:else}
                    <button class="btn hot" onpointerenter={hoverBlip} onclick={() => go(1)}>{tx('vgNext')}</button>
                {/if}
            </span>
        </div>
    </div>
</div>

<style>
    .veil {
        position: fixed; inset: 0; z-index: 60; display: flex; align-items: center; justify-content: center;
        background: radial-gradient(ellipse at 50% 45%, rgba(4, 6, 10, .72), rgba(0, 0, 0, .9));
    }
    .win {
        position: relative; width: min(94vw, calc(var(--u) * 86)); max-height: 90vh; display: flex; flex-direction: column; outline: none;
        padding: calc(var(--u) * 2) calc(var(--u) * 2.4); background: var(--veil); box-shadow: var(--glow-in), 0 calc(var(--u) * 1) calc(var(--u) * 4) #000;
        border-left: calc(var(--u) * .45) solid #2e3846; border-right: calc(var(--u) * .45) solid #2e3846;
        border-top: calc(var(--u) * .6) solid #e6b75c; border-bottom: calc(var(--u) * .45) solid #8e150c;
    }
    .orn { position: absolute; width: calc(var(--u) * 2.4); height: calc(var(--u) * 2.4); background-size: contain; background-repeat: no-repeat; pointer-events: none; }
    .orn.tl { left: calc(var(--u) * -.9); top: calc(var(--u) * -1); background-image: var(--orn-tl); }
    .orn.tr { right: calc(var(--u) * -.9); top: calc(var(--u) * -1); background-image: var(--orn-tr); }
    .orn.bl { left: calc(var(--u) * -.9); bottom: calc(var(--u) * -.9); background-image: var(--orn-bl); }
    .orn.br { right: calc(var(--u) * -.9); bottom: calc(var(--u) * -.9); background-image: var(--orn-br); }
    h2 { font-size: calc(var(--u) * 2.2); text-align: center; margin: 0 0 calc(var(--u) * 1.4); }
    .page { display: grid; grid-template-columns: calc(var(--u) * 44) minmax(0, 1fr); gap: calc(var(--u) * 2.4); min-height: calc(var(--u) * 27); overflow-y: auto; }
    .txt h3 { margin: 0 0 calc(var(--u) * .9); font-size: calc(var(--t) * 2.1); line-height: 1.2; color: var(--head); text-wrap: balance; }
    .txt p { margin: 0 0 calc(var(--u) * .9); font-size: calc(var(--t) * 1.6); line-height: 1.45; }
    .txt p + p { color: var(--lav); }

    /* the console */
    .vita {
        display: grid; grid-template-columns: calc(var(--u) * 5) minmax(0, 1fr) calc(var(--u) * 5); align-items: center;
        height: calc(var(--u) * 21); padding: calc(var(--u) * .9) 0; border-radius: calc(var(--u) * 10.5);
        background: linear-gradient(#2a323e, #0c0f14); border: 1px solid #55647a;
    }
    .pad, .keys { justify-self: center; width: calc(var(--u) * 3); height: calc(var(--u) * 3); }
    .pad { background: linear-gradient(#0a0d12, #0a0d12) center / 100% 34% no-repeat, linear-gradient(#0a0d12, #0a0d12) center / 34% 100% no-repeat; }
    .keys { background: radial-gradient(circle at 50% 14%, #55647a 13%, transparent 15%), radial-gradient(circle at 50% 86%, #55647a 13%, transparent 15%),
        radial-gradient(circle at 14% 50%, #55647a 13%, transparent 15%), radial-gradient(circle at 86% 50%, #55647a 13%, transparent 15%); }
    .scr { position: relative; height: 100%; overflow: hidden; background: #05070b; border: 1px solid #000; font-size: calc(var(--t) * 1.4); }
    .path { padding: calc(var(--u) * .5) calc(var(--u) * .9); color: var(--dim); border-bottom: 1px solid #26303d; }
    .row { display: flex; align-items: center; gap: calc(var(--u) * .7); padding: calc(var(--u) * .5) calc(var(--u) * .9); }
    .row.lit { background: #26415f; color: #fff; }
    .fold { width: calc(var(--u) * 1.4); height: calc(var(--u) * 1); background: var(--gold2); border-radius: 2px; }
    .menu { position: absolute; right: 0; top: 0; bottom: 0; width: 46%; display: flex; flex-direction: column; justify-content: center; background: #1a222e; border-left: 1px solid #55647a; }
    .menu span { padding: calc(var(--u) * .42) calc(var(--u) * 1); color: var(--lav); }
    .menu span.lit { background: var(--blood); color: #fff; }
    .usb { position: absolute; right: calc(var(--u) * 1); bottom: calc(var(--u) * 1); padding: calc(var(--u) * .4) calc(var(--u) * 1); background: var(--blood); color: #fff; }
    .big { margin-top: calc(var(--u) * 6); text-align: center; font-size: calc(var(--t) * 2.8); color: var(--text); }
    .cap { text-align: center; color: var(--dim); margin-top: calc(var(--u) * .5); }
    .press { display: flex; justify-content: center; margin-top: calc(var(--u) * 1.2); }
    kbd { min-width: calc(var(--u) * 3.4); padding: calc(var(--u) * .5) calc(var(--u) * 1); text-align: center; font: inherit; font-size: calc(var(--t) * 1.9); color: var(--gold1); background: var(--sunk); border: 1px solid var(--rim); border-radius: calc(var(--u) * 1.7); }

    .foot { display: grid; grid-template-columns: 1fr auto 1fr; align-items: center; margin-top: calc(var(--u) * 1.4); }
    .foot > .btn { justify-self: start; }
    .nav { justify-self: end; display: flex; gap: calc(var(--u) * .8); }
    .dots { display: flex; gap: calc(var(--u) * .6); }
    .dots i { width: calc(var(--u) * .9); height: calc(var(--u) * .9); border-radius: 50%; background: #2e3846; }
    .dots i.on { background: var(--gold1); }
</style>
