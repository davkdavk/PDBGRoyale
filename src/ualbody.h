// ualbody.h - 3.9.0 people on foot as one skinned body moved by real animation (the user: "i just feel like our
// movement is from 1998"; his Universal Animation Library, Quaternius, CC0). The mannequin and its clips are baked into
// anim_ual.h by tools/bake_anims.py. Each frame a fighter's state picks clips and how much of each (standing, walking,
// jogging and sprinting blended by speed and kept in step with its stride; crouched; in the air; landing; rolling;
// riding; down), the legs turned to the way it runs and the chest back to where it aims, then its arms reach for the
// gun where the pose system (foot.h bodyMats) holds it. Skinned on the CPU, a mesh a fighter. --oldbody: the old body.
#pragma once
#include "anim_ual.h"
namespace ualb {
using namespace ual;
static bool off = false;   // (--oldbody)
struct Q { float x = 0, y = 0, z = 0, w = 1; };
static Q qmul(Q a, Q b) { return { a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z }; }
static Q qnorm(Q q) { float l = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w); if (l < 1e-8f) return Q(); return { q.x / l, q.y / l, q.z / l, q.w / l }; }
static Q qaxis(V3 a, float ang) { a = norm(a); float s = sinf(ang * 0.5f); return { a.x * s, a.y * s, a.z * s, cosf(ang * 0.5f) }; }
static Q qlerp(Q a, Q b, float t) { if (a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0) b = { -b.x, -b.y, -b.z, -b.w }; return qnorm({ a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t }); }
static M4 qm(Q q, V3 t) {   // (rotation then the place, column-major as M4)
    M4 r = ident(); float x = q.x, y = q.y, z = q.z, w = q.w;
    r.m[0] = 1 - 2 * (y * y + z * z); r.m[1] = 2 * (x * y + z * w); r.m[2] = 2 * (x * z - y * w);
    r.m[4] = 2 * (x * y - z * w); r.m[5] = 1 - 2 * (x * x + z * z); r.m[6] = 2 * (y * z + x * w);
    r.m[8] = 2 * (x * z + y * w); r.m[9] = 2 * (y * z - x * w); r.m[10] = 1 - 2 * (x * x + y * y);
    r.m[12] = t.x; r.m[13] = t.y; r.m[14] = t.z; return r; }
static Q mq(const M4& m) {   // (a rotation matrix's quaternion)
    float tr = m.m[0] + m.m[5] + m.m[10]; Q q;
    if (tr > 0) { float s = sqrtf(tr + 1) * 2; q = { (m.m[6] - m.m[9]) / s, (m.m[8] - m.m[2]) / s, (m.m[1] - m.m[4]) / s, 0.25f * s }; }
    else if (m.m[0] > m.m[5] && m.m[0] > m.m[10]) { float s = sqrtf(1 + m.m[0] - m.m[5] - m.m[10]) * 2; q = { 0.25f * s, (m.m[4] + m.m[1]) / s, (m.m[8] + m.m[2]) / s, (m.m[6] - m.m[9]) / s }; }
    else if (m.m[5] > m.m[10]) { float s = sqrtf(1 + m.m[5] - m.m[0] - m.m[10]) * 2; q = { (m.m[4] + m.m[1]) / s, 0.25f * s, (m.m[9] + m.m[6]) / s, (m.m[8] - m.m[2]) / s }; }
    else { float s = sqrtf(1 + m.m[10] - m.m[0] - m.m[5]) * 2; q = { (m.m[8] + m.m[2]) / s, (m.m[9] + m.m[6]) / s, 0.25f * s, (m.m[1] - m.m[4]) / s }; }
    return qnorm(q); }
