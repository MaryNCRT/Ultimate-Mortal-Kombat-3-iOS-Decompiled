#!/usr/bin/env python3
"""python tools/hdmodels/test_ue3pkg.py [folder with real .upk/.xxx]

Made-up packages with Mortal Kombat 2011's header (472/46), as UE Viewer's source
reads it: this proves the reader does what that source says, not that a real MK9
package is so.  With a folder, up to 60 of its packages must open too."""
import os
import struct
import sys
import tempfile
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ue3pkg as u  # noqa: E402


def make(end="<", method=0, version=472, licensee=46):
    i = lambda *v: struct.pack(end + "i" * len(v), *v)
    s = lambda t: i(len(t) + 1) + t.encode() + b"\0"
    names = ["None", "Core", "Class", "Engine", "SkeletalMesh", "Texture2D", "Scorpion_E", "Body"]
    nt = b"".join(s(n) + b"\0" * 8 for n in names)
    im = i(1, 0, 2, 0, 0, 4, 0) + i(1, 0, 2, 0, 0, 5, 0)
    mesh, tex = b"MESHDATA", b"TEX"

    def head(names_at, exports_at, imports_at, chunks):
        return (struct.pack(end + "II", u.TAG, version | licensee << 16) + i(0) + b"MK  " + i(36) + s("None") + i(8)
                + i(len(names), names_at, 2, exports_at, 2, imports_at) + i(0, 0) + b"G" * 16 + i(1, 2, method)
                + i(len(chunks)) + b"".join(i(*c) for c in chunks))

    def body(at):
        n, e = at, at + len(nt) + len(im)
        export = lambda c, name, num, outer, size, where, comp: (
            i(c, 0, outer, name, num, 0) + b"\0" * 8 + i(size, where, comp) + i(7, 0, 1) * comp + i(0) + b"g" * 16)
        end_ = e + 2 * 64 + 12
        ex = export(-1, 6, 0, 0, len(mesh), end_, 1) + export(-2, 7, 3, 1, len(tex), end_ + len(mesh), 0)
        assert len(ex) == 2 * 64 + 12
        return nt + im + ex + mesh + tex, (n, e, at + len(nt))

    if not method:
        at = len(head(0, 0, 0, []))
        data, where = body(at)
        return head(*where, []) + data
    at = len(head(0, 0, 0, [(0,) * 4]))
    data, where = body(at)
    parts = [data[k:k + 100] for k in range(0, len(data), 100)]
    z = [zlib.compress(p) for p in parts]
    c = struct.pack(end + "III", u.TAG, 100, sum(map(len, z))) + i(len(data)) + b"".join(i(len(a), len(b)) for a, b in zip(z, parts)) + b"".join(z)
    return head(*where, [(at, len(data), at, len(c))]) + c


def main():
    with tempfile.TemporaryDirectory() as d:
        f = os.path.join(d, "CHAR_Test.xxx")

        def look(data):
            with open(f, "wb") as h:
                h.write(data)
            return u.look(f)

        for end in "<>":
            for method in (0, 1):
                r = look(make(end, method))
                assert r["status"] == "ok", r
                assert (r["game"], r["midway"], r["exports"]) == ("Mortal Kombat (2011)", 36, 2), r
                p = u.Package(f)
                assert [(e["class"], e["path"]) for e in p.exports] == [("SkeletalMesh", "Scorpion_E"), ("Texture2D", "Scorpion_E.Body_2")]
                assert [p.data[e["at"]:e["at"] + e["size"]] for e in p.exports] == [b"MESHDATA", b"TEX"]
        whole = make()
        z = zlib.compress(whole)
        assert look(struct.pack("<6I", u.TAG, 0x20000, len(z), len(whole), len(z), len(whole)) + z)["compression"] == "zlib"
        assert look(os.urandom(70000))["status"] == "no-tag"
        assert look(make()[:200])["status"] == "error"
        assert look(make(method=1)[:-20])["status"] == "error"
        # literals, then a match of 4 at distance 4, then the end mark
        assert u.lzo1x(bytes([21]) + b"abcd" + bytes([0x6C, 0, 0x11, 0, 0]), 8) == b"abcdabcd"
        for bad in (b"\x15abc", bytes([21]) + b"abcd" + bytes([0x6C, 9, 0x11, 0, 0])):
            try:
                u.lzo1x(bad, 8)
            except u.PackageError:
                continue
            raise AssertionError("bad LZO data was taken")
    print("ue3pkg: ok")
    if len(sys.argv) > 1:
        fs = u.files(sys.argv[1])
        fs = fs[::max(1, len(fs) // 60)][:60]
        r = [u.look(x) for x in fs]
        bad = [x for x in r if x["status"] != "ok"]
        print(f"real packages: {len(r) - len(bad)} of {len(r)}", {c: sum(x.get('compression') == c for x in r) for c in ("none", "zlib", "lzo")})
        assert not bad, bad[:3]


main()
