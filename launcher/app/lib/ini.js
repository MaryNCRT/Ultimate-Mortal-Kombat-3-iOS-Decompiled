/* umk3.ini reader/writer -- byte-for-byte the same format launcher.c wrote
 * and runtime/game_main.c reads:
 *
 *     width=960      height=640      fullscreen=0   borderless=0
 *     hide_controls=1   (no on-screen stick and buttons)
 *     vsync=1           (0: frames presented without waiting for the refresh)
 *     low_latency=1     (0: the driver may queue frames ahead of the screen)
 *     smooth_anims=1    (fighters' animation frames blended, drawing only)
 *     smooth_models=1   (fighters smoothed: Blender's weld + Catmull-Clark, level 1 or 2)
 *     sharp_edge_angle=80  sharp_edge_strength=100   (the smoothing keeps an edge
 *       whose faces turn by more than the angle, by that percent of a crease;
 *       src/thirdparty/blender/umk3_subsurf.h)
 *     rt_shadows=1      (ENHANCED LIGHTING: real-time shadows and texture relief, experimental: a shadow map from a
 *       light over the stage, Vulkan and Direct3D 12; the flattened shadow
 *       under a fighter goes; src/runtime/render/rgl.h)
 *     graphics_preset=original|enhanced|custom   (GRAPHICS QUALITY, what the switches
 *       below match: src/runtime/gfx_preset.c; written, the game reads the switches)
 *     contact_shadows=1  bloom=30  tonemap=1   (CONTACT SHADOWS, with ENHANCED LIGHTING
 *       and AMBIENT OCCLUSION; BLOOM percent and TONEMAP over the fight, the HUD left out)
 *     texture_quality=iphone|ipad|max
 *     arch=x86|x64   (the launcher's own: which game it builds and plays,
 *       umk3-game.exe, 32 bits, or umk3-game64.exe, 64 bits)
 *     ui_size=iphone|ipad   (ipad: the game lays out on 960x640, a smaller HUD)
 *     antialiasing=0|2|4|8|16   aspect=3:2|4:3|16:9|21:9 (3:2 the iPhone's, 4:3 the iPad's;
 *       wider: the fight fills it, the menus stay 3:2)
 *     render_width=1920  render_height=1280   (the 3D resolution; absent =
 *       the window's size)
 *     language=ES    ui=EN           ipa=C:\x\UMK3.ipa
 *     discord=1         (0: no Discord Rich Presence; runtime/discord_presence.h)
 *     essentials=1      (COMPILE installs the MOD HUB's essential mods; 0: not)
 *     debug_keys=1   skip_intro=1   key_up=87 ... key_moves=77   key_special=72
 *     marco=C:\x\picture.png   (the picture behind the bars in fullscreen)
 *     buttons=5|6    key5_p=85 key5_b=79 key5_k=74 key5_r=76
 *       (the layout, and the five-button layout's own keys; its S is
 *        key_special, the six-button layout's keys are key_hp .. key_run)
 *     pad=auto|off|xinput|054c:0ce6   (player one's pad: the first found,
 *       none, an Xbox pad, or one pad by USB vendor:product)
 *     pad_name=DualSense Wireless Controller   (the launcher's own label)
 *     pad_hp=WEST ... pad_moves=SELECT, pad5_p=WEST+NORTH ...   (the pad's
 *       button for each action, PB_* names joined by "+", empty = none)
 *     p2pad= p2pad_name= p2pad_<action>= p2pad5_<x>= p2key_<name>=
 *       p2key5_<x>=   (player two's, for DUELO; same values)
 *
 * The game only reads width/height/render_width/render_height/fullscreen/borderless/
 * language/debug_keys/skip_intro and the
 * key_<name> lines (see runtime/game_main.c:read_config); ui= and ipa= are
 * the launcher's own.  Missing keys keep the defaults, exactly like the C
 * launcher did.  Pure Node, no Electron -- tested in tests/launcher.
 */
'use strict';

const fs = require('fs');
const path = require('path');
const { StringDecoder } = require('string_decoder');

/* The resolutions the launcher offers, index = g_cfg_res in launcher.c.
 * Smallest to largest, by width then height; umk3.ini keeps the width and
 * height, never the index, so the order can change. */
const RES = [
    { w: 480, h: 320 },
    { w: 960, h: 640 },
    { w: 1024, h: 768 },
    { w: 1280, h: 720 },
    { w: 1440, h: 960 },
    { w: 1600, h: 900 },
    { w: 1600, h: 1200 },
    { w: 1920, h: 1080 },
    { w: 1920, h: 1280 },
    { w: 2048, h: 1536 },
    { w: 2400, h: 1600 },
    { w: 2560, h: 1080 },
    { w: 2560, h: 1440 },
    { w: 2880, h: 1920 },
    { w: 3440, h: 1440 },
    { w: 3840, h: 2160 },
    { w: 3840, h: 2560 },
];

