<script>
    /* PLAY: the game's language, which build when both are compiled, debug
     * mode, the intros, compiling the shaders first, and the button. */
    import { app, tx, ARCH, LANGS, save, refreshRoot, doPlay } from '#lib/app.svelte.js';
    import { isWin } from '#lib/platform.js';
    import { hoverBlip } from '#lib/sound.js';
    import Page from '#lib/components/Page.svelte';

    const when = $derived(app.builtAt ? new Date(app.builtAt).toLocaleString(app.ui === 'ES' ? 'es' : 'en') : '');
    const archIdx = $derived(Math.max(0, ARCH.indexOf(app.cfg.arch || (isWin ? 'x86' : 'x64'))));

    /* the Patreon box: the list is read once when PLAY opens */
    let pat = $state(null);
    $effect(() => {
        if (window.umk3?.patrons) window.umk3.patrons.list().then(r => { pat = r; }).catch(() => { pat = { tiers: [], ok: false }; });
    });
    const credited = $derived(pat ? pat.tiers.filter(t => t.names.length) : []);

    async function arch(e) {
        await save({ arch: ARCH[e.currentTarget.selectedIndex] });
        await refreshRoot();
    }
</script>

<Page>
  <div class="cols">
   <div class="col">
    <div class="state {app.ready ? 'ok' : 'need'}">{app.ready ? tx('builtAt') + ' — ' + when : tx('notBuilt')}</div>
    <div class="field">
        <label class="lbl" for="lang">{tx('lang')}</label>
        <select id="lang" class="sel" value={app.cfg.language || 0}
                onchange={e => save({ language: e.currentTarget.selectedIndex })}>
            {#each LANGS as n, i}<option value={i}>{n || tx('auto')}</option>{/each}
        </select>
    </div>
    {#if app.both}
        <div class="field">
            <label class="lbl" for="playarch">{tx('playArchLbl')}</label>
            <select id="playarch" class="sel" value={archIdx} onchange={arch}>
                {#each tx('arches') as n, i}<option value={i}>{n}</option>{/each}
            </select>
        </div>
    {/if}
    <label class="chk"><input type="checkbox" checked={!!app.cfg.debug}
        onchange={e => save({ debug: e.currentTarget.checked })}><span>{tx('dbg')}</span></label>
    <label class="chk"><input type="checkbox" checked={!!app.cfg.skipIntro}
        onchange={e => save({ skipIntro: e.currentTarget.checked })}><span>{tx('skip')}</span></label>
    <label class="chk"><input type="checkbox" checked={app.cfg.discord !== false}
        onchange={e => save({ discord: e.currentTarget.checked })}><span>{tx('discordOn')}</span></label>
    <label class="chk"><input type="checkbox" checked={!!app.cfg.noobSaibot}
        onchange={e => save({ noobSaibot: e.currentTarget.checked })}><span>{tx('noob')}</span></label>
    <label class="chk"><input type="checkbox" checked={app.cfg.humanSmokeCell === false}
        onchange={e => save({ humanSmokeCell: !e.currentTarget.checked })}><span>{tx('hsmokeSecret')}</span></label>
    <label class="chk"><input type="checkbox" checked={app.cfg.komboSlide === false}
        onchange={e => save({ komboSlide: !e.currentTarget.checked })}><span>{tx('noSlide')}</span></label>
    <label class="chk"><input type="checkbox" checked={!!app.cfg.compileShaders}
        onchange={e => save({ compileShaders: e.currentTarget.checked })}><span>{tx('shaders')}</span></label>
    <p class="note">{tx('offlineNote')}</p>
    <button class="btn hot big" disabled={!app.ready || app.build.on} onpointerenter={hoverBlip} onclick={doPlay}>{tx('play')}</button>
   </div>
    <section class="col pat">
        <div class="pathead">
            <span class="lbl">{tx('patHead')}</span>
            <button class="btn" onpointerenter={hoverBlip} onclick={() => window.umk3.patrons.open()}>{tx('patBtn')}</button>
        </div>
        <p class="note">{tx('patNote')}</p>
        <div class="lbl patlist">{tx('patList')}</div>
        {#if pat && credited.length}
            {#each credited as t}
                <div class="tier"><span class="tn">{t.name.toUpperCase()}</span> {t.names.join(' · ')}</div>
            {/each}
        {:else if pat}
            <p class="note">{pat.ok ? tx('patNone') : tx('patOff')}</p>
        {/if}
    </section>
  </div>
</Page>

<style>
    /* two columns: the settings and PLAY, then the Patreon box */
    .cols { display: grid; grid-template-columns: minmax(0, 1fr) minmax(0, 1fr); gap: calc(var(--u) * 3); align-items: start; }
    .col { min-width: 0; }
    .pat { padding-left: calc(var(--u) * 3); border-left: 1px solid var(--gold2); }
    @media (max-width: 760px) {
        .cols { grid-template-columns: 1fr; }
        .pat { padding-left: 0; border-left: 0; border-top: 1px solid var(--gold2); padding-top: calc(var(--u) * 1.6); }
    }
    .pathead { display: flex; align-items: center; justify-content: space-between; gap: calc(var(--u) * 1.2); }
    .patlist { margin-top: calc(var(--u) * 1.4); }
    .tier { font-size: calc(var(--t) * 1.4); margin-top: calc(var(--u) * .6); }
    .tn { color: var(--gold1); font-weight: 700; margin-right: calc(var(--u) * .6); }
</style>
