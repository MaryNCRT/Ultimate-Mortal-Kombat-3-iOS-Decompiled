<script>
    /* The patrons on the main menu (Mary, 2026-12-10: "al inicio del
     * launcher ... en la esquina izquierda arriba con su icono y todo en una
     * lista"): a small stone tablet in the backdrop's free top-left corner,
     * the Patreon mark and PATRONS on its gold bar, then every patron of a
     * paid tier, the highest tier first, a gem of the tier's colour before
     * each name. A list taller than the tablet scrolls by itself, slowly,
     * and stops under the pointer. A click opens the Patreon page.
     * The list is lib/patrons.js's (Patreon live through the account server,
     * else SPONSORS.md), read now and every two minutes. */
    import { tx } from '#lib/app.svelte.js';
    import { hoverBlip } from '#lib/sound.js';

    let pat = $state(null);
    $effect(() => {
        if (!window.umk3?.patrons) return;
        const read = () => window.umk3.patrons.list().then(r => { pat = r; }).catch(() => {});
        read();
        const t = setInterval(read, 120000);
        return () => clearInterval(t);
    });

    /* the tiers' gems, highest first; a tier Patreon adds later is bronze */
    const GEM = ['#ffd36b', '#e0473a', '#6fa8ff', '#c98a4b'];
    const names = $derived(pat && Array.isArray(pat.tiers)
        ? pat.tiers.flatMap((t, i) => t.names.map(n => ({ n, tier: t.name, gem: GEM[Math.min(i, GEM.length - 1)] })))
        : []);

    /* scrolling only when the list does not fit */
    let box = $state(), first = $state(), roll = $state(0);
    function measure() {
        if (!box || !first) return;
        const h = first.offsetHeight;
        roll = h > box.clientHeight - 6 ? h : 0;
    }
    $effect(() => { names; queueMicrotask(measure); });
    $effect(() => {
        const r = new ResizeObserver(measure);
        r.observe(document.documentElement);
        return () => r.disconnect();
    });
</script>