/* The languages Info.plist maps (LANGUAGE_TEXT_xx); "" follows Windows. */
const LANGS = [
    { code: '',   name: null },
    { code: 'EN', name: 'English' },
    { code: 'ES', name: 'Español' },
    { code: 'FR', name: 'Français' },
    { code: 'DE', name: 'Deutsch' },
    { code: 'IT', name: 'Italiano' },
    { code: 'KO', name: '한국어' },
    { code: 'ZH', name: '中文' },
];

/* Player 1's keys, in the same order game_main.c binds them by name. */
const KEY_NAMES = [
    'up', 'down', 'left', 'right',
    'hp', 'lp', 'block', 'hk', 'lk', 'run',
    'pause', 'moves', 'special',
    /* debug mode's keys (debug_keys=1): the menu, its info line and pages,
     * the four fight keys and the three front-end screen keys */
    'dbg_menu', 'dbg_info', 'dbg_page_prev', 'dbg_page_next',
    'dbg_ko_p2', 'dbg_ko_p1', 'dbg_win', 'dbg_lose',
    'dbg_scr_prev', 'dbg_scr_next', 'dbg_scr_menu',
];
/* The five-button layout's own keys: punch, block, kick, run. */
const KEY5_NAMES = ['p', 'b', 'k', 'r'];
const KEY5_DEFAULTS = { p: 'U', b: 'O', k: 'J', r: 'L' };
const KEY_DEFAULTS = {
    up: 'W', down: 'S', left: 'A', right: 'D',
    hp: 'U', lp: 'I', block: 'O', hk: 'J', lk: 'K', run: 'L',
    pause: 'P', moves: 'M', special: 'H',
    /* virtual-key codes: F2 F3 Q E, F9..F12, F6 F7 F8 */
    dbg_menu: 113, dbg_info: 114, dbg_page_prev: 81, dbg_page_next: 69,
    dbg_ko_p2: 120, dbg_ko_p1: 121, dbg_win: 122, dbg_lose: 123,
    dbg_scr_prev: 117, dbg_scr_next: 118, dbg_scr_menu: 119,
};

/* The pad's button for each action (pad_<name>= and pad5_<name>=): the
 * game's PB_* names joined by "+" (any one presses it), "" for none.
 * The defaults are the game's own, by position (runtime/game_main.c). */
const PAD_NAMES = ['hp', 'lp', 'block', 'hk', 'lk', 'run', 'special', 'pause', 'moves', 'settings'];
const PAD_DEFAULTS = {
    hp: 'WEST', lp: 'SOUTH', block: 'R1', hk: 'NORTH', lk: 'EAST', run: 'L1+L2',
    special: 'R2', pause: 'START', moves: 'SELECT', settings: 'HOME',
};
/* pad_icons= / p2pad_icons=: the pictures of a player's pad buttons, in the
 * game's menus and here (auto: the pad's own) */
const PAD_ICONS = ['auto', 'xbox', 'ps5', 'ps4', 'nintendo', 'dreamcast'];
const PAD5_NAMES = ['p', 'b', 'k', 'r'];
const PAD5_DEFAULTS = { p: 'WEST+NORTH', b: 'R1', k: 'SOUTH+EAST', r: 'L1+L2' };
const PAD_VALUE = /^([A-Z0-9]+(\+[A-Z0-9]+)*)?$/i;

/* Player two (DUELO, two players on one PC): p2key_<name>= for the moves
 * and the six buttons and S, p2key5_<p|b|k|r>=, p2pad=, p2pad_name=,
 * p2pad_<action>= and p2pad5_<p|b|k|r>= -- the same as player one's. The
 * keys default to the game's second set: arrows and the numeric keypad. */
const P2_KEY_NAMES = ['up', 'down', 'left', 'right',
    'hp', 'lp', 'block', 'hk', 'lk', 'run', 'special'];
const P2_KEY_DEFAULTS = {
    up: 38, down: 40, left: 37, right: 39,
    hp: 103, lp: 104, block: 105, hk: 100, lk: 101, run: 102, special: 96,
};
const P2_KEY5_DEFAULTS = { p: 103, b: 105, k: 100, r: 102 };

/* SHARP EDGES' defaults, as src/thirdparty/blender/umk3_subsurf.h has them
 * (UMK_SHARP_ANGLE_DEFAULT, UMK_SHARP_STRENGTH_DEFAULT) */
const SHARP_ANGLE = 80;
const SHARP_STRENGTH = 100;

function clampInt(v, lo, hi, d) {
    const n = Math.round(Number(v));
    return Number.isFinite(n) ? Math.min(hi, Math.max(lo, n)) : d;
}

