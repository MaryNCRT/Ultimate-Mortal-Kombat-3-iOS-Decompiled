/* The select screen's portraits (FrontEnd.c, the MKX rows; Mary,
 * 2026-12-18): each fighter's own model, made here once rather than drawn
 * by the game every frame -- head and shoulders, seen from the front, in the
 * first frame of his fight stance, on a background of its own, as Mortal
 * Kombat X's select screen shows them. One a fighter in his own clothes,
 * "aditional textures/portraits/<ID>.png", and one an outfit (a type=skin
 * mod, or one carried inside a mod), "<CHARACTER>@<its folder>.png", where
 * the game's cs_portrait finds them. Like the stage pictures
 * (stagepics.js): once each; a picture already there is kept, and
 * main.js makes the launcher's older renders again when PORTRAIT_VERSION
 * changes. */
import * as THREE from 'three';
import { api } from '../platform.js';
import { src, ms, loadCatalog, refreshMods } from './store.svelte.js';
import { loadFighter, fighterDesc, textureFile, isPng, attachVerts } from './assets.js';
import { decodePvr } from './formats.js';
import { framePose } from './rig.js';

const SIZE = 256;

/* the name the game looks for: an outfit's folder, its last part */
export const portraitName = (id, folder) =>
    folder ? id + '@' + String(folder).split(/[\\/]/).pop().replace(/[^A-Za-z0-9_-]/g, '_') : id;

let running = null, again = false;
export function fighterPortraits() {
    if (running) { again = true; return running; }
    running = make().catch(e => console.warn('portraits:', e)).finally(() => {
        running = null;
        if (again) { again = false; fighterPortraits(); }
    });
    return running;
}

async function make() {
    if (!api || !api.portraitList) return;
    await loadCatalog();
    if (!ms.cat || ms.noGame) return;
    if (!ms.list || !ms.list.length) await refreshMods();
    /* the mods on, in their order: a pack switched on or off makes them
     * again, in its textures (Mary: "de acuerdo al skin ... o pack") */
    const sig = (ms.list || []).filter(m => m.on).map(m => m.folder).join('|');
    const have = new Set((await api.portraitList(sig)).map(s => s.toUpperCase()));
    const byId = new Map(ms.cat.characters.map(c => [c.id, c]));

    /* what to make: every fighter, Rain (Scorpion's model in his sheets,
     * docs/research/RAIN.md), then every outfit */
    const todo = [];
    for (const ch of ms.cat.characters)
        if (ch.id !== 'DUMMY') todo.push({ name: ch.id, ch, layer: '*' });
    if (byId.has('SCORPION')) todo.push({ name: 'RAIN', ch: byId.get('SCORPION'), layer: '*', variant: 'RAIN_DIFFUSE' });
    for (const m of [...(ms.list || []), ...(ms.skins || [])]) {
        const id = m.skin && String(m.skin.character || '').toUpperCase();
        if (id && byId.has(id)) todo.push({ name: portraitName(id, m.folder), ch: byId.get(id), layer: m.folder });
    }
    /* and each in his other colours, <NAME>_C2 .. _C6 (Mary: the picture
     * changes with the COLOR picked; runtime/palettes.c writes 3 .. 6); an
     * outfit in as many as it has */
    for (const t of todo.splice(0)) {
        todo.push(t);
        const m = [...(ms.list || []), ...(ms.skins || [])].find(x => x.folder === t.layer);
        const n = m && m.skin ? Math.min(6, +m.skin.colors || 2) : 6;
        for (let k = 2; k <= n; k++) todo.push(Object.assign({}, t, { name: t.name + '_C' + k, pal: k }));
    }
    const left = todo.filter(t => !have.has(t.name.toUpperCase()));
    if (!left.length) return;

    const canvas = new OffscreenCanvas(SIZE, SIZE);
    const renderer = new THREE.WebGLRenderer({ canvas, antialias: true, alpha: true, preserveDrawingBuffer: true });
    renderer.setSize(SIZE, SIZE, false);
    renderer.setClearColor(0x000000, 0);
    renderer.outputColorSpace = THREE.SRGBColorSpace;
    const out = new OffscreenCanvas(SIZE, SIZE);
    const loaded = new Map();
    try {
        for (const t of left) {
            try {
                const png = await one(renderer, canvas, out, t, loaded);
                if (png) {
                    await api.portraitPut(t.name + '_T', await towerSheet(out), sig);
                    await api.portraitPut(t.name, png, sig);
                }
            } catch (e) {
                console.warn('portrait', t.name, e);
            }
        }
    } finally {
        renderer.dispose();
    }
}

/* the files as the game sees them with this outfit on (lib/mods.js resRead) */
const layered = layer => ({ get files() { return src.files; }, read: rel => src.read(rel, layer) });

