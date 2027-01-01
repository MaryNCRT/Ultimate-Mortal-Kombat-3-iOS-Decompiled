#!/usr/bin/env python3
"""make_release.py -- the folder a player downloads: only what the build needs.

    python launcher/make_release.py <win-unpacked dir> <out dir> [--zip]

<win-unpacked dir> is the Electron launcher built unpacked
(`npm run dist` in launcher/app -> dist/win-unpacked). It goes to
launcher/bin/, and launcher/stub/umk3_launcher_stub.c is compiled into the
UMK3-Launcher.exe the player double-clicks: the portable single .exe took
9.3 s to open (it unpacked itself at every start), this takes 0.7 s.

Copies all of src/ (the tree launcher/app/lib/compile.js compiles from), the
table generators and their helpers, the launcher stub's sources, LEEME.txt,
and the Epic Online Services SDK with the product's eos.ini (online over the
internet): UMK3_EOS_DIR, else tools/eos (in the repository since after
0.1.10b), else TOOLS/eos; eos.ini beside the SDK, or UMK3_EOS_INI, or the
repository's tools/eos/eos.ini. It refuses to finish without them
(UMK3_NO_EOS=1 makes such a package on purpose). Nothing of the game: the player's own
.ipa supplies the data tables and res\\ when they press Compilar.

The script refuses to finish if a header one of the sources includes is
missing (it checks every #include "..." it can resolve against the copied tree).
"""

import os
import re
import shutil
import sys
import zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

TOOLS = ["tools/build/logic_tables.py", "tools/build/logic_tables.map", "tools/build/macho.py", "tools/build/low32_static.py",
         "tools/build/level_info.py", "tools/build/seq_data.py", "tools/build/check_binary.py"]
LAUNCHER = ["launcher/LEEME.txt", "launcher/stub/umk3_launcher_stub.c",
            "launcher/build-game.cmd", "launcher/eos.ini.example",
            "launcher/stub/umk3_launcher_stub.rc"]
TOP = ["LICENSE", "docs/AI-DISCLOSURE.md", "CMakeLists.txt", "build.py"]


def find_mingw():
    """x86_64-w64-mingw32-clang and -windres: the game's own toolchain
    (toolchain/llvm-mingw-*/bin, which build_game.ps1 downloads) or PATH;
    None when neither is there (build_stub then uses zig)."""
    import glob
    for d in sorted(glob.glob(os.path.join(ROOT, "toolchain", "llvm-mingw-*", "bin"))):
        cc = os.path.join(d, "x86_64-w64-mingw32-clang.exe")
        if os.path.exists(cc):
            return cc, os.path.join(d, "x86_64-w64-mingw32-windres.exe")
    cc = shutil.which("x86_64-w64-mingw32-clang")
    if cc:
        return cc, shutil.which("x86_64-w64-mingw32-windres")
    return None


def find_zig():
    """The zig the launcher downloads (%LOCALAPPDATA%/umk3-launcher/toolchain),
    UMK3_ZIG, or PATH."""
    import glob
    if os.environ.get("UMK3_ZIG"):
        return os.environ["UMK3_ZIG"]
    base = os.path.join(os.environ.get("LOCALAPPDATA", ""), "umk3-launcher", "toolchain")
    for z in sorted(glob.glob(os.path.join(base, "zig-*", "zig.exe"))):
        return z
    z = shutil.which("zig")
    if z:
        return z
    raise SystemExit("no x86_64-w64-mingw32-clang and no zig: run the launcher's "
                     "compile once, set UMK3_ZIG, or put llvm-mingw on PATH")


