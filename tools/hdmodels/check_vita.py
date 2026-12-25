#!/usr/bin/env python3
"""Is this MK9 PS Vita package readable, and what is in it?

    python tools/hdmodels/check_vita.py <CHAR_x.xxx> [--out DIR]
        [--encrypted FILE]   the console's encrypted copy of it, to compare
        [--wait MINUTES]     until the file is there and done copying
        [--umodel EXE]       then ask UE Viewer (spiritovod's build) as well

Only reads the package; the report (report.json, report.txt) and UE Viewer's
export go to --out.  It does not decrypt.  A UE Viewer that knows the game is not
enough: the result is good only with a PSK that has points, bones and weights.
Exit: 0 readable with a mesh, 1 not readable, 2 no file, 3 readable without a
mesh we can see.  Port tooling, not in the iOS binary; see
docs/research/MK9-VITA-ASSET-EXTRACTION.md.
"""
import argparse
import hashlib
import json
import os
import struct
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ue3pkg  # noqa: E402


def sha1(path):
    h = hashlib.sha1()
    with open(path, "rb") as f:
        for b in iter(lambda: f.read(1 << 20), b""):
            h.update(b)
    return h.hexdigest()


def wait_for(path, minutes):
    """The file, once its size has not changed for three seconds."""
    end, last, same = time.time() + minutes * 60, -1, 0
    while True:
        size = os.path.getsize(path) if os.path.isfile(path) else -1
        same = same + 1 if size == last and size > 0 else 0
        if same >= 3 or not minutes and size > 0:
            return True
        if time.time() >= end:
            return False
        last = size
        time.sleep(1)


def inspect(path, encrypted=None):
    with open(path, "rb") as f:
        head = f.read(32)
    r = {"file": path, "size": os.path.getsize(path), "sha1": sha1(path), "first_bytes": head.hex(" ")}
    if encrypted and os.path.isfile(encrypted) and not os.path.samefile(path, encrypted):
        r["encrypted_size"] = os.path.getsize(encrypted)
        r["same_as_encrypted"] = sha1(encrypted) == r["sha1"]
    r["package"] = ue3pkg.look(path)
    if r["package"]["status"] != "ok":
        # the header by itself, when only the tables did not hold together
        try:
            tag, v = struct.unpack_from("<II", head)
            if tag == ue3pkg.TAG:
                r["header"] = {"version": v & 0xFFFF, "licensee": v >> 16}
        except struct.error:
            pass
        r["verdict"] = {"no-tag": "encrypted", "error": "unreal, but our reader fails"}[r["package"]["status"]]
        return r
    p = ue3pkg.Package(path)
    r["expected_version"] = (p.version, p.licensee) == (472, 46)
    for key, cls in (("meshes", "SkeletalMesh"), ("textures", "Texture2D"), ("animations", "AnimSet")):
        r[key] = [{"name": e["path"], "bytes": e["size"]} for e in p.exports if e["class"].lower() == cls.lower()]
    r["materials"] = [e["path"] for e in p.exports if e["class"].startswith("Material")]
    r["verdict"] = "readable" if r["meshes"] else "readable, no SkeletalMesh listed"
    return r


def psk_facts(path):
    """Counts of a PSK's chunks, and whether they add up to a rigged mesh."""
    with open(path, "rb") as f:
        b = f.read()
    n, at = {}, 0
    while at + 32 <= len(b):
        name = b[at:at + 20].split(b"\0")[0].decode("latin-1")
        size, count = struct.unpack_from("<ii", b, at + 24)
        if size < 0 or count < 0 or at + 32 + size * count > len(b):
            return {"file": path, "rigged": False, "error": f"chunk {name} is cut short"}
        n[name] = count
        at += 32 + size * count
    faces = n.get("FACE0000", 0) + n.get("FACE3200", 0)
    return {"file": path, "points": n.get("PNTS0000", 0), "faces": faces, "bones": n.get("REFSKELT", 0),
            "weights": n.get("RAWWEIGHTS", 0), "normals": n.get("VTXNORMS", 0), "materials": n.get("MATT0000", 0),
            "rigged": bool(faces and n.get("REFSKELT") and n.get("RAWWEIGHTS", 0) >= n.get("PNTS0000", 0) > 0)}


