<script>
    /* One setting: its name at the left, its control in a column of its own
     * at the right, what it does at the page's foot while it is pointed at
     * or focused. `k` names its texts (i18n.js st: [name, help]); `why`
     * replaces the help while the setting cannot act. A long name takes a
     * second line, it never reaches the control. */
    import { tx } from '#lib/app.svelte.js';
    import { help } from '#lib/help.svelte.js';
    let { k, id = undefined, disabled = false, why = '', toggle = false, children } = $props();
    const text = $derived(tx('st')[k] || [k, '']);
    const show = () => { help.text = disabled && why ? why : text[1]; };
</script>

<div class="set" class:disabled class:toggle role="group" aria-label={text[0]} onpointerenter={show} onfocusin={show}>
    <label class="name" for={id}>{text[0]}</label>
    <div class="ctl">{@render children()}</div>
</div>

<style>
    .set {
        display: grid; grid-template-columns: minmax(0, 1fr) minmax(0, var(--ctlw, calc(var(--u) * 40)));
        align-items: center; gap: calc(var(--u) * 2);
        min-height: calc(var(--u) * 4.3); padding: calc(var(--u) * .35) calc(var(--u) * 1);
        border-radius: var(--r-sm);
    }
    .set + :global(.set) { box-shadow: 0 -1px 0 rgba(120, 140, 170, .16); }
    .set:hover, .set:focus-within { background: rgba(125, 143, 171, .13); }
    .set.toggle { grid-template-columns: minmax(0, 1fr) auto; }
    .name { font-size: calc(var(--t) * 1.65); line-height: 1.2; text-wrap: balance; cursor: inherit; }
    .set.disabled .name { color: var(--dim); opacity: .7; }
    .ctl { display: flex; justify-content: flex-end; align-items: center; gap: calc(var(--u) * .8); min-width: 0; }
    .ctl :global(.sel) { width: 100%; text-overflow: ellipsis; }
</style>