def build_stub(dst):
    import subprocess
    import tempfile
    mingw = find_mingw()
    stub = os.path.join(ROOT, "launcher", "stub")
    with tempfile.TemporaryDirectory(dir=os.path.dirname(dst)) as tmp:
        res = os.path.join(tmp, "stub.res")
        if mingw:
            cc, rc = mingw
            subprocess.check_call([rc, "umk3_launcher_stub.rc", "-O", "coff", "-o", res], cwd=stub)
            subprocess.check_call([cc, "-O2", "-municode", "-mwindows", "-s",
                                   "umk3_launcher_stub.c", res, "-o", dst], cwd=stub)
        else:
            zig = find_zig()
            subprocess.check_call([zig, "rc", "-fo", res, "umk3_launcher_stub.rc"], cwd=stub)
            subprocess.check_call([zig, "cc", "-target", "x86_64-windows-gnu", "-O2",
                                   "-municode", "-Wl,--subsystem,windows", "-s",
                                   "umk3_launcher_stub.c", res, "-o", dst], cwd=stub)


def eos_dir():
    """The EOS SDK's folder: UMK3_EOS_DIR, else TOOLS/eos (not in the
    repository). None when UMK3_NO_EOS=1; exits when there is none, since a
    package without it plays online on the local network alone."""
    for d in (os.environ.get("UMK3_EOS_DIR"), os.path.join(ROOT, "tools", "eos"),
              os.path.join(ROOT, "TOOLS", "eos")):
        if d and os.path.exists(os.path.join(d, "SDK", "Include", "eos_sdk.h")):
            return d
    if os.environ.get("UMK3_NO_EOS") == "1":
        print("no EOS SDK (UMK3_NO_EOS=1): online on the local network alone")
        return None
    raise SystemExit("no EOS SDK: set UMK3_EOS_DIR to the folder with SDK/ and eos.ini "
                     "(E:/MK3 PROJECT/TOOLS/eos), or UMK3_NO_EOS=1 for a package without internet play")


def copy_dlss5(out):
    """DLSS 5 (src/runtime/neural_mod.c): our ReShade build and DLSS5 ReShade AIO,
    staged by tools/neural/stage_dlss5.py into launcher/dlss5, to
    launcher/dlss5 in the release; the compile copies them to graphics/dlss5
    (launcher/app/lib/build.js). Never NVIDIA's files. Refuses without them
    (UMK3_NO_DLSS5=1 makes such a package on purpose)."""
    src = os.path.join(ROOT, "launcher", "dlss5")
    need = ["ReShade64.dll", "ReShade-LICENSE.md", "standalone-dlssnr.addon64", "nvngx.dll",
            os.path.join("licenses", "DLSS5-ReShade-AIO-LICENSE.txt"),
            os.path.join("reshade-shaders", "Shaders", "DLSS5_AIO_Feed.fx"),
            os.path.join("reshade-shaders", "Shaders", "StandaloneBoundary.fx"),
            os.path.join("reshade-shaders", "Shaders", "vort_Motion.fx"),
            os.path.join("reshade-shaders", "Shaders", "ReShade.fxh")]
    missing = [n for n in need if not os.path.exists(os.path.join(src, n))]
    if missing:
        if os.environ.get("UMK3_NO_DLSS5") == "1":
            print("no DLSS 5 files (UMK3_NO_DLSS5=1): the package has no DLSS 5")
            return
        raise SystemExit("DLSS 5 files missing from launcher/dlss5 (%s): run "
                         "python tools/neural/stage_dlss5.py <work folder>, or UMK3_NO_DLSS5=1"
                         % ", ".join(missing))
    for bad in ("nvngx_dlss.dll", "nvngx_dlssnr.dll"):
        if os.path.exists(os.path.join(src, bad)):
            raise SystemExit("launcher/dlss5 holds %s: NVIDIA's files may not be shipped" % bad)
    shutil.copytree(src, os.path.join(out, "launcher", "dlss5"))
    print("DLSS 5: ReShade and DLSS5 ReShade AIO from launcher/dlss5")


