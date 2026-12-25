/* HD MODELS: what hangs on a model from Mortal Kombat X -- cloth, tails of
 * hair, scarves, dreadlocks. That game leaves them to Havok Cloth, and its
 * package has each one as it was set up: *_CLOTH, a Havok packfile (2014.1)
 * with a mesh of its own (fixed points, a radius and a stiffness each, the
 * bones it is worn on), the body's capsules it hits, and the bones it moves.
 * All of that goes, as it is, to
 *
 *   <skin>.cloth (runtime/hd_cloth.c), a place always from its bone:
 *       cloth <gravity> <damping> <friction> <link stiffness>
 *       v <fixed> <radius> <bend> <n> { <bone> <weight> <x> <y> <z> }
 *       t <a> <b> <c>
 *       c <bone> <x y z> <x y z> <radius> <radius> <n> { <point> }    whom it hits
 *       b <bone>                                                     moved by it
 *
 * What its setup does not name is told from its place and value. The step
 * itself is this port's. No window in here. */
import { properties } from './mkxpkg.js';

/* a packfile's objects: class and place, and what every pointer goes to */
function packfile(d) {
    const v = new DataView(d.buffer, d.byteOffset, d.byteLength), u = o => v.getUint32(o, true);
    if (u(0) !== 0x57e0e057 || d[16] !== 8 || d[17] !== 1) return null;
    const head = 64 + Math.max(0, v.getInt16(62, true)), n = u(20), sec = i => Array.from({ length: 7 }, (_, j) => u(head + i * 64 + 20 + j * 4));
    const names = sec(0)[0], [a, lf, gf, vf, ex] = sec(n - 1), to = new Map(), is = new Map();
    const str = o => { let e = o; while (d[e]) e++; return String.fromCharCode(...d.subarray(o, e)); };
    for (let o = a + lf; o + 8 <= a + gf; o += 8) if (u(o) !== 0xffffffff) to.set(u(o), u(o + 4));
    for (let o = a + gf; o + 12 <= a + vf; o += 12) if (u(o) !== 0xffffffff) to.set(u(o), u(o + 8));
    for (let o = a + vf; o + 12 <= a + ex; o += 12) if (u(o) !== 0xffffffff) is.set(u(o), str(names + u(o + 8)));
    const h = {
        is, to, all: c => [...is.keys()].filter(k => is.get(k) === c),
        u: o => u(a + o), u16: o => v.getUint16(a + o, true), u8: o => d[a + o], f: o => v.getFloat32(a + o, true),
        text: o => (to.has(o) ? str(a + to.get(o)) : ''),
        list: o => ({ at: to.get(o), n: u(a + o + 8) }),
    };
    return h;
}

const three = (h, o) => [h.f(o), h.f(o + 4), h.f(o + 8)];
/* its metres, z up, to the model's centimetres, y up */
const model = p => [p[0] * 100, p[2] * 100, p[1] * 100];

