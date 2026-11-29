// ice.h - 2.9.9.19 the ice theme's moving parts (TrackDef::theme 2): snow falling round you, and polar bears.
//
// Polar bears are the ice tracks' minis. Every 18 to 32 s of a race (or of free roam) one lumbers out beside the road
// a way ahead of you and, once you're in range, lobs big ice cubes at your car, leading you. A cube that hits spins
// the car out (a shield takes it instead); one that misses shatters on the ground. A rocket's blast knocks a bear
// out; so does driving into one, but that costs you most of your speed. They go when you're well past.
// Offline only; their dice are their own (the race's are not used).
namespace polar {

struct Bear { V3 p; float yaw = 0, t = 0, throwCD = 0.6f, walk = 0, hit = 0; bool up = true; };
struct Cube { V3 p, v; float spin = 0, life = 4; };
static std::vector<Bear> bears; static std::vector<Cube> cubes;
static Mesh bearMesh, cubeMesh, sandMesh, rockMesh;   // (2.9.9.20 sandMesh, rockMesh: a desert track's small sand elementals and their rocks)
static Rng r;
static float nextT = 12, snowAcc = 0;
static int made = 0, thrown = 0, hits = 0, shieldSaves = 0, downed = 0, runOver = 0, forTrack = -999;   // test metrics
static const float RANGE = 95, CUBE_R = 1.9f;

static void reset() {
    bears.clear(); cubes.clear(); nextT = 12; made = thrown = hits = shieldSaves = downed = runOver = 0; forTrack = W.id;
    r.s = 0x85ebca6bu ^ (unsigned)(W.def ? W.def->seed * 2246822519u : 7u);
}
static bool active() { return (W.icy() || W.desert()) && !W.space && state == RACE && !nc.on && !netRace && !showdownOn && !trialMode; }

static void spinOut(Car& c, bool mine) {
    if (c.shield > 0) { shieldPop(c); if (mine) shieldSaves++; return; }
    if (W.desert()) {   // 2.9.9.20 a sand elemental's rock: a dent (12% of the car) and a knock, not a spin
        c.vel = c.vel * 0.75f; c.vf *= 0.75f; c.latV += r.r(-3, 3);
        if (mine) { hits++; if (carDamageOn()) damageCar(12); say("ROCK HIT!", SAY_WARN, 1.5f); shake = std::max(shake, 0.45f); rumble(0.7f, 250); } else damageBot(c, 12, false);
        return; }
    float s = r.f() < 0.5f ? -1.0f : 1.0f; c.yawRate += s * 5.5f; c.vel = c.vel * 0.55f; c.vf *= 0.55f; c.latV += s * 6;
    if (mine) { hits++; say("ICE CUBE! SPUN OUT", SAY_WARN, 1.8f); shake = std::max(shake, 0.5f); rumble(0.8f, 350); }
}
static void shatter(V3 p) {
    for (int i = 0; i < 16; i++) { V3 d = norm(V3(r.r(-1, 1), r.r(0.2f, 1), r.r(-1, 1))); spawn(p, d * r.r(3, 9), r.r(0.5f, 1.0f), 0.25f, 0.2f, W.desert() ? V3(0.5f, 0.48f, 0.45f) : V3(0.75f, 0.9f, 1.0f), 0.8f, W.desert() ? 0.0f : 0.3f, -1.5f); }
    sfx(p, 1700, 0.12f, 0.45f * nearK(p), 2, -900);
}
static void knockOut(int i, V3 dir) {
    Bear& b = bears[i]; for (int k = 0; k < 24; k++) { V3 d = norm(V3(r.r(-1, 1), r.r(0, 1), r.r(-1, 1)) + dir * 0.5f); spawn(b.p + V3(0, 1.2f, 0), d * r.r(2, 7), r.r(0.8f, 1.6f), 0.5f, 1.2f, W.desert() ? V3(0.72f, 0.58f, 0.40f) : V3(0.92f, 0.94f, 0.97f), 0.6f, 0, 0); }
    downed++; say(W.desert() ? "SAND MINI DOWN!" : "POLAR BEAR DOWN!", SAY_GOOD, 1.4f); sfx(b.p, 150, 0.35f, 0.6f * nearK(b.p), 0, -60); bears.erase(bears.begin() + i);
}
// a rocket's blast (minis.h blastMinis): it knocks out any bear inside it
static int count() { return (int)bears.size(); }
static V3 posOf(int k) { return bears[k].p; }
static void blastAt(V3 p, float rad) { for (int i = (int)bears.size() - 1; i >= 0; i--) if (len(bears[i].p + V3(0, 1, 0) - p) < rad + 1.2f) knockOut(i, norm(bears[i].p - p)); }

// where to put the next one: beside the road, 120 to 190 m on round the lap from you, on one side or the other
static bool place(V3& at, float& yaw) {
    if (W.ts.empty()) return false; int n = (int)W.ts.size(), i0 = W.nearest(player.pos.x, player.pos.z);
    float step = n > 1 ? len(V3(W.ts[1].x - W.ts[0].x, 0, W.ts[1].z - W.ts[0].z)) : 4; int ahead = (int)(r.r(120, 190) / std::max(step, 0.5f));
    const TS& s = W.ts[(i0 + ahead) % n]; float tl = std::max(sqrtf(s.tx * s.tx + s.tz * s.tz), 1e-4f), px = s.tz / tl, pz = -s.tx / tl, side = r.f() < 0.5f ? -1.0f : 1.0f, off = r.r(10, 15);
    if (s.tun || s.br) return false;
    float x = s.x + px * off * side, z = s.z + pz * off * side, y = W.H(x, z); if (y < 0.5f) return false;
    at = V3(x, y, z); yaw = atan2f(-px * side, -pz * side); return true;
}

static void step(float dt) {
    if (forTrack != W.id) reset();
    if ((!W.icy() && !W.desert()) || W.space) return;
    // snow: flakes drifting down in the air round the camera
    if (W.icy() && (state == RACE || state == TITLE || state == TRACKSEL)) {
        snowAcc += dt * 140; V3 c = player.pos, wv = player.vel * 0.6f;
        while (snowAcc >= 1) { snowAcc -= 1; V3 p = c + wv + V3(r.r(-45, 45), r.r(4, 22), r.r(-45, 45));
            spawn(p, V3(r.r(-0.6f, 0.6f) + 0.8f, -r.r(1.6f, 2.6f), r.r(-0.6f, 0.6f)), r.r(5, 8), r.r(0.13f, 0.22f), 0, V3(0.95f, 0.97f, 1.0f), 0.9f, 0.35f, 0); }
    }
    if (!active() || countdown > 0) return;
    nextT -= dt;
    if (nextT <= 0 && bears.size() < 3) { V3 at; float yaw; if (place(at, yaw)) { Bear b; b.p = at; b.yaw = yaw; bears.push_back(b); made++; nextT = r.r(18, 32); } else nextT = 1; }
    for (int i = (int)bears.size() - 1; i >= 0; i--) {
        Bear& b = bears[i]; b.t += dt; b.hit = std::max(0.0f, b.hit - dt);
        V3 to = player.pos - b.p; to.y = 0; float d = len(to);
        if (d > 320 || (d > 90 && b.t > 60)) { bears.erase(bears.begin() + i); continue; }   // (left behind)
        float want = atan2f(to.x, to.z), dd = want - b.yaw; while (dd > 3.14159f) dd -= 6.28318f; while (dd < -3.14159f) dd += 6.28318f; b.yaw += clampf(dd, -1.6f * dt, 1.6f * dt);
        float rd = W.RD(b.p.x, b.p.z);
        if (d > 25 && rd > 8.5f) { V3 f(sinf(b.yaw), 0, cosf(b.yaw)); b.p = b.p + f * (1.6f * dt); b.p.y = W.H(b.p.x, b.p.z); b.walk += dt * 1.6f; }   // (lumbers towards you, stopping at the road's edge)
        // run down: a car into it at more than 25 km/h. The bear's out; the car loses most of its speed
        for (int k = -1; k < NAI; k++) {
            Car& c = k < 0 ? player : ai[k]; if (c.dead || (k < 0 && me.on)) continue; V3 e = b.p - c.pos; float sp = len(c.vel);
            if (sp > 7 && fabsf(e.y) < 2.5f && e.x * e.x + e.z * e.z < 2.8f * 2.8f) { c.vel = c.vel * 0.35f; c.vf *= 0.35f; if (k < 0) { runOver++; shake = std::max(shake, 0.6f); rumble(0.9f, 300); } knockOut(i, norm(c.vel)); goto next; }
        }
        b.throwCD -= dt;
        if (b.throwCD <= 0 && d < RANGE && d > 12 && !player.dead && !me.on) {   // a cube: lobbed to where you'll be, leading you
            V3 from = b.p + V3(0, 2.6f, 0); float tf = clampf(d / 34, 0.6f, 2.0f); V3 aim = player.pos + player.vel * tf + V3(0, 0.6f, 0);
            if (!W.ts.empty()) {   // (where you'll be along the road, not in a straight line: the road bends)
                int n = (int)W.ts.size(), i0 = W.nearest(player.pos.x, player.pos.z); float st = n > 1 ? std::max(0.5f, len(V3(W.ts[1].x - W.ts[0].x, 0, W.ts[1].z - W.ts[0].z))) : 4;
                const TS& s2 = W.ts[(i0 + (int)(len(player.vel) * tf / st)) % n]; V3 lat = player.pos - V3(W.ts[i0].x, 0, W.ts[i0].z); lat.y = 0;
                aim = V3(s2.x + lat.x, W.H(s2.x + lat.x, s2.z + lat.z) + 0.6f, s2.z + lat.z); }
            V3 v = (aim - from) * (1 / tf); v.y += 0.5f * 14 * tf; v = v + V3(r.r(-1, 1), 0, r.r(-1, 1)) * (W.desert() ? 2.4f : 1.6f);   // (not dead on every time)   // (falls at 14 m/s/s)
            cubes.push_back({ from, v, r.r(-6, 6), 4 }); thrown++; b.throwCD = r.r(1.8f, 2.8f); b.hit = 0.5f;
            sfx(from, 220, 0.25f, 0.5f * nearK(from), 0, 80);
        }
        next:;
    }
    for (int i = (int)cubes.size() - 1; i >= 0; i--) {
        Cube& q = cubes[i]; q.life -= dt; q.v.y -= 14 * dt; q.p = q.p + q.v * dt; q.spin += dt * 6;
        bool done = q.life <= 0;
        for (int k = -1; k < NAI && !done; k++) { Car& c = k < 0 ? player : ai[k]; if (c.dead) continue; if (len(c.pos + V3(0, 0.6f, 0) - q.p) < CUBE_R) { spinOut(c, k < 0); shatter(q.p); done = true; } }
        if (!done && q.p.y < W.ground(q.p.x, q.p.z, q.p.y + 1) + 0.4f) { shatter(q.p); done = true; }
        if (done) cubes.erase(cubes.begin() + i);
    }
}

// the meshes (game.cpp makes them once): a bear of boxes, white with a black nose and eyes; a cube of pale blue ice
static void build() {
    MB m; V3 w(0.92f, 0.92f, 0.88f), s(0.80f, 0.80f, 0.76f), k(0.05f, 0.05f, 0.06f);
    m.box(0, 0, 0.75f, 1.25f, 0, 0.75f, 2.0f, w, 0, w, 0);                 // body
    m.box(0, 1.25f, 0.5f, 0.5f, 0, 1.3f, 2.25f, w, 0, w, 0);               // head, forward (+z)
    m.box(0, 1.85f, 0.24f, 0.2f, 0, 1.4f, 1.75f, s, 0, s, 0);              // snout
    m.box(0, 2.06f, 0.09f, 0.04f, 0, 1.6f, 1.72f, k, 0, k, 0);             // nose
    for (int e = -1; e <= 1; e += 2) { m.box(e * 0.22f, 1.76f, 0.06f, 0.02f, 0, 1.95f, 2.05f, k, 0, k, 0); m.box(e * 0.32f, 1.1f, 0.1f, 0.1f, 0, 2.2f, 2.42f, s, 0, s, 0); }   // eyes, ears
    for (int lx = -1; lx <= 1; lx += 2) for (int lz = -1; lz <= 1; lz += 2) m.box(lx * 0.48f, lz * 0.85f, 0.24f, 0.28f, 0, 0, 1.0f, s, 0, s, 0);   // legs
    bearMesh.upload(m);
    MB c; V3 ic(0.62f, 0.82f, 0.95f), it(0.85f, 0.95f, 1.0f); c.box(0, 0, 0.55f, 0.55f, 0, -0.55f, 0.55f, ic, 0, it, 0); cubeMesh.upload(c);
    {   // 2.9.9.20 a small sand elemental: a lumpy body of packed sand, a rock for a head, rock fists, glowing eyes
        MB e; V3 sd(0.72f, 0.57f, 0.38f), dk(0.55f, 0.42f, 0.28f), rk(0.42f, 0.40f, 0.38f), gl(1.0f, 0.55f, 0.1f);
        e.box(0, 0, 0.55f, 0.45f, 0, 0, 1.0f, dk, 0, sd, 0); e.box(0, 0, 0.7f, 0.5f, 0.3f, 0.9f, 1.9f, sd, 0, sd, 0);
        e.box(0, 0.05f, 0.42f, 0.4f, 0.5f, 1.9f, 2.6f, rk, 0, rk, 0);
        for (int s = -1; s <= 1; s += 2) { e.box(s * 0.16f, 0.43f, 0.07f, 0.03f, 0, 2.25f, 2.35f, gl, 0, gl, 0); e.box(s * 0.95f, 0.1f, 0.25f, 0.25f, 0, 0.9f, 1.8f, sd, 0, sd, 0); e.box(s * 0.95f, 0.15f, 0.33f, 0.33f, 0.4f, 0.4f, 1.0f, rk, 0, rk, 0); }
        sandMesh.upload(e);
        MB q; V3 g1(0.46f, 0.45f, 0.43f), g2(0.36f, 0.35f, 0.34f); q.box(0, 0, 0.55f, 0.45f, 0.3f, -0.45f, 0.5f, g1, 0, g2, 0); q.box(0.1f, -0.1f, 0.4f, 0.5f, 1.1f, -0.35f, 0.4f, g2, 0, g1, 0); rockMesh.upload(q);
    }
}
static void draw(Prog& p) {
    for (const Bear& b : bears) {
        float bob = sinf(b.walk * 5) * 0.06f, lean = b.hit > 0 ? -0.35f * sinf(b.hit * 6.28f) : 0;   // (a lumbering bob; up on its back legs to throw)
        p.m4("uModel", mul(translate(b.p + V3(0, bob, 0)), mul(rotY(b.yaw), rotX(lean)))); (W.desert() ? sandMesh : bearMesh).draw();
    }
    for (const Cube& q : cubes) { p.m4("uModel", mul(translate(q.p), mul(rotY(q.spin), rotX(q.spin * 0.7f)))); (W.desert() ? rockMesh : cubeMesh).draw(); }
}

}  // namespace polar