function defaultConfig() {
    const keys = {};
    for (const name of KEY_NAMES)
        keys[name] = typeof KEY_DEFAULTS[name] === 'number'
            ? KEY_DEFAULTS[name] : KEY_DEFAULTS[name].charCodeAt(0);
    const keys5 = {};
    for (const name of KEY5_NAMES)
        keys5[name] = KEY5_DEFAULTS[name].charCodeAt(0);
    return {
        res: 1,                      /* 960x640: the window */
        rres: 0,                     /* the 3D resolution: 0 = the window's, else RES[rres - 1] */
        fullscreen: false,
        borderless: false,           /* fullscreen without a border, at the desktop's mode */
        antialiasing: 0,             /* 0, 2, 4, 8 or 16 samples */
        uiSize: 'iphone',            /* ui_size=: iphone (480x320) or ipad (960x640: HUD at 1.75 of 2) */
        arch: process.platform === 'win32' ? 'x86' : 'x64',
        renderer: 'opengl',          /* renderer=: opengl, vulkan or d3d12 (Windows) */
        textureQuality: 'iphone',    /* texture_quality=: iphone (the _LOW sheets), ipad (full sheets) or max (full sheets, PNG first, mipmaps) */
        aspect: '3:2',               /* aspect=: 3:2, 4:3, 16:9 or 21:9 */
        widescreen: false,           /* native: widen the 3D view, no stretch */
        debug: false,
        skipIntro: false,            /* skip_intro=1: no publisher logos */
        discord: true,               /* discord=1: Discord Rich Presence */
        essentials: true,            /* essentials=1: COMPILE adds the essential mods */
        compileShaders: false,       /* compile_shaders=1: PLAY runs --compile-shaders first */
        replays: true,               /* replays=1: the game keeps the last fights (REPLAYS) */
        hideControls: true,          /* hide_controls=1: no on-screen stick and buttons (hidden by default since 0.4.4) */
        cornerButtons: true,         /* corner_buttons=0: no INFO / PAUSE buttons in a fight */
        vsync: true,                 /* vsync=0: no waiting for the screen's refresh */
        lowLatency: true,            /* low_latency=0: frames may queue ahead */
        smoothAnims: false,          /* smooth_anims=1: blend the fighters' frames (drawing only) */
        mkxLight: false,             /* mkx_light=1: lit as Mortal Kombat X (runtime/mkx_light.c) */
        hdModels: false,             /* hd_models=1: the fighters' HD models (lib/hdmodels.js) */
        smoothModels: 0,             /* smooth_models=: 0 off, 1 or 2 the subdivision level */
        sharpAngle: SHARP_ANGLE,     /* sharp_edge_angle=: degrees, 0..180 */
        sharpStrength: SHARP_STRENGTH,   /* sharp_edge_strength=: percent, 0..100 */
        rtShadows: false,            /* rt_shadows=1: ENHANCED LIGHTING (experimental) */
        ao: 2,                       /* ao=: AMBIENT OCCLUSION, 0 off, 1 Crytek SSAO, 2 HBAO, 3 Alchemy AO */
        contactShadows: false,       /* contact_shadows=1: CONTACT SHADOWS */
        bloom: 0,                    /* bloom=: percent, 0..100 */
        tonemap: false,              /* tonemap=1 */
        dlss5: false,                /* dlss5=1: DLSS 5 at the next start (neural_mod.c) */
        noobSaibot: false,           /* noob_saibot=1: Noob Saibot on the select grid (offline only) */
        humanSmokeCell: true,        /* human_smoke_cell=0: Human Smoke the original's secret (Smoke held) */
        xmasHat: 2,                  /* xmas_hat=: the Christmas hat, 0 off, 1 on, 2 on December 24 and 25 */
        komboSlide: true,            /* kombo_slide=0: no push apart mid-kombo (offline only) */
        netLogs: true,               /* net_logs=0: the online sessions' logs are not sent (lib/netlogs.js) */
        language: 0,                 /* "" = follow Windows */
        ui: 'EN',                    /* the launcher's own language */
        ipa: '',
        preset: '',                  /* preset=: the first start's choice, original or enhanced ('' = not asked yet) */
        seenVersion: '',             /* seen_version=: the launcher version whose WHAT'S NEW was shown */
        accountAsked: false,         /* account_asked=1: the first start's ACCOUNT window was shown */
        marco: '',                   /* fullscreen bars picture, optional */
        buttons: 5,                  /* the layout the game starts with (its factory default, Settings[4] = 5) */
        pad: 'auto',                 /* pad=: auto, off, xinput or vvvv:pppp */
        padName: '',                 /* pad_name=: how the launcher showed it */
        padDbgMenu: 'L3+R3',
        padIcons: 'auto',            /* pad_icons=: auto xbox ps5 ps4 nintendo dreamcast */
        monitor: 0,                  /* monitor=: 0 automatic, 1..n */
        gpu: 'auto',                 /* gpu=: auto (the most powerful) or a card's name */
        audioDevice: 'auto',         /* audio_device=: auto (the system's) or a name */
        musicVolume: 100,            /* music_volume=: 0..100, over the game's own */
        sfxVolume: 100,              /* sfx_volume=: 0..100 */
        p2PadIcons: 'auto',          /* p2pad_icons= */         /* pad_dbg_menu=: the pad buttons that open the debug menu */
        keys,
        keys5,
        padKeys: Object.assign({}, PAD_DEFAULTS),
        padKeys5: Object.assign({}, PAD5_DEFAULTS),
        p2Pad: 'auto',               /* p2pad=: player two's pad */
        p2PadName: '',
        p2Keys: Object.assign({}, P2_KEY_DEFAULTS),
        p2Keys5: Object.assign({}, P2_KEY5_DEFAULTS),
        p2PadKeys: Object.assign({}, PAD_DEFAULTS),
        p2PadKeys5: Object.assign({}, PAD5_DEFAULTS),
    };
}

