#!/usr/bin/env python3
"""Reads what is inside Unreal Engine 3 packages (.xxx, .upk), for the HD MODELS work.

    python tools/hdmodels/ue3pkg.py <file or folder>              one line a package
    python tools/hdmodels/ue3pkg.py <file> --list [--class Name]  its objects
    python tools/hdmodels/ue3pkg.py <file> --dump DIR [--class Name]
                                       each object's bytes, as the package has them
    add --json for a machine-readable report

Only the container is read: header, compressed chunks, names, imports, exports.
It does not decode meshes or textures, and it does not decrypt: a file with no
Unreal tag is reported as `no-tag` and left alone.

Field order for Mortal Kombat 2011 (version 472, licensee 46) follows UE Viewer's
source, Unreal/UnrealPackage/UnPackage3.cpp (Konstantin Nosov, MIT licence). Not
yet run on a real MK9 package, PC or Vita: see docs/research/MK9-VITA-ASSET-EXTRACTION.md.
Port code, not in the iOS binary. Python 3 only, no packages to install.
"""
import argparse
import collections
import json
import math
import os
import re
import struct
import sys
import zlib

TAG = 0x9E2A83C1
ZLIB, LZO, LZX = 1, 2, 4
MIDWAY = {(402, 30): "Mortal Kombat vs. DC", (472, 46): "Mortal Kombat (2011)",
          (573, 49): "Injustice", (677, 157): "Mortal Kombat X"}
MAX_COUNT = 4_000_000


class PackageError(Exception):
    pass


def lzo1x(src, size):
    """LZO1X decompression, written from the stream format's description
    (Documentation/staging/lzo.rst in the Linux kernel)."""
    out, i, n = bytearray(), 0, len(src)

    def more(i, base):
        while src[i] == 0:
            base += 255
            i += 1
        return base + src[i], i + 1

    def copy(dist, length):
        at = len(out) - dist
        if dist <= 0 or at < 0:
            raise PackageError("LZO: a match before the start")
        if dist >= length:
            out.extend(out[at:at + length])
        else:
            for k in range(length):
                out.append(out[at + k])

    try:
        state = 0
        if src[0] > 17:
            lit = src[0] - 17
            out += src[1:1 + lit]
            i, state = 1 + lit, min(lit, 4)
        while True:
            c = src[i]
            i += 1
            if c < 16:
                if state == 0:
                    lit = c + 3
                    if c == 0:
                        lit, i = more(i, 18)
                    out += src[i:i + lit]
                    i, state = i + lit, 4
                    continue
                h = src[i]
                i += 1
                if state == 4:
                    dist, length = (h << 2) + (c >> 2) + 2049, 3
                else:
                    dist, length = (h << 2) + (c >> 2) + 1, 2
                state = c & 3
            elif c < 64:
                if c >= 32:
                    length, base, long = (c & 31) + 2, 1, 33
                else:
                    length, base, long = (c & 7) + 2, 16384 + ((c & 8) << 11), 9
                if length == 2:
                    length, i = more(i, long)
                le = src[i] | src[i + 1] << 8
                i += 2
                dist, state = base + (le >> 2), le & 3
                if c < 32 and dist == 16384:
                    break
            else:
                h = src[i]
                i += 1
                if c >= 128:
                    length, dist = 5 + ((c >> 5) & 3), (h << 3) + ((c >> 2) & 7) + 1
                else:
                    length, dist = 3 + ((c >> 5) & 1), (h << 3) + ((c >> 2) & 7) + 1
                state = c & 3
            copy(dist, length)
            out += src[i:i + state]
            i += state
            if len(out) > size:
                raise PackageError("LZO: more data than announced")
    except IndexError:
        raise PackageError("LZO: the data ends early") from None
    if len(out) != size or i != n:
        raise PackageError(f"LZO: {len(out)} bytes for {size}, {i} read of {n}")
    return bytes(out)