// a pose: each bone's own turn, and where the root and the pelvis are
struct PoseL { Q r[NJ]; V3 root, pel; };
static int clipIdx(const char* n) { for (int c = 0; c < NCLIP; c++) if (!strcmp(CLIPS[c].name, n)) return c; return 0; }
static float clipLen(int c) { return (CLIPS[c].frames - 1) / FPS; }
static void sample(int c, float t, PoseL& o) {   // t in seconds: a loop wraps, the rest hold their ends
    const Clip& C = CLIPS[c]; float L = clipLen(c), u;
    if (C.loop) { t = fmodf(t, L); if (t < 0) t += L; } else t = clampf(t, 0, L);
    u = t * FPS; int f0 = std::min((int)u, C.frames - 1), f1 = C.loop ? (f0 + 1) % C.frames : std::min(f0 + 1, C.frames - 1); float a = u - f0;
    for (int j = 0; j < NJ; j++) { const short* p = C.rot + ((size_t)f0 * NJ + j) * 4; const short* q = C.rot + ((size_t)f1 * NJ + j) * 4;
        Q A{ p[0] / 32767.f, p[1] / 32767.f, p[2] / 32767.f, p[3] / 32767.f }, B{ q[0] / 32767.f, q[1] / 32767.f, q[2] / 32767.f, q[3] / 32767.f }; o.r[j] = qlerp(A, B, a); }
    auto v3 = [&](const float* d, int f) { return V3(d[f * 3], d[f * 3 + 1], d[f * 3 + 2]); };
    o.root = v3(C.rootT, f0) * (1 - a) + v3(C.rootT, f1) * a; o.pel = v3(C.pelT, f0) * (1 - a) + v3(C.pelT, f1) * a;
}
static void blend(PoseL& a, const PoseL& b, float w) {   // a becomes a (1 - w) + b w
    if (w <= 0) return; if (w >= 1) { a = b; return; }
    for (int j = 0; j < NJ; j++) a.r[j] = qlerp(a.r[j], b.r[j], w);
    a.root = a.root * (1 - w) + b.root * w; a.pel = a.pel * (1 - w) + b.pel * w;
}
static void addClip(PoseL& acc, float& wsum, int c, float t, float w) { if (w <= 0.001f) return; PoseL p; sample(c, t, p); if (wsum <= 0) acc = p; else blend(acc, p, w / (wsum + w)); wsum += w; }
// each bone's matrix in the body's own space (the mannequin's metres, facing +z, feet at 0)
static void globals(const PoseL& P, M4 G[NJ]) {
    for (int j = 0; j < NJ; j++) { V3 t = j == 0 ? P.root : j == 1 ? P.pel : V3(REST_T[j][0], REST_T[j][1], REST_T[j][2]);
        M4 L = qm(P.r[j], t); G[j] = PARENT[j] < 0 ? L : mul(G[PARENT[j]], L); }
}
// the clips by name
// tests
static struct Stats { int drawn = 0, posed = 0, bad = 0; float handErr = 0; int lastClip = -1; int gpu = 0, backs = 0, lastDir = -1; } stats;   // (lastDir: 3.9.3 of the eight-way clips, the one most in the last pose)
static int JOG8[8], CROUCH8[8], C_DEATH2;   // (3.9.3 the Pro pack's eight ways round: forward, then turning left, by 45 degrees)
static int C_IDLE, C_WALK, C_JOG, C_SPRINT, C_CIDLE, C_CWALK, C_JSTART, C_JLOOP, C_JLAND, C_ROLL, C_PIDLE, C_HIT, C_DEATH, C_SIT, C_DANCE, C_SWIM; static bool named = false;
static void name() { if (named) return; named = true;
    C_IDLE = clipIdx("Idle_Loop"); C_WALK = clipIdx("Walk_Loop"); C_JOG = clipIdx("Jog_Fwd_Loop"); C_SPRINT = clipIdx("Sprint_Loop"); C_CIDLE = clipIdx("Crouch_Idle_Loop"); C_CWALK = clipIdx("Crouch_Fwd_Loop");
    C_JSTART = clipIdx("Jump_Start"); C_JLOOP = clipIdx("Jump_Loop"); C_JLAND = clipIdx("Jump_Land"); C_ROLL = clipIdx("Roll"); C_PIDLE = clipIdx("Pistol_Idle_Loop"); C_HIT = clipIdx("Hit_Chest");
    C_DEATH = clipIdx("Death01"); C_SIT = clipIdx("Driving_Loop"); C_DANCE = clipIdx("Dance_Loop"); C_SWIM = clipIdx("Swim_Fwd_Loop"); C_DEATH2 = clipIdx("Death02");
    const char* J[8] = { "Jog_Fwd_Loop", "Jog_Fwd_L_Loop", "Jog_Left_Loop", "Jog_Bwd_L_Loop", "Jog_Bwd_Loop", "Jog_Bwd_R_Loop", "Jog_Right_Loop", "Jog_Fwd_R_Loop" };
    const char* K[8] = { "Crouch_Fwd_Loop", "Crouch_Fwd_L_Loop", "Crouch_Left_Loop", "Crouch_Bwd_L_Loop", "Crouch_Bwd_Loop", "Crouch_Bwd_R_Loop", "Crouch_Right_Loop", "Crouch_Fwd_R_Loop" };
    for (int i = 0; i < 8; i++) { JOG8[i] = clipIdx(J[i]); CROUCH8[i] = clipIdx(K[i]); } }