/* Decode latin-* / mixed files the way a C launcher would have written them.
 * umk3.ini from the old launcher is UTF-8 without BOM; sql defaults. */
function readFileText(p) {
    const buf = fs.readFileSync(p);
    const dec = new StringDecoder('utf8');
    return dec.write(buf) + dec.end();
}

function load(p) {
    const cfg = defaultConfig();
    let text;
    try {
        text = readFileText(p);
    } catch (err) {
        if (err.code === 'ENOENT')
            return cfg;              /* missing file, keep defaults */
        throw err;
    }
    let w = 960, h = 640, rw = 0, rh = 0;
    for (const line of text.split(/\r?\n/)) {
        if (!line.includes('='))
            continue;
        const eq = line.indexOf('=');
        const key = line.slice(0, eq);
        let val = line.slice(eq + 1).trim();
        const num = parseInt(val, 10);
        if (key === 'width')        w = Number.isFinite(num) ? num : w;
        else if (key === 'height')  h = Number.isFinite(num) ? num : h;
        else if (key === 'render_width')  rw = Number.isFinite(num) ? num : 0;
        else if (key === 'render_height') rh = Number.isFinite(num) ? num : 0;
        else if (key === 'fullscreen') cfg.fullscreen = num === 1;
        else if (key === 'borderless') cfg.borderless = num === 1;
        else if (key === 'antialiasing') cfg.antialiasing = [2, 4, 8, 16].includes(num) ? num : 0;
        else if (key === 'widescreen') cfg.widescreen = num === 1;
        else if (key === 'aspect') cfg.aspect = ['3:2', '4:3', '16:9', '21:9'].includes(val) ? val : '3:2';
        else if (key === 'debug_keys') cfg.debug = num === 1;
        else if (key === 'skip_intro') cfg.skipIntro = num === 1;
        else if (key === 'discord') cfg.discord = num !== 0;
        else if (key === 'essentials') cfg.essentials = num !== 0;
        else if (key === 'compile_shaders') cfg.compileShaders = num === 1;
        else if (key === 'replays') cfg.replays = num !== 0;
        else if (key === 'hide_controls') cfg.hideControls = num === 1;
        else if (key === 'corner_buttons') cfg.cornerButtons = num !== 0;
        else if (key === 'vsync') cfg.vsync = num !== 0;
        else if (key === 'low_latency') cfg.lowLatency = num !== 0;
        else if (key === 'smooth_anims') cfg.smoothAnims = num === 1;
        else if (key === 'hd_models') cfg.hdModels = num === 1;
        else if (key === 'mkx_light') cfg.mkxLight = num === 1;
        else if (key === 'smooth_models') cfg.smoothModels = num >= 1 && num <= 2 ? num : 0;
        else if (key === 'sharp_edge_angle') cfg.sharpAngle = clampInt(num, 0, 180, SHARP_ANGLE);
        else if (key === 'sharp_edge_strength') cfg.sharpStrength = clampInt(num, 0, 100, SHARP_STRENGTH);
        else if (key === 'rt_shadows') cfg.rtShadows = num === 1;
        else if (key === 'ao') cfg.ao = num >= 0 && num <= 3 ? num : 2;
        else if (key === 'contact_shadows') cfg.contactShadows = num === 1;
        else if (key === 'bloom') cfg.bloom = clampInt(num, 0, 100, 0);
        else if (key === 'tonemap') cfg.tonemap = num === 1;
        else if (key === 'dlss5') cfg.dlss5 = num === 1;
        else if (key === 'noob_saibot') cfg.noobSaibot = num === 1;
        else if (key === 'human_smoke_cell') cfg.humanSmokeCell = num !== 0;
        else if (key === 'xmas_hat') cfg.xmasHat = num >= 0 && num <= 2 ? num : 2;
        else if (key === 'kombo_slide') cfg.komboSlide = num !== 0;
        else if (key === 'net_logs') cfg.netLogs = num !== 0;
        else if (key === 'language') {
            const i = LANGS.findIndex(l => l.code.toUpperCase() === val.toUpperCase());
            if (i >= 0)
                cfg.language = i;
        } else if (key === 'ui') {
            cfg.ui = val.toUpperCase() === 'ES' ? 'ES' : 'EN';
        } else if (key === 'ipa') {
            cfg.ipa = val;
        } else if (key === 'account_asked') {
            cfg.accountAsked = num === 1;
        } else if (key === 'preset') {
            cfg.preset = /^(original|enhanced|kept)$/.test(val) ? val : '';
        } else if (key === 'seen_version') {
            cfg.seenVersion = val.replace(/[^0-9A-Za-z.\-]/g, '');
        } else if (key === 'marco') {
            cfg.marco = val;
        } else if (key === 'gpu') {
            cfg.gpu = val || 'auto';
        } else if (key === 'audio_device') {
            cfg.audioDevice = val || 'auto';
        } else if (key === 'music_volume' || key === 'sfx_volume') {
            cfg[key === 'music_volume' ? 'musicVolume' : 'sfxVolume'] =
                Number.isFinite(num) ? Math.max(0, Math.min(100, num)) : 100;
        } else if (key === 'monitor') {
            cfg.monitor = num >= 0 && num < 16 ? num : 0;
        } else if (key === 'pad_icons' || key === 'p2pad_icons') {
            cfg[key === 'pad_icons' ? 'padIcons' : 'p2PadIcons'] =
                PAD_ICONS.includes(val.toLowerCase()) ? val.toLowerCase() : 'auto';
        } else if (key === 'p2pad') {
            cfg.p2Pad = /^(auto|off|xinput|[0-9a-f]{4}:[0-9a-f]{4})$/i.test(val)
                ? val.toLowerCase() : 'auto';
        } else if (key === 'p2pad_name') {
            cfg.p2PadName = val;
        } else if (key.startsWith('p2pad5_') && PAD5_NAMES.includes(key.slice(7))) {
            if (PAD_VALUE.test(val))
                cfg.p2PadKeys5[key.slice(7)] = val.toUpperCase();
        } else if (key.startsWith('p2pad_') && PAD_NAMES.includes(key.slice(6))) {
            if (PAD_VALUE.test(val))
                cfg.p2PadKeys[key.slice(6)] = val.toUpperCase();
        } else if (key.startsWith('p2key5_') && KEY5_NAMES.includes(key.slice(7))) {
            if (num > 0 && num < 256)
                cfg.p2Keys5[key.slice(7)] = num;
        } else if (key.startsWith('p2key_') && P2_KEY_NAMES.includes(key.slice(6))) {
            if (num > 0 && num < 256)
                cfg.p2Keys[key.slice(6)] = num;
        } else if (key === 'pad') {
            cfg.pad = /^(auto|off|xinput|[0-9a-f]{4}:[0-9a-f]{4})$/i.test(val)
                ? val.toLowerCase() : 'auto';
        } else if (key === 'ui_size') {
            cfg.uiSize = /^(iphone|ipad)$/i.test(val) ? val.toLowerCase() : 'iphone';
        } else if (key === 'arch') {
            cfg.arch = /^x64$/i.test(val) ? 'x64' : 'x86';
        } else if (key === 'texture_quality') {
            cfg.textureQuality = /^(iphone|ipad|max)$/i.test(val) ? val.toLowerCase() : 'iphone';
        } else if (key === 'renderer') {
            cfg.renderer = /^(opengl|vulkan|d3d12)$/i.test(val) ? val.toLowerCase() : 'opengl';
        } else if (key === 'pad_dbg_menu') {
            cfg.padDbgMenu = /^([A-Z0-9]+(\+[A-Z0-9]+)*)?$/i.test(val) ? val.toUpperCase() : 'L3+R3';
        } else if (key === 'pad_name') {
            cfg.padName = val;
        } else if (key.startsWith('pad5_') && PAD5_NAMES.includes(key.slice(5))) {
            if (PAD_VALUE.test(val))
                cfg.padKeys5[key.slice(5)] = val.toUpperCase();
        } else if (key.startsWith('pad_') && PAD_NAMES.includes(key.slice(4))) {
            if (PAD_VALUE.test(val))
                cfg.padKeys[key.slice(4)] = val.toUpperCase();
        } else if (key === 'buttons') {
            cfg.buttons = num === 6 ? 6 : 5;
        } else if (key.startsWith('key5_') && KEY5_NAMES.includes(key.slice(5))) {
            if (num > 0 && num < 256)
                cfg.keys5[key.slice(5)] = num;
        } else if (key.startsWith('key_') && KEY_NAMES.includes(key.slice(4))) {
            const vk = Number.isFinite(num) ? num : 0;
            if (vk > 0 && vk < 256)
                cfg.keys[key.slice(4)] = vk;
        }
    }
    cfg.res = RES.findIndex(r => r.w === w && r.h === h);
    if (cfg.res < 0)
        cfg.res = 1;
    cfg.rres = RES.findIndex(r => r.w === rw && r.h === rh) + 1;
    return cfg;
}

