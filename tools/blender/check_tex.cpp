// check_tex.cpp - a look at what tools/blender/fcf_textured.py wrote (stage 3.3; docs/TEXTURES.md). Not part of the game.
//
//   g++ -std=c++17 -O2 -Isrc -o /tmp/check_tex tools/blender/check_tex.cpp
//   /tmp/check_tex <model|list> [out prefix] [mip]
//
// It unpacks the model's textures, decodes one mip of each DXT texture on the CPU (the same decoder a platform without
// S3TC would use at load time) and writes PNGs to look at:
//   <prefix>_base.png, _normal.png, _mr.png   the mip, enlarged, with the model's UV triangles drawn over it
//   <prefix>_view.png                         the model from its side, drawn four ways by a small software rasteriser:
//                                             Lean (vertex colours) | High (base texture) | lit by its own normals |
//                                             lit through the normal map (tangents from the triangles' UVs)
// It also checks the numbers: indices in range, UVs used, mip sizes adding up to the bytes stored.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <cstdint>
#include <vector>
#include <string>
#include <algorithm>
#include "model_guns_tex.h"
using texmodel::Tex; using texmodel::Model;

struct Img { int w = 0, h = 0; std::vector<uint8_t> px;   // RGBA
    Img() {} Img(int W, int H) : w(W), h(H), px((size_t)W * H * 4, 255) {}
    uint8_t* at(int x, int y) { return &px[((size_t)y * w + x) * 4]; } const uint8_t* at(int x, int y) const { return &px[((size_t)y * w + x) * 4]; }
    void set(int x, int y, int r, int g, int b) { if (x < 0 || y < 0 || x >= w || y >= h) return; uint8_t* p = at(x, y); p[0] = (uint8_t)r; p[1] = (uint8_t)g; p[2] = (uint8_t)b; p[3] = 255; } };

// ---- PNG, uncompressed (stored deflate blocks) ----
static uint32_t crcOf(const uint8_t* d, size_t n, uint32_t c = 0) { static uint32_t T[256]; static bool made = false;
    if (!made) { for (uint32_t i = 0; i < 256; i++) { uint32_t k = i; for (int j = 0; j < 8; j++) k = (k & 1) ? 0xEDB88320u ^ (k >> 1) : k >> 1; T[i] = k; } made = true; }
    c = ~c; for (size_t i = 0; i < n; i++) c = T[(c ^ d[i]) & 255] ^ (c >> 8); return ~c; }
static void be32(std::vector<uint8_t>& o, uint32_t v) { for (int i = 3; i >= 0; i--) o.push_back((uint8_t)(v >> (8 * i))); }
static void chunk(FILE* f, const char* tag, const std::vector<uint8_t>& d) { std::vector<uint8_t> o; be32(o, (uint32_t)d.size()); o.insert(o.end(), tag, tag + 4); o.insert(o.end(), d.begin(), d.end());
    uint32_t c = crcOf(o.data() + 4, o.size() - 4); be32(o, c); fwrite(o.data(), 1, o.size(), f); }
static bool writePNG(const std::string& path, const Img& im) {
    FILE* f = fopen(path.c_str(), "wb"); if (!f) return false;
    fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
    std::vector<uint8_t> hd; be32(hd, (uint32_t)im.w); be32(hd, (uint32_t)im.h); hd.insert(hd.end(), { 8, 2, 0, 0, 0 }); chunk(f, "IHDR", hd);   // 8-bit RGB
    std::vector<uint8_t> raw; raw.reserve((size_t)im.h * (im.w * 3 + 1));
    for (int y = 0; y < im.h; y++) { raw.push_back(0); for (int x = 0; x < im.w; x++) { const uint8_t* p = im.at(x, y); raw.push_back(p[0]); raw.push_back(p[1]); raw.push_back(p[2]); } }
    std::vector<uint8_t> z = { 0x78, 0x01 }; uint32_t a = 1, b = 0;
    for (size_t i = 0; i < raw.size(); i++) { a = (a + raw[i]) % 65521; b = (b + a) % 65521; }
    for (size_t o = 0; o < raw.size(); o += 65535) { size_t n = std::min<size_t>(65535, raw.size() - o); z.push_back(o + n == raw.size() ? 1 : 0);
        z.push_back((uint8_t)(n & 255)); z.push_back((uint8_t)(n >> 8)); z.push_back((uint8_t)(~n & 255)); z.push_back((uint8_t)((~n >> 8) & 255)); z.insert(z.end(), raw.begin() + o, raw.begin() + o + n); }
    be32(z, (b << 16) | a); chunk(f, "IDAT", z); chunk(f, "IEND", {}); fclose(f); return true;
}