async function one(renderer, canvas, out, t, loaded) {
    const from = layered(t.layer);
    const which = t.layer + '|' + t.ch.id;
    if (!loaded.has(which)) loaded.set(which, loadFighter(from, t.ch));
    const f = await loaded.get(which);
    /* the colour: <base>N of his sheet; none in the game, no picture */
    let variant = t.variant || f.variants[0];
    if (t.pal > 1) {
        if (!/_DIFFUSE$/i.test(variant)) return null;
        variant += t.pal;
        if (!textureFile(from.files, variant) && !(await from.read(variant + '.png')) && !(await from.read(variant + '.pvr')))
            return null;
    }
    /* the first frame of his stance: the select screen's fight pose */
    const clip = f.clips.find(c => /STANCE$/i.test(c.name)) || f.clips.find(c => /STANCE/i.test(c.name));
    const frame = clip ? clip.from : 0;
    const desc = fighterDesc(f, { rest: 'bind', frame, parts: true, variant });
    const pose = framePose(f.rig, frame);

    /* what rides his bones in that frame: Kung Lao's hat (assets.js) */
    for (const a of f.attach || []) {
        const v = attachVerts(a, frame, pose);
        if (v) {
            desc.materials.push({ stem: a.texture ? a.texture.replace(/\.\w+$/, '') : null });
            desc.meshes.push({ pos: v, uv: a.uv, faces: a.faces, material: desc.materials.length - 1 });
        }
    }

    const scene = new THREE.Scene();
    const used = [];
    for (const m of desc.meshes) {
        const g = new THREE.BufferGeometry();
        g.setAttribute('position', new THREE.BufferAttribute(Float32Array.from(m.pos), 3));
        g.setAttribute('uv', new THREE.BufferAttribute(Float32Array.from(m.uv), 2));
        g.setIndex(new THREE.BufferAttribute(Uint32Array.from(m.faces), 1));
        g.computeVertexNormals();
        const map = await texture(from, desc.materials[m.material].stem);
        if (map) used.push(map);
        scene.add(new THREE.Mesh(g, new THREE.MeshLambertMaterial({ map, color: map ? 0xffffff : 0x9a96c8, side: THREE.DoubleSide, alphaTest: 0.35 })));
    }
    /* the light: soft all round, a key from the front, above and to his
     * right, a cool rim from behind */
    const lit = (PER[t.name] || PER[t.ch.id] || {}).light || 1;
    scene.add(new THREE.AmbientLight(0xffffff, 1.5 * lit));
    const key = new THREE.DirectionalLight(0xfff4e8, 2.2 * lit);
    const rim = new THREE.DirectionalLight(0x9ab8ff, 1.2 * lit);
    scene.add(key, key.target, rim, rim.target);

    /* where he is, in the frame's pose: his head and shoulders (a rig
     * without names, Motaro's, names its own in PER) */
    const own = Object.assign({}, TUNE, PER[t.name] || PER[t.ch.id] || {});
    const at = name => { const i = f.names.indexOf(name); return i >= 0 ? new THREE.Vector3(...pose[i].T) : null; };
    const head = at(own.head) || top(desc);
    const L = at(own.l), R = at(own.r);
    const up = new THREE.Vector3(0, 1, 0);
    /* the way he faces: his chest's front, square to his shoulders, then
     * turned by his own amount so the face looks out of the picture */
    const fwd = L && R ? new THREE.Vector3().subVectors(L, R).cross(up) : new THREE.Vector3(0, 0, 1);
    fwd.y = 0;
    if (fwd.lengthSq() < 1e-6) fwd.set(0, 0, 1);
    fwd.normalize();
    if (own.turn) fwd.applyAxisAngle(up, THREE.MathUtils.degToRad(own.turn));
    /* the frame: the top of his head near the top, his shoulders low down,
     * from the mesh itself (helmets, hair, Kung Lao's hat in) */
    const span = L && R ? L.distanceTo(R) : 30;
    const shoulderY = L && R ? (L.y + R.y) / 2 : head.y - span * 0.5;
    let topY = head.y;
    for (const m of desc.meshes)
        for (let i = 0; i < m.pos.length; i += 3) {
            const dx = m.pos[i] - head.x, dz = m.pos[i + 2] - head.z;
            if (dx * dx + dz * dz < span * span * 0.5 && m.pos[i + 1] > topY) topY = m.pos[i + 1];
        }
    const hv = Math.max(topY - shoulderY, span * 0.4) / own.fill;
    const target = new THREE.Vector3(head.x, topY - hv * (0.5 - own.margin), head.z);
    target.addScaledVector(new THREE.Vector3().crossVectors(up, fwd).normalize(), hv * own.dx);
    const camera = new THREE.PerspectiveCamera(TUNE.fov, 1, hv * 0.05, hv * 100);
    const dist = hv * 0.5 / Math.tan(THREE.MathUtils.degToRad(TUNE.fov / 2));
    camera.position.copy(target).addScaledVector(fwd, dist);
    camera.lookAt(target);
    const side = new THREE.Vector3().crossVectors(up, fwd).normalize();
    key.position.copy(target).addScaledVector(fwd, dist).addScaledVector(up, dist * 0.8).addScaledVector(side, -dist * 0.6);
    key.target.position.copy(target);
    rim.position.copy(target).addScaledVector(fwd, -dist).addScaledVector(up, dist * 0.5).addScaledVector(side, dist);
    rim.target.position.copy(target);

    renderer.render(scene, camera);
    for (const g of scene.children) if (g.geometry) { g.geometry.dispose(); g.material.dispose(); }
    for (const m of used) m.dispose();

    /* the background behind him, then him */
    const g = out.getContext('2d');
    background(g);
    g.drawImage(canvas, 0, 0);
    return new Uint8Array(await (await out.convertToBlob({ type: 'image/png' })).arrayBuffer());
}

