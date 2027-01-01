'use strict';

const fs = require('fs');
const path = require('path');
const os = require('os');
const { spawn, execSync } = require('child_process');

function getCSourceFiles(dir) {
    if (!fs.existsSync(dir)) return [];
    return fs.readdirSync(dir)
        .filter(f => f.endsWith('.c'))
        .map(f => path.join(dir, f));
}

/* State files that hold the machine's side of the game -- the clock and the
 * sound table, the low heap, the network session: a save state keeps them,
 * a rollback of an online fight does not (src/runtime/savestate.h). */
const NO_ROLLBACK = ['lime_menu', 'lime_platform', 'lime_app', 'wav', 'limeMPGameSpecific'];

/**
 * ONLINE over the internet (src/runtime/mp_eos.c, Port, not in the binary):
 * the Epic Online Services SDK, which is not in the repository. Found through
 * UMK3_EOS_DIR, or a TOOLS/eos folder in the root or any folder above it.
 * Returns that folder, or null: then the game plays on the local network
 * alone.
 */
function findEosDir(rootDir) {
    const has = d => d && fs.existsSync(path.join(d, 'SDK', 'Include', 'eos_sdk.h'));
    if (has(process.env.UMK3_EOS_DIR)) return process.env.UMK3_EOS_DIR;
    let d = path.resolve(rootDir);
    for (;;) {
        // tools/eos too: a package made on Windows merges TOOLS/ into tools/
        for (const t of ['TOOLS', 'tools']) {
            const c = path.join(d, t, 'eos');
            if (has(c)) return c;
        }
        const up = path.dirname(d);
        if (up === d) return null;
        d = up;
    }
}

function isStateFile(srcPath, buildDir) {
    const filename = path.basename(srcPath);
    const normalized = srcPath.replace(/\\/g, '/');
    const normalizedBuild = buildDir.replace(/\\/g, '/');

    if (normalized.includes('/src/decomp/')) return true;
    if (normalized.includes('/src/runtime/lime/')) return true;
    if (normalized.startsWith(normalizedBuild)) return true;

    const stateRuntimeNames = [
        'gamecode_globals.c',
        'gamecode_globals64.c',
        'gamecode_stubs.c',
        'lime_menu.c',
        'lime_platform.c',
        'lime_app.c',
        'wav.c',
        'fight_runtime.c',
    ];

    if (normalized.includes('/src/runtime/') && stateRuntimeNames.includes(filename)) {
        return true;
    }

    return false;
}

/**
 * Compiles a single source file into an object file.
 */
/* An object is kept when it was compiled with these very arguments (its
 * .rsp) and everything it was built from -- the source and every header, as
 * clang's .d lists them -- still has the date and size it had then (its
 * .stamp). Every compile used to build all of the game's sources again, an
 * update's included. Up to 0.2.0 a file only had to be no newer than the
 * object: an update's sources keep the dates they had when the release was
 * made, often older than the player's last compile, so a changed source
 * kept its old object (a player: "undefined symbol: rb_sound_ok", an
 * updated lime_menu.c over the old rollback.o). */