// ---- DXT1 / DXT5 -> RGBA ----
static void colourBlock(const uint8_t* s, uint8_t out[16][4], bool dxt1) {
    unsigned c0 = s[0] | (s[1] << 8), c1 = s[2] | (s[3] << 8); int pal[4][4];
    auto ex = [](unsigned c, int* o) { int r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31; o[0] = (r << 3) | (r >> 2); o[1] = (g << 2) | (g >> 4); o[2] = (b << 3) | (b >> 2); o[3] = 255; };
    ex(c0, pal[0]); ex(c1, pal[1]);
    for (int k = 0; k < 3; k++) {
        if (c0 > c1 || !dxt1) { pal[2][k] = (2 * pal[0][k] + pal[1][k] + 1) / 3; pal[3][k] = (pal[0][k] + 2 * pal[1][k] + 1) / 3; }
        else { pal[2][k] = (pal[0][k] + pal[1][k]) / 2; pal[3][k] = 0; }
    }
    pal[2][3] = 255; pal[3][3] = (c0 > c1 || !dxt1) ? 255 : 0;
    uint32_t bits = s[4] | (s[5] << 8) | (s[6] << 16) | ((uint32_t)s[7] << 24);
    for (int i = 0; i < 16; i++) { const int* p = pal[(bits >> (2 * i)) & 3]; for (int k = 0; k < 4; k++) out[i][k] = (uint8_t)p[k]; }
}
static void alphaBlock(const uint8_t* s, uint8_t out[16][4]) {
    int a[8]; a[0] = s[0]; a[1] = s[1];
    if (a[0] > a[1]) for (int k = 1; k < 7; k++) a[1 + k] = ((7 - k) * a[0] + k * a[1] + 3) / 7;
    else { for (int k = 1; k < 5; k++) a[1 + k] = ((5 - k) * a[0] + k * a[1] + 2) / 5; a[6] = 0; a[7] = 255; }
    uint64_t bits = 0; for (int i = 0; i < 6; i++) bits |= (uint64_t)s[2 + i] << (8 * i);
    for (int i = 0; i < 16; i++) out[i][3] = (uint8_t)a[(bits >> (3 * i)) & 7];
}
static Img decodeMip(const Tex& t, const std::vector<uint8_t>& all, int mip) {
    int w = texmodel::mipDim(t.w, mip), h = texmodel::mipDim(t.h, mip), bw = (w + 3) / 4, bh = (h + 3) / 4, bs = t.fmt == texmodel::DXT5 ? 16 : 8;
    const uint8_t* s = all.data() + texmodel::mipOffset(t, mip); Img im(w, h);
    for (int by = 0; by < bh; by++) for (int bx = 0; bx < bw; bx++, s += bs) {
        uint8_t px[16][4];
        if (t.fmt == texmodel::DXT5) { colourBlock(s + 8, px, false); alphaBlock(s, px); } else colourBlock(s, px, true);
        for (int i = 0; i < 16; i++) { int x = bx * 4 + (i & 3), y = by * 4 + (i >> 2); if (x < w && y < h) memcpy(im.at(x, y), px[i], 4); }
    }
    return im;
}
static bool unpackTex(const Tex& t, std::vector<uint8_t>& out, const char* what) {
    if (!t.w) { printf("  %-6s none\n", what); return false; }
    out.assign((size_t)t.bytes, 0); int n = texmodel::unpack(t, out.data()); int sum = texmodel::mipOffset(t, t.mips);
    printf("  %-6s %dx%d DXT%d, %d mips, %d bytes (base64 gave %d, mips add up to %d)%s\n", what, t.w, t.h, t.fmt, t.mips, t.bytes, n, sum, n == t.bytes && sum == t.bytes ? "" : "   <-- MISMATCH");
    return n == t.bytes && sum == t.bytes;
}

