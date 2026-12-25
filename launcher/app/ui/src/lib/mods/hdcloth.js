/* HD MODELS: what hangs on a model from Mortal Kombat X -- cloth, tails of
 * hair, scarves, dreadlocks, dog tags. That game leaves them to its physics
 * (Havok Cloth, *_CLOTH in the character's package), over chains of bones named
 * C_...Joint0, 1, 2; so are they here, over the same bones:
 *
 *   <skin>.cloth (runtime/hd_cloth.c)
 *       unit <mesh units a centimetre>
 *       chain <pull> <kept> <bone> <bone> ...     from where it hangs
 *       capsule <bone> <bone>                     what it does not go through
 *
 * pull: how much of the way back to how it hangs in that game's animation it
 * goes a tick; kept: how much of its speed. Both are this port's own: Havok's
 * setup is not read. No window in here. */
const KIND = [[/dread/i, 0.07, 0.95], [/hair/i, 0.16, 0.92], [/dogtag/i, 0.03, 0.96], [/bandana/i, 0.05, 0.96], [/./, 0.05, 0.95]];
const BODY = [['hips', 'spine3'], ['spine3', 'neck'], ['neck', 'head'], ['leftarm', 'rightarm'],
    ['leftupleg', 'leftleg'], ['leftleg', 'leftfoot'], ['rightupleg', 'rightleg'], ['rightleg', 'rightfoot'],
    ['leftarm', 'leftforearm'], ['rightarm', 'rightforearm'], ['leftforearm', 'lefthand'], ['rightforearm', 'righthand']];

/* still: chains that stay as they are animated */
export function clothText(mdl, unit, still = null) {
    const at = new Map(mdl.bones.map((b, i) => [b.name.toLowerCase(), i])), ours = b => /^c_/i.test(b.name);
    const lines = [];
    mdl.bones.forEach((b, i) => {
        if (!ours(b) || (still && still.test(b.name)) || (b.parent >= 0 && ours(mdl.bones[b.parent]))) return;
        const l = [i];
        for (let n = i; (n = mdl.bones.findIndex(x => x.parent === n && ours(x))) >= 0;) l.push(n);
        const k = KIND.find(x => x[0].test(b.name));
        lines.push(['chain', k[1], k[2], ...l].join(' '));
    });
    if (!lines.length) return null;
    for (const [a, b] of BODY) if (at.has(a) && at.has(b)) lines.push(`capsule ${at.get(a)} ${at.get(b)}`);
    return ['# HD MODELS: what hangs (hdcloth.js)', `unit ${unit}`, ...lines, ''].join('\n');
}
