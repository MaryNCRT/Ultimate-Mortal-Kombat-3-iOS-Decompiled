/* A model's bone map, written by hand: which of the fighter's bones each of
 * the file's bones moves with, for a skeleton whose names retarget.js does
 * not read (or reads wrong). A text file beside the model, so a map changes
 * with no build:
 *
 *   <model>.bones.txt     this model's own (scorpion.fbx: scorpion.bones.txt)
 *   skeleton.bones.txt    every model's in the folder (one game's skeleton),
 *                         read first; the model's own lines go over it
 *
 *   # a comment
 *   [bones]
 *   Spine_03   = chest            the file's bone = the fighter's (rig.js boneNames)
 *   Arm_L_Roll = upperarm.L follow    moves with it, does not say where its joint is
 *   Cape_*     = chest follow     * is any run of characters
 *   Weapon     = -                no job of its own: moves with its parent
 *   [move]
 *   head       = 0 1.5 0          the fighter's joint, game units
 *   [turn]
 *   upperarm.L = 0 0 12           degrees about X, Y, Z, its children with it
 *   [options]
 *   keep  = on                    KEEP PROPORTIONS (off: FIT TO THE FIGHTER)
 *   scale = 1.02
 *
 * A bone the map does not name is still known by its name, or follows its
 * parent. Lines for bones the file does not have are left out and counted,
 * so one map serves a game's costumes. An exact name goes before a pattern
 * and a later line over an earlier one. [move] and [turn] change the
 * fighter's joints, which an online fight puts back (skin_mats.c
 * port_skin_bones_online); so does keep = on. */

export function parseBoneMap(text) {
    const out = { bones: [], move: new Map(), turn: new Map(), options: {}, errors: [] };
    let sec = 'bones';
    String(text).replace(/^\uFEFF/, '').split(/\r?\n/).forEach((raw, k) => {
        const line = raw.trim();
        if (!line || line.startsWith('#') || line.startsWith(';')) return;
        const bad = why => out.errors.push('line ' + (k + 1) + ': ' + why);
        const h = /^\[(\w+)\]$/.exec(line);
        if (h) {
            sec = h[1].toLowerCase();
            if (!['bones', 'move', 'turn', 'options'].includes(sec)) bad('unknown section [' + h[1] + ']');
            return;
        }
        /* the last '=': a bone's name may hold one */
        const at = line.lastIndexOf('=');
        const key = at < 0 ? '' : line.slice(0, at).trim(), val = at < 0 ? '' : line.slice(at + 1).trim();
        if (!key || !val) return bad('expected "name = value"');
        if (sec === 'bones') {
            const m = /^(\S+)(?:\s+(follow))?$/i.exec(val);
            if (!m) return bad('expected a fighter bone, then "follow" or nothing');
            out.bones.push({ from: key, to: m[1], follow: !!m[2], line: k + 1 });
        } else if (sec === 'move' || sec === 'turn') {
            const v = val.split(/[\s,]+/).map(Number);
            if (v.length !== 3 || !v.every(Number.isFinite)) return bad('expected three numbers');
            out[sec].set(key, v);
        } else if (sec === 'options') {
            const o = key.toLowerCase();
            if (o === 'keep' && /^(on|off)$/i.test(val)) out.options.keep = /^on$/i.test(val);
            else if (o === 'scale' && Number(val) > 0 && Number.isFinite(Number(val))) out.options.scale = Number(val);
            else bad('unknown option or value "' + key + ' = ' + val + '"');
        }
    });
    return out;
}

/* the map beside a model, the folder's under the model's own; null when
 * there is neither. beside: { name: bytes } (main.js besideModel) */
export function boneMapBeside(name, beside) {
    const stem = String(name).replace(/\.\w+$/, '').toLowerCase();
    const get = want => {
        const hit = Object.entries(beside || {}).find(([n]) => n.toLowerCase() === want);
        if (!hit) return null;
        const m = parseBoneMap(new TextDecoder().decode(hit[1]));
        m.errors = m.errors.map(e => hit[0] + ' ' + e);
        return m;
    };
    const all = get('skeleton.bones.txt'), own = get(stem + '.bones.txt');
    if (!all || !own) return own || all;
    return {
        bones: [...all.bones, ...own.bones],
        move: new Map([...all.move, ...own.move]), turn: new Map([...all.turn, ...own.turn]),
        options: { ...all.options, ...own.options }, errors: [...all.errors, ...own.errors],
    };
}

const isPattern = s => s.includes('*');
const pattern = s => new RegExp('^' + s.split('*').map(x => x.replace(/[.+?^${}()|[\]\\]/g, '\\$&')).join('.*') + '$', 'i');

/* The map on a file's bones and a fighter's:
 *   at      per file bone: { g, follow }, { none: true } or undefined (not named)
 *   move, turn   { fighter bone index: [x, y, z] } (buildSkin o.joints, o.turns)
 *   notes   what could not be used, to show
 *   unused  how many [bones] lines name no bone of this file */
export function resolveBoneMap(map, fileNames, fighterNames) {
    const gOf = new Map(fighterNames.map((n, i) => [n.toLowerCase(), i]));
    const at = new Array(fileNames.length).fill(undefined), notes = [...map.errors];
    let unused = 0;
    const lines = [...map.bones.filter(l => isPattern(l.from)), ...map.bones.filter(l => !isPattern(l.from))];
    for (const l of lines) {
        const g = l.to === '-' ? -1 : gOf.get(l.to.toLowerCase());
        if (g === undefined) { notes.push('"' + l.from + '": the fighter has no bone "' + l.to + '"'); continue; }
        const re = isPattern(l.from) ? pattern(l.from) : null, want = l.from.toLowerCase();
        let hit = false;
        fileNames.forEach((n, i) => {
            if (re ? !re.test(n) : String(n).toLowerCase() !== want) return;
            hit = true;
            at[i] = g < 0 ? { none: true } : { g, follow: l.follow };
        });
        if (!hit) unused++;
    }
    const joints = m => {
        const o = {};
        for (const [n, v] of m) {
            const g = gOf.get(n.toLowerCase());
            if (g === undefined) notes.push('the fighter has no bone "' + n + '"');
            else o[g] = v;
        }
        return o;
    };
    return { at, move: joints(map.move), turn: joints(map.turn), notes, unused };
}