// ---- drawing ----
static void line(Img& im, float x0, float y0, float x1, float y1, int r, int g, int b) {
    int n = (int)std::max(fabsf(x1 - x0), fabsf(y1 - y0)) + 1;
    for (int i = 0; i <= n; i++) { float t = (float)i / n; im.set((int)lroundf(x0 + (x1 - x0) * t), (int)lroundf(y0 + (y1 - y0) * t), r, g, b); }
}
static Img enlarge(const Img& s, int k) { Img o(s.w * k, s.h * k); for (int y = 0; y < o.h; y++) for (int x = 0; x < o.w; x++) memcpy(o.at(x, y), s.at(x / k, y / k), 4); return o; }
static Img atlasWithUVs(const Model& m, const Img& mip, int r, int g, int b) {
    int k = std::max(1, 1024 / mip.w); Img o = enlarge(mip, k); float W = (float)o.w, H = (float)o.h;
    for (int i = 0; i + 2 < m.ni; i += 3) for (int e = 0; e < 3; e++) {
        int a = m.idx[i + e], c = m.idx[i + (e + 1) % 3];
        line(o, m.uv[a * 2] / 65535.0f * W - 0.5f, m.uv[a * 2 + 1] / 65535.0f * H - 0.5f, m.uv[c * 2] / 65535.0f * W - 0.5f, m.uv[c * 2 + 1] / 65535.0f * H - 0.5f, r, g, b);
    }
    return o;
}
struct F3 { float x, y, z; };
static F3 operator+(F3 a, F3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; } static F3 operator-(F3 a, F3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
static F3 operator*(F3 a, float s) { return { a.x * s, a.y * s, a.z * s }; } static float dot(F3 a, F3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static F3 unit(F3 a) { float l = sqrtf(dot(a, a)); return l > 1e-12f ? a * (1 / l) : F3{ 0, 0, 1 }; }
// bilinear, clamped; u, v in 0..1 with v = 0 the top row
static void sample(const Img& t, float u, float v, float o[4]) {
    float x = std::min(std::max(u * t.w - 0.5f, 0.0f), (float)t.w - 1), y = std::min(std::max(v * t.h - 0.5f, 0.0f), (float)t.h - 1);
    int x0 = (int)x, y0 = (int)y, x1 = std::min(x0 + 1, t.w - 1), y1 = std::min(y0 + 1, t.h - 1); float fx = x - x0, fy = y - y0;
    for (int k = 0; k < 4; k++) o[k] = (t.at(x0, y0)[k] * (1 - fx) + t.at(x1, y0)[k] * fx) * (1 - fy) + (t.at(x0, y1)[k] * (1 - fx) + t.at(x1, y1)[k] * fx) * fy;
}
// The model seen from +x or -x (its side: z across, y up), four panels across. mode 0 Lean, 1 base texture, 2 lit by the
// vertex normals, 3 lit through the normal map.
static void drawView(const Model& m, const Img* base, const Img* nrm, Img& out, int px0, int py0, int PW, int PH, int mode, float side) {
    F3 lo{ 1e9f, 1e9f, 1e9f }, hi{ -1e9f, -1e9f, -1e9f };
    for (int i = 0; i < m.nv; i++) { F3 p{ m.p[i * 3] / 4000.0f, m.p[i * 3 + 1] / 4000.0f, m.p[i * 3 + 2] / 4000.0f }; lo = { std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z) }; hi = { std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z) }; }
    float s = std::min((PW - 16) / (hi.z - lo.z), (PH - 16) / (hi.y - lo.y)); F3 mid = (lo + hi) * 0.5f;
    std::vector<float> zb((size_t)PW * PH, -1e9f); const F3 L = unit(F3{ 0.55f * side, 0.75f, 0.35f });
    for (int i = 0; i + 2 < m.ni; i += 3) {
        F3 P[3], N[3], C[3]; float U[3], V[3], X[3], Y[3], D[3];
        for (int k = 0; k < 3; k++) { int a = m.idx[i + k]; P[k] = { m.p[a * 3] / 4000.0f, m.p[a * 3 + 1] / 4000.0f, m.p[a * 3 + 2] / 4000.0f }; N[k] = unit(F3{ (float)m.n[a * 3], (float)m.n[a * 3 + 1], (float)m.n[a * 3 + 2] });
            C[k] = { m.c[a * 3] / 255.0f, m.c[a * 3 + 1] / 255.0f, m.c[a * 3 + 2] / 255.0f }; U[k] = m.uv[a * 2] / 65535.0f; V[k] = m.uv[a * 2 + 1] / 65535.0f;
            X[k] = PW * 0.5f + (P[k].z - mid.z) * s * side; Y[k] = PH * 0.5f - (P[k].y - mid.y) * s; D[k] = P[k].x * side; }
        // the triangle's tangent and bitangent: the directions in space in which u and v grow (what a fragment shader gets from dFdx / dFdy)
        F3 e1 = P[1] - P[0], e2 = P[2] - P[0]; float du1 = U[1] - U[0], du2 = U[2] - U[0], dv1 = V[1] - V[0], dv2 = V[2] - V[0], det = du1 * dv2 - du2 * dv1;
        F3 T{ 1, 0, 0 }, B{ 0, 1, 0 }; if (fabsf(det) > 1e-12f) { T = (e1 * dv2 - e2 * dv1) * (1 / det); B = (e2 * du1 - e1 * du2) * (1 / det); }
        float area = (X[1] - X[0]) * (Y[2] - Y[0]) - (X[2] - X[0]) * (Y[1] - Y[0]); if (fabsf(area) < 1e-6f) continue;
        int x0 = std::max(0, (int)floorf(std::min({ X[0], X[1], X[2] }))), x1 = std::min(PW - 1, (int)ceilf(std::max({ X[0], X[1], X[2] })));
        int y0 = std::max(0, (int)floorf(std::min({ Y[0], Y[1], Y[2] }))), y1 = std::min(PH - 1, (int)ceilf(std::max({ Y[0], Y[1], Y[2] })));
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
            float fx = x + 0.5f, fy = y + 0.5f;
            float w0 = ((X[1] - fx) * (Y[2] - fy) - (X[2] - fx) * (Y[1] - fy)) / area, w1 = ((X[2] - fx) * (Y[0] - fy) - (X[0] - fx) * (Y[2] - fy)) / area, w2 = 1 - w0 - w1;
            if (w0 < 0 || w1 < 0 || w2 < 0) continue;
            float d = D[0] * w0 + D[1] * w1 + D[2] * w2; float& z = zb[(size_t)y * PW + x]; if (d <= z) continue; z = d;
            float u = U[0] * w0 + U[1] * w1 + U[2] * w2, v = V[0] * w0 + V[1] * w1 + V[2] * w2; F3 n = unit(N[0] * w0 + N[1] * w1 + N[2] * w2), col;
            if (mode == 0) col = C[0] * w0 + C[1] * w1 + C[2] * w2;
            else if (mode == 1) { float t[4] = { 128, 128, 128, 255 }; if (base) sample(*base, u, v, t); col = { t[0] / 255, t[1] / 255, t[2] / 255 }; }
            else {
                if (mode == 3 && nrm) { float t[4]; sample(*nrm, u, v, t); float nx = t[3] / 127.5f - 1, ny = t[1] / 127.5f - 1, nz = sqrtf(std::max(0.0f, 1 - nx * nx - ny * ny));
                    F3 t1 = unit(T - n * dot(T, n)), b1 = unit(B - n * dot(B, n)); n = unit(t1 * nx + b1 * ny + n * nz); }
                float l = 0.18f + 0.82f * std::max(0.0f, dot(n, L)); col = { l, l, l };
            }
            out.set(px0 + x, py0 + y, (int)(std::min(1.0f, col.x) * 255), (int)(std::min(1.0f, col.y) * 255), (int)(std::min(1.0f, col.z) * 255));
        }
    }
}

int main(int argc, char** argv) {
    using namespace gun_models_tex;
    if (argc < 2 || !strcmp(argv[1], "list")) { for (int i = 0; i < count; i++) printf("%s  %d verts, %d indices\n", all[i]->name, all[i]->nv, all[i]->ni); return argc < 2 ? 2 : 0; }
    const Model* m = nullptr; for (int i = 0; i < count; i++) if (!strcmp(all[i]->name, argv[1])) m = all[i];
    if (!m) { fprintf(stderr, "no model called %s (try: list)\n", argv[1]); return 2; }
    std::string pre = argc > 2 ? argv[2] : std::string("/tmp/check_tex_") + m->name; int mip = argc > 3 ? atoi(argv[3]) : 0; bool ok = true;
    printf("%s: %d verts, %d indices (%d triangles)\n", m->name, m->nv, m->ni, m->ni / 3);
    // the numbers
    int bad = 0; for (int i = 0; i < m->ni; i++) if (m->idx[i] >= m->nv) bad++;
    std::vector<char> used((size_t)m->nv, 0); for (int i = 0; i < m->ni; i++) if (m->idx[i] < m->nv) used[m->idx[i]] = 1;
    int unusedV = 0; for (char c : used) if (!c) unusedV++;
    int degUV = 0; double uvArea = 0; for (int i = 0; i + 2 < m->ni; i += 3) { const unsigned short* a = m->uv + m->idx[i] * 2, *b = m->uv + m->idx[i + 1] * 2, *c = m->uv + m->idx[i + 2] * 2;
        double ar = 0.5 * fabs(((double)b[0] - a[0]) * ((double)c[1] - a[1]) - ((double)c[0] - a[0]) * ((double)b[1] - a[1])) / (65535.0 * 65535.0); uvArea += ar; if (ar < 1e-9) degUV++; }
    printf("  indices out of range %d, vertices unused %d, triangles with no UV area %d, UV area summed %.3f of the atlas (over 1: overlaps)\n", bad, unusedV, degUV, uvArea);
    if (bad || m->ni % 3) ok = false;
    std::vector<uint8_t> bb, nb, mb; Img base, nrm, mr; bool hb = unpackTex(m->base, bb, "base"), hn = unpackTex(m->normal, nb, "normal"), hm = unpackTex(m->mr, mb, "mr");
    if ((m->base.w && !hb) || (m->normal.w && !hn) || (m->mr.w && !hm)) ok = false;
    if (hb) { base = decodeMip(m->base, bb, std::min(mip, m->base.mips - 1)); writePNG(pre + "_base.png", atlasWithUVs(*m, base, 0, 255, 255)); printf("  wrote %s_base.png (mip %d: %dx%d)\n", pre.c_str(), std::min(mip, m->base.mips - 1), base.w, base.h); }
    if (hn) { nrm = decodeMip(m->normal, nb, std::min(mip, m->normal.mips - 1));
        // shown the usual way (x red, y green, z blue) so it looks like a normal map
        Img show(nrm.w, nrm.h); double len = 0; for (int y = 0; y < nrm.h; y++) for (int x = 0; x < nrm.w; x++) { const uint8_t* p = nrm.at(x, y); float nx = p[3] / 127.5f - 1, ny = p[1] / 127.5f - 1, q = nx * nx + ny * ny; len += q > 1 ? 1 : 0;
            show.set(x, y, p[3], p[1], (int)(sqrtf(std::max(0.0f, 1 - q)) * 127.5f + 127.5f)); }
        writePNG(pre + "_normal.png", atlasWithUVs(*m, show, 255, 255, 255)); printf("  wrote %s_normal.png (mip %d: %dx%d; texels with x^2+y^2 > 1: %.0f)\n", pre.c_str(), std::min(mip, m->normal.mips - 1), nrm.w, nrm.h, len); }
    if (hm) { mr = decodeMip(m->mr, mb, std::min(mip, m->mr.mips - 1)); writePNG(pre + "_mr.png", atlasWithUVs(*m, mr, 255, 0, 0)); printf("  wrote %s_mr.png (mip %d: %dx%d; green roughness, blue metallic)\n", pre.c_str(), std::min(mip, m->mr.mips - 1), mr.w, mr.h); }
    // the smallest mips, decoded too (so a bad mip offset shows): their average colour
    if (hb) { printf("  base mip averages:"); for (int k = 0; k < m->base.mips; k++) { Img t = decodeMip(m->base, bb, k); double s[3] = { 0, 0, 0 }; for (int i = 0; i < t.w * t.h; i++) for (int c = 0; c < 3; c++) s[c] += t.px[(size_t)i * 4 + c];
        printf(" %d:(%.0f,%.0f,%.0f)", k, s[0] / (t.w * t.h), s[1] / (t.w * t.h), s[2] / (t.w * t.h)); } printf("\n"); }
    // the model from both sides, four ways
    const int PW = 640, PH = 300; Img view(PW * 2, PH * 4); for (auto& c : view.px) c = 40;
    for (int mode = 0; mode < 4; mode++) for (int sd = 0; sd < 2; sd++) drawView(*m, hb ? &base : nullptr, hn ? &nrm : nullptr, view, sd * PW, mode * PH, PW, PH, mode, sd ? -1.0f : 1.0f);
    writePNG(pre + "_view.png", view); printf("  wrote %s_view.png (rows: Lean vertex colours, High base texture, lit by vertex normals, lit through the normal map; left from +x, right from -x)\n", pre.c_str());
    printf(ok ? "OK\n" : "FAILED\n"); return ok ? 0 : 1;
}