def umodel(exe, path, out, game=None):
    """UE Viewer's export into a new folder.  spiritovod's build takes -vita,
    which its help does not list; the public one says the option is unknown.
    It finds the game by itself; if that gives no rigged PSK, tag mk is tried."""
    if not game:
        r = umodel(exe, path, out, "auto")
        return r if r["usable"] else {**umodel(exe, path, out, "mk"), "first_try": r}
    r = {"exe": exe, "sha1": sha1(exe)}

    def run(*a):
        try:
            q = subprocess.run([exe, *a], capture_output=True, timeout=120, cwd=os.path.dirname(exe) or ".")
            return q.returncode, (q.stdout + q.stderr).decode("utf-8", "replace")
        except subprocess.TimeoutExpired:
            return None, "no answer in 120 s"
        except OSError as e:
            return None, str(e)

    _, text = run("-version")
    r["version"] = text.splitlines()[1:2]
    _, tags = run("-taglist")
    r["game_tags"] = [s.strip() for s in tags.splitlines() if "mortal" in s.lower()]
    folder = os.path.join(out, "umodel-" + time.strftime("%Y%m%d-%H%M%S-") + game)
    os.makedirs(folder)
    args = ["-export", *([] if game == "auto" else [f"-game={game}"]), "-dds", "-nooverwrite", f"-path={os.path.dirname(os.path.abspath(path))}",
            f"-out={folder}", "-vita", os.path.basename(path)]
    code, text = run(*args)
    with open(os.path.join(folder, "umodel.log"), "w", encoding="utf-8") as f:
        f.write(text)
    made = [os.path.join(d, x) for d, _, xs in os.walk(folder) for x in xs]
    r.update(args=args, exit=code, folder=folder, psk=[psk_facts(x) for x in made if x.lower().endswith((".psk", ".pskx"))],
             pictures=sum(x.lower().endswith((".dds", ".tga", ".png")) for x in made))
    r["usable"] = any(x["rigged"] for x in r["psk"])
    return r


def text_of(r):
    k = r["package"]
    out = [f"File      {r['file']}", f"Size      {r['size']}   SHA-1 {r['sha1']}", f"Starts    {r['first_bytes']}"]
    if "same_as_encrypted" in r:
        out.append("Compared  " + ("THE SAME BYTES as the encrypted copy" if r["same_as_encrypted"] else
                                   f"different from the encrypted copy ({r['encrypted_size']} bytes)"))
    out.append(f"VERDICT   {r['verdict'].upper()}")
    if k["status"] != "ok":
        out.append(f"          {k['error']}" + (f"  header {r['header']}" if "header" in r else ""))
    else:
        out.append(f"Package   version {k['version']}/{k['licensee']}, {k['game'] or 'not a version we know'}, compression {k['compression']}, {k['exports']} objects")
        for key in ("meshes", "textures", "animations"):
            out.append(f"{key.capitalize():11}{len(r[key])}")
            out += [f"          {e['bytes']:>9}  {e['name']}" for e in r[key][:30]]
        out.append(f"Materials {len(r['materials'])}")
    if "umodel" in r:
        u = r["umodel"]
        out.append(f"UE Viewer exit {u['exit']}, {u['pictures']} pictures, {'a rigged PSK' if u['usable'] else 'NO rigged PSK'}  ({u['folder']})")
        out += [f"          {x}" for x in u["psk"]]
    return "\n".join(out)


def main():
    a = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    a.add_argument("file")
    a.add_argument("--out", default=".")
    a.add_argument("--encrypted")
    a.add_argument("--wait", type=float, default=0, metavar="MINUTES")
    a.add_argument("--umodel")
    a.add_argument("--game", help="UE Viewer's tag for the game, or auto (first auto, then mk)")
    o = a.parse_args()
    if not wait_for(o.file, o.wait):
        print(f"NO FILE   {o.file}")
        return 2
    r = inspect(o.file, o.encrypted)
    os.makedirs(o.out, exist_ok=True)
    if o.umodel and r["verdict"] != "encrypted":
        r["umodel"] = umodel(o.umodel, o.file, o.out, o.game)
    text = text_of(r)
    with open(os.path.join(o.out, "report.json"), "w", encoding="utf-8") as f:
        json.dump(r, f, indent=1)
    with open(os.path.join(o.out, "report.txt"), "w", encoding="utf-8") as f:
        f.write(text + "\n")
    print(text)
    if r["package"]["status"] != "ok":
        return 0 if r.get("umodel", {}).get("usable") else 1
    return 0 if r["meshes"] or r.get("umodel", {}).get("usable") else 3


if __name__ == "__main__":
    sys.exit(main())