function save(p, cfg) {
    if (!cfg)
        cfg = defaultConfig();
    const res = RES[cfg.res] || RES[1];
    const lang = (LANGS[cfg.language] || LANGS[0]).code;
    const lines = [
        'width=' + res.w,
        'height=' + res.h,
        'fullscreen=' + (cfg.fullscreen ? 1 : 0),
        'borderless=' + (cfg.borderless ? 1 : 0),
        'antialiasing=' + ([2, 4, 8, 16].includes(cfg.antialiasing) ? cfg.antialiasing : 0),
        'aspect=' + (cfg.aspect || '3:2'),
        'widescreen=' + (cfg.widescreen ? 1 : 0),
        'language=' + lang,
        'ui=' + (cfg.ui === 'ES' ? 'ES' : 'EN'),
        'ipa=' + cfg.ipa,
        'account_asked=' + (cfg.accountAsked ? 1 : 0),
        'preset=' + (/^(original|enhanced|kept)$/.test(cfg.preset || '') ? cfg.preset : ''),
        'seen_version=' + String(cfg.seenVersion || '').replace(/[^0-9A-Za-z.\-]/g, ''),
        'debug_keys=' + (cfg.debug ? 1 : 0),
        'skip_intro=' + (cfg.skipIntro ? 1 : 0),
        'discord=' + (cfg.discord === false ? 0 : 1),
        'essentials=' + (cfg.essentials === false ? 0 : 1),
        'compile_shaders=' + (cfg.compileShaders ? 1 : 0),
        'replays=' + (cfg.replays ? 1 : 0),
        'hide_controls=' + (cfg.hideControls ? 1 : 0),
        'corner_buttons=' + (cfg.cornerButtons === false ? 0 : 1),
        'vsync=' + (cfg.vsync === false ? 0 : 1),
        'low_latency=' + (cfg.lowLatency === false ? 0 : 1),
        'smooth_anims=' + (cfg.smoothAnims ? 1 : 0),
        'hd_models=' + (cfg.hdModels ? 1 : 0),
        'mkx_light=' + (cfg.mkxLight ? 1 : 0),
        'smooth_models=' + (cfg.smoothModels === 1 || cfg.smoothModels === 2 ? cfg.smoothModels : 0),
        'sharp_edge_angle=' + clampInt(cfg.sharpAngle, 0, 180, SHARP_ANGLE),
        'sharp_edge_strength=' + clampInt(cfg.sharpStrength, 0, 100, SHARP_STRENGTH),
        'rt_shadows=' + (cfg.rtShadows ? 1 : 0),
        'ao=' + (cfg.ao >= 0 && cfg.ao <= 3 ? cfg.ao : 2),
        'contact_shadows=' + (cfg.contactShadows ? 1 : 0),
        'bloom=' + clampInt(cfg.bloom, 0, 100, 0),
        'tonemap=' + (cfg.tonemap ? 1 : 0),
        'dlss5=' + (cfg.dlss5 ? 1 : 0),
        'graphics_preset=' + graphicsPreset(cfg),
        'noob_saibot=' + (cfg.noobSaibot ? 1 : 0),
        'human_smoke_cell=' + (cfg.humanSmokeCell === false ? 0 : 1),
        'xmas_hat=' + (cfg.xmasHat ?? 2),
        'kombo_slide=' + (cfg.komboSlide === false ? 0 : 1),
        'net_logs=' + (cfg.netLogs === false ? 0 : 1),
        'buttons=' + (cfg.buttons === 6 ? 6 : 5),
        'pad=' + (cfg.pad || 'auto'),
        'arch=' + (cfg.arch === 'x64' ? 'x64' : 'x86'),
        'texture_quality=' + (cfg.textureQuality || 'iphone'),
        'renderer=' + (cfg.renderer || 'opengl'),
        'ui_size=' + (cfg.uiSize || 'iphone'),
        'pad_dbg_menu=' + (cfg.padDbgMenu === undefined ? 'L3+R3' : cfg.padDbgMenu),
        'pad_icons=' + (cfg.padIcons || 'auto'),
        'monitor=' + (cfg.monitor | 0),
        'gpu=' + String(cfg.gpu || 'auto').replace(/[\r\n=]/g, ' '),
        'audio_device=' + String(cfg.audioDevice || 'auto').replace(/[\r\n=]/g, ' '),
        'music_volume=' + (Number.isFinite(cfg.musicVolume) ? cfg.musicVolume : 100),
        'sfx_volume=' + (Number.isFinite(cfg.sfxVolume) ? cfg.sfxVolume : 100),
        'p2pad_icons=' + (cfg.p2PadIcons || 'auto'),
    ];
    if (cfg.padName)
        lines.push('pad_name=' + cfg.padName.replace(/[\r\n]/g, ' '));
    if (cfg.rres > 0 && RES[cfg.rres - 1])
        lines.push('render_width=' + RES[cfg.rres - 1].w,
                   'render_height=' + RES[cfg.rres - 1].h);
    if (cfg.marco)
        lines.push('marco=' + cfg.marco);
    for (const name of KEY_NAMES)
        lines.push('key_' + name + '=' + cfg.keys[name]);
    for (const name of KEY5_NAMES)
        lines.push('key5_' + name + '=' + cfg.keys5[name]);
    const pk = cfg.padKeys || {}, pk5 = cfg.padKeys5 || {};
    for (const name of PAD_NAMES)
        lines.push('pad_' + name + '=' + (pk[name] === undefined ? PAD_DEFAULTS[name] : pk[name]));
    for (const name of PAD5_NAMES)
        lines.push('pad5_' + name + '=' + (pk5[name] === undefined ? PAD5_DEFAULTS[name] : pk5[name]));
    lines.push('p2pad=' + (cfg.p2Pad || 'auto'));
    if (cfg.p2PadName)
        lines.push('p2pad_name=' + cfg.p2PadName.replace(/[\r\n]/g, ' '));
    const k2 = cfg.p2Keys || {}, k25 = cfg.p2Keys5 || {};
    for (const name of P2_KEY_NAMES)
        lines.push('p2key_' + name + '=' + (k2[name] || P2_KEY_DEFAULTS[name]));
    for (const name of KEY5_NAMES)
        lines.push('p2key5_' + name + '=' + (k25[name] || P2_KEY5_DEFAULTS[name]));
    const p2k = cfg.p2PadKeys || {}, p2k5 = cfg.p2PadKeys5 || {};
    for (const name of PAD_NAMES)
        lines.push('p2pad_' + name + '=' + (p2k[name] === undefined ? PAD_DEFAULTS[name] : p2k[name]));
    for (const name of PAD5_NAMES)
        lines.push('p2pad5_' + name + '=' + (p2k5[name] === undefined ? PAD5_DEFAULTS[name] : p2k5[name]));
    /* keys this file does not know (the game's own: p2key_pause,
     * p2key_moves, p2key_ok, replay_scale, ...) are kept as they were --
     * written over, they were lost at every change made here (Mary). The
     * ones the launcher leaves out on purpose stay out. */
    const mine = new Set(lines.map(l => l.slice(0, l.indexOf('='))));
    for (const k of ['render_width', 'render_height', 'pad_name', 'p2pad_name', 'marco'])
        mine.add(k);
    let old = '';
    try { old = readFileText(p); } catch (_) { old = ''; }
    for (const raw of old.split(/\r?\n/)) {
        const l = raw.trim();
        const eq = l.indexOf('=');
        if (eq > 0 && !l.startsWith(';') && !l.startsWith('#') && !mine.has(l.slice(0, eq).trim()))
            lines.push(l);
    }
    fs.writeFileSync(p, lines.join('\n') + '\n', 'utf8');
}

