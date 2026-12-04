#!/usr/bin/env python3
"""Bake a model you hold a licence for into the game, on your own machine only.

    python3 tools/private_model.py jetski /path/to/jetski.zip

Some models may be shipped only inside a compiled game (3DLowPoly's licence, for one): their data must never be
committed to this public repository. This script reads the model from your copy (the zip as you downloaded it, or
a folder with the .obj and the textures in it) and writes src/private/model_<name>.h, which git ignores. A build on
a machine that has that file uses the model; one without it (GitHub's builds) uses the game's own.

What is kept: the triangles, their normals, and a colour per corner taken from the base colour texture (the game
draws it with the materials it has, not with the texture). The model is turned to face +z, stood on y = 0 and
scaled to `length` metres long.

Only Python's standard library is used (PNG: 8-bit RGB or RGBA, not interlaced).
"""
import io, os, struct, sys, zipfile, zlib

KNOWN = {   # name: (obj file, base colour texture, length in metres, the model's forward axis)
    "jetski": ("Jet_Ski.obj", "FINAL_jetski_1001_BaseColor.png", 3.1, "+x"),
}

def png(data):
    if data[:8] != b"\x89PNG\r\n\x1a\n": raise ValueError("not a PNG")
    p = 8; idat = b""; w = h = ct = 0
    while p < len(data):
        n, t = struct.unpack(">I4s", data[p:p + 8]); c = data[p + 8:p + 8 + n]; p += 12 + n
        if t == b"IHDR":
            w, h, bd, ct, _, _, il = struct.unpack(">IIBBBBB", c)
            if bd != 8 or ct not in (2, 6) or il: raise ValueError("only 8-bit RGB/RGBA, not interlaced")
        elif t == b"IDAT": idat += c
        elif t == b"IEND": break
    bpp = 3 if ct == 2 else 4; raw = zlib.decompress(idat); stride = w * bpp
    out = bytearray(h * stride); prev = bytearray(stride); q = 0
    for y in range(h):
        f = raw[q]; line = bytearray(raw[q + 1:q + 1 + stride]); q += 1 + stride
        for i in range(stride):
            a = line[i - bpp] if i >= bpp else 0; b = prev[i]; c = prev[i - bpp] if i >= bpp else 0
            if f == 1: line[i] = (line[i] + a) & 255
            elif f == 2: line[i] = (line[i] + b) & 255
            elif f == 3: line[i] = (line[i] + ((a + b) >> 1)) & 255
            elif f == 4:
                pa, pb, pc = abs(b - c), abs(a - c), abs(a + b - 2 * c)
                line[i] = (line[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        out[y * stride:(y + 1) * stride] = line; prev = line
    return w, h, bpp, bytes(out)

def files(src):
    """name -> bytes, from a zip (and any zip inside it) or a folder"""
    got = {}
    def add_zip(z):
        for n in z.namelist():
            if n.endswith("/"): continue
            b = z.read(n)
            if n.lower().endswith(".zip"): add_zip(zipfile.ZipFile(io.BytesIO(b)))
            else: got[os.path.basename(n)] = b
    if os.path.isdir(src):
        for root, _, fs in os.walk(src):
            for f in fs:
                b = open(os.path.join(root, f), "rb").read()
                if f.lower().endswith(".zip"): add_zip(zipfile.ZipFile(io.BytesIO(b)))
                else: got[f] = b
    else: add_zip(zipfile.ZipFile(src))
    return got

def main():
    if len(sys.argv) != 3 or sys.argv[1] not in KNOWN:
        print(__doc__); print("known models:", ", ".join(KNOWN)); return 2
    name, src = sys.argv[1], sys.argv[2]; objn, texn, length, fwd = KNOWN[name]
    fs = files(src)
    if objn not in fs or texn not in fs: print("not found in %s: %s" % (src, ", ".join(x for x in (objn, texn) if x not in fs))); return 1
    tw, th, bpp, tex = png(fs[texn])
    V, T, N, tris = [], [], [], []
    for l in fs[objn].decode("utf-8", "replace").splitlines():
        a = l.split()
        if not a: continue
        if a[0] == "v": V.append(tuple(map(float, a[1:4])))
        elif a[0] == "vt": T.append(tuple(map(float, a[1:3])))
        elif a[0] == "vn": N.append(tuple(map(float, a[1:4])))
        elif a[0] == "f":
            c = [tuple(int(x) - 1 if x else -1 for x in (p.split("/") + ["", ""])[:3]) for p in a[1:]]
            for k in range(1, len(c) - 1): tris.append((c[0], c[k], c[k + 1]))
    # turn: the model's forward axis to +z, up stays y
    def turn(p):
        x, y, z = p
        return {"-x": (-z, y, -x), "+x": (z, y, x), "+z": (x, y, z), "-z": (-x, y, -z)}[fwd]
    P = [turn(p) for p in V]; NN = [turn(n) for n in N]
    zs = [p[2] for p in P]; s = length / (max(zs) - min(zs))
    cx = (max(p[0] for p in P) + min(p[0] for p in P)) / 2; cz = (max(zs) + min(zs)) / 2; y0 = min(p[1] for p in P)
    P = [((p[0] - cx) * s, (p[1] - y0) * s, (p[2] - cz) * s) for p in P]
    def colour(t):
        if t < 0: return (200, 200, 200)
        u, v = T[t]; x = min(tw - 1, max(0, int((u % 1.0) * tw))); y = min(th - 1, max(0, int((1 - (v % 1.0)) * th)))
        i = (y * tw + x) * bpp; return tuple(tex[i:i + 3])
    key = {}; pos, nor, col, idx = [], [], [], []
    for tri in tris:
        for (vi, ti, ni) in tri:
            k = (vi, ti, ni)
            if k not in key:
                key[k] = len(pos); pos.append(P[vi]); nor.append(NN[ni] if ni >= 0 else (0, 1, 0)); col.append(colour(ti))
            idx.append(key[k])
    os.makedirs(os.path.join("src", "private"), exist_ok=True)
    out = os.path.join("src", "private", "model_%s.h" % name)
    with open(out, "w") as f:
        f.write("// made by tools/private_model.py from a licensed model: NOT to be committed (src/private/ is ignored by git)\n#pragma once\n")
        f.write("namespace priv_%s {\nstatic const int NV = %d, NI = %d;\n" % (name, len(pos), len(idx)))
        f.write("static const float P[] = {" + ",".join("%.4f,%.4f,%.4f" % p for p in pos) + "};\n")
        f.write("static const float N[] = {" + ",".join("%.3f,%.3f,%.3f" % n for n in nor) + "};\n")
        f.write("static const unsigned char C[] = {" + ",".join("%d,%d,%d" % c for c in col) + "};\n")
        f.write("static const unsigned short I[] = {" + ",".join(map(str, idx)) + "};\n}\n")
    print("%s: %d triangles, %d corners -> %s (git ignores it)" % (name, len(idx) // 3, len(pos), out))
    if len(pos) > 65535: print("too many corners for 16-bit indices"); return 1
    return 0

if __name__ == "__main__":
    sys.exit(main())
