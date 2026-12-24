<script>
    /* REPLAYS: the last five fights the game kept and the ones kept for good
     * (lib/replays.js). WATCH opens the game on that fight, with its player;
     * a recent one can be kept for good; any can be exported for someone
     * else, and theirs imported. */
    import { onMount } from 'svelte';
    import { app, tx, save, setStatus, rebuildAfterUpdate } from '#lib/app.svelte.js';
    import { api } from '#lib/platform.js';
    import { selectBlip, hoverBlip } from '#lib/sound.js';
    import Page from '#lib/components/Page.svelte';
    import Setting from '#lib/components/Setting.svelte';
    import Switch from '#lib/components/Switch.svelte';

    let lists = $state({ recent: [], saved: [] });
    /* the game's EXTRAS > REPLAYS pages: one each, TAG TEAM, SIMUL */
    const KINDS = ['single', 'tag', 'simul'];
    let kind = $state('single');
    const shown = folder => (lists[folder] || []).filter(r => (r.kind || 'single') === kind);
    const count = k => [...(lists.recent || []), ...(lists.saved || [])].filter(r => (r.kind || 'single') === k).length;
    /* the game's characters by number (gamecode_globals.c CharacterNames) */
    const NAMES = ['KANO', 'SONYA', 'JAX', 'NIGHTWOLF', 'SUB-ZERO', 'STRYKER', 'SINDEL', 'SEKTOR',
        'CYRAX', 'KUNG LAO', 'KABAL', 'SHEEVA', 'SHANG TSUNG', 'LIU KANG', 'SMOKE', 'KITANA',
        'JADE', 'MILEENA', 'SCORPION', 'REPTILE', 'ERMAC', 'SUB-ZERO', 'SMOKE', 'NOOB SAIBOT',
        'MOTARO', 'SHAO KAHN'];

    async function refresh() {
        lists = await api.replaysList();
    }
    onMount(refresh);
    /* back from the game: the fight just played may be a new one */
    let seenClosed = app.gameClosed;
    $effect(() => {
        if (app.gameClosed !== seenClosed) {
            seenClosed = app.gameClosed;
            refresh();
        }
    });

    const clock = s => `${Math.floor(s / 60)}:${String(Math.floor(s % 60)).padStart(2, '0')}`;
    const pretty = n => (n || '').replace(/-/g, ' ').toUpperCase();
    const title = r => {
        const base = r.n1 ? [pretty(r.n1), pretty(r.n2)] : null;
        if (base && r.partners && r.partners[0] >= 0 && r.partners[1] >= 0)
            return `${base[0]} + ${NAMES[r.partners[0]] || '?'}  VS  ${base[1]} + ${NAMES[r.partners[1]] || '?'}`;
        return base ? `${base[0]}  VS  ${base[1]}` : r.name.replace(/\.umkr$/i, '').toUpperCase();
    };

    async function watch(r) {
        selectBlip();
        const res = await api.replaysPlay(r.folder, r.name);
        if (res.rebuild)                /* an update to compile first */
            rebuildAfterUpdate();
        else if (!res.ok)
            setStatus('need', tx('rpPlayFail'));
        else
            setStatus('playing', tx('statusPlaying'));
    }
    async function keep(r) {
        selectBlip();
        await api.replaysKeep(r.name);
        await refresh();
    }
    async function del(r) {
        selectBlip();
        await api.replaysDelete(r.folder, r.name);
        await refresh();
    }
    async function exp(r) {
        selectBlip();
        await api.replaysExport(r.folder, r.name);
    }
    async function imp() {
        selectBlip();
        if (await api.replaysImport())
            await refresh();
    }
</script>