/* one *_CLOTH's simulations */
export function readCloth(bytes) {
    let i = 0;
    while (i + 4 < bytes.length && !(bytes[i] === 0x57 && bytes[i + 1] === 0xe0 && bytes[i + 2] === 0xe0 && bytes[i + 3] === 0x57)) i++;
    const h = i + 64 < bytes.length ? packfile(bytes.slice(i)) : null;
    if (!h) return [];
    const nodes = h.all('hkxNode'), links = h.all('hclStandardLinkSetupObject')[0], moves = h.all('hclMeshBoneDeformSetupObject')[0];
    const out = [];
    for (const s of h.all('hclSimClothSetupObject')) {
        const mesh0 = h.to.get(h.to.get(s + 24) + 24), named = h.text(mesh0 + 24);
        const node = nodes.find(n => h.text(n + 32) === named), bind = node === undefined ? undefined : h.to.get(node + 40);
        if (h.is.get(bind) !== 'hkxSkinBinding') continue;
        const mesh = h.to.get(bind + 16), sections = h.list(mesh + 16), part = h.to.get(sections.at), vb = h.to.get(part + 16), n = h.u(vb + 96);
        const pos = h.to.get(vb + 16), wide = h.u(vb + 100), bi = h.list(vb + 64), wi = h.list(vb + 80);
        if (sections.n !== 1 || bi.n !== n * 4 || wi.n !== n * 4) continue;
        const bones = h.list(bind + 24), bone = k => h.text(bones.at + k * 8);
        const infos = h.list(mesh + 32), chans = h.list(part + 48), chan = new Map();
        for (let k = 0; k < Math.min(infos.n, chans.n); k++) chan.set(h.text(h.to.get(infos.at + k * 8) + 32), h.to.get(chans.at + k * 8));
        const list = (o, read) => { const l = h.list(o + 16); return Array.from({ length: l.n }, (_, k) => read(l.at + k * 4)); };
        const floats = (kind, value, name) => (h.u(kind) === 1 && chan.has(h.text(name)) ? list(chan.get(h.text(name)), h.f) : Array(n).fill(h.f(value)));
        /* 0 all of them, 1 none, 2 the ones named, 3 all but the ones named */
        const points = (kind, name) => {
            const k = h.u(kind), l = k > 1 && chan.has(h.text(name)) ? list(chan.get(h.text(name)), h.u) : [];
            return k === 0 ? null : k === 3 ? Array.from({ length: n }, (_, i) => i).filter(i => !l.includes(i)) : l;
        };
        const radius = floats(s + 112, s + 116, s + 120), fixed = new Set(points(s + 144, s + 152) || []);
        const bends = h.all('hclBendStiffnessSetupObject')[0], bend = bends === undefined ? Array(n).fill(0) : floats(bends + 48, bends + 52, bends + 56);
        const ibs = h.list(part + 24), ib = h.to.get(ibs.at), idx = ibs.n === 1 && h.is.get(ib) === 'hkxIndexBuffer' ? h.list(ib + 24) : null;
        if (!idx) continue;
        const caps = h.list(s + 328);
        out.push({
            name: h.text(s + 16), gravity: h.f(s + 56) * 100, damping: h.f(s + 64), friction: h.f(s + 132), stiff: links === undefined ? 1 : h.f(links + 76),
            verts: Array.from({ length: n }, (_, k) => ({
                p: model(three(h, pos + k * wide)), fixed: fixed.has(k), radius: radius[k] * 100, bend: bend[k],
                on: [0, 1, 2, 3].map(j => [bone(h.u16(bi.at + (k * 4 + j) * 2)), h.u8(wi.at + k * 4 + j) / 255]).filter(x => x[1] > 0),
            })),
            tris: Array.from({ length: Math.floor(idx.n / 3) }, (_, k) => [0, 1, 2].map(j => h.u16(idx.at + (k * 3 + j) * 2))),
            caps: Array.from({ length: caps.n }, (_, k) => {
                const o = caps.at + k * 40, c = h.to.get(o), shape = h.to.get(c + 136), kind = h.is.get(shape), put = p => {
                    const x = three(h, c + 32), y = three(h, c + 48), z = three(h, c + 64), t = three(h, c + 80);
                    return model([0, 1, 2].map(j => p[0] * x[j] + p[1] * y[j] + p[2] * z[j] + t[j]));
                };
                if (!/CapsuleShape$/.test(kind || '')) return null;
                const taper = /Tapered/.test(kind);
                return { bone: h.text(c + 16).replace(/^(DUPLICATE\d+_)*Collidable_/i, ''), a: put(three(h, shape + 32)), b: put(three(h, shape + 48)),
                    ra: h.f(shape + (taper ? 144 : 80)) * 100, rb: h.f(shape + (taper ? 148 : 80)) * 100, whom: points(o + 8, o + 16) };
            }).filter(Boolean),
            moves: moves === undefined ? [] : Array.from({ length: h.list(moves + 56).n }, (_, k) => h.text(h.to.get(moves + 56) + k * 8)),
        });
    }
    return out;
}

/* the ones a package's mesh wears: { name: simulations } */
export async function clothsOf(p) {
    const worn = {};
    for (const e of p.exports.filter(x => x.type === 'MKMeshClothDescriptor')) {
        const d = await p.bytes(e.at, e.size), q = properties(p, d).props.ClothSetupData;
        const c = q && p.exports[new DataView(d.buffer, d.byteOffset).getInt32(q.at, true) - 1];
        if (c && c.type === 'ClothAsset' && !worn[c.name]) worn[c.name] = readCloth(await p.bytes(c.at, c.size));
    }
    return worn;
}

/* unit: mesh units a centimetre; still: those that stay as they are animated */
export function clothText(mdl, cloths, unit, still = null) {
    const at = new Map(mdl.bones.map((b, i) => [b.name.toLowerCase(), i])), id = n => at.get(n.toLowerCase());
    const fix = x => +x.toFixed(4), lines = [];
    const from = (i, p) => {                    /* a place from a bone at rest */
        const m = mdl.bones[i].rest, d = [p[0] - m[12], p[1] - m[13], p[2] - m[14]];
        return [0, 4, 8].map(k => fix((d[0] * m[k] + d[1] * m[k + 1] + d[2] * m[k + 2]) * unit));
    };
    for (const [name, sims] of Object.entries(cloths)) {
        if (still && still.test(name)) continue;
        /* one of its simulations: others are for a move or an ending */
        for (const s of [sims.find(x => /normal/i.test(x.name)) || sims[0]].filter(Boolean)) {
            const moved = s.moves.map(id).filter(i => i !== undefined);
            if (!moved.length || !s.verts.some(v => v.fixed) || s.verts.some(v => v.on.some(x => id(x[0]) === undefined))) continue;
            lines.push(`# ${name}`, ['cloth', fix(s.gravity * unit), fix(s.damping), fix(s.friction), fix(s.stiff)].join(' '));
            for (const v of s.verts) lines.push(['v', +v.fixed, fix(v.radius * unit), fix(v.bend), v.on.length, ...v.on.flatMap(([b, w]) => [id(b), fix(w), ...from(id(b), v.p)])].join(' '));
            for (const t of s.tris) lines.push(['t', ...t].join(' '));
            for (const c of s.caps) {
                const b = id(c.bone), whom = c.whom || s.verts.map((_, i) => i);
                if (b !== undefined && whom.length) lines.push(['c', b, ...from(b, c.a), ...from(b, c.b), fix(c.ra * unit), fix(c.rb * unit), whom.length, ...whom].join(' '));
            }
            for (const b of moved) lines.push(`b ${b}`);
        }
    }
    return lines.length ? ['# HD MODELS: what hangs (hdcloth.js)', ...lines, ''].join('\n') : null;
}
