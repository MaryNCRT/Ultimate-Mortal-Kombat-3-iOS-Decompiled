/* PSK or PSKX to GLB, with its skeleton and weights, to look at in Blender or
 * any viewer:  node tools/hdmodels/psk2glb.mjs <model.psk> <out.glb>
 * The colour pictures are taken from beside the file when they are PNG
 * (<material>.mat says which, else the material's own name).  Reads with the
 * launcher's reader, so what is seen here is what REPLACE MODEL gets.  At most
 * the four strongest weights of a point are kept, which is all glTF needs. */
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

const here = path.dirname(fileURLToPath(import.meta.url));
const { readPsk, matDiffuse } = await import(pathToFileURL(path.join(here, '../../launcher/app/ui/src/lib/mods/psk.js')).href);

export function pskToGlb(p, pictures = {}) {
    const parts = [], views = [], accessors = [];
    let len = 0;
    const view = u8 => {
        const pad = (4 - (u8.length & 3)) & 3;
        views.push({ buffer: 0, byteOffset: len, byteLength: u8.length });
        parts.push(Buffer.from(u8.buffer, u8.byteOffset, u8.length), Buffer.alloc(pad));
        len += u8.length + pad;
        return views.length - 1;
    };
    const acc = (arr, type, componentType, n, extra = {}) => {
        accessors.push({ bufferView: view(new Uint8Array(arr.buffer)), componentType, count: arr.length / n, type, ...extra });
        return accessors.length - 1;
    };
    /* the file's normals, or smooth ones by area, over the points: a file without normals
     * splits its points where an edge is hard */
    const nrm = p.nrm || new Float64Array(p.pos.length);
    for (let t = 0; !p.nrm && t < p.tm.length; t++) {
        const [a, b, c] = [0, 1, 2].map(k => p.tv[t * 3 + k] * 3);
        const e = [0, 1, 2].map(k => p.pos[b + k] - p.pos[a + k]), g = [0, 1, 2].map(k => p.pos[c + k] - p.pos[a + k]);
        const n = [e[1] * g[2] - e[2] * g[1], e[2] * g[0] - e[0] * g[2], e[0] * g[1] - e[1] * g[0]];
        for (const v of [a, b, c]) for (let k = 0; k < 3; k++) nrm[v + k] += n[k];
    }
    const images = [], textures = [];
    const materials = p.materials.map(name => {
        const m = { name, doubleSided: true, pbrMetallicRoughness: { metallicFactor: 0, roughnessFactor: 0.9 } };
        if (pictures[name]) {
            images.push({ mimeType: 'image/png', bufferView: view(pictures[name]) });
            textures.push({ source: images.length - 1 });
            m.pbrMetallicRoughness.baseColorTexture = { index: textures.length - 1 };
        }
        return m;
    });
    const primitives = [];
    for (let mi = 0; mi < p.materials.length; mi++) {
        const seen = new Map(), P = [], N = [], T = [], J = [], W = [], I = [];
        for (let c = 0; c < p.tv.length; c++) {
            if (p.tm[Math.floor(c / 3)] !== mi) continue;
            const v = p.tv[c], u = p.tuv[c * 2], w = p.tuv[c * 2 + 1], key = v + '/' + u + '/' + w;
            if (!seen.has(key)) {
                seen.set(key, seen.size);
                const l = Math.hypot(nrm[v * 3], nrm[v * 3 + 1], nrm[v * 3 + 2]);
                for (let k = 0; k < 3; k++) { P.push(p.pos[v * 3 + k]); N.push(l ? nrm[v * 3 + k] / l : k === 1 ? 1 : 0); }
                T.push(u, w);
                if (p.inf) {
                    const q = [...p.inf[v]].sort((a, b) => b[1] - a[1]).slice(0, 4), s = q.reduce((a, x) => a + x[1], 0) || 1;
                    for (let k = 0; k < 4; k++) { J.push(q[k] ? q[k][0] : 0); W.push(q[k] ? q[k][1] / s : !q.length && !k ? 1 : 0); }
                }
            }
            I.push(seen.get(key));
        }
        if (!I.length) continue;
        const box = f => [0, 1, 2].map(k => { let m = P[k]; for (let i = k; i < P.length; i += 3) m = f(m, P[i]); return Math.fround(m); });
        const attributes = { POSITION: acc(Float32Array.from(P), 'VEC3', 5126, 3, { min: box(Math.min), max: box(Math.max) }),
            NORMAL: acc(Float32Array.from(N), 'VEC3', 5126, 3), TEXCOORD_0: acc(Float32Array.from(T), 'VEC2', 5126, 2) };
        if (p.inf) {
            attributes.JOINTS_0 = acc(Uint16Array.from(J), 'VEC4', 5123, 4);
            attributes.WEIGHTS_0 = acc(Float32Array.from(W), 'VEC4', 5126, 4);
        }
        primitives.push({ attributes, indices: acc(Uint32Array.from(I), 'SCALAR', 5125, 1), material: mi });
    }
    /* the inverse of a turn and a place */
    const inv = m => {
        const o = [m[0], m[4], m[8], 0, m[1], m[5], m[9], 0, m[2], m[6], m[10], 0];
        return [...o, ...[0, 1, 2].map(r => -(o[r] * m[12] + o[4 + r] * m[13] + o[8 + r] * m[14])), 1];
    };
    const mul = (a, b) => Array.from({ length: 16 }, (_, i) => [0, 1, 2, 3].reduce((s, k) => s + a[k * 4 + i % 4] * b[(i >> 2) * 4 + k], 0));
    const nodes = p.bones.map(b => ({ name: b.name, matrix: b.parent < 0 ? b.rest : mul(inv(p.bones[b.parent].rest), b.rest) }));
    p.bones.forEach((b, i) => { if (b.parent >= 0) (nodes[b.parent].children ??= []).push(i); });
    const skinned = p.inf && p.bones.length;
    nodes.push({ name: 'mesh', mesh: 0, ...(skinned ? { skin: 0 } : {}) });
    /* Unreal's units taken as centimetres, glTF's are metres */
    nodes.push({ name: 'model', scale: [0.01, 0.01, 0.01], children: [...(p.bones.length ? [0] : []), p.bones.length] });
    const json = { asset: { version: '2.0', generator: 'umk3 psk2glb' }, scene: 0, scenes: [{ nodes: [nodes.length - 1] }], nodes,
        meshes: [{ primitives }], materials,
        ...(skinned ? { skins: [{ joints: p.bones.map((_, i) => i), skeleton: 0,
            inverseBindMatrices: acc(Float32Array.from(p.bones.flatMap(b => inv(b.rest))), 'MAT4', 5126, 16) }] } : {}),
        ...(images.length ? { images, textures } : {}), accessors, bufferViews: views, buffers: [{ byteLength: len }] };
    let j = Buffer.from(JSON.stringify(json));
    j = Buffer.concat([j, Buffer.alloc((4 - (j.length & 3)) & 3, 32)]);
    const head = Buffer.alloc(20), mid = Buffer.alloc(8);
    head.writeUInt32LE(0x46546c67, 0); head.writeUInt32LE(2, 4); head.writeUInt32LE(28 + j.length + len, 8);
    head.writeUInt32LE(j.length, 12); head.writeUInt32LE(0x4e4f534a, 16);
    mid.writeUInt32LE(len, 0); mid.writeUInt32LE(0x004e4942, 4);
    return Buffer.concat([head, j, mid, ...parts]);
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
    const [src, out] = process.argv.slice(2);
    if (!src || !out) { console.error('node tools/hdmodels/psk2glb.mjs <model.psk> <out.glb>'); process.exit(2); }
    const p = readPsk(fs.readFileSync(src)), dir = path.dirname(src), pictures = {};
    for (const name of p.materials) {
        let pic = name;
        try { pic = matDiffuse(fs.readFileSync(path.join(dir, name + '.mat'), 'utf8')) || name; } catch { /* no .mat */ }
        try { pictures[name] = new Uint8Array(fs.readFileSync(path.join(dir, pic + '.png'))); } catch { console.log('no picture beside it:', pic + '.png'); }
    }
    fs.writeFileSync(out, pskToGlb(p, pictures), { flag: 'wx' });
    console.log(`${p.pos.length / 3} points, ${p.tm.length} triangles, ${p.bones.length} bones, ${p.materials.length} materials -> ${out}`);
}