/* The largest listed resolution that fits a screen of w x h pixels (the
 * desktop's): its index in RES, the 960x640 window when none fits. */
function fitRes(w, h) {
    let best = -1;
    RES.forEach((r, i) => {
        if (r.w <= w && r.h <= h && (best < 0 || r.w * r.h > RES[best].w * RES[best].h))
            best = i;
    });
    return best < 0 ? 1 : best;
}

/* The game's aspect nearest a screen's shape. */
function aspectFor(w, h) {
    const want = w / Math.max(1, h);
    let best = '3:2', d = Infinity;
    for (const [a, v] of [['3:2', 1.5], ['4:3', 4 / 3], ['16:9', 16 / 9], ['21:9', 21 / 9]])
        if (Math.abs(v - want) < d) { d = Math.abs(v - want); best = a; }
    return best;
}

/* A new umk3.ini's look (0.4.4, Mary): the screen's largest resolution,
 * borderless over the monitor, the on-screen controls hidden. */
function fitScreen(cfg, screen) {
    if (!screen || !(screen.w > 0) || !(screen.h > 0))
        return cfg;
    cfg.res = fitRes(screen.w, screen.h);
    cfg.aspect = aspectFor(screen.w, screen.h);
    cfg.fullscreen = false;
    cfg.borderless = true;
    cfg.hideControls = true;
    return cfg;
}