def inflate(data, size, method):
    if method & ZLIB:
        try:
            out = zlib.decompress(data)
        except zlib.error as e:
            raise PackageError(f"zlib: {e}") from None
        if len(out) != size:
            raise PackageError(f"zlib: {len(out)} bytes for {size}")
        return out
    if method & LZO:
        return lzo1x(data, size)
    raise PackageError(f"compression {method} is not supported (LZX, or unknown)")


class Reader:
    def __init__(self, data, at=0, end="<"):
        self.b, self.at, self.end = data, at, end

    def _get(self, f):
        s = struct.calcsize(f)
        if self.at < 0 or self.at + s > len(self.b):
            raise PackageError(f"read past the end at 0x{self.at:x}")
        v = struct.unpack_from(self.end + f, self.b, self.at)[0]
        self.at += s
        return v

    def i32(self): return self._get("i")
    def u32(self): return self._get("I")
    def u64(self): return self._get("Q")

    def skip(self, n):
        self.at += n
        if self.at > len(self.b):
            raise PackageError("skipped past the end")

    def count(self, what, most=MAX_COUNT):
        n = self.i32()
        if not 0 <= n <= most:
            raise PackageError(f"{what}: {n} is not a count")
        return n

    def string(self):
        n = self.i32()
        if abs(n) > 65536:
            raise PackageError(f"a string of {n} letters")
        size = n if n >= 0 else -n * 2
        if self.at + size > len(self.b):
            raise PackageError("a string past the end")
        raw = self.b[self.at:self.at + size]
        self.at += size
        code = "latin-1" if n >= 0 else ("utf-16-le" if self.end == "<" else "utf-16-be")
        return raw.decode(code, "replace").rstrip("\0")


