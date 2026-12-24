<script>
    /* An on / off setting: the iPhone's switch, the one the game's settings
     * menu draws (Mary 2026-12-24). A real checkbox, so the keyboard and the
     * pad work it as before. */
    import { selectBlip } from '#lib/sound.js';
    let { checked = false, disabled = false, onchange, id = undefined, label = '' } = $props();
</script>

<span class="sw" class:on={checked} class:off={disabled}>
    <input {id} type="checkbox" role="switch" aria-label={label || undefined} {checked} {disabled}
           onchange={e => { selectBlip(); onchange?.(e.currentTarget.checked); }}>
    <span class="t" aria-hidden="true">{checked ? 'ON' : 'OFF'}</span>
    <i class="k" aria-hidden="true"></i>
</span>

<style>
    .sw {
        --h: calc(var(--u) * 2.3); --w: calc(var(--h) * 2.7);
        position: relative; display: inline-block; flex: none; width: var(--w); height: var(--h);
        border-radius: 99px; border: 1px solid #c9d2df;
        background: linear-gradient(#b3b5ba, #eceef1);
        box-shadow: inset 0 calc(var(--h) * .1) calc(var(--h) * .2) rgba(0, 0, 0, .35);
    }
    .sw.on { background: linear-gradient(#0d52c4, #3f99f7); }
    .sw.off { opacity: .4; }
    input { position: absolute; inset: 0; width: 100%; height: 100%; margin: 0; opacity: 0; cursor: pointer; z-index: 1; }
    input:disabled { cursor: default; }
    .sw:has(input:focus-visible) { outline: 2px solid var(--hot-rim); outline-offset: 2px; }
    .t {
        position: absolute; top: 0; bottom: 0; right: calc(var(--h) * .32); display: flex; align-items: center;
        font-size: calc(var(--h) * .5); font-weight: 700; letter-spacing: .02em; color: #4d4f55;
    }
    .on .t { right: auto; left: calc(var(--h) * .42); color: #fff; text-shadow: 0 1px 1px rgba(0, 0, 0, .4); }
    .k {
        position: absolute; top: 0; left: 0; height: 100%; aspect-ratio: 1; border-radius: 50%;
        background: linear-gradient(#d3d5d9, #fff); box-shadow: 0 1px 3px rgba(0, 0, 0, .55);
        transition: left .16s cubic-bezier(.2, .8, .2, 1);
    }
    .on .k { left: calc(100% - var(--h) + 2px); }
    @media (prefers-reduced-motion: reduce) { .k { transition: none; } }
</style>