function depFiles(depPath) {
    const text = fs.readFileSync(depPath, 'utf8').replace(/\\\r?\n/g, ' ');
    const toks = [];
    let cur = '';
    for (let i = 0; i < text.length; i++) {
        const c = text[i];
        if (c === '\\' && i + 1 < text.length && /[ #$]/.test(text[i + 1])) { cur += text[++i]; continue; }
        if (/\s/.test(c)) { if (cur) toks.push(cur); cur = ''; continue; }
        cur += c;
    }
    if (cur) toks.push(cur);
    const at = toks.findIndex(t => t.endsWith(':'));
    return at < 0 ? null : toks.slice(at + 1).filter(t => t !== ':');
}

/* the headers' dates, once a compile: every object lists the same few
 * thousand (the system's among them) */
let g_mtimes = new Map();
function mtime(f) {
    let t = g_mtimes.get(f);
    if (t === undefined) {
        const s = fs.statSync(f);
        t = s.mtimeMs + '/' + s.size;
        g_mtimes.set(f, t);
    }
    return t;
}

function upToDate(objPath, rspPath, rspContent, depPath) {
    try {
        if (fs.readFileSync(rspPath, 'utf8') !== rspContent) return false;
        fs.statSync(objPath);
        const deps = depFiles(depPath);
        if (!deps || !deps.length) return false;
        const was = JSON.parse(fs.readFileSync(objPath + '.stamp', 'utf8'));
        return deps.length === Object.keys(was).length && deps.every(d => was[d] === mtime(d));
    } catch (_) {
        return false;
    }
}

/* what upToDate compares against, after a compile */
function writeStamp(objPath, depPath) {
    try {
        const was = {};
        for (const d of depFiles(depPath) || [])
            was[d] = fs.statSync(d).mtimeMs + '/' + fs.statSync(d).size;
        fs.writeFileSync(objPath + '.stamp', JSON.stringify(was));
    } catch (_) {
        fs.rmSync(objPath + '.stamp', { force: true });
    }
}

function compileSingleFile(zigExe, args, rspPath, objPath) {
    return new Promise((resolve, reject) => {
        const depPath = objPath + '.d';
        const all = [...args, '-MD', '-MF', depPath];
        // Write arguments to response file to avoid CLI length limits on Windows
        const rspContent = all.map(a => a.startsWith('-') ? a : `"${a.replace(/\\/g, '/')}"`).join('\n');
        if (upToDate(objPath, rspPath, rspContent, depPath)) {
            resolve();
            return;
        }
        fs.writeFileSync(rspPath, rspContent, 'utf8');
        fs.rmSync(objPath + '.stamp', { force: true });

        const child = spawn(zigExe, ['cc', `@${rspPath}`], {
            stdio: ['ignore', 'pipe', 'pipe'],
            windowsHide: true,
        });

        let stderr = '';
        child.stderr.on('data', d => { stderr += d.toString('utf8'); });

        child.on('close', code => {
            if (code === 0) {
                writeStamp(objPath, depPath);
                resolve();
            } else {
                /* not kept: a failed compile must run again */
                try { fs.rmSync(rspPath, { force: true }); } catch (_) { /* none */ }
                reject(new Error(`Error compiling ${path.basename(rspPath, '.rsp')}: ${stderr || 'code ' + code}`));
            }
        });

        child.on('error', reject);
    });
}

/**
 * Runs tasks with a concurrency pool.
 */
/* 0.5.5: every task runs to its end and the failures are returned, not
 * thrown at the first: the first used to end the compile while the others
 * went on reporting, so the log's last lines were other files' and the
 * error was lost among them (a player: "EXIT CODE: -1" after omp_lite.c,
 * nothing else). The caller tries each failure again on its own. */
async function runWithPool(tasks, concurrency, onItemComplete) {
    let index = 0;
    const running = new Set();
    const failed = [];

    async function next() {
        if (index >= tasks.length) return;
        const currentIdx = index++;
        const task = tasks[currentIdx];
        const promise = Promise.resolve().then(task).then(
            res => {
                onItemComplete(currentIdx, null);
                return res;
            },
            err => {
                failed.push({ idx: currentIdx, err });
                onItemComplete(currentIdx, err);
            }
        );

        running.add(promise);
        promise.finally(() => running.delete(promise));

        if (running.size < concurrency && index < tasks.length) {
            next();
        }

        return promise;
    }

    const initialBatches = [];
    for (let i = 0; i < Math.min(concurrency, tasks.length); i++) {
        initialBatches.push(next());
    }

    while (running.size > 0) {
        await Promise.race(running);
        if (index < tasks.length) {
            next();
        }
    }
    return failed;
}

/**
 * Orchestrates the full native compilation of UMK3.
 */
async function compileGame({
    rootDir = path.resolve(__dirname, '../../..'),
    buildDir,
    destDir,
    targetArch = 'x64',
    targetOs = process.platform === 'win32' ? 'windows' : 'linux',
    zigExe,
    godot = false,          /* the GDExtension instead of the exe (godot/README.md) */
    onProgress = () => {},
}) {
    const isWindows = targetOs === 'windows';
    const isLow32 = targetArch === 'x64';
    g_mtimes = new Map();
    const objDir = path.join(buildDir, godot ? 'obj64-godot' : isLow32 ? 'obj64' : 'obj');
    fs.mkdirSync(objDir, { recursive: true });

    // 1. Gather all source files
    const sources = [
        path.join(rootDir, 'src/runtime/game_main.c'),
        path.join(rootDir, 'src/runtime/debug_menu.c'),
        path.join(rootDir, 'src/runtime/settings_menu.c'),
        path.join(rootDir, 'src/runtime/adaptive_music.c'),
        path.join(rootDir, 'src/runtime/fatal_trainer.c'),
        path.join(rootDir, 'src/runtime/photo_mode.c'),
        path.join(rootDir, 'src/runtime/gfx_preset.c'),
        path.join(rootDir, 'src/runtime/pad_nav.c'),
        path.join(rootDir, 'src/runtime/profiles.c'),
        path.join(rootDir, 'src/runtime/mods.c'),
        path.join(rootDir, 'src/runtime/neural_mod.c'),
        path.join(rootDir, 'src/runtime/draw_gl.c'),
        path.join(rootDir, 'src/runtime/gamecode_stubs.c'),
        path.join(rootDir, 'src/runtime/mp_net.c'),
        path.join(rootDir, 'src/runtime/mp_eos.c'),
        path.join(rootDir, 'src/runtime/mp_lan.c'),
        path.join(rootDir, 'src/runtime/online_ui.c'),
        path.join(rootDir, 'src/runtime/online_rules.c'),
        path.join(rootDir, 'src/runtime/discord_presence.c'),
        path.join(rootDir, 'src/runtime/presence_game.c'),
        path.join(rootDir, 'src/runtime/lime_menu.c'),
        path.join(rootDir, 'src/runtime/lime_platform.c'),
        path.join(rootDir, 'src/runtime/lime_app.c'),
        path.join(rootDir, 'src/runtime/wav.c'),
        path.join(rootDir, 'src/runtime/fight_runtime.c'),
        path.join(rootDir, 'src/runtime/savestate.c'),
        path.join(rootDir, 'src/runtime/rollback_probe.c'),
        path.join(rootDir, 'src/runtime/rollback.c'),
        path.join(rootDir, 'src/runtime/smooth_models.c'),
        path.join(rootDir, 'src/runtime/skin_mats.c'),
        path.join(rootDir, 'src/runtime/hd_rig.c'),
        path.join(rootDir, 'src/runtime/hd_hat.c'),
        path.join(rootDir, 'src/runtime/hd_cloth.c'),
        path.join(rootDir, 'src/runtime/hd_smoke.c'),
        path.join(rootDir, 'src/runtime/hd_spear.c'),
        path.join(rootDir, 'src/runtime/hd_statue.c'),
        path.join(rootDir, 'src/runtime/port_animals.c'),
        path.join(rootDir, 'src/runtime/hd_tints.c'),
        path.join(rootDir, 'src/runtime/mkx_light.c'),
        path.join(rootDir, 'src/runtime/mkx_fx.c'),
        path.join(rootDir, 'src/runtime/tex_ahead.c'),
        path.join(rootDir, 'src/runtime/hud_bars.c'),
        path.join(rootDir, 'src/runtime/palettes.c'),
        path.join(rootDir, 'src/runtime/custom_palettes.c'),
        path.join(rootDir, 'src/runtime/palette_studio.c'),
        path.join(rootDir, 'src/runtime/xmas_hat.c'),
    ];

    if (isWindows) {
        sources.push(
            path.join(rootDir, 'src/runtime/platform/win32_gl.c'),
            path.join(rootDir, 'src/runtime/platform/win32_audio.c'),
            path.join(rootDir, 'src/runtime/platform/ui_alert.c'),
            path.join(rootDir, 'src/runtime/render/rgl_d3d12.c')
        );
        if (godot)
            sources.push(path.join(rootDir, 'src/runtime/platform/godot_host.c'));
    } else {
        sources.push(
            path.join(rootDir, 'src/runtime/platform/sdl_gl.c'),
            path.join(rootDir, 'src/runtime/platform/sdl_audio.c'),
            path.join(rootDir, 'src/runtime/platform/ui_alert.c')
        );
    }
    /* what draws: every GL call through rgl_front.c, to OpenGL or to the
     * Vulkan / Direct3D 12 fixed-function layer (src/runtime/render) */
    sources.push(
        path.join(rootDir, 'src/runtime/render/rgl_front.c'),
        path.join(rootDir, 'src/runtime/render/rgl_ff.c'),
        path.join(rootDir, 'src/runtime/render/rgl_post.c'),
        path.join(rootDir, 'src/runtime/render/rgl_vk.c')
    );

    /* SMOOTH MODELS: Blender's Weld and Subdivision Surface (GPL), with the
     * stand-in headers of src/thirdparty/blender/shim */
    const blenderDir = path.join(rootDir, 'src/thirdparty/blender');

    // Glob directory sources
    for (const d of ['src/decomp/gamecode', 'src/decomp/lime', 'src/runtime/lime', 'src/decomp/gamecode/logic',
                     'src/thirdparty/blender']) {
        sources.push(...getCSourceFiles(path.join(rootDir, d)));
    }

    // Generated tables
    sources.push(
        path.join(buildDir, 'logic_tables.c'),
        path.join(buildDir, 'level_info.c'),
        path.join(buildDir, 'seq_data.c')
    );
    if (godot)
        sources.push(path.join(buildDir, 'godot_tables.c'));

    // Globals (low32 or standard)
    if (isLow32) {
        sources.push(path.join(buildDir, 'gamecode_globals64.c'));
    } else {
        sources.push(path.join(rootDir, 'src/runtime/gamecode_globals.c'));
    }

    // 2. Base flags
    const baseFlags = [
        '-std=gnu11',
        '-w',
        '-O2',
        '-fno-strict-aliasing',
        '-fno-sanitize=undefined',
        '-fwrapv',
        /* the same floating point on every machine, or an online fight's two
         * sides drift apart: no a*b+c fused where one CPU has FMA */
        '-ffp-contract=off',
        '-DUMK3_HAVE_MK3',
        '-DUMK3_REAL_GL',
        '-DUMK3_SHELL',
        '-I', path.join(rootDir, 'src/runtime'),
        '-I', path.join(rootDir, 'src/decomp/lime'),
        '-I', path.join(rootDir, 'src/decomp/gamecode/logic'),
        '-include', path.join(rootDir, 'src/runtime/savestate.h'),
        '-I', path.join(rootDir, 'src/runtime/platform/vulkan-include'),
    ];

    if (isWindows) {
        baseFlags.push(`-target`, isLow32 ? 'x86_64-windows-gnu' : 'x86-windows-gnu', '-fms-extensions');
    } else {
        if (process.platform !== 'linux') {
            baseFlags.push(`-target`, isLow32 ? 'x86_64-linux-gnu' : 'x86-linux-gnu');
        }
        /* Linux compiles for this machine's own target (no -target, for
         * its system's libraries), which zig takes as this CPU's: AVX2, FMA.
         * Windows' -target is the baseline x86-64; Linux takes it too, so
         * both compute the same fight. */
        if (process.platform === 'linux')
            baseFlags.push(isLow32 ? '-mcpu=x86_64' : '-mcpu=i686');
        baseFlags.push('-D_GNU_SOURCE=1', '-D_REENTRANT', '-DUMK3_NO_SDL_MIXER=1', '-D_strdup=strdup', '-D_snprintf=snprintf');
        if (fs.existsSync('/usr/include')) {
            baseFlags.push('-I', '/usr/include');
        }
        if (fs.existsSync('/usr/include/SDL2')) {
            baseFlags.push('-I', '/usr/include/SDL2');
        }
        /* The OpenGL and SDL2 headers come with the game too
         * (src/runtime/platform/linux-include): a desktop without the
         * -dev packages has the libraries but not their headers. Searched
         * after the system's own, which win when they are there. */
        const inc = path.join(rootDir, 'src/runtime/platform/linux-include');
        baseFlags.push('-idirafter', inc, '-idirafter', path.join(inc, 'SDL2'));
    }

    // EOS: 64 bits only (the SDK has no 32-bit Windows or Linux library)
    const eosDir = isLow32 ? findEosDir(rootDir) : null;
    const eosLib = isWindows ? 'EOSSDK-Win64-Shipping.dll' : 'libEOSSDK-Linux-Shipping.so';
    if (eosDir && fs.existsSync(path.join(eosDir, 'SDK', 'Bin', eosLib))) {
        baseFlags.push('-DUMK3_EOS', '-I', path.join(eosDir, 'SDK', 'Include'));
    }

    if (isLow32) {
        baseFlags.push(
            '-DUMK3_LOW32',
            '-fms-extensions',
            '-fno-jump-tables'
        );
    }
    if (godot)
        baseFlags.push('-DUMK3_GODOT');

    const objFiles = [];
    const tasks = [];

    for (let i = 0; i < sources.length; i++) {
        const src = sources[i];
        const baseName = path.basename(src, '.c');
        const objName = `${String(i + 1).padStart(3, '0')}_${baseName}.o`;
        const objPath = path.join(objDir, objName);
        const rspPath = path.join(objDir, `${objName}.rsp`);
        objFiles.push(objPath);

        const fileFlags = [...baseFlags];
        if (isStateFile(src, buildDir)) {
            fileFlags.push('-DUMK3_STATE_FILE');
            if (NO_ROLLBACK.includes(baseName)) {
                fileFlags.push('-DUMK3_NO_ROLLBACK');
            }
        }
        /* the version crash reports and the session log name (game_main.c,
         * port_report_context): this launcher's, which built the game. Only
         * there, so a new version does not compile every other file again. */
        if (baseName === 'game_main') {
            fileFlags.push('-DUMK3_VERSION=' + require('../package.json').version);
            if (godot)
                fileFlags.push('-Dmain=umk3_main');
        }
        if (baseName === 'text') {
            fileFlags.push('-DUMK3_NO_LONG_REMAP');
        }
        if (['rgl_ff', 'rgl_vk', 'mkx_fx'].includes(baseName)) {
            fileFlags.push('-fopenmp');     /* its big meshes on every core */
        }
        if (path.dirname(src) === blenderDir) {
            fileFlags.push('-I', blenderDir, '-I', path.join(blenderDir, 'shim'));
            /* CCGSubSurf's own OpenMP loops, on omp_lite.c's threads */
            fileFlags.push('-fopenmp');
        }

        const compileArgs = [...fileFlags, '-c', src, '-o', objPath];
        tasks.push(() => compileSingleFile(zigExe, compileArgs, rspPath, objPath));
    }

    // Windows icon resource (.rc)
    if (isWindows) {
        const rcPath = path.join(rootDir, 'src/runtime/umk3_game.rc');
        const resObj = path.join(objDir, 'umk3_game.res');
        objFiles.push(resObj);
        tasks.push(async () => {
            /* the icon and version: again only when the .rc or its icon changed */
            try {
                const made = fs.statSync(resObj).mtimeMs;
                const ico = path.join(path.dirname(rcPath), 'umk3_game.ico');
                if (fs.statSync(rcPath).mtimeMs <= made
                    && (!fs.existsSync(ico) || fs.statSync(ico).mtimeMs <= made))
                    return;
            } catch (_) { /* not made yet */ }
            /* 0.5.5 (a player: "icon: error: FileNotFound", the whole compile
             * stopped): zig rc builds its resource compiler on its first use,
             * into zig's own cache, and answers FileNotFound for anything it
             * cannot find or make there. The icon is only the exe's picture:
             * without it the game is linked all the same, with Windows' plain
             * one, and the log says why. */
            try {
                fs.mkdirSync(path.dirname(resObj), { recursive: true });
                execSync(`"${zigExe}" rc -- "${rcPath}" "${resObj}"`,
                         { stdio: 'pipe', cwd: path.dirname(rcPath) });
            } catch (err) {
                const why = String((err.stderr && err.stderr.toString()) || err.message || err)
                    .split(/\r?\n/).filter(l => l.trim()).slice(0, 2).join(' / ');
                fs.rmSync(resObj, { force: true });
                const at = objFiles.indexOf(resObj);
                if (at >= 0)
                    objFiles.splice(at, 1);
                onProgress({ phase: `Warning: the exe's icon was not made (${why}); the game is built without it`,
                             pct: 42 });
            }
        });
    }

    const totalTasks = tasks.length;
    let completedCount = 0;
    /* a compile at a time per core, and per 1.5 GB of the machine's memory:
     * gamecode_globals64.c alone takes over a gigabyte, and a machine with
     * many cores and little memory ran out with every core compiling */
    const concurrency = Math.max(1, Math.min(os.cpus().length,
                                             Math.floor(os.totalmem() / (1536 * 1048576))));

    onProgress({
        phase: `Compiling game code (0/${totalTasks})`,
        pct: 42,
        done: 0,
        total: totalTasks,
    });

    const progress = idx => {
        completedCount++;
        const pct = Math.round(42 + (completedCount / totalTasks) * 48);
        const fileName = path.basename(sources[idx] || 'icon');
        onProgress({
            phase: `Compiling [${completedCount}/${totalTasks}] ${fileName}`,
            pct,
            done: completedCount,
            total: totalTasks,
            file: fileName,
        });
    };
    const failed = await runWithPool(tasks, concurrency, (idx, err) => {
        if (!err)
            progress(idx);
    });
    /* each failure once more, alone: a file held by an antivirus, a compile
     * that ran out of memory beside the others */
    for (const f of failed) {
        const fileName = path.basename(sources[f.idx] || 'icon');
        onProgress({ phase: `${fileName} failed; compiling it again on its own`, pct: 90 });
        try {
            await tasks[f.idx]();
            progress(f.idx);
        } catch (err) {
            err.file = fileName;
            throw err;
        }
    }

    // 3. Linking
    onProgress({ phase: 'Linking final executable...', pct: 92 });
    const exeName = godot ? 'umk3-godot.dll' : isWindows ? (isLow32 ? 'umk3-game64.exe' : 'umk3-game.exe') : 'umk3-game';
    const outExe = path.join(destDir, exeName);

    const linkArgs = [...objFiles, '-o', outExe];
    if (isWindows) {
        linkArgs.push(
            `-target`, isLow32 ? 'x86_64-windows-gnu' : 'x86-windows-gnu',
            '-Wl,--subsystem,windows',
            '-lopengl32', '-lwinmm', '-lmsacm32', '-lgdi32', '-luser32', '-lkernel32', '-lws2_32'
        );
        if (isLow32) {
            linkArgs.push('-Wl,--image-base,0x400000', '-Wl,--no-dynamicbase');
            if (godot)
                linkArgs.push('-shared');
        }
        // the 32-bit game is already large-address-aware (4 GB on 64-bit
        // Windows): zig's linker sets it and takes no flag for it
    } else {
        if (process.platform !== 'linux') {
            linkArgs.push(`-target`, isLow32 ? 'x86_64-linux-gnu' : 'x86-linux-gnu');
        }
        linkArgs.push('-no-pie');
        /* the 64-bit directories first: on Fedora and its kin /usr/lib
         * holds the 32-bit libraries (libGL.so.1 "incompatible with
         * elf64-x86-64"), the 64-bit ones are in /usr/lib64 */
        const libDirs = ['/usr/lib64', '/usr/lib/x86_64-linux-gnu', '/lib/x86_64-linux-gnu', '/lib64', '/usr/lib'];
        const want = process.platform === 'linux' || isLow32 ? 2 : 1;      /* ELF class: 2 = 64-bit */
        /* a library of the build's own width (a linker script, not ELF, is
         * taken as it is) */
        const fits = p => {
            try {
                const fd = fs.openSync(p, 'r'), h = Buffer.alloc(5);
                fs.readSync(fd, h, 0, 5, 0);
                fs.closeSync(fd);
                return h.readUInt32BE(0) !== 0x7f454c46 || h[4] === want;
            } catch { return false; }
        };
        for (const dir of libDirs) {
            if (fs.existsSync(dir)) {
                linkArgs.push(`-L${dir}`);
            }
        }
        /* libSDL2.so and libGL.so are the -dev packages' names for the
         * libraries; without them, the libraries themselves by their
         * versioned names, which every desktop has */
        const sysLib = (base, sonames) => {
            for (const dir of libDirs)
                if (fits(path.join(dir, `lib${base}.so`)))
                    return path.join(dir, `lib${base}.so`);
            for (const so of sonames)
                for (const dir of libDirs)
                    if (fits(path.join(dir, so)))
                        return path.join(dir, so);
            return `-l${base}`;
        };
        /* no libGL: render/rgl_front.c loads it when OpenGL draws, so a
         * machine without it can still run the game with Vulkan */
        linkArgs.push(sysLib('SDL2', ['libSDL2-2.0.so.0', 'libSDL2-2.0.so']), '-lm', '-ldl', '-lpthread');
    }

    const linkRsp = path.join(buildDir, 'link.rsp');
    const linkRspContent = linkArgs.map(a => a.startsWith('-') ? a : `"${a.replace(/\\/g, '/')}"`).join('\n');
    fs.writeFileSync(linkRsp, linkRspContent, 'utf8');

    await new Promise((resolve, reject) => {
        const linkChild = spawn(zigExe, ['cc', `@${linkRsp}`], {
            stdio: ['ignore', 'pipe', 'pipe'],
            windowsHide: true,
        });

        let linkErr = '';
        linkChild.stderr.on('data', d => { linkErr += d.toString('utf8'); });

        linkChild.on('close', code => {
            if (code === 0) {
                if (isWindows) {
                    try {
                        const buf = fs.readFileSync(outExe);
                        if (buf.length >= 0x40 && buf.readUInt16LE(0) === 0x5A4D) {
                            const peOff = buf.readUInt32LE(0x3C);
                            if (peOff + 96 <= buf.length && buf.readUInt32LE(peOff) === 0x00004550) {
                                if (isLow32) {
                                    const dllCharOff = peOff + 94;
                                    const dllChar = buf.readUInt16LE(dllCharOff);
                                    buf.writeUInt16LE(dllChar & ~(0x0020 | 0x0040), dllCharOff);
                                } else {
                                    const charOff = peOff + 22;
                                    const ch = buf.readUInt16LE(charOff);
                                    buf.writeUInt16LE(ch | 0x0020, charOff);
                                }
                                fs.writeFileSync(outExe, buf);
                            }
                        }
                    } catch (_) {}
                } else {
                    try { fs.chmodSync(outExe, 0o755); } catch (_) {}
                }
                resolve();
            } else {
                /* a failed link keeps no object: the next compile builds
                 * them all again, so a stale one cannot stop it twice */
                try {
                    for (const f of fs.readdirSync(objDir))
                        if (f.endsWith('.rsp')) fs.rmSync(path.join(objDir, f), { force: true });
                } catch (_) { /* none */ }
                reject(new Error(`Link failed: ${linkErr || 'code ' + code}`));
            }
        });

        linkChild.on('error', reject);
    });

    // The EOS library and the product's eos.ini beside the game
    if (baseFlags.includes('-DUMK3_EOS')) {
        fs.copyFileSync(path.join(eosDir, 'SDK', 'Bin', eosLib), path.join(destDir, eosLib));
        const ini = path.join(eosDir, 'eos.ini');
        if (fs.existsSync(ini)) {
            fs.copyFileSync(ini, path.join(destDir, 'eos.ini'));
        } else {
            onProgress({ phase: `EOS: no ${ini}; online on the local network only`, pct: 99 });
        }
    }

    /* Colours 3..6 (runtime/palettes.c) written out as pictures beside the
     * sheets they come from -- res/Textures and a texture mod's folder -- so
     * a player can paint over them; files already there are kept. The game
     * does it (it reads the sheets), with no window. */
    if (!godot && fs.existsSync(path.join(destDir, 'res', 'Info.plist'))) {
        onProgress({ phase: 'Writing colours 3-6', pct: 99 });
        try {
            const { spawnSync } = require('child_process');
            const r = spawnSync(outExe, ['--make-colors'], { cwd: destDir, timeout: 600000, encoding: 'utf8' });
            const last = String(r.stdout || '').trim().split(/\r?\n/).pop();
            if (last) onProgress({ phase: last, pct: 99 });
        } catch (e) {
            onProgress({ phase: `colours 3-6 not written: ${e.message}`, pct: 99 });
        }
    }

    onProgress({ phase: 'Compilation completed', pct: 100 });
    return {
        success: true,
        exePath: outExe,
        exeName,
    };
}

module.exports = {
    compileGame,
    isStateFile,
};