<button class="pc" onpointerenter={hoverBlip} onclick={() => window.umk3?.patrons?.open()}
        title="patreon.com/MaryNCRTProjects">
    <span class="bar">
        <!-- Patreon's mark: the disc and the upright -->
        <svg class="mark" viewBox="0 0 24 24" aria-hidden="true">
            <circle cx="14.6" cy="9.4" r="7.4" fill="#ff424d" />
            <rect x="2.2" y="2" width="3.6" height="20" fill="#141414" stroke="#ff424d" stroke-width=".6" />
        </svg>
        <span class="ttl">{tx('patCorner')}</span>
        {#if names.length}<span class="cnt">{names.length}</span>{/if}
    </span>
    <span class="body" bind:this={box}>
        {#if names.length}
            <!-- twice, so the roll loops without a jump; the copy is not read out -->
            <span class="list" class:roll={roll > 0} style:--roll={roll} style:--dur={Math.max(8, names.length * 1.6) + 's'}
                  >
                <span class="half" class:one={names.length < 5} bind:this={first}>
                    {#each names as p}<span class="nm" title={p.tier}><i style:--gem={p.gem}></i>{p.n}</span>{/each}
                </span>
                {#if roll}
                    <span class="half" class:one={names.length < 5} aria-hidden="true">
                        {#each names as p}<span class="nm"><i style:--gem={p.gem}></i>{p.n}</span>{/each}
                    </span>
                {/if}
            </span>
        {:else}
            <span class="empty">{pat ? tx('patFirst') : '…'}</span>
        {/if}
    </span>
</button>

<style>
    /* in the backdrop's box: x 24..424, from y 50, never under the title bar
     * nor past the window's left edge; as tall as its names, and always ending
     * above the menu and its orb (y 197 less a margin) -- it covered the menu
     * in a small window (Mary 2026-12-10: "no puede estar tapando nada") */
    .pc {
        position: fixed; z-index: 5; box-sizing: border-box;
        left: max(calc(var(--u) * 1.4), calc(50vw + (24 - 800) * var(--k)));
        top: max(calc(var(--u) * 4.8), calc(50vh + (50 - 450) * var(--k)));
        width: calc(var(--k) * 400); height: auto;
        max-height: min(calc(var(--k) * 150),
                        calc(50vh + (150 - 450) * var(--k) - max(calc(var(--u) * 4.8), calc(50vh + (50 - 450) * var(--k)))));
        display: flex; flex-direction: column; padding: 0; text-align: left; cursor: pointer;
        font: inherit; color: var(--text); text-shadow: 0 1px 0 #000;
        background: var(--orn-bl) left 2px bottom 2px / calc(var(--k) * 18) no-repeat,
                    var(--orn-br) right 2px bottom 2px / calc(var(--k) * 18) no-repeat,
                    var(--panel);
        border: 2px solid #46546a; border-top-color: #e6bb63; border-radius: 2px;
        box-shadow: var(--glow-in), 0 calc(var(--k) * 6) calc(var(--k) * 18) rgba(0, 0, 0, .75);
        transition: border-color .15s, box-shadow .15s;
    }
    .pc:hover, .pc:focus-visible {
        border-color: #e6bb63; outline: none;
        box-shadow: var(--glow-in), 0 0 calc(var(--k) * 14) rgba(255, 190, 90, .35),
                    0 calc(var(--k) * 6) calc(var(--k) * 18) rgba(0, 0, 0, .75);
    }
    /* the title bar: dark bronze, a gold line under it */
    .bar {
        flex: none; display: flex; align-items: center; gap: calc(var(--k) * 9); width: 100%; box-sizing: border-box;
        height: calc(var(--k) * 38); padding: 0 calc(var(--k) * 12);
        background: linear-gradient(rgba(60, 40, 14, .85), rgba(18, 12, 6, .9));
        border-bottom: 1px solid var(--gold2);
    }
    .mark { flex: none; width: calc(var(--k) * 26); height: calc(var(--k) * 26);
            filter: drop-shadow(0 1px 0 #000) drop-shadow(0 0 calc(var(--k) * 4) rgba(255, 66, 77, .45)); }
    .ttl { color: var(--gold1); font-weight: 700; font-size: calc(var(--k) * 23); letter-spacing: .08em; }
    .cnt { margin-left: auto; color: var(--gold2); font-size: calc(var(--k) * 17); font-weight: 700; }
    .body { flex: 1; min-height: 0; display: block; width: 100%; box-sizing: border-box; overflow: hidden; position: relative;
            padding: calc(var(--k) * 6) calc(var(--k) * 12) calc(var(--k) * 10);
            mask-image: linear-gradient(transparent, #000 calc(var(--k) * 8), #000 calc(100% - var(--k) * 12), transparent); }
    .list { display: flex; flex-direction: column; }
    .list.roll { animation: roll var(--dur) linear infinite; }
    .pc:hover .list.roll { animation-play-state: paused; }
    @keyframes roll { to { transform: translateY(calc(var(--roll) * -1px)); } }
    /* two columns of names; one while there are few, so long names fit */
    .half { display: grid; grid-template-columns: 1fr 1fr; column-gap: calc(var(--k) * 10); }
    .half.one { grid-template-columns: 1fr; }
    .nm { display: flex; align-items: center; gap: calc(var(--k) * 6); min-width: 0;
          font-size: calc(var(--k) * 20); line-height: calc(var(--k) * 28);
          white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }
    /* the tier's gem: a small cut diamond */
    .nm i { flex: none; width: calc(var(--k) * 9); height: calc(var(--k) * 9); transform: rotate(45deg);
            background: linear-gradient(135deg, #fff8, transparent 55%), var(--gem);
            box-shadow: 0 0 calc(var(--k) * 4) var(--gem), 0 0 0 1px #0008; }
    .empty { display: block; padding-top: calc(var(--k) * 10); font-size: calc(var(--k) * 19);
             color: var(--gold1); opacity: .85; line-height: 1.35; }
    @media (prefers-reduced-motion: reduce) { .list.roll { animation: none; } .body { overflow-y: auto; } }
</style>