{#snippet row(r)}
    <div class="rp">
        <div class="who">
            <span class="name">{title(r)}</span>
            <span class="meta">{r.when || new Date(r.mtime).toLocaleString(app.ui === 'ES' ? 'es' : 'en')} — {clock(r.seconds)}</span>
        </div>
        <button class="btn hot" disabled={!app.ready} onpointerenter={hoverBlip} onclick={() => watch(r)}>{tx('rpWatch')}</button>
        {#if r.folder === 'recent'}
            <button class="btn" onpointerenter={hoverBlip} onclick={() => keep(r)}>{tx('rpKeep')}</button>
        {/if}
        <button class="btn" onpointerenter={hoverBlip} onclick={() => exp(r)}>{tx('rpExport')}</button>
        <button class="btn danger" onpointerenter={hoverBlip} onclick={() => del(r)}>{tx('rpDelete')}</button>
    </div>
{/snippet}

<Page>
    <Setting k="replays" id="replays" toggle>
        <Switch id="replays" checked={app.cfg.replays !== false} onchange={v => save({ replays: v })} />
    </Setting>

    <div class="kinds">
        {#each KINDS as k}
            <button class="btn" class:hot={kind === k} onpointerenter={hoverBlip}
                onclick={() => { selectBlip(); kind = k; }}>{tx(k === 'single' ? 'rpKindSingle' : k === 'tag' ? 'rpKindTag' : 'rpKindSimul')} ({count(k)})</button>
        {/each}
    </div>

    <h3>{tx('rpRecent')}</h3>
    {#each shown('recent') as r (r.name)}{@render row(r)}{:else}<div class="none">{tx('rpNoneRecent')}</div>{/each}

    <h3>{tx('rpSaved')}</h3>
    <div class="tools">
        <button class="btn" onpointerenter={hoverBlip} onclick={imp}>{tx('rpImport')}</button>
        <button class="btn" onpointerenter={hoverBlip} onclick={() => { selectBlip(); api.replaysOpen(); }}>{tx('rpOpen')}</button>
    </div>
    {#each shown('saved') as r (r.name)}{@render row(r)}{:else}<div class="none">{tx('rpNone')}</div>{/each}

    <p class="how">{tx('rpHow')}</p>
</Page>

<style>
    /* 0.4.2: each fight a black-steel plate -- the red edge on the left,
     * the two fighters' names in heavy capitals, WATCH the red plate */
    .rp {
        display: flex; align-items: center; gap: calc(var(--u) * .8);
        margin-bottom: calc(var(--u) * .5); padding: calc(var(--u) * .6) calc(var(--u) * 1);
        background: var(--plate); border: 1px solid #2e3846; border-left: calc(var(--u) * .35) solid var(--blood);
        box-shadow: var(--bevel), 0 calc(var(--u) * .2) calc(var(--u) * .5) rgba(0, 0, 0, .5);
        transition: border-color .12s;
    }
    .rp:hover { border-color: #5d6e88; border-left-color: #e6bb63; }
    .who { flex: 1; min-width: 0; display: flex; flex-direction: column; }
    .name {
        color: #fff; font-family: var(--font-head); font-weight: 900; letter-spacing: .06em;
        font-size: calc(var(--u) * 1.6); white-space: nowrap; overflow: hidden; text-overflow: ellipsis;
        text-shadow: 0 1px 0 #000;
    }
    .meta { color: var(--dim); font-size: calc(var(--u) * 1.25); letter-spacing: .04em; }
    .tools { display: flex; gap: calc(var(--u) * .8); margin-bottom: calc(var(--u) * .8); }
    .kinds { display: flex; gap: calc(var(--u) * .8); margin: calc(var(--u) * .8) 0; }
    .kinds .btn { flex: 1; }
    .none {
        color: var(--dim); font-size: calc(var(--u) * 1.35); padding: calc(var(--u) * .8) calc(var(--u) * 1.2);
        background: var(--sunk); border-left: calc(var(--u) * .35) solid #2e3846; margin-bottom: calc(var(--u) * .5);
    }
    .how {
        color: var(--dim); font-size: calc(var(--u) * 1.25); margin-top: calc(var(--u) * 1.4);
        padding: calc(var(--u) * .7) calc(var(--u) * 1.2); background: var(--sunk); border-left: calc(var(--u) * .35) solid #e6bb63;
    }
</style>
