<script>
    /* PLAY: the game's language, which build when both are compiled, debug
     * mode, the intros, compiling the shaders first, and the button. */
    import { app, tx, ARCH, LANGS, save, refreshRoot, doPlay } from '#lib/app.svelte.js';
    import { isWin } from '#lib/platform.js';
    import { hoverBlip } from '#lib/sound.js';
    import Page from '#lib/components/Page.svelte';

    const when = $derived(app.builtAt ? new Date(app.builtAt).toLocaleString(app.ui === 'ES' ? 'es' : 'en') : '');
    const archIdx = $derived(Math.max(0, ARCH.indexOf(app.cfg.arch || (isWin ? 'x86' : 'x64'))));

    /* the Patreon box: read when PLAY opens and again every two minutes
     * while it is open (lib/patrons.js: Patreon live through the account
     * server, else SPONSORS.md) */
    let pat = $state(null);
    $effect(() => {
        if (!window.umk3?.patrons) return;
        const read = () => window.umk3.patrons.list().then(r => { pat = r; })
            .catch(() => { if (!pat) pat = { tiers: [], posts: [], ok: false }; });
        read();
        const t = setInterval(read, 120000);
        return () => clearInterval(t);
    });
    const posts = $derived(pat && pat.posts ? pat.posts.filter(p => p.title) : []);
    /* the posts' pictures, fetched by the launcher (main.js patrons:image) */
    let imgs = $state({});
    $effect(() => {
        for (const p of posts)
            if (p.image && !(p.image in imgs) && window.umk3?.patrons?.image) {
                imgs[p.image] = '';
                window.umk3.patrons.image(p.image).then(d => { imgs[p.image] = d || ''; }).catch(() => {});
            }
    });
    const day = d => { const t = Date.parse(d); return t ? new Date(t).toLocaleDateString(app.ui === 'ES' ? 'es' : 'en', { day: 'numeric', month: 'short', year: 'numeric', timeZone: 'UTC' }) : d; };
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
    <label class="chk"><input type="checkbox" checked={app.cfg.netLogs !== false}
        onchange={e => save({ netLogs: e.currentTarget.checked })}><span>{tx('netLogs')}</span></label>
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
        {#if posts.length}
            <div class="lbl patlist">{tx('patPosts')}</div>
            {#each posts as p}
                <!-- a card: the picture, the date, the title and the start of the
                     text; a click opens the post in the launcher's small browser -->
                <button class="post" disabled={!p.url} onpointerenter={hoverBlip} onclick={() => window.umk3.patrons.post(p.url)}>
                    {#if imgs[p.image]}<img class="pimg" src={imgs[p.image]} alt="" />{:else}<span class="pimg none"></span>{/if}
                    <span class="pbody">
                        <span class="pd">{day(p.date)}</span>
                        <span class="pt">{p.title}</span>
                        {#if p.excerpt}<span class="px">{p.excerpt}</span>{/if}
                    </span>
                </button>
            {/each}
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
    /* a post: its picture beside the date, the title and the start of the
     * text; a click opens it in the launcher's small browser */
    .post { display: flex; gap: calc(var(--u) * 1.2); align-items: flex-start; width: 100%; text-align: left;
            background: none; border: 0; border-bottom: 1px solid color-mix(in srgb, var(--gold2) 35%, transparent);
            padding: calc(var(--u) * .8) 0; color: inherit; font: inherit; font-size: calc(var(--t) * 1.4); cursor: pointer; }
    .post:hover:not(:disabled) .pt { color: var(--gold1); }
    .post:hover:not(:disabled) .pimg { outline: 1px solid var(--gold1); }
    .post:disabled { cursor: default; }
    .pimg { flex: none; width: calc(var(--u) * 13); aspect-ratio: 16 / 9; object-fit: cover; display: block;
            background: color-mix(in srgb, var(--gold2) 12%, transparent); }
    .pbody { min-width: 0; display: flex; flex-direction: column; gap: calc(var(--u) * .25); }
    .pd { color: var(--gold2); font-size: .8em; }
    .pt { font-weight: 700; overflow: hidden; text-overflow: ellipsis; white-space: nowrap; }
    .px { font-size: .8em; opacity: .75; line-height: 1.3; display: -webkit-box; -webkit-line-clamp: 2;
          line-clamp: 2; -webkit-box-orient: vertical; overflow: hidden; }
</style>