// 3.9.3 the way it moves, a (from its facing: + to its left), between the two nearest of eight clips, in step with the stride
static void addDir(PoseL& acc, float& wsum, const int D[8], float a, float phase, float w) {
    if (w <= 0.001f) return; float u = a / ((float)M_PI / 4); { float uu = fmodf(u, 8.0f); if (uu < 0) uu += 8; if (w > 0.3f) stats.lastDir = D[(int)(uu + 0.5f) % 8]; } u = fmodf(u, 8.0f); if (u < 0) u += 8; int i0 = (int)u % 8, i1 = (i0 + 1) % 8; float k = u - floorf(u);
    addClip(acc, wsum, D[i0], phase * clipLen(D[i0]), w * (1 - k)); addClip(acc, wsum, D[i1], phase * clipLen(D[i1]), w * k); }
// a fighter's pose: its clips, blended. legYaw: the legs turned from the chest toward the way it moves
static void poseFighter(const Fighter& f, const Pose& P, PoseL& o) {
    name(); float w = 0; float sp = f.run;
    const bool back = fabsf(f.moveAng) > 1.7f;   // (3.9.2 backing away. 3.9.3 its own clips: the jog and the crouched walk backwards, no longer played in reverse)
    const float phase = f.stride / (2 * (float)M_PI);   // (a stride's whole cycle: two footfalls, as foot.h counts them)
    const float ma = f.moveAng; const float fwdK = clampf(1 - fabsf(ma) / 0.6f, 0, 1);   // (how nearly forward: the walk and the sprint have one way only)
    int top = C_IDLE;
    if (!f.alive) { int dc = (f.id & 1) ? C_DEATH2 : C_DEATH; sample(dc, f.deadT, o); top = dc; }   // (3.9.3 two ways to fall)
    else if (f.riding) { sample(C_SIT, T, o); top = C_SIT; }
    else if (f.rollT > 0) { sample(C_ROLL, (1 - f.rollT / ROLL_LEN) * clipLen(C_ROLL), o); top = C_ROLL; }
    else if (f.air) {
        addClip(o, w, C_JLOOP, f.airT, 1); if (f.airT < 0.25f) { PoseL s; sample(C_JSTART, clipLen(C_JSTART) * 0.55f + f.airT, s); blend(o, s, 1 - f.airT / 0.25f); } top = C_JLOOP;
    } else if (f.crouchK > 0.5f || f.slideT > 0) {
        float k = clampf(sp / FOOT_CROUCH, 0, 1); addClip(o, w, C_CIDLE, T, 1 - k); addDir(o, w, CROUCH8, ma, phase, k); top = k > 0.5f ? C_CWALK : C_CIDLE;
    } else {   // on its feet: standing, walking, jogging, sprinting, by speed
        const float S[4] = { 0.0f, 1.6f, 4.2f, FOOT_SPRINT }; const int Cs[4] = { f.gun != G_FISTS ? C_PIDLE : C_IDLE, C_WALK, C_JOG, C_SPRINT };
        float best = 0;
        for (int i = 0; i < 4; i++) { float wi; if (i == 0) wi = clampf(1 - sp / S[1], 0, 1); else if (i == 3) wi = clampf((sp - S[2]) / (S[3] - S[2]), 0, 1);
            else { float lo = S[i - 1], hi = S[i + 1]; wi = sp < S[i] ? clampf((sp - lo) / (S[i] - lo), 0, 1) : clampf((hi - sp) / (hi - S[i]), 0, 1); }
            if (wi > best) { best = wi; top = Cs[i]; }
            if (i == 0) addClip(o, w, Cs[0], T, wi);
            else if (i == 2) addDir(o, w, JOG8, ma, phase, wi);   // (the jog, any way round)
            else { addClip(o, w, Cs[i], phase * clipLen(Cs[i]), wi * fwdK); addDir(o, w, JOG8, ma, phase, wi * (1 - fwdK)); } }   // (walking or sprinting not forward: the jog's way instead)
        if (w <= 0) sample(Cs[0], T, o);
        if (f.landK > 0.05f) { PoseL l; sample(C_JLAND, (1 - f.landK) * clipLen(C_JLAND), l); blend(o, l, f.landK * 0.8f); }
        if (f.hurtT > 0) { PoseL h; sample(C_HIT, (0.25f - f.hurtT) * 2.0f, h); blend(o, h, clampf(f.hurtT * 4, 0, 0.7f)); }
        if (f.cheer > 0) { PoseL d; sample(C_DANCE, T, d); blend(o, d, clampf(f.cheer, 0, 1)); }
    }
    stats.lastClip = top; if (back && f.alive && !f.air && sp > 0.5f) stats.backs++;
    // the legs the way it runs, the chest back to where it looks (about the up of the body: the root's own z in the mannequin's frame is up)
    if (f.alive && !f.riding && f.rollT <= 0 && f.air && fabsf(P.legYaw) > 0.01f) {   // (3.9.3 in the air only: on the ground the eight-way clips carry the legs the way it goes)
        Q yl = qaxis(V3(0, 1, 0), P.legYaw); o.r[0] = qmul(yl, o.r[0]);
        M4 G[NJ]; globals(o, G); Q gs = mq(G[2]); Q back = qaxis(V3(0, 1, 0), -P.legYaw); Q want = qmul(back, gs); Q par = mq(G[1]);
        Q inv{ -par.x, -par.y, -par.z, par.w }; o.r[2] = qmul(inv, want);
    }
}
// two bones from s reach for t: the elbow stays on the side it was (pole); turns G[a], G[b], G[c] (and the hand with them)
static void reach(M4 G[NJ], int a, int b, int c, V3 t) {
    V3 s(G[a].m[12], G[a].m[13], G[a].m[14]), e(G[b].m[12], G[b].m[13], G[b].m[14]), h(G[c].m[12], G[c].m[13], G[c].m[14]);
    float l1 = len(e - s), l2 = len(h - e), d = clampf(len(t - s), 0.05f, (l1 + l2) * 0.999f); V3 dir = norm(t - s);
    V3 pole = e - s - dir * dot(e - s, dir); if (len(pole) < 1e-3f) pole = V3(0, -1, 0); pole = norm(pole);
    float ca = clampf((l1 * l1 + d * d - l2 * l2) / (2 * l1 * d), -1, 1), sa = sqrtf(1 - ca * ca); V3 e2 = s + dir * (ca * l1) + pole * (sa * l1);
    auto turnAbout = [&](int j, V3 pivot, V3 from, V3 to) { V3 ax = cross(from, to); float sn = len(ax), cs = dot(from, to); if (sn < 1e-6f) return; Q q = qaxis(ax, atan2f(sn, cs));
        M4 R = qm(q, V3()); M4 Mv = mul(translate(pivot), mul(R, translate(pivot * -1))); G[j] = mul(Mv, G[j]); };
    V3 f1 = norm(e - s), t1 = norm(e2 - s); turnAbout(a, s, f1, t1); turnAbout(b, s, f1, t1); turnAbout(c, s, f1, t1);
    V3 hn(G[c].m[12], G[c].m[13], G[c].m[14]); V3 f2 = norm(hn - e2), t2 = norm(t - e2); turnAbout(b, e2, f2, t2); turnAbout(c, e2, f2, t2);
}
// the mesh: bound once, then a copy bent a fighter a frame
struct SVt { V3 p, n; uint8_t b0, b1; float w1, mat; };
static std::vector<SVt> bindV; static std::vector<uint32_t> idx; static M4 invB[NJ]; static bool built = false;
static void build() {
    if (built) return; built = true; bindV.resize(NV); idx.assign(IDX, IDX + NI);
    for (int j = 0; j < NJ; j++) memcpy(invB[j].m, INV_BIND[j], sizeof invB[j].m);
    for (int v = 0; v < NV; v++) { SVt& s = bindV[v]; s.p = V3(VPOS[v][0], VPOS[v][1], VPOS[v][2]); s.n = norm(V3(VNRM[v][0], VNRM[v][1], VNRM[v][2]));
        int b0 = VJNT[v][0], b1 = VJNT[v][1]; float w0 = VWGT[v][0], w1 = VWGT[v][1]; s.b0 = (uint8_t)b0; s.b1 = (uint8_t)(w1 > 0 ? b1 : b0); s.w1 = w0 + w1 > 0 ? w1 / (w0 + w1) : 0; s.mat = VMAT[v] ? 5.0f : 1.0f; }
}
// 3.9.2 the two halves for the graphics card: the legs and hips, and the chest, head and arms (each clavicle bent with
// the chest, the neck with the head). A vertex's bones not in its half go to the half's nearest (the waist: the pelvis
// below, the spine's first bone above); each triangle to the half most of its corners are in, its corners copied there
static const int HALF[2][10] = { { 0, 1, 15, 16, 17, 18, 19, 20, 21, 22 }, { 2, 3, 4, 6, 8, 9, 10, 12, 13, 14 } };
static Mesh gm[2]; static bool gpuBuilt = false; static int halfTris[2] = { 0, 0 };
static int inHalf(int h, int j) { if (h == 1) { if (j == 5) j = 6; if (j == 7 || j == 11) j = 4; } for (int i = 0; i < 10; i++) if (HALF[h][i] == j) return i; return -1; }
static int nearIn(int h, int j) { int i = inHalf(h, j); if (i >= 0) return i; return h == 0 ? 1 : 0; }   // (the pelvis; the spine's first)
static void buildGpu() {
    if (gpuBuilt) return; gpuBuilt = true; build();
    std::vector<skin::SV> hv[2]; std::vector<uint32_t> hi[2];
    for (size_t t = 0; t + 2 < idx.size(); t += 3) {
        int votes = 0; for (int c = 0; c < 3; c++) votes += inHalf(0, bindV[idx[t + c]].b0) >= 0 ? 1 : 0; int h = votes >= 2 ? 0 : 1;
        for (int c = 0; c < 3; c++) { const SVt& v = bindV[idx[t + c]]; skin::SV o; o.p = v.p; o.n = v.n; o.b0 = nearIn(h, v.b0); o.b1 = nearIn(h, v.b1); o.w1 = o.b1 == o.b0 ? 0 : v.w1;
            float g = v.mat > 3 ? 0.16f : 1.0f; o.r = o.g = o.b = g; o.u = o.v = 0; o.mat = v.mat; hi[h].push_back((uint32_t)hv[h].size()); hv[h].push_back(o); }
    }
    for (int h = 0; h < 2; h++) { skin::upload(gm[h], hv[h], hi[h]); halfTris[h] = (int)hi[h].size() / 3; }
}
static const int SLOTS = 24; static Mesh meshes[SLOTS]; static float doneAt[SLOTS]; static std::vector<Vtx> scratch;
// draw a fighter's body; B: the old pose's matrices (the gun and the hands' places on it). false: draw it the old way
static bool draw(Prog& p, const Fighter& f, const Pose& P, BodyMats& B, int slot, bool lit) {
    if (off || g_noGL || slot < 0 || slot >= SLOTS) return false;
    build(); PoseL L; poseFighter(f, P, L); M4 G[NJ]; globals(L, G);
    M4 base = mul(translate(f.pos + V3(0, P.sink, 0)), mul(rotY(f.yaw), rotZ(P.bank)));
    if (f.riding) base = mul(base, mul(translate(V3(0, P.hipY, 0)), mul(mul(rotX(-f.ridePitch), rotZ(f.rideRoll)), translate(V3(0, -P.hipY, 0)))));
    for (int j = 0; j < NJ; j++) G[j] = mul(base, G[j]);
    // the arms: on the gun where the pose system holds it (both hands, or the right alone), else as the clip has them
    const int UL = 8, LL = 9, HL = 10, UR = 12, LR = 13, HR = 14;
    if (gunInHand(f) != G_FISTS && f.alive && f.rollT <= 0) {
        if (!P.gunFree) { reach(G, UR, LR, HR, B.hand[1]); if (!P.oneHand) reach(G, UL, LL, HL, B.hand[0]); else if (f.riding) reach(G, UL, LL, HL, B.hand[0]); }
        else B.gun = mul(G[HR], mul(translate(V3(0, 0.09f, 0.03f)), rotX(-(float)M_PI / 2)));   // (hanging in the right hand: along it, the barrel out of the fist)
        stats.handErr = std::max(stats.handErr, P.gunFree ? 0.0f : len(V3(G[HR].m[12], G[HR].m[13], G[HR].m[14]) - B.hand[1]));
    } else if (f.riding) { reach(G, UR, LR, HR, B.hand[1]); reach(G, UL, LL, HL, B.hand[0]); }   // (the jetski's bars)
    stats.posed++;
    if (skin::gpu) {   // 3.9.2 on the graphics card, every platform the 360 too: two halves of ten bones (what the shaders take), the mesh sent once
        buildGpu(); M4 S[NJ]; for (int j = 0; j < NJ; j++) S[j] = mul(G[j], invB[j]);
        for (int h = 0; h < 2; h++) { M4 S10[skin::GPU_NB]; for (int i = 0; i < skin::GPU_NB; i++) S10[i] = S[HALF[h][i]]; skin::gpuDraw(p, gm[h], S10, skin::GPU_NB); }
        stats.drawn++; stats.gpu++; return true;
    }
#ifdef FCF_GFX_XSDK
    return false;   // (the 360 bends bodies only on its graphics card)
#endif
    if (doneAt[slot] != T || !lit) {
        M4 S[NJ]; for (int j = 0; j < NJ; j++) S[j] = mul(G[j], invB[j]);
        scratch.resize(bindV.size());
        for (size_t k = 0; k < bindV.size(); k++) { const SVt& s = bindV[k]; Vtx& o = scratch[k]; V3 q = xfP(S[s.b0], s.p), n = skin::xfD(S[s.b0], s.n);
            if (s.w1 > 0) { q = q * (1 - s.w1) + xfP(S[s.b1], s.p) * s.w1; n = n * (1 - s.w1) + skin::xfD(S[s.b1], s.n) * s.w1; }
            n = norm(n); if (!std::isfinite(q.x + q.y + q.z)) { stats.bad++; q = f.pos; }
            o.px = q.x; o.py = q.y; o.pz = q.z; o.nx = n.x; o.ny = n.y; o.nz = n.z; float g = s.mat > 3 ? 0.16f : 1.0f; o.r = o.g = o.b = g; o.u = o.v = 0; o.mat = s.mat; }
        gfx::mesh(meshes[slot].buf, scratch.data(), (int)scratch.size(), idx.data(), (int)idx.size()); meshes[slot].n = (int)idx.size(); doneAt[slot] = T;
    }
    p.m4("uModel", ident()); meshes[slot].draw(); stats.drawn++;
    return true;
}
}  // namespace ualb