/* The first start's choice (0.4.4, Mary), so a player who does not know the
 * options finds them:
 *   original  the iPhone's game: its 960x640 window and 3:2, the on-screen
 *             controls, its own textures, no ENHANCED LIGHTING
 *   enhanced  the screen's largest resolution borderless, no on-screen
 *             controls, ENHANCED LIGHTING (with a renderer that has it:
 *             Direct3D 12 on Windows, Vulkan elsewhere) and the full textures
 *   kept      the settings already there, untouched */
/* GRAPHICS QUALITY, as src/runtime/gfx_preset.c has it: the preset is the
 * one the switches match (custom when none); setting one sets them. The
 * occlusion and contact shadows draw nothing without ENHANCED LIGHTING. */
const ENH_BLOOM = 30;
function graphicsPreset(cfg) {
    if (!cfg.rtShadows && !cfg.bloom && !cfg.tonemap)
        return 'original';
    if (cfg.rtShadows && cfg.ao && cfg.contactShadows && cfg.bloom === ENH_BLOOM && cfg.tonemap)
        return 'enhanced';
    return 'custom';
}
function setGraphicsPreset(cfg, name) {
    if (name === 'original')
        Object.assign(cfg, { rtShadows: false, ao: 0, contactShadows: false, bloom: 0, tonemap: false });
    else if (name === 'enhanced')
        Object.assign(cfg, { rtShadows: true, ao: 2, contactShadows: true, bloom: ENH_BLOOM, tonemap: true });
    return cfg;
}

