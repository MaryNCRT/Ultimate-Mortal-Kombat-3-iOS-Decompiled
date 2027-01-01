#!/usr/bin/env python3
"""The pictures and sounds of Rain's moves and of his and Noob's animalities,
from the player's own games.

    python tools/build/rain_fx.py "<Mortal Kombat Trilogy HD>" "<UMK3 web game>"
                                  <textures folder> <sounds folder>

Port, not in the binary: Rain is not in the iOS game, and Noob has no
animality there. Rain's orb, its splash, its drops and his lightning are the
sprites of chars/rain/sprites.sff in Mortal Kombat Trilogy HD; the fire of the
change, the skull, the crack and the sounds are in the UMK3 web game's
rom-assets (the animals themselves are models: animals.py). They are never part of this tree: this only writes them where the game looks for them.
Without them the moves work, unseen and unheard.

Each picture is square with its axis at the centre, so Particles.c draws it by
its centre alone. `KINDS` has, for each letter, the sprite group, its numbers,
the square's side in the sprite's pixels and the picture's side. Trilogy HD is
4.8 times the arcade's pixels.
"""
import io
import json
import os
import struct
import sys
import wave

from PIL import Image, ImageFilter, ImageMath

KINDS = {
    #       group  first last  square picture
    "o": (101, 5300, 5310, 512, 512),      # the orb
    "s": (102, 5300, 5305, 1024, 1024),    # its splash
    "d": (103, 5300, 5313, 256, 256),      # its drops, falling and landing
    "b": (111, 5300, 5303, 3072, 1024),    # the lightning coming down
    "r": (111, 5304, 5309, 1280, 1024),    # its rings on the floor
}


class Sff:
    """An SFF v2 file, as much of it as these sprites need."""

    def __init__(self, path):
        self.f = open(path, "rb")
        head = self.f.read(512)
        so, ns, po, np, self.lo, _, self.to, _ = struct.unpack_from("<8I", head, 36)
        self.f.seek(so)
        data = self.f.read(ns * 28)
        self.list = [struct.unpack_from("<4H2hHBBIIHH", data, i * 28) for i in range(ns)]
        self.by = {(r[0], r[1]): r for r in self.list}
        self.f.seek(po)
        data = self.f.read(np * 16)
        self.pal = [struct.unpack_from("<4HII", data, i * 16)[3:] for i in range(np)]

    def palette(self, i):
        link, off, size = self.pal[i]
        if size == 0:
            return self.palette(link)
        self.f.seek(self.lo + off)
        raw = self.f.read(size).ljust(1024, b"\0")
        return [(raw[4 * k], raw[4 * k + 1], raw[4 * k + 2], 255 if k else 0)
                for k in range(256)]

    def image(self, key):
        r = self.by[key]
        own = self.list[r[6]] if r[10] == 0 and r[6] else r
        w, h, fmt, off, size, pal, flags = own[2], own[3], own[7], own[9], own[10], own[11], own[12]
        self.f.seek((self.to if flags & 1 else self.lo) + off)
        raw = self.f.read(size)
        if fmt in (10, 11, 12):
            im = Image.open(io.BytesIO(raw[4:]))
            if fmt != 10:
                return im.convert("RGBA"), r[4], r[5]
            index = list(im.getdata())
            w, h = im.size
        elif fmt == 4:
            index = lz5(raw[4:], w * h)
        else:
            raise SystemExit("sprite %s: format %d is not read here" % (key, fmt))
        table = self.palette(pal)
        im = Image.new("RGBA", (w, h))
        im.putdata([table[v] for v in index])
        return im, r[4], r[5]


def lz5(b, n):
    out = bytearray()
    i = bits = count = 0
    while i < len(b) and len(out) < n:
        control = b[i]
        i += 1
        for k in range(8):
            if i >= len(b) or len(out) >= n:
                break
            d = b[i]
            i += 1
            if control >> k & 1:
                if d & 0x3f == 0:
                    off = (d << 2 | b[i]) + 1
                    length = b[i + 1] + 3
                    i += 2
                else:
                    bits |= (d & 0xc0) >> (count * 2)
                    count += 1
                    length = (d & 0x3f) + 1
                    if count == 4:
                        off = bits + 1
                        bits = count = 0
                    else:
                        off = b[i] + 1
                        i += 1
                for _ in range(length):
                    out.append(out[-off])
            elif d & 0xe0 == 0:
                out += bytes([d & 0x1f]) * (b[i] + 8)
                i += 1
            else:
                out += bytes([d & 0x1f]) * (d >> 5)
    return bytes(out[:n]).ljust(n, b"\0")


# ---------------------------------------------------------------- the animals
#
# One unit here is 0.8 of an arcade pixel, as in Particles.c.

def save(im, out, name):
    if name[0] in SOFT and name[1:].isdigit():
        im = soften(im, SOFT[name[0]])
    im.save(os.path.join(out, name + ".png"))


SOFT = {"o": 6, "s": 4, "d": 3}             # half their painted pixel, about


def soften(im, r):
    """The water's sprites are small ones enlarged: their squares rounded off."""
    im = im.convert("RGBA")
    a = im.getchannel("A")
    c = Image.composite(im.convert("RGB"), Image.new("RGB", im.size), a)
    blur = ImageFilter.GaussianBlur(r)
    c, a = c.filter(blur), a.filter(blur)
    cs = [ImageMath.lambda_eval(lambda v: v["min"](v["x"] * 255 / v["max"](v["a"], 1), 255), x=ch, a=a).convert("L")
          for ch in c.split()]
    return Image.merge("RGBA", cs + [a])


def unblack(im):
    """A flame painted on black: the black becomes what is seen through it."""
    r, g, b, a = [c.load() for c in im.split()]
    out = Image.new("RGBA", im.size)
    o = out.load()
    for y in range(im.size[1]):
        for x in range(im.size[0]):
            m = max(r[x, y], g[x, y], b[x, y])
            if a[x, y] and m:
                o[x, y] = (r[x, y] * 255 // m, g[x, y] * 255 // m, b[x, y] * 255 // m, a[x, y] * m // 255)
    return out


def change(web, out):
    """f0..13 the fire of the change, k0 the skull, t0 the crack."""
    sheet = Image.open(os.path.join(web, "hd", "animality", "blast.webp")).convert("RGBA")
    #       x in the sheet, width, height; what the flame stands on, in it
    fire = [(1, 116, 112, 46, 86), (119, 124, 125, 49, 99), (245, 126, 133, 49, 107),
            (373, 127, 150, 50, 124), (502, 136, 166, 52, 140), (640, 142, 176, 53, 150),
            (784, 145, 179, 55, 154), (931, 145, 182, 55, 157), (1078, 144, 184, 55, 158),
            (1224, 144, 185, 55, 160), (1370, 147, 179, 56, 155), (1519, 141, 152, 56, 133),
            (1662, 78, 80, 31, 58), (1742, 73, 54, 29, 33)]
    for k, (x, w, h, ax, ay) in enumerate(fire):
        sq = Image.new("RGBA", (340, 340))
        sq.paste(sheet.crop((x, 1, x + w, 1 + h)), (170 - ax - 10, 170 - ay - 11))
        sq = unblack(sq)
        save(sq, out, "f%d" % k)
    sheet = Image.open(os.path.join(web, "hd", "animality", "arcade",
                                    "centipede.webp")).convert("RGBA")
    for name, x, w, h, side in (("k0", 359, 24, 24, 32), ("t0", 435, 100, 18, 120)):
        sq = Image.new("RGBA", (3 * side, 3 * side))
        sq.paste(sheet.crop((x, 1890, x + 3 * w, 1890 + 3 * h)),
                 (3 * (side - w) // 2, 3 * (side - h) // 2))
        save(sq, out, name)


# ----------------------------------------------------------------- the sounds

SOUNDS = [
    ("arcade/arcade", "f24.12", "rain_bolt"),
    ("arcade/arcade", "f24.21", "rain_orb"),
    ("arcade/arcade", "f24.22", "rain_orb_hit"),
    ("our-fx/fighters", "mkt.animality.elephant", "rain_elephant"),
    ("our-fx/fighters", "our.skullRoll", "noob_skull"),
]


def sounds(web, out):
    """Mono 16-bit samples in one pack, written as the game's own: 8 bits."""
    for pack, cue, name in SOUNDS:
        base = os.path.join(web, "sound-hd", *pack.split("/"))
        with open(base + ".json", encoding="utf-8") as f:
            index = json.load(f)
        e = index["cues"][cue]
        with open(base + ".bin", "rb") as f:
            f.seek(e["offset"] * 2)
            raw = f.read(e["length"] * 2)
        v = struct.unpack("<%dh" % (len(raw) // 2), raw)
        top = max(1, max(abs(x) for x in v))
        with wave.open(os.path.join(out, name + ".wav"), "wb") as w:
            w.setnchannels(1)
            w.setsampwidth(1)
            w.setframerate(index["rate"] // 2)
            w.writeframes(bytes(128 + int(110.0 * (v[i] + v[i + 1]) / 2 / top)
                                for i in range(0, len(v) - 1, 2)))


def main():
    if len(sys.argv) != 5:
        raise SystemExit(__doc__)
    sff = Sff(os.path.join(sys.argv[1], "chars", "rain", "sprites.sff"))
    web = os.path.join(sys.argv[2], "game", "rom-assets")
    out = sys.argv[3]
    os.makedirs(out, exist_ok=True)
    os.makedirs(sys.argv[4], exist_ok=True)
    for kind, (group, first, last, side, size) in KINDS.items():
        for n in range(first, last + 1):
            im, ax, ay = sff.image((group, n))
            sheet = Image.new("RGBA", (side, side))
            sheet.paste(im, (side // 2 - ax, side // 2 - ay))
            if size != side:
                sheet = sheet.resize((size, size), Image.LANCZOS)
            save(sheet, out, "%s%d" % (kind, n - first))
    change(web, out)
    sounds(web, sys.argv[4])
    print("rain_fx: %d pictures in %s" % (len(os.listdir(out)), out))


if __name__ == "__main__":
    main()