/* The ARCADE towers' and the TAG TEAM's faces (FrontEnd.c PortFace): the
 * game's portrait sheets keep the face in the top left 48 x 59 of 64 (the
 * towers' brick meshes map that part), so the picture is cut to that shape
 * from its middle and put there. */
async function towerSheet(out) {
    const c = new OffscreenCanvas(SIZE, SIZE), g = c.getContext('2d');
    const w = SIZE * 48 / 59;
    g.imageSmoothingQuality = 'high';
    g.drawImage(out, (SIZE - w) / 2, 0, w, SIZE, 0, 0, SIZE * 0.75, SIZE * 59 / 64);
    return new Uint8Array(await (await c.convertToBlob({ type: 'image/png' })).arrayBuffer());
}

/* the framing; UMK3_PORTRAIT in the launcher's environment does not reach
 * here, so it is tuned in the code */
/* fill: the part from the top of his head to his shoulders, of the
 * height; margin: the room over his head */
const TUNE = { fov: 25, fill: 0.5, margin: 0.1, turn: 0, dx: 0, head: 'head', l: 'upperarm.L', r: 'upperarm.R' };
/* Each fighter's own (Mary: "mejora cada uno individualmente"): turn,
 * degrees about his up; dx, the picture moved sideways, of its height;
 * light, the lamps brighter; head, l, r, the bones where the rig has no
 * names. Sindel's picture is hers, kept as it was. */
const PER = {
    MOTARO: { head: 'bone_09', l: 'bone_11', r: 'bone_19', fill: 0.45 },
    KUNGLAO: { turn: 55, fill: 0.3, margin: 0.05 },
    OLDSMOKE: { turn: 50 },
    KANO: { turn: 45 },
    ERMAC: { turn: 55 },
    OLDSUBZERO: { turn: 55 },
    SONYA: { turn: 45 },
    JAX: { turn: 35 },
    NOOBSAIBOT: { turn: 50, light: 4 },
    SHANGTSUNG: { turn: 50 },
};

/* Mortal Kombat X's cells: a dark stone grey, lit from the middle, darker
 * to the edges and the foot */
function background(g) {
    const s = SIZE;
    const r = g.createRadialGradient(s * 0.5, s * 0.42, s * 0.05, s * 0.5, s * 0.5, s * 0.75);
    r.addColorStop(0, '#5d5f66');
    r.addColorStop(0.55, '#2c2e33');
    r.addColorStop(1, '#0b0b0d');
    g.fillStyle = r;
    g.fillRect(0, 0, s, s);
    const v = g.createLinearGradient(0, s * 0.6, 0, s);
    v.addColorStop(0, 'rgba(0,0,0,0)');
    v.addColorStop(1, 'rgba(0,0,0,0.55)');
    g.fillStyle = v;
    g.fillRect(0, 0, s, s);
}

function top(desc) {
    const v = new THREE.Vector3(0, -Infinity, 0);
    for (const m of desc.meshes)
        for (let i = 0; i < m.pos.length; i += 3)
            if (m.pos[i + 1] > v.y) v.set(m.pos[i], m.pos[i + 1], m.pos[i + 2]);
    return v;
}

/* a texture by name, the way the game finds it (as the viewer's) */
async function texture(from, stem) {
    if (!stem) return null;
    const file = textureFile(from.files, stem);
    const b = file ? await from.read(file) : (await from.read(stem + '.png')) || (await from.read(stem + '.pvr'));
    if (!b) return null;
    let t;
    if (!isPng(b)) {
        const img = decodePvr(b);
        if (!img) return null;
        t = new THREE.DataTexture(img.rgba, img.width, img.height, THREE.RGBAFormat);
    } else {
        const bmp = await createImageBitmap(new Blob([b]), { imageOrientation: 'none' });
        t = new THREE.Texture(bmp);
    }
    t.flipY = false;
    t.colorSpace = THREE.SRGBColorSpace;
    t.wrapS = t.wrapT = THREE.RepeatWrapping;
    t.magFilter = THREE.LinearFilter;
    t.needsUpdate = true;
    return t;
}