function applyPreset(cfg, name, screen, platform) {
    if (name === 'original') {
        cfg.res = 1;
        cfg.aspect = '3:2';
        cfg.fullscreen = false;
        cfg.borderless = false;
        cfg.hideControls = false;
        setGraphicsPreset(cfg, 'original');
        cfg.textureQuality = 'iphone';
    } else if (name === 'enhanced') {
        fitScreen(cfg, screen);
        /* 0.5.2 (Mary): wide screen 16:9 (21:9 on a 21:9 monitor), the
         * pad's or the keys' pictures following what is plugged in */
        if (cfg.aspect !== '21:9')
            cfg.aspect = '16:9';
        cfg.widescreen = true;
        cfg.padIcons = 'auto';
        cfg.p2PadIcons = 'auto';
        setGraphicsPreset(cfg, 'enhanced');
        if (cfg.renderer === 'opengl' || !cfg.renderer)
            cfg.renderer = (platform || process.platform) === 'win32' ? 'd3d12' : 'vulkan';
        cfg.textureQuality = 'max';
    } else if (name !== 'kept') {
        return cfg;
    }
    cfg.preset = name;
    return cfg;
}

/* The game's executable for arch= (x86 or x64) across platforms. */
function gameExe(arch) {
    if (process.platform !== 'win32') {
        return 'umk3-game';
    }
    return arch === 'x64' ? 'umk3-game64.exe' : 'umk3-game.exe';
}

/* When the game was last compiled: the exe's time, or null. */
function gameBuiltAt(root, arch) {
    for (const name of [gameExe(arch), 'umk3-game.exe', 'umk3-game']) {
        try {
            return fs.statSync(path.join(root, name)).mtimeMs;
        } catch (_) {}
    }
    return null;
}

function gameReady(root, arch) {
    const exe = path.join(root, gameExe(arch));
    const plist = path.join(root, 'res', 'Info.plist');
    const hasExe = fs.existsSync(exe)
        || fs.existsSync(path.join(root, 'umk3-game.exe'))
        || fs.existsSync(path.join(root, 'umk3-game'));
    return hasExe && fs.existsSync(plist);
}

module.exports = { graphicsPreset, setGraphicsPreset, SHARP_ANGLE, SHARP_STRENGTH, RES, LANGS, KEY_NAMES, KEY_DEFAULTS, KEY5_NAMES, KEY5_DEFAULTS,
                   PAD_NAMES, PAD_DEFAULTS, PAD5_NAMES, PAD5_DEFAULTS,
                   P2_KEY_NAMES, P2_KEY_DEFAULTS, P2_KEY5_DEFAULTS, defaultConfig,
                   load, save, gameExe, gameReady, gameBuiltAt,
                   fitRes, aspectFor, fitScreen, applyPreset };