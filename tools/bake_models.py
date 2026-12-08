#!/usr/bin/env python3
"""Bake a licensed model you own into the game, for builds you make or release (3.6.10.36).

    python3 tools/bake_models.py JETSKI.zip [OUT.h]

Writes src/private/model_jetski.h (git ignores src/private/: never commit it). The game compiles it in when it is
there (jetski.h), on every build but the web's, and uses it when no models folder holds the model.

Why this way: the jetski's licence (TurboSquid's, 3DLowPoly's) allows it only inside a compiled game, in a format
public software can't open, with reasonable measures against taking it out, and never as a file anyone can download.
So nothing of the zip, the OBJ or the PNG goes in: the triangles are worked out here exactly as the game's own loader
works them out (modelload.h: turned to face +z, stood on y = 0, 3.1 m long, a colour a corner from the base-colour
texture), packed as the game's vertices, and scrambled, then compiled into the program.

The release workflow runs this on each build machine from the private repository davkdavk/fogcityfury-private (the
PRIVATE_MODELS_TOKEN secret) and throws the checkout away; your own builds (the 360's) run it on the zip you have.
Standard library only.
"""
import io, os, re, struct, sys, zipfile, zlib

KEY0 = 0x5EA5F1E7


def files_of(data, depth=0):
    """every file in a zip (and in a zip inside it), by its name without folders"""
    out = {}
    with zipfile.ZipFile(io.BytesIO(data)) as z:
        for i in z.infolist():
            if i.is_dir():
                continue
            b = z.read(i); base = i.filename.rsplit("/", 1)[-1]
            if base.lower().endswith(".zip") and depth < 1:
                out.update(files_of(b, depth + 1))
            else:
                out[base] = b
    return out


def png(data):
    """8-bit RGB or RGBA, not interlaced (as modelload.h): width, height, bytes a pixel, pixels"""
    assert data[:8] == b"\x89PNG\r\n\x1a\n", "not a PNG"
    p, idat, w = 8, b"", None
    while p + 12 <= len(data):
        n = struct.unpack(">I", data[p:p + 4])[0]; t = data[p + 4:p + 8]; c = data[p + 8:p + 8 + n]
        if t == b"IHDR":
            w, h, bd, ct, _, _, il = struct.unpack(">IIBBBBB", c); assert bd == 8 and ct in (2, 6) and il == 0, "PNG kind"
        elif t == b"IDAT":
            idat += c
        elif t == b"IEND":
            break
        p += 12 + n
    bpp = 3 if ct == 2 else 4; stride = w * bpp; raw = zlib.decompress(idat); px = bytearray(stride * h); prev = bytearray(stride)
    for y in range(h):
        ft = raw[y * (stride + 1)]; line = bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        for i in range(stride):
            a = line[i - bpp] if i >= bpp else 0; b = prev[i]; c = prev[i - bpp] if i >= bpp else 0
            if ft == 1: line[i] = (line[i] + a) & 255
            elif ft == 2: line[i] = (line[i] + b) & 255
            elif ft == 3: line[i] = (line[i] + ((a + b) >> 1)) & 255
            elif ft == 4:
                pa, pb, pc = abs(b - c), abs(a - c), abs(a + b - 2 * c)
                line[i] = (line[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        px[y * stride:(y + 1) * stride] = line; prev = line
    return w, h, bpp, bytes(px)


def f32(x):
    return struct.unpack("<f", struct.pack("<f", x))[0]


def obj(text, tex, fwd="+x", length=3.1):
    P, N, U, V, corners = [], [], [], [], []
    for l in text.splitlines():
        if l.startswith("v "):
            P.append([f32(float(x)) for x in l.split()[1:4]])
        elif l.startswith("vt "):
            q = l.split(); U.append(f32(float(q[1]))); V.append(f32(float(q[2])))
        elif l.startswith("vn "):
            N.append([f32(float(x)) for x in l.split()[1:4]])
        elif l.startswith("f "):
            f = []
            for c in l.split()[1:]:
                a = c.split("/"); f.append((int(a[0]) - 1, int(a[1]) - 1 if len(a) > 1 and a[1] else -1, int(a[2]) - 1 if len(a) > 2 and a[2] else -1))
            for k in range(1, len(f) - 1):
                corners += [f[0], f[k], f[k + 1]]
    turn = {"+x": lambda p: [p[2], p[1], p[0]], "-x": lambda p: [-p[2], p[1], -p[0]], "-z": lambda p: [-p[0], p[1], -p[2]], "+z": lambda p: p}[fwd]
    P = [turn(p) for p in P]; N = [turn(n) for n in N]
    lo = [min(p[i] for p in P) for i in range(3)]; hi = [max(p[i] for p in P) for i in range(3)]
    sc = length / max(1e-4, hi[2] - lo[2]); c0 = [(lo[0] + hi[0]) * 0.5, lo[1], (lo[2] + hi[2]) * 0.5]
    tw, th, bpp, px = tex if tex else (0, 0, 0, b"")
    seen, verts, idx = {}, [], []
    for c in corners:
        if c in seen:
            idx.append(seen[c]); continue
        assert len(verts) < 65535, "too many corners"
        p = [(P[c[0]][i] - c0[i]) * sc for i in range(3)]; n = N[c[2]] if c[2] >= 0 else [0, 1, 0]; col = [0.8, 0.8, 0.8]
        if c[1] >= 0 and tex:
            u = U[c[1]] - __import__("math").floor(U[c[1]]); w = V[c[1]] - __import__("math").floor(V[c[1]])
            x = min(tw - 1, int(u * tw)); y = min(th - 1, int((1 - w) * th)); o = (y * tw + x) * bpp; col = [px[o] / 255.0, px[o + 1] / 255.0, px[o + 2] / 255.0]
        seen[c] = len(verts); idx.append(len(verts)); verts.append(p + list(n) + col)
    return verts, idx


def main():
    if len(sys.argv) < 2:
        print(__doc__); sys.exit(1)
    src = sys.argv[1]; root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    out = sys.argv[2] if len(sys.argv) > 2 else os.path.join(root, "src", "private", "model_jetski.h")
    files = files_of(open(src, "rb").read())
    objs = [k for k in files if k.lower().endswith(".obj")]; objs.sort(key=lambda k: "jetski" not in k.lower())
    assert objs, "no .obj in " + src
    texs = [k for k in files if k.lower().endswith(".png") and "basecolor" in k.lower()]; texs.sort(key=lambda k: "1001" not in k)
    verts, idx = obj(files[objs[0]].decode("utf-8", "replace"), png(files[texs[0]]) if texs else None)
    words = [struct.unpack("<I", struct.pack("<f", x))[0] for v in verts for x in v] + idx
    k = KEY0; data = []
    for wd in words:   # scrambled: a running key, so the numbers in the program read as nothing
        k = (k * 1664525 + 1013904223) & 0xFFFFFFFF; data.append(wd ^ k)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, "w") as f:
        f.write("// generated by tools/bake_models.py from a model its owner holds a licence for. NEVER COMMIT THIS FILE\n")
        f.write("// (src/private/ is ignored by git): the licence allows it only compiled into the game\n#pragma once\n#include <cstdint>\n")
        f.write("namespace baked_jetski {\nstatic const unsigned NV = %d, NI = %d; static const uint32_t KEY = 0x%08Xu;\nstatic const uint32_t D[] = {\n" % (len(verts), len(idx), KEY0))
        for i in range(0, len(data), 12):
            f.write("".join("0x%08Xu," % d for d in data[i:i + 12]) + "\n")
        f.write("};\n}\n")
    print("baked %s: %d triangles, %d corners -> %s" % (os.path.basename(objs[0]), len(idx) // 3, len(verts), out))


if __name__ == "__main__":
    main()
