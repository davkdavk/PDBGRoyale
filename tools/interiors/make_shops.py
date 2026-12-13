#!/usr/bin/env python3
"""make_shops.py OUTDIR - 4.1 the shop interiors, made from nothing by a kit and a generator (the user: "a modular kit and a
generator"; docs/INTERIORS.md). Four kinds of shop (a grocer, a cafe, a hardware store, a boutique), each in the two widths
the town's shop rooms come in (about 7 m and 9.8 m wide, 7.2 m deep, 2.7 to 3.3 m high), written as glTF binaries
OUTDIR/shop_<kind>_<s|l>.glb. Run by `make interiors`, which then embeds every .glb in assets/interiors.

The kit: tiling textures (generated here: no outside art) and pieces (shelving, counters, tables, chairs, racks, rails,
a partition with a doorway). The generator: each kind's layout, laid out over the width it is given, its stock room
behind a partition at the back. Conventions as docs/INTERIORS.md: metres, +Y up, the street side at z = 0, x across centred;
`fit` (the room it needs); shell materials floor / wall / ceiling; anything that reaches the top of the fit (y = H) is
stretched or cut to the room's own ceiling by the game; markers door, switch, crate, drum, light.
"""
import io, json, math, os, struct, sys
import numpy as np
from PIL import Image

S = 256
H = 2.6     # (the room it needs: the lowest shop rooms are 2.68 m high)
D = 7.0     # (7.2 m deep)
WIDTHS = {"s": 6.6, "l": 9.4}