def find_eos_ini():
    """The product's eos.ini: UMK3_EOS_INI, else the SDK folder's. Exits
    when there is none, as eos_dir does."""
    d = eos_dir()
    if d is None:
        return None
    for c in (os.environ.get("UMK3_EOS_INI"), os.path.join(d, "eos.ini"),
              os.path.join(ROOT, "tools", "eos", "eos.ini")):
        if c and os.path.isfile(c):
            return c
    raise SystemExit("no eos.ini in %s: set UMK3_EOS_INI, or UMK3_NO_EOS=1" % d)


def copy_eos(out):
    """ONLINE over the internet (src/runtime/mp_eos.c): the Epic Online
    Services SDK's headers and Windows library (eos_dir), and the
    product's eos.ini (find_eos_ini), to TOOLS/eos in the release, where the
    launcher's compile finds them."""
    src = eos_dir()
    if src is None:
        return
    dst = os.path.join(out, "TOOLS", "eos")
    shutil.copytree(os.path.join(src, "SDK", "Include"), os.path.join(dst, "SDK", "Include"))
    os.makedirs(os.path.join(dst, "SDK", "Bin"))
    shutil.copy2(os.path.join(src, "SDK", "Bin", "EOSSDK-Win64-Shipping.dll"),
                 os.path.join(dst, "SDK", "Bin"))
    shutil.copytree(os.path.join(src, "ThirdPartyNotices"), os.path.join(dst, "ThirdPartyNotices"))
    ini = find_eos_ini()
    if ini:
        shutil.copy2(ini, os.path.join(dst, "eos.ini"))
    print("EOS SDK from %s, eos.ini from %s" % (src, ini))


def find_sgdb_key():
    """The project's SteamGridDB API key (the launcher's STEAM section picks
    the game's artwork with it, so no player types one): UMK3_SGDB_KEY_FILE,
    else TOOLS/steamgriddb.key beside the repository's tools.  Never in git
    (.gitignore).  None: the package works, without artwork."""
    for c in (os.environ.get("UMK3_SGDB_KEY_FILE"), os.path.join(ROOT, "TOOLS", "steamgriddb.key"),
              os.path.join(ROOT, "tools", "steamgriddb.key")):
        if c and os.path.isfile(c) and open(c, encoding="utf-8").read().strip():
            return c
    print("no steamgriddb.key (UMK3_SGDB_KEY_FILE): STEAM adds the game without artwork")
    return None


def copy_sgdb_key(out):
    key = find_sgdb_key()
    if key:
        os.makedirs(os.path.join(out, "TOOLS"), exist_ok=True)
        shutil.copy2(key, os.path.join(out, "TOOLS", "steamgriddb.key"))
        print("SteamGridDB key from %s" % key)