def chunk(data, at, end, method):
    """One compressed chunk: tag, block size, two totals, the blocks' sizes, the blocks."""
    r = Reader(data, at, end)
    if r.u32() != TAG:
        raise PackageError(f"no chunk tag at 0x{at:x}")
    block, csize, usize = r.u32(), r.u32(), r.u32()
    if block == TAG:
        block = 0x20000
    if not block or usize > 1 << 31:
        raise PackageError("a chunk header that makes no sense")
    sizes = [(r.u32(), r.u32()) for _ in range((usize + block - 1) // block)]
    if sum(c for c, _ in sizes) != csize or sum(u for _, u in sizes) != usize:
        raise PackageError("the chunk's blocks do not add up")
    out = []
    for c, u in sizes:
        if r.at + c > len(data):
            raise PackageError("a block past the end")
        out.append(inflate(data[r.at:r.at + c], u, method))
        r.at += c
    return b"".join(out)


class Package:
    def __init__(self, path):
        with open(path, "rb") as f:
            data = f.read()
        self.path, self.size, self.whole = path, len(data), None
        if len(data) < 16:
            raise PackageError("too short")
        self.end = {TAG: "<"}.get(struct.unpack_from("<I", data)[0]) or \
                   {TAG: ">"}.get(struct.unpack_from(">I", data)[0])
        if not self.end:
            raise NoTag(data)
        if struct.unpack_from(self.end + "I", data, 4)[0] in (0x20000, TAG):
            data = self._whole(data)
        self.data = data
        self._header()
        self._tables()

    def _whole(self, data):
        """A file that is one chunk from its first byte: the method is not
        written anywhere, so the one that gives a package is taken."""
        for name, method in (("zlib", ZLIB), ("lzo", LZO)):
            try:
                out = chunk(data, 0, self.end, method)
            except PackageError:
                continue
            if len(out) > 4 and struct.unpack_from(self.end + "I", out)[0] == TAG:
                self.whole = name
                return out
        raise PackageError("compressed whole, not with zlib or LZO")

    def _header(self):
        r = Reader(self.data, 4, self.end)
        v = r.u32()
        self.version, self.licensee = v & 0xFFFF, v >> 16
        self.game = MIDWAY.get((self.version, self.licensee))
        mk = self.mk = self.game is not None
        if self.version >= 677 and mk:
            raise PackageError("Mortal Kombat X tables are not read")
        self.headers = r.i32() if self.version >= 249 else 0
        self.midway = 0
        if mk:
            r.skip(4)
            self.midway = r.i32()
            if self.version >= 596:
                r.skip(16)
        self.group = r.string() if self.version >= 269 else ""
        self.flags = r.u32()
        self.names_n, self.names_at = r.count("names"), r.i32()
        self.exports_n, self.exports_at = r.count("exports"), r.i32()
        self.imports_n, self.imports_at = r.count("imports"), r.i32()
        short = False
        if mk:
            r.skip(4 * ((self.version >= 524) + (self.midway >= 16) + (self.version >= 391)
                        + 3 * (self.version >= 482) + (self.version >= 484)))
            short = self.version >= 472
        if not short:
            if self.version >= 415:
                r.skip(4)
            if self.version >= 623:
                r.skip(12)
            if self.version >= 584:
                r.skip(4)
        r.skip(16)                                      # guid
        if not short:
            r.skip(12 * r.count("generations", 10000))
        self.engine = r.i32() if self.version >= 245 else 0
        self.cooker = r.i32() if self.version >= 277 else 0
        self.method, chunks = 0, []
        if self.version >= 334:
            self.method = r.u32()
            chunks = [tuple(r.u32() for _ in range(4)) for _ in range(r.count("chunks", 100000))]
        self.chunks = len(chunks)
        if self.method and chunks:
            total = max(u + us for u, us, _, _ in chunks)
            if total > 1 << 31:
                raise PackageError("chunks larger than 2 GB")
            out = bytearray(total)
            first = min(u for u, _, _, _ in chunks)
            out[:first] = self.data[:first]
            for u, us, c, _ in chunks:
                got = chunk(self.data, c, self.end, self.method)
                if len(got) != us:
                    raise PackageError(f"a chunk of {len(got)} bytes for {us}")
                out[u:u + us] = got
            self.data = bytes(out)

    def _name(self, r):
        i, n = r.i32(), r.i32()
        if not 0 <= i < len(self.names):
            raise PackageError(f"name {i} of {len(self.names)}")
        return self.names[i] + (f"_{n - 1}" if n > 0 else "")

    def _tables(self):
        r = Reader(self.data, self.names_at, self.end)
        self.names = []
        for _ in range(self.names_n):
            self.names.append(r.string())
            r.skip(8 if self.version >= 195 else 4)
        r.at = self.imports_at
        self.imports = []
        for _ in range(self.imports_n):
            pkg, cls = self._name(r), self._name(r)
            outer = r.i32()
            self.imports.append({"package": pkg, "class": cls, "outer": outer, "name": self._name(r)})
        r.at = self.exports_at
        self.exports = [self._export(r) for _ in range(self.exports_n)]
        for e in self.exports:
            if e["size"] < 0 or e["size"] and not 0 < e["at"] <= len(self.data) - e["size"]:
                raise PackageError(f"object {e['name']} is outside the package")
            e["class"] = self._class(e.pop("_class"))
            e["path"] = self._path(e)

    def _export(self, r):
        cls = r.i32()
        r.skip(4)
        e = {"_class": cls, "outer": r.i32(), "name": self._name(r)}
        if self.version >= 220:
            r.skip(4)
        if self.mk and self.version >= 573:
            r.skip(4)
        r.skip(8 if self.version >= 195 else 4)
        e["size"] = r.i32()
        e["at"] = r.i32() if e["size"] or self.version >= 249 else 0
        if self.version < 543 or self.mk:
            r.skip(12 * r.count("components", 100000))
        if self.version >= 247:
            r.skip(4)
        if self.mk and self.version >= 446:
            r.skip(16)
            return e
        if self.version >= 322:
            r.skip(4 * r.count("net objects", 1000000) + 16)
        if self.version >= 475:
            r.skip(4)
        return e

    def _class(self, i):
        if i == 0:
            return "Class"
        t, k = (self.exports, i - 1) if i > 0 else (self.imports, -i - 1)
        if k >= len(t):
            raise PackageError(f"class {i} does not exist")
        return t[k]["name"]

    def _path(self, e):
        parts, seen = [e["name"]], 0
        while e["outer"] > 0 and seen < 64:
            if e["outer"] > len(self.exports):
                raise PackageError("an outer that does not exist")
            e = self.exports[e["outer"] - 1]
            parts.append(e["name"])
            seen += 1
        return ".".join(reversed(parts))

    def report(self):
        return {"file": self.path, "status": "ok", "size": self.size, "version": self.version,
                "licensee": self.licensee, "game": self.game, "midway": self.midway,
                "endian": "little" if self.end == "<" else "big", "engine": self.engine,
                "cooker": self.cooker, "compression": self.whole or
                {0: "none", 1: "zlib", 2: "lzo", 4: "lzx"}.get(self.method, str(self.method)),
                "chunks": self.chunks, "names": self.names_n, "imports": self.imports_n,
                "exports": self.exports_n,
                "classes": dict(collections.Counter(e["class"] for e in self.exports).most_common())}


class NoTag(PackageError):
    """Not an Unreal package as it stands: encrypted, or something else."""
    def __init__(self, data):
        head = data[:65536]
        c = collections.Counter(head)
        self.entropy = -sum(k / len(head) * math.log2(k / len(head)) for k in c.values())
        super().__init__(f"no Unreal tag, {self.entropy:.2f} bits a byte")


def look(path):
    try:
        return Package(path).report()
    except NoTag as e:
        return {"file": path, "status": "no-tag", "entropy": round(e.entropy, 2), "error": str(e)}
    except (PackageError, struct.error, MemoryError) as e:
        return {"file": path, "status": "error", "error": str(e)}


def files(path):
    if os.path.isfile(path):
        return [path]
    return sorted(os.path.join(d, n) for d, _, ns in os.walk(path) for n in ns
                  if n.lower().endswith((".xxx", ".upk")))


def dump(p, chosen, folder):
    os.makedirs(folder, exist_ok=True)
    done = 0
    for k, e in enumerate(chosen):
        if not e["size"]:
            continue
        name = re.sub(r"[^\w.-]", "_", f"{e['path']}.{e['class']}")[-150:]
        out = os.path.join(folder, f"{k:05d}_{name}")
        with open(out, "xb") as f:                      # never over a file that is there
            f.write(p.data[e["at"]:e["at"] + e["size"]])
        done += 1
    return done


def main():
    a = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    a.add_argument("path")
    a.add_argument("--list", action="store_true")
    a.add_argument("--dump", metavar="DIR")
    a.add_argument("--class", dest="cls")
    a.add_argument("--json", action="store_true")
    o = a.parse_args()
    if o.list or o.dump:
        try:
            p = Package(o.path)
        except (PackageError, struct.error) as e:
            sys.exit(f"{o.path}: {e}")
        chosen = [e for e in p.exports if not o.cls or e["class"].lower() == o.cls.lower()]
        if o.dump:
            print(f"{dump(p, chosen, o.dump)} objects written to {o.dump}")
        elif o.json:
            print(json.dumps(chosen, indent=1))
        else:
            for e in chosen:
                print(f"{e['class']:28} {e['size']:>10} @{e['at']:<10} {e['path']}")
        return
    got = [look(f) for f in files(o.path)]
    if not got:
        sys.exit("no .xxx or .upk files there")
    if o.json:
        print(json.dumps(got, indent=1))
    else:
        for r in got:
            print(f"{r['status']:7} {os.path.basename(r['file']):40}", r.get("error") or
                  f"v{r['version']}/{r['licensee']} {r['compression']} {r['exports']} objects, "
                  f"{r['classes'].get('SkeletalMesh', 0)} skeletal meshes, {r['classes'].get('Texture2D', 0)} textures")
        print(dict(collections.Counter(r["status"] for r in got)))
    if any(r["status"] != "ok" for r in got):
        sys.exit(1)


if __name__ == "__main__":
    main()