# ======================================================================== the kit: textures
rng = np.random.default_rng(4101)
def noise(octaves=4, base=8):
    out = np.zeros((S, S))
    for o in range(octaves):
        n = base * 2 ** o; g = rng.random((n, n))
        a = np.asarray(Image.fromarray((g * 255).astype(np.uint8)).resize((S, S), Image.BICUBIC), dtype=np.float64) / 255
        out += (a + np.roll(a, S // 2, (0, 1))) * 0.5 / (2 ** o)
    out -= out.min(); out /= max(out.max(), 1e-6); return out
def u8(a): return np.clip(a * 255, 0, 255).astype(np.uint8)
def col(field, c): return u8(field[..., None] * np.array(c)[None, None, :])
def tiles(n, grout, c0, c1, jit=0.05, gc=(0.42, 0.41, 0.39)):
    y, x = np.mgrid[0:S, 0:S] / S * n; fx, fy = x - np.floor(x), y - np.floor(y); idx = (np.floor(x) + np.floor(y)) % 2
    g = (np.minimum(np.minimum(fx, 1 - fx), np.minimum(fy, 1 - fy)) < grout).astype(float); nz = noise(3, 16)
    base = np.where(idx[..., None] > 0, np.array(c0), np.array(c1)) * (1 - jit + jit * 2 * nz[..., None])
    return u8(base * (1 - g[..., None]) + np.array(gc) * g[..., None]), (1 - g) * 0.75
def plaster(c): return col(0.9 + 0.1 * noise(5, 4), c), np.full((S, S), 0.12)
def ceiling():
    img, sh = tiles(2, 0.012, (0.93, 0.93, 0.91), (0.91, 0.91, 0.89), 0.03); return img, sh * 0.1
def wood(c0, c1, rings=9):
    y, x = np.mgrid[0:S, 0:S] / S; nz = noise(4, 4); r = np.sin((x * rings + nz * 3.0) * math.pi * 2) * 0.5 + 0.5
    a = 0.7 * r + 0.3 * noise(3, 32); return u8(np.array(c0) * (1 - a[..., None]) + np.array(c1) * a[..., None]), 0.25 + 0.2 * r
def planks(c0, c1):   # a floor of boards, 4 across a texture (a metre), staggered joints
    img, sh = wood(c0, c1, 3); y, x = np.mgrid[0:S, 0:S]; row = x // (S // 4); off = (row * 97) % S
    joint = (((y + off) % S) < 3) | ((x % (S // 4)) < 2); img = img.copy(); img[joint] = (img[joint] * 0.45).astype(np.uint8); return img, np.where(joint, 0.1, 0.55)
def metal(c): return col(0.85 + 0.15 * np.roll(noise(2, 64), 3, 1), c), np.full((S, S), 0.85)
def concrete():
    nz = noise(5, 8); spots = (noise(2, 64) > 0.92).astype(float); return col(0.62 + 0.25 * nz - 0.08 * spots, (0.78, 0.77, 0.74)), np.full((S, S), 0.2)
def brick():
    y, x = np.mgrid[0:S, 0:S]; rows = y // 32; bx = (x + (rows % 2) * 32) % 64; mort = ((y % 32) < 3) | (bx < 3)
    nz = noise(4, 16); tint = (rng.random((S // 32 + 1, S // 64 + 2)) * 0.25)[rows, ((x + (rows % 2) * 32) // 64) % (S // 64 + 2)]
    c = np.array((0.62, 0.30, 0.22))[None, None] * (0.8 + tint[..., None] + 0.15 * nz[..., None]); c[mort] = (0.72, 0.70, 0.66)
    return u8(c), np.where(mort, 0.05, 0.2)
def laminate(c): return col(0.92 + 0.08 * noise(4, 32), c), np.full((S, S), 0.55)
def rubber():
    y, x = np.mgrid[0:S, 0:S]; return col(0.85 + 0.15 * ((x // 6) % 2), (0.12, 0.12, 0.13)), np.full((S, S), 0.1)
def atlas(nx, ny, pal, draw):   # an atlas of nx x ny labels: each cell coloured, then drawn on
    img = np.zeros((S, S, 3)); cw, ch = S // nx, S // ny
    for j in range(ny):
        for i in range(nx):
            c = np.array(pal[rng.integers(0, len(pal))]); b = np.array(pal[rng.integers(0, len(pal))])
            blk = np.ones((ch, cw, 3)) * c; draw(blk, b, cw, ch); img[j * ch:(j + 1) * ch, i * cw:(i + 1) * cw] = blk
    return u8(img), np.full((S, S), 0.5)
PAL = [(0.85, 0.18, 0.12), (0.95, 0.75, 0.15), (0.15, 0.45, 0.80), (0.20, 0.65, 0.25), (0.92, 0.90, 0.85), (0.55, 0.25, 0.60), (0.95, 0.50, 0.15), (0.30, 0.20, 0.15)]
def packet(blk, b, cw, ch):
    blk[int(ch * 0.55):int(ch * 0.75)] = b; yy, xx = np.mgrid[0:ch, 0:cw]; blk[((xx - cw / 2) ** 2 + (yy - ch * 0.3) ** 2) ** 0.5 < cw * 0.22] = (0.97, 0.96, 0.92)
    blk[:2], blk[-2:], blk[:, :1], blk[:, -1:] = 0.15, 0.15, 0.2, 0.2
def tin(blk, b, cw, ch):   # paint tins: a coloured lid band, a white label with a swatch
    blk[:int(ch * 0.2)] = (0.55, 0.56, 0.58); blk[int(ch * 0.3):int(ch * 0.85), int(cw * 0.1):int(cw * 0.9)] = (0.95, 0.94, 0.9)
    blk[int(ch * 0.45):int(ch * 0.7), int(cw * 0.25):int(cw * 0.75)] = b
def cloth(blk, b, cw, ch):   # folded clothes, stripes or plain
    if rng.random() < 0.5: blk[(np.mgrid[0:ch, 0:cw][0] // 6) % 2 == 0] = b
    blk[:, :] *= (0.85 + 0.15 * np.sin(np.mgrid[0:ch, 0:cw][1] / cw * math.pi))[..., None]
def produce():
    img = np.ones((S, S, 3)) * np.array([0.25, 0.18, 0.1]); yy, xx = np.mgrid[0:S, 0:S]
    cols = [(0.85, 0.12, 0.1), (0.95, 0.6, 0.1), (0.3, 0.6, 0.15), (0.95, 0.85, 0.2), (0.5, 0.15, 0.4)]
    for _ in range(220):
        cx, cy, r = rng.random() * S, rng.random() * S, 9 + rng.random() * 10; c = np.array(cols[rng.integers(0, 5)])
        for ox in (-S, 0, S):
            for oy in (-S, 0, S):
                d = ((xx - cx - ox) ** 2 + (yy - cy - oy) ** 2) ** 0.5; m = d < r
                if m.any(): img[m] = c[None, :] * np.clip(1.1 - (d[m] / r) ** 2 * 0.6, 0.3, 1.2)[:, None]
    return u8(img), np.full((S, S), 0.6)
def pastry():
    img = np.ones((S, S, 3)) * np.array([0.93, 0.92, 0.88]); yy, xx = np.mgrid[0:S, 0:S]
    for _ in range(90):
        cx, cy, r = rng.random() * S, rng.random() * S, 10 + rng.random() * 8; c = np.array([(0.80, 0.55, 0.25), (0.60, 0.35, 0.15), (0.90, 0.75, 0.45), (0.85, 0.3, 0.35)][rng.integers(0, 4)])
        d = ((xx - cx) ** 2 + (yy - cy) ** 2) ** 0.5; m = d < r; img[m] = c * np.clip(1.15 - (d[m] / r) ** 2 * 0.5, 0.4, 1.2)[:, None]
    return u8(img), np.full((S, S), 0.45)
def chalk():   # a menu board: dark slate, lines of chalk "writing"
    img = np.ones((S, S, 3)) * 0.12; img += noise(4, 16)[..., None] * 0.05; yy, xx = np.mgrid[0:S, 0:S]
    for r in range(9):
        y0 = 20 + r * 25; n = rng.integers(4, 9); x = 18
        for _ in range(n):
            w = rng.integers(10, 30); m = (yy > y0) & (yy < y0 + 8) & (xx > x) & (xx < x + w); img[m] = (0.85, 0.85, 0.8) if r else (0.95, 0.8, 0.4); x += w + 8
            if x > S - 40: break
    return u8(img), np.full((S, S), 0.1)
def pegboard():
    y, x = np.mgrid[0:S, 0:S]; holes = (((x % 16) - 8) ** 2 + ((y % 16) - 8) ** 2) < 5; c = np.ones((S, S, 3)) * np.array((0.62, 0.48, 0.32)) * (0.9 + 0.1 * noise(3, 8))[..., None]; c[holes] *= 0.3
    return u8(c), np.full((S, S), 0.15)
def tools():   # hand tools hung: handles and heads in a grid
    img = np.zeros((S, S, 4)); img[..., 3] = 0
    for j in range(4):
        for i in range(8):
            x0, y0 = i * 32 + 8, j * 64 + 6; hc = PAL[rng.integers(0, 8)]
            img[y0:y0 + 40, x0 + 6:x0 + 11, :3] = hc; img[y0:y0 + 40, x0 + 6:x0 + 11, 3] = 1
            img[y0 + 38:y0 + 52, x0:x0 + 17, :3] = (0.55, 0.56, 0.6); img[y0 + 38:y0 + 52, x0:x0 + 17, 3] = 1
    return u8(img[..., :3]), img[..., 3]
def mirror(): return col(0.75 + 0.25 * np.mgrid[0:S, 0:S][0] / S, (0.82, 0.88, 0.92)), np.full((S, S), 1.0)
def fabric(c): y, x = np.mgrid[0:S, 0:S]; w = ((x + y) % 4 < 2).astype(float); return col(0.85 + 0.1 * w + 0.05 * noise(3, 32), c), np.full((S, S), 0.05)
def fridge(): return col(0.85 + 0.15 * noise(3, 8), (0.86, 0.94, 1.0)), np.full((S, S), 0.9)

TEXFN = {
    "floor_tiles": (tiles, 4, 0.01, (0.82, 0.80, 0.76), (0.32, 0.33, 0.36)), "floor_planks": (planks, (0.55, 0.38, 0.22), (0.42, 0.28, 0.16)),
    "floor_concrete": (concrete,), "floor_pale": (planks, (0.80, 0.72, 0.60), (0.70, 0.62, 0.50)),
    "wall_plaster": (plaster, (0.90, 0.88, 0.82)), "wall_brick": (brick,), "wall_grey": (plaster, (0.72, 0.74, 0.76)), "wall_blush": (plaster, (0.93, 0.86, 0.84)),
    "ceiling": (ceiling,), "wood": (wood, (0.50, 0.36, 0.22), (0.36, 0.25, 0.15)), "darkwood": (wood, (0.30, 0.20, 0.12), (0.20, 0.13, 0.08)),
    "steel": (metal, (0.70, 0.71, 0.73)), "black": (metal, (0.12, 0.12, 0.13)), "laminate": (laminate, (0.84, 0.83, 0.80)),
    "goods": (atlas, 8, 4, PAL, packet), "tins": (atlas, 8, 4, PAL, tin), "clothes": (atlas, 4, 8, PAL, cloth), "produce": (produce,), "pastry": (pastry,),
    "menu": (chalk,), "pegboard": (pegboard,), "tools": (tools,), "mirror": (mirror,), "rubber": (rubber,), "fridge": (fridge,),
    "crate": (wood, (0.55, 0.40, 0.22), (0.40, 0.28, 0.15), 4), "fabric_teal": (fabric, (0.15, 0.45, 0.48)),
    # 4.4 the lobbies and the halls
    "floor_stone": (tiles, 2, 0.006, (0.78, 0.76, 0.72), (0.62, 0.60, 0.57)), "wall_panel": (plaster, (0.80, 0.78, 0.74)), "leaves": (fabric, (0.18, 0.42, 0.16)),
    "fabric_grey": (fabric, (0.36, 0.38, 0.42)), "pallet": (wood, (0.62, 0.50, 0.34), (0.50, 0.40, 0.26), 6), "orange": (metal, (0.85, 0.42, 0.10)),
}
_tex = {}
def tex(name):
    if name not in _tex:
        f = TEXFN[name]; _tex[name] = f[0](*f[1:])
    return _tex[name]

# ======================================================================== the kit: pieces
class Scene:
    def __init__(s): s.m, s.marks = {}, []
    def mesh(s, mat):
        if mat not in s.m: s.m[mat] = ([], [], [], [])
        return s.m[mat]
    def quad(s, mat, a, b, c, d, uv=((0, 0), (1, 0), (1, 1), (0, 1))):
        P, N, U, I = s.mesh(mat); a, b, c, d = map(np.array, (a, b, c, d)); n = np.cross(b - a, d - a); n = n / (np.linalg.norm(n) + 1e-12); k = len(P)
        for p, t in zip((a, b, c, d), uv): P.append(p); N.append(n); U.append(t)
        I += [k, k + 1, k + 2, k, k + 2, k + 3]
    def box(s, mat, x0, y0, z0, x1, y1, z1, tile=1.0, bottom=True):
        t = tile; f = lambda u0, v0, u1, v1: ((u0 / t, v0 / t), (u1 / t, v0 / t), (u1 / t, v1 / t), (u0 / t, v1 / t))
        s.quad(mat, (x0, y1, z0), (x0, y1, z1), (x1, y1, z1), (x1, y1, z0), f(x0, z0, x1, z1))
        if bottom: s.quad(mat, (x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1), f(x0, z0, x1, z1))
        s.quad(mat, (x0, y0, z0), (x0, y1, z0), (x1, y1, z0), (x1, y0, z0), f(x0, y0, x1, y1)); s.quad(mat, (x1, y0, z1), (x1, y1, z1), (x0, y1, z1), (x0, y0, z1), f(x0, y0, x1, y1))
        s.quad(mat, (x0, y0, z1), (x0, y1, z1), (x0, y1, z0), (x0, y0, z0), f(z0, y0, z1, y1)); s.quad(mat, (x1, y0, z0), (x1, y1, z0), (x1, y1, z1), (x1, y0, z1), f(z0, y0, z1, y1))
    def cyl(s, mat, cx, cz, r, y0, y1, seg=12):
        for i in range(seg):
            a0, a1 = 2 * math.pi * i / seg, 2 * math.pi * (i + 1) / seg
            p0, p1 = (cx + math.cos(a0) * r, cz + math.sin(a0) * r), (cx + math.cos(a1) * r, cz + math.sin(a1) * r)
            s.quad(mat, (p0[0], y0, p0[1]), (p0[0], y1, p0[1]), (p1[0], y1, p1[1]), (p1[0], y0, p1[1]), ((i / seg, 0), (i / seg, 1), ((i + 1) / seg, 1), ((i + 1) / seg, 0)))
            s.quad(mat, (cx, y1, cz), (p1[0], y1, p1[1]), (p0[0], y1, p0[1]), (cx, y1, cz), ((0.5, 0.5),) * 4)
    def label(s, mat, x0, y0, x1, y1, z, cell, nx, ny):   # one cell of an atlas, facing the street
        i, j = cell % nx, (cell // nx) % ny; s.quad(mat, (x0, y0, z), (x0, y1, z), (x1, y1, z), (x1, y0, z), ((i / nx, (j + 1) / ny), (i / nx, j / ny), ((i + 1) / nx, j / ny), ((i + 1) / nx, (j + 1) / ny)))
    def mark(s, name, pos, scale=None, yaw=None, extras=None):
        n = {"name": name, "translation": [float(v) for v in pos]}
        if scale: n["scale"] = [float(v) for v in scale]
        if yaw is not None: n["rotation"] = [0, math.sin(yaw / 2), 0, math.cos(yaw / 2)]
        if extras: n["extras"] = extras
        s.marks.append(n)

def shelving(sc, x0, x1, z0, z1, h, rows, stock="goods", nx=8, ny=4):   # steel shelving, its stock facing the street
    sc.box("steel", x0, 0, z1 - 0.05, x1, h, z1); sc.box("steel", x0, 0, z0, x0 + 0.04, h, z1); sc.box("steel", x1 - 0.04, 0, z0, x1, h, z1)
    for r in range(rows):
        y = 0.1 + r * (h - 0.25) / max(rows - 0.5, 1); sc.box("steel", x0 + 0.04, y - 0.03, z0, x1 - 0.04, y, z1 - 0.05)
        if r == rows - 1 and y + 0.3 > h: continue
        x = x0 + 0.07
        while x < x1 - 0.12:
            w = 0.1 + rng.random() * 0.16; hh = 0.15 + rng.random() * 0.2; xe = min(x1 - 0.06, x + w); zf = z0 + 0.04; d = (z1 - z0) * 0.7
            sc.label(stock, x, y, xe, y + hh, zf, int(rng.integers(0, nx * ny)), nx, ny); sc.box("laminate" if stock == "clothes" else "black", x, y, zf + 0.005, xe, y + hh, zf + d, bottom=False)
            x = xe + 0.015
def counter(sc, x0, x1, z0, z1, body="wood", top="laminate"):
    sc.box(body, x0, 0, z0, x1, 0.92, z1); sc.box(top, x0 - 0.03, 0.92, z0 - 0.03, x1 + 0.03, 0.96, z1 + 0.03)
def till(sc, x, z):
    sc.box("black", x, 0.96, z, x + 0.35, 1.08, z + 0.3); sc.box("black", x + 0.05, 1.08, z + 0.08, x + 0.3, 1.28, z + 0.12)
def table(sc, x, z, r=0.38):
    sc.cyl("darkwood", x, z, r, 0.72, 0.75, 14); sc.cyl("black", x, z, 0.04, 0.0, 0.72, 6); sc.cyl("black", x, z, 0.22, 0.0, 0.03, 10)
def chair(sc, x, z, face):   # face: +1 back towards +z, -1 towards -z
    sc.box("darkwood", x - 0.2, 0.44, z - 0.2, x + 0.2, 0.48, z + 0.2)
    for dx in (-0.17, 0.15):
        for dz in (-0.17, 0.15): sc.box("black", x + dx, 0, z + dz, x + dx + 0.03, 0.44, z + dz + 0.03)
    zb = z + 0.18 * face; sc.box("darkwood", x - 0.2, 0.48, min(zb, zb + 0.03 * face), x + 0.2, 0.9, max(zb, zb + 0.03 * face))
def rail(sc, x0, x1, z, n=None):   # a clothes rail, garments hung across it
    sc.box("steel", x0, 0, z - 0.02, x0 + 0.03, 1.55, z + 0.02); sc.box("steel", x1 - 0.03, 0, z - 0.02, x1, 1.55, z + 0.02); sc.box("steel", x0, 1.5, z - 0.015, x1, 1.53, z + 0.015)
    x = x0 + 0.1
    while x < x1 - 0.1:
        i = int(rng.integers(0, 32)); ln = 0.55 + rng.random() * 0.35
        sc.quad("clothes", (x, 1.47 - ln, z - 0.22), (x, 1.47, z - 0.22), (x, 1.47, z + 0.22), (x, 1.47 - ln, z + 0.22), (((i % 4) / 4, ((i // 4) % 8 + 1) / 8), ((i % 4) / 4, ((i // 4) % 8) / 8), (((i % 4) + 1) / 4, ((i // 4) % 8) / 8), (((i % 4) + 1) / 4, ((i // 4) % 8 + 1) / 8)))
        sc.quad("clothes", (x + 0.01, 1.47 - ln, z + 0.22), (x + 0.01, 1.47, z + 0.22), (x + 0.01, 1.47, z - 0.22), (x + 0.01, 1.47 - ln, z - 0.22), (((i % 4) / 4, ((i // 4) % 8 + 1) / 8), ((i % 4) / 4, ((i // 4) % 8) / 8), (((i % 4) + 1) / 4, ((i // 4) % 8) / 8), (((i % 4) + 1) / 4, ((i // 4) % 8 + 1) / 8)))
        x += 0.07 + rng.random() * 0.05
def stockroom(sc, W, PZ, DX, DW, wallmat):   # the partition at z = PZ with a doorway at DX; racks and stock behind it
    t = 0.1
    sc.box(wallmat, -W / 2, 0, PZ - t, DX - DW / 2, H, PZ, 2.0); sc.box(wallmat, DX + DW / 2, 0, PZ - t, W / 2, H, PZ, 2.0); sc.box(wallmat, DX - DW / 2, 2.12, PZ - t, DX + DW / 2, H, PZ, 2.0)
    for x0, x1, y0, y1 in ((DX - DW / 2 - 0.06, DX - DW / 2, 0, 2.18), (DX + DW / 2, DX + DW / 2 + 0.06, 0, 2.18), (DX - DW / 2 - 0.06, DX + DW / 2 + 0.06, 2.12, 2.18)): sc.box("wood", x0, y0, PZ - t - 0.02, x1, y1, PZ + 0.02)
    sc.mark("door", (DX, 0, PZ - 0.05), (DW - 0.04, 2.1, 0.05), extras={"colour": "0.45 0.32 0.21"})
    nr = max(1, int((W - 0.6) // 2.3))
    for k in range(nr):
        x0 = -W / 2 + 0.25 + k * 2.3; sc.box("steel", x0, 0, D - 0.5, x0 + 2.0, 0.04, D - 0.05)
        for r in range(3): sc.box("steel", x0, 0.45 + r * 0.6, D - 0.5, x0 + 2.0, 0.48 + r * 0.6, D - 0.05)
        for e in (x0, x0 + 1.96): sc.box("steel", e, 0, D - 0.5, e + 0.04, 2.0, D - 0.05)
    for i in range(int(3 + W // 3)):
        kind = "drum" if rng.random() < 0.3 else "crate"; x = -W / 2 + 0.7 + rng.random() * (W - 1.4)
        if abs(x - DX) < 0.9: continue
        sc.mark(kind, (x, 0, PZ + 0.9 + rng.random() * (D - PZ - 1.8)))
    sc.mark("light", (DX - 1.6 if DX > 0 else DX + 1.6, H - 0.3, (PZ + D) / 2), extras={"colour": "1.0 0.92 0.8"})

# ======================================================================== the generator: each kind laid out over a width
def grocer(sc, W):
    PZ, DX = D - 1.8, W / 2 - 1.1; stockroom(sc, W, PZ, DX, 0.95, "partition")
    n = int((DX - 0.6 + W / 2) // 2.1)
    for k in range(n): x0 = -W / 2 + 0.15 + k * 2.1; shelving(sc, x0, x0 + 2.0, PZ - 0.62, PZ - 0.12, 2.1, 4)
    for gz in ([2.9] if W < 8 else [2.6, 4.0]):
        gw = min(3.6, W - 2.6); shelving(sc, -gw / 2, gw / 2, gz - 0.5, gz, 1.45, 3); sc.box("steel", -gw / 2, 0, gz - 0.02, gw / 2, 1.5, gz + 0.02)
    counter(sc, -W / 2 + 0.3, -W / 2 + 2.1, 0.9, 1.55); till(sc, -W / 2 + 0.45, 1.0); sc.box("rubber", -W / 2 + 0.9, 0.96, 1.0, -W / 2 + 2.0, 0.965, 1.45)
    fx0 = W / 2 - 0.85; sc.box("steel", fx0, 0, 1.9, W / 2 - 0.05, 2.05, 3.5); sc.quad("fridge", (fx0 - 0.005, 0.15, 1.96), (fx0 - 0.005, 1.95, 1.96), (fx0 - 0.005, 1.95, 3.44), (fx0 - 0.005, 0.15, 3.44))
    for k in range(3):
        x0 = W / 2 - 2.6 + k * 0.62; sc.box("crate", x0, 0, 0.6, x0 + 0.55, 0.32, 1.02, 0.55); sc.quad("produce", (x0 + 0.02, 0.3, 0.62), (x0 + 0.02, 0.36, 1.0), (x0 + 0.53, 0.36, 1.0), (x0 + 0.53, 0.3, 0.62))
    sc.box("rubber", -0.6, 0, 0.15, 0.6, 0.01, 1.0)
    return "floor_tiles", "wall_plaster", "partition"
def cafe(sc, W):
    PZ, DX = D - 1.9, -W / 2 + 1.0; stockroom(sc, W, PZ, DX, 0.95, "partition")
    cx0, cx1 = DX + 0.8, W / 2 - 0.4; counter(sc, cx0, cx1, PZ - 1.3, PZ - 0.7, "darkwood", "laminate"); till(sc, cx0 + 0.3, PZ - 1.2)
    sc.box("steel", cx1 - 1.0, 0.96, PZ - 1.2, cx1 - 0.35, 1.42, PZ - 0.8); sc.box("black", cx1 - 0.9, 1.08, PZ - 1.24, cx1 - 0.45, 1.2, PZ - 1.2)   # (the coffee machine)
    sc.box("steel", cx0 + 0.9, 0.96, PZ - 1.28, cx0 + 2.2, 1.3, PZ - 0.75); sc.quad("pastry", (cx0 + 0.92, 1.0, PZ - 1.285), (cx0 + 0.92, 1.26, PZ - 1.285), (cx0 + 2.18, 1.26, PZ - 1.285), (cx0 + 2.18, 1.0, PZ - 1.285))
    sc.box("darkwood", cx0, 0, PZ - 0.6, cx1, 2.0, PZ - 0.15); sc.quad("menu", (cx0 + 0.3, 1.25, PZ - 0.605), (cx0 + 0.3, 2.2, PZ - 0.605), (cx1 - 0.3, 2.2, PZ - 0.605), (cx1 - 0.3, 1.25, PZ - 0.605))
    nx = int((W - 1.6) // 1.7)
    for i in range(nx):
        for zt in (1.1, 2.6):
            x = -W / 2 + 1.0 + i * 1.7
            if x > W / 2 - 0.8: continue
            table(sc, x, zt); chair(sc, x, zt - 0.55, -1); chair(sc, x, zt + 0.55, 1)
    sc.box("darkwood", -W / 2 + 0.05, 0, 0.3, -W / 2 + 0.45, 0.45, 3.4)   # (a bench seat along the wall)
    sc.box("fabric_teal", -W / 2 + 0.05, 0.45, 0.3, -W / 2 + 0.45, 0.55, 3.4)
    return "floor_planks", "wall_brick", "partition"
def hardware(sc, W):
    PZ, DX = D - 1.8, W / 2 - 1.0; stockroom(sc, W, PZ, DX, 0.95, "partition")
    sc.quad("pegboard", (-W / 2 + 0.06, 0.6, 0.6), (-W / 2 + 0.06, 2.3, 0.6), (-W / 2 + 0.06, 2.3, PZ - 0.2), (-W / 2 + 0.06, 0.6, PZ - 0.2), ((0, 0), (0, 1.7), (PZ - 0.8, 1.7), (PZ - 0.8, 0)))
    sc.quad("tools", (-W / 2 + 0.09, 0.8, 0.8), (-W / 2 + 0.09, 2.1, 0.8), (-W / 2 + 0.09, 2.1, PZ - 0.4), (-W / 2 + 0.09, 0.8, PZ - 0.4), ((0, 1), (0, 0), (2, 0), (2, 1)))
    n = int((DX - 0.6 + W / 2) // 2.1)
    for k in range(n): x0 = -W / 2 + 0.15 + k * 2.1; shelving(sc, x0, x0 + 2.0, PZ - 0.62, PZ - 0.12, 2.2, 4, "tins", 8, 4)
    for gz in ([2.8] if W < 8 else [2.5, 3.9]):
        gw = min(3.6, W - 3.0); shelving(sc, -gw / 2 + 0.3, gw / 2 + 0.3, gz - 0.55, gz, 1.6, 3, "tins", 8, 4)
    for i in range(6): y = 0.05 + i * 0.07; sc.box("wood", W / 2 - 0.9, y, 0.8, W / 2 - 0.15, y + 0.06, 3.4, 1.0)   # (timber, stacked)
    counter(sc, -0.9, 0.9, 0.9, 1.5, "steel", "darkwood"); till(sc, -0.7, 1.0)
    return "floor_concrete", "wall_grey", "partition"
def boutique(sc, W):
    PZ, DX = D - 1.7, 0.0; stockroom(sc, W, PZ, DX, 0.95, "partition")
    for zr in (1.6, 3.2): rail(sc, -W / 2 + 0.9, -0.6, zr); rail(sc, 0.6, W / 2 - 0.9, zr)
    sc.box("darkwood", -W / 2 + 0.05, 0, 0.6, -W / 2 + 0.5, 1.9, PZ - 0.3)
    for r in range(4):
        y = 0.25 + r * 0.42; sc.box("laminate", -W / 2 + 0.05, y, 0.6, -W / 2 + 0.55, y + 0.03, PZ - 0.3)
        z = 0.7
        while z < PZ - 0.45:
            i = int(rng.integers(0, 32)); sc.quad("clothes", (-W / 2 + 0.56, y + 0.03, z), (-W / 2 + 0.56, y + 0.2, z), (-W / 2 + 0.56, y + 0.2, z + 0.3), (-W / 2 + 0.56, y + 0.03, z + 0.3), (((i % 4) / 4, ((i // 4) % 8 + 1) / 8), ((i % 4) / 4, ((i // 4) % 8) / 8), (((i % 4) + 1) / 4, ((i // 4) % 8) / 8), (((i % 4) + 1) / 4, ((i // 4) % 8 + 1) / 8))); z += 0.34
    sc.quad("mirror", (W / 2 - 0.06, 0.3, 1.2), (W / 2 - 0.06, 2.1, 1.2), (W / 2 - 0.06, 2.1, 2.2), (W / 2 - 0.06, 0.3, 2.2))
    sc.box("darkwood", W / 2 - 0.12, 0.25, 1.15, W / 2 - 0.05, 2.15, 2.25)
    counter(sc, W / 2 - 2.4, W / 2 - 0.6, PZ - 1.2, PZ - 0.65, "darkwood", "laminate"); till(sc, W / 2 - 2.2, PZ - 1.1)
    sc.box("fabric_teal", -0.7, 0, 0.9, 0.7, 0.42, 1.3)   # (a bench in the window)
    return "floor_pale", "wall_blush", "partition"
KINDS = {"grocer": grocer, "cafe": cafe, "hardware": hardware, "boutique": boutique}

# 4.4 (the user: "interiors for every building") the ground floors of the other buildings: an office or a block of flats'
# lobby behind its front door, and a warehouse's hall behind its roller door. Each is its own kind (the name's first
# word: "lobby", "hall"), fitted by the town into the buildings that aren't shops.
def plant(sc, x, z):
    sc.cyl("black", x, z, 0.22, 0, 0.45, 10)
    for k in range(3): r = 0.32 - k * 0.08; sc.box("leaves", x - r, 0.5 + k * 0.32, z - r, x + r, 0.82 + k * 0.32, z + r, 0.5)
def sofa(sc, x0, x1, z, face):   # face: +1 its back towards +z
    zb = z + 0.42 * face; sc.box("fabric_grey", x0, 0, min(z, zb), x1, 0.42, max(z, zb)); sc.box("fabric_grey", x0, 0, min(zb, zb + 0.18 * face), x1, 0.85, max(zb, zb + 0.18 * face))
    for e in (x0, x1 - 0.16): sc.box("fabric_grey", e, 0, min(z, zb), e + 0.16, 0.6, max(z, zb))
def lobby(sc, W):
    # the lifts on the back wall, a reception desk to one side, sofas round a low table on the other, plants in the corners
    nl = 2 if W > 8 else 1
    for k in range(nl):
        x = (k - (nl - 1) / 2) * 1.9; sc.box("steel", x - 0.75, 0, D - 0.12, x + 0.75, 2.35, D - 0.02); sc.box("black", x - 0.02, 0.05, D - 0.13, x + 0.02, 2.2, D - 0.12)
        sc.box("black", x - 0.2, 2.45, D - 0.1, x + 0.2, 2.6, D - 0.02)   # (the floor numbers over it)
    rx = W / 2 - 1.9; counter(sc, rx - 1.0, rx + 1.0, 2.2, 2.85, "darkwood", "laminate"); till(sc, rx + 0.4, 2.75)
    sx = -W / 2 + 1.9; sofa(sc, sx - 1.0, sx + 1.0, 1.0, -1); sofa(sc, sx - 1.0, sx + 1.0, 3.2, 1); sc.box("darkwood", sx - 0.6, 0, 1.75, sx + 0.6, 0.4, 2.45)
    for x, z in ((-W / 2 + 0.45, D - 0.45), (W / 2 - 0.45, D - 0.45), (-W / 2 + 0.45, 0.5), (W / 2 - 0.45, 0.5)): plant(sc, x, z)
    sc.box("rubber", -0.8, 0, 0.15, 0.8, 0.01, 1.2)   # (the mat inside the door)
    sc.mark("bin", (W / 2 - 0.5, 0, 1.4)); sc.mark("light", (0, H - 0.3, D / 2), extras={"colour": "1.0 0.94 0.84"})
    return "floor_stone", "wall_panel", "partition"
def hall(sc, W):
    # pallet racking down both side walls and across the back, pallets and crates on the floor, a forklift's worth of
    # space down the middle
    def rack(x0, x1, z0, z1):
        for y in (0.0, 1.5, 3.0): sc.box("orange", x0, y + 0.1, z0, x1, y + 0.2, z1, 1.0, False)
        for x in (x0, x1 - 0.08):
            for z in (z0, z1 - 0.08): sc.box("steel", x, 0, z, x + 0.08, H, z + 0.08, 1.0, False)
        n = max(1, int((x1 - x0) // 1.3)); w = (x1 - x0) / n
        for y in (0.2, 1.7, 3.2):
            for i in range(n):
                if rng.random() < 0.25: continue
                a = x0 + i * w + 0.1; sc.box("pallet", a, y, z0 + 0.1, a + w - 0.2, y + 0.14, z1 - 0.1, 0.6); sc.box("crate", a + 0.05, y + 0.14, z0 + 0.15, a + w - 0.25, y + 0.14 + 0.5 + rng.random() * 0.5, z1 - 0.15, 0.6)
    rack(-W / 2 + 0.2, W / 2 - 0.2, D - 1.2, D - 0.1)
    for sx in (-1, 1):   # (the side racks run front to back: drawn as a rack rotated by swapping x and z)
        xa = -W / 2 + 0.2 if sx < 0 else W / 2 - 1.2
        for y in (0.0, 1.5, 3.0): sc.box("orange", xa, y + 0.1, 1.2, xa + 1.0, y + 0.2, D - 1.5, 1.0, False)
        for z in (1.2, (1.2 + D - 1.5) / 2, D - 1.58):
            for x in (xa, xa + 0.92): sc.box("steel", x, 0, z, x + 0.08, H, z + 0.08, 1.0, False)
        n = max(1, int((D - 2.7) // 1.3)); w = (D - 2.7) / n
        for y in (0.2, 1.7, 3.2):
            for i in range(n):
                if rng.random() < 0.3: continue
                a = 1.2 + i * w + 0.1; sc.box("pallet", xa + 0.1, y, a, xa + 0.9, y + 0.14, a + w - 0.2, 0.6); sc.box("crate", xa + 0.15, y + 0.14, a + 0.05, xa + 0.85, y + 0.14 + 0.5 + rng.random() * 0.5, a + w - 0.25, 0.6)
    for i in range(4):   # pallets on the floor, the odd one loaded
        x = (rng.random() - 0.5) * (W - 5.0); z = 2.0 + rng.random() * (D - 4.5); sc.box("pallet", x - 0.6, 0, z - 0.5, x + 0.6, 0.14, z + 0.5, 0.6)
        if rng.random() < 0.6: sc.box("crate", x - 0.5, 0.14, z - 0.4, x + 0.5, 0.14 + 0.6 + rng.random() * 0.6, z + 0.4, 0.6)
    for i in range(int(3 + W // 4)):
        kind = "drum" if rng.random() < 0.4 else "crate"; sc.mark(kind, ((rng.random() - 0.5) * (W - 4.0), 0, 1.2 + rng.random() * 1.6))
    sc.mark("light", (0, H - 0.3, D / 2), extras={"colour": "1.0 0.96 0.9"})
    return "floor_concrete", "wall_grey", "partition"
ROOMS = {"lobby": (lobby, 6.0, 3.0, {"s": 6.6, "l": 9.4}), "hall": (hall, 9.0, 4.4, {"s": 9.4, "l": 12.0})}   # (its generator, depth, height, widths)

# ======================================================================== writing a .glb
def write(path, sc, W, shell):
    floor, wall, part = shell; mats = list(sc.m.keys())
    texname = {"partition": wall}
    bin_ = bytearray(); views, acc, images, textures, materials, prims = [], [], [], [], [], []
    def view(data, target=None):
        while len(bin_) % 4: bin_.append(0)
        o = len(bin_); bin_.extend(data); v = {"buffer": 0, "byteOffset": o, "byteLength": len(data)}
        if target: v["target"] = target
        views.append(v); return len(views) - 1
    def accessor(a, ct, ty, tgt, mm=False):
        a = np.asarray(a); r = {"bufferView": view(a.tobytes(), tgt), "componentType": ct, "count": int(a.shape[0]), "type": ty}
        if mm: r["min"] = a.min(0).tolist(); r["max"] = a.max(0).tolist()
        acc.append(r); return len(acc) - 1
    imgOf = {}
    def material(name, tname):
        if tname not in imgOf:
            img, shine = tex(tname); rgba = np.dstack([img, u8(np.clip(shine, 0, 1))]); b = io.BytesIO(); Image.fromarray(rgba, "RGBA").save(b, "PNG")
            images.append({"bufferView": view(b.getvalue()), "mimeType": "image/png", "name": tname}); textures.append({"source": len(images) - 1}); imgOf[tname] = len(textures) - 1
        materials.append({"name": name, "pbrMetallicRoughness": {"baseColorTexture": {"index": imgOf[tname]}, "metallicFactor": 0.0, "roughnessFactor": 0.7}})
        return len(materials) - 1
    for nm, tn in (("floor", floor), ("wall", wall), ("ceiling", "ceiling")): material(nm, tn)
    for m in mats:
        mi = material(m, texname.get(m, m)); P, N, U, I = sc.m[m]
        prims.append({"attributes": {"POSITION": accessor(np.array(P, np.float32), 5126, "VEC3", 34962, True), "NORMAL": accessor(np.array(N, np.float32), 5126, "VEC3", 34962), "TEXCOORD_0": accessor(np.array(U, np.float32), 5126, "VEC2", 34962)},
                      "indices": accessor(np.array(I, np.uint32), 5125, "SCALAR", 34963), "material": mi})
    nodes = [{"name": "fittings", "mesh": 0}, {"name": "fit", "translation": [0, 0, D / 2], "scale": [W, H, D]},
             {"name": "switch", "translation": [W / 2 - 0.12, 1.25, 0.4], "rotation": [0, -0.7071068, 0, 0.7071068]}] + sc.marks
    g = {"asset": {"version": "2.0", "generator": "fogcityfury tools/interiors/make_shops.py"}, "scene": 0, "scenes": [{"nodes": list(range(len(nodes)))}], "nodes": nodes,
         "meshes": [{"name": "fittings", "primitives": prims}], "materials": materials, "textures": textures, "images": images, "samplers": [{}], "accessors": acc, "bufferViews": views, "buffers": [{"byteLength": len(bin_)}]}
    js = json.dumps(g, separators=(",", ":")).encode()
    while len(js) % 4: js += b" "
    while len(bin_) % 4: bin_.append(0)
    out = struct.pack("<III", 0x46546C67, 2, 12 + 8 + len(js) + 8 + len(bin_)) + struct.pack("<II", len(js), 0x4E4F534A) + js + struct.pack("<II", len(bin_), 0x004E4942) + bytes(bin_)
    open(path, "wb").write(out); return len(out), sum(len(sc.m[m][3]) // 3 for m in mats), len(images)

if __name__ == "__main__":
    out = sys.argv[1]; os.makedirs(out, exist_ok=True)
    for kind, fn in KINDS.items():
        for sz, W in WIDTHS.items():
            sc = Scene(); shell = fn(sc, W); path = os.path.join(out, f"shop_{kind}_{sz}.glb")
            n, tris, imgs = write(path, sc, W, shell); print(f"{path}: {n} bytes, {tris} triangles, {imgs} textures")
    for kind, (fn, dep, hgt, widths) in ROOMS.items():   # (4.4 after the shops, so theirs come out as before)
        D, H = dep, hgt
        for sz, W in widths.items():
            sc = Scene(); shell = fn(sc, W); path = os.path.join(out, f"{kind}_{sz}.glb")
            n, tris, imgs = write(path, sc, W, shell); print(f"{path}: {n} bytes, {tris} triangles, {imgs} textures")