def copy_godot(out):
    """GOLD and LEGACY (godot/README.md), to godot/: the project, its library
    (empty tables: nothing of the .ipa), Godot's own executable (MIT, its
    licence beside it) and LEGACY's sources, which the launcher compiles from
    the player's .ipa (launcher/app/lib/godot.js).

    godot/base is made here, never copied whole: the project's own copy holds
    pictures of other games. In: what the repository has, Mary's GOLD pictures
    and what tools/godot/own_fx.py draws.

    UMK3_GODOT_EXE: Godot 4.8 for Windows. UMK3_LEGACY: the `legacy` branch's
    worktree. UMK3_NO_GODOT=1 makes a package without them."""
    import subprocess
    if os.environ.get("UMK3_NO_GODOT") == "1":
        return
    exe, legacy = os.environ.get("UMK3_GODOT_EXE", ""), os.environ.get("UMK3_LEGACY", "")
    src, dst = os.path.join(ROOT, "godot"), os.path.join(out, "godot")
    lib = os.path.join(src, "bin", "umk3-godot.dll")
    for f in (exe, os.path.join(legacy, "build-legacy.js"), lib):
        if not os.path.isfile(f):
            raise SystemExit("GOLD: %r is missing (UMK3_GODOT_EXE, UMK3_LEGACY, node godot/build.js), "
                             "or UMK3_NO_GODOT=1" % f)

    def tracked(root, *paths):
        r = subprocess.run(["git", "-C", root, "ls-files", "-z", "--"] + list(paths), capture_output=True, check=True)
        return [p for p in r.stdout.decode("utf-8").split("\0") if p]

    def put(a, b):
        os.makedirs(os.path.dirname(b), exist_ok=True)
        shutil.copy2(a, b)

    for p in tracked(ROOT, "godot"):
        if not p.endswith((".js", ".gitignore")):
            put(os.path.join(ROOT, p), os.path.join(out, p))
    # the compiler leaves the building folder's path in the library
    data = open(lib, "rb").read()
    here = ROOT.replace("\\", "/").encode()
    os.makedirs(os.path.join(dst, "bin"))
    with open(os.path.join(dst, "bin", "umk3-godot.dll"), "wb") as f:
        f.write(data.replace(here, b"umk3".ljust(len(here), b"/")))
    put(os.path.join(eos_dir(), "SDK", "Bin", "EOSSDK-Win64-Shipping.dll"), os.path.join(dst, "bin", "EOSSDK-Win64-Shipping.dll"))
    put(find_eos_ini(), os.path.join(dst, "bin", "eos.ini"))
    put(exe, os.path.join(dst, "godot-4.8.exe"))
    for n in ("LICENSE.txt", "COPYRIGHT.txt"):
        put(os.path.join(os.path.dirname(exe), n), os.path.join(dst, "GODOT-" + n))

    tex = os.path.join(dst, "base", "textures")
    for p in tracked(ROOT, "launcher/aditional textures"):
        put(os.path.join(ROOT, p), os.path.join(tex, os.path.relpath(p, "launcher/aditional textures")))
    for n in ("hud_digits.png", "hud_coin.png"):
        put(os.path.join(src, "base", "textures", "ui", n), os.path.join(tex, "ui", n))
    for n in ("gold.jpg", "gold_spine.jpg", "start_gold.png", "start_gold_glow.png", "start_fire.jpg"):
        put(os.path.join(src, "base", "ui", n), os.path.join(dst, "base", "ui", n))
    subprocess.check_call([sys.executable, os.path.join(ROOT, "tools", "godot", "own_fx.py"), tex])
    # the machine's screen: the picture of a fight the README has
    from PIL import Image
    shot = Image.open(os.path.join(ROOT, "docs", "img", "screenshots", "1.0.0-legacy-fight.jpg")).convert("RGB")
    w = round(shot.height * 4 / 3)
    shot.crop(((shot.width - w) // 2, 0, (shot.width + w) // 2, shot.height)).resize((1024, 768), Image.LANCZOS).save(
        os.path.join(dst, "base", "ui", "legacy_screen.jpg"), quality=92)
    # the port's own models (tools/build/friends.py, animals.py)
    for n in ("ball.mdl", "ball.png", "pin.mdl", "pin.png", "flower.mdl", "flower0.png", "flower1.png", "flower2.png",
              "w0.png", "w1.png", "w2.png", "w3.png", "elephant.mdl", "centipede.mdl"):
        put(os.path.join(src, "base", "textures", "rain_fx", n), os.path.join(tex, "rain_fx", n))
    open(os.path.join(dst, "base", ".gdignore"), "w").close()

    to = os.path.join(dst, "legacy-src")
    for p in tracked(legacy, "src", "tools/build", "launcher/app/lib", "launcher/app/package.json", "launcher/aditional textures",
                     "launcher/lighting", "build-legacy.js", "LICENSE", "CMakeLists.txt"):
        put(os.path.join(legacy, p), os.path.join(to, p))
    for d in ("rain_fx", "noob_disabler"):
        shutil.copytree(os.path.join(tex, d), os.path.join(to, "launcher", "aditional textures", d))
    head = subprocess.run(["git", "-C", legacy, "rev-parse", "HEAD"], capture_output=True, check=True).stdout.decode().strip()
    with open(os.path.join(to, "BUILD"), "w") as f:
        f.write(head + "\n")
    open(os.path.join(to, ".gdignore"), "w").close()
    print("GOLD and LEGACY (%s)" % head[:8])


def main(argv):
    if len(argv) < 3:
        raise SystemExit(__doc__.strip().splitlines()[2].strip())
    launcher_exe, out = argv[1], os.path.abspath(argv[2])
    if os.path.exists(out):
        shutil.rmtree(out)

    # all of src/: the tree the launcher's compile (launcher/app/lib/compile.js)
    # picks its sources from
    files = []
    for dp, _, fns in os.walk(os.path.join(ROOT, "src")):
        for n in sorted(fns):
            files.append(os.path.relpath(os.path.join(dp, n), ROOT).replace("\\", "/"))
    files += TOOLS + LAUNCHER + TOP

    for rel in files:
        dst = os.path.join(out, rel)
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        shutil.copy2(os.path.join(ROOT, rel), dst)
    shutil.copy2(os.path.join(ROOT, "launcher", "LEEME.txt"),
                 os.path.join(out, "LEEME.txt"))
    # the build from a terminal (launcher/app/cli.js) and the online example
    for n in ("build-game.cmd", "eos.ini.example"):
        shutil.copy2(os.path.join(ROOT, "launcher", n), os.path.join(out, n))
    shutil.copytree(launcher_exe, os.path.join(out, "launcher", "bin"))
    # Mary's own pictures for the wide screens (FrontEnd.c, the continue
    # screens): under launcher\ so an update copies them, and build_game.ps1
    # puts them beside the game
    shutil.copytree(os.path.join(ROOT, "launcher", "aditional textures"),
                    os.path.join(out, "launcher", "aditional textures"))
    # ENHANCED LIGHTING's stage files (lighting/README.txt), copied beside
    # the game the same way
    shutil.copytree(os.path.join(ROOT, "launcher", "lighting"),
                    os.path.join(out, "launcher", "lighting"))
    copy_dlss5(out)
    build_stub(os.path.join(out, "UMK3-Launcher.exe"))
    copy_eos(out)
    copy_sgdb_key(out)
    copy_godot(out)

    # Every quoted include of every copied source has to resolve in the copy.
    inc_dirs = ["src/runtime", "src/decomp/lime", "src/decomp/gamecode/logic"]
    missing = set()
    for rel in files:
        if not rel.endswith((".c", ".h")):
            continue
        with open(os.path.join(out, rel), encoding="utf-8", errors="replace") as f:
            text = f.read()
        for m in re.finditer(r'^\s*#\s*include\s+"([^"]+)"', text, re.M):
            name = m.group(1)
            cands = [os.path.join(out, os.path.dirname(rel), name)]
            cands += [os.path.join(out, d, name) for d in inc_dirs]
            if not any(os.path.exists(c) for c in cands):
                in_repo = [os.path.join(ROOT, os.path.dirname(rel), name)]
                in_repo += [os.path.join(ROOT, d, name) for d in inc_dirs]
                if any(os.path.exists(c) for c in in_repo):
                    missing.add("%s (from %s)" % (name, rel))
    if missing:
        raise SystemExit("missing from the release:\n  " + "\n  ".join(sorted(missing)))

    print("%s: %d files" % (out, len(files) + 2))
    if "--zip" in argv:
        z = out.rstrip("\\/") + ".zip"
        base = os.path.basename(out.rstrip("\\/"))
        with zipfile.ZipFile(z, "w", zipfile.ZIP_DEFLATED) as zf:
            for dp, _, fns in os.walk(out):
                for fn in fns:
                    p = os.path.join(dp, fn)
                    zf.write(p, os.path.join(base, os.path.relpath(p, out)))
        print("%s: %.1f MB" % (z, os.path.getsize(z) / 1e6))


if __name__ == "__main__":
    main(sys.argv)
