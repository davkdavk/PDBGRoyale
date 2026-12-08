// Pub Dick's BG. Copyright (C) 2026 Dave (davkdavk) and contributors.
// This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
// License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later
// version. It comes with ABSOLUTELY NO WARRANTY. See LICENSE and CREDITS.md.
// SPDX-License-Identifier: GPL-3.0-or-later
// pubdicksbg-server: the battle royale's dedicated server. Headless, no SDL/OpenGL: builds from this file and net.h.
//
// It keeps the lobby and the match: who is connected; when the drop starts (once --min players are in, after --lobby
// seconds, sooner if everyone is ready); the match's seed, island and weather; its clock; who is in which of the 25
// places (people first, bots in the rest); who is down, in what order and by whose hand; which crates are open and who
// got each; the winner. It does not simulate anything: each game runs its own player, one game (the host) runs the
// bots, and every game builds the same island, crates and fog from the seed (see net.h and src/netbr.h).
#include "net.h"
#include <cmath>
#include <ctime>
#include <csignal>
#include <cstdarg>
#include <chrono>
#include <string>
#include <algorithm>
using namespace net;

struct Person {
    bool used = false; sockaddr_in addr; char name[NAMELEN + 1] = ""; uint8_t paint = 0; double lastHeard = 0; bool ready = false; uint32_t seq = 0;
    int slot = -1;   // its place in this match (-1: watching, it came after the drop)
    double graceUntil = 0;   // its game is building the island (BrMe::ready 2): not dropped for being quiet until then
};
struct Slot {
    uint8_t pid = BR_EMPTY; bool alive = false, heard = false; uint8_t place = 0, kills = 0, hitBy = NOBODY; BrFoot s; uint32_t botSeq = 0;
    uint16_t dealt[BR_MAX] = {};   // what this place has dealt each place, in total (tenths), as its game says
};
static Person P[BR_MAX]; static Slot S[BR_MAX];
static int sock = -1, players = 0, winner = -1, track = 0, weather = 0, host = -1, cfgPlayers = BR_MAX, cfgMin = 1, cfgTrack = -1; static uint32_t seed = 0, cfgSeed = 0, tick = 0;
static BrStage stage = BR_LOBBY; static double matchT = 0, lobbyT = -1, overT = 0;
static double cfgLobby = 45, cfgReady = 5, cfgOver = 12, cfgTimeout = 6, cfgRate = 15, cfgMaxMatch = 1200; static bool quiet = false, cfgBots = true; static volatile bool running = true;
static uint8_t opened[BR_CRATEBYTES]; static BrGrant grants[BR_GRANTS]; static uint16_t ngrants = 0; static int matches = 0;
static char srvName[24] = "PUB DICK'S BG";
static const char* BOTNAMES[BR_MAX] = { "BAZZA", "SHAZZA", "KEVO", "DAZZA", "TRACE", "MICK", "BRUCE", "SHEILA", "WAZZA", "GAZZA", "STEVO", "JONNO", "THOMMO",
                                        "ROBBO", "NUGGET", "SKIP", "DIGGER", "CHOOK", "SPUD", "MACCA", "HAZZA", "TOFFY", "FITZY", "COOPS", "BLUEY" };
static const int POOL[4] = { 0, 1, 5, 4 };   // the islands (br.h start): Hilltop Heights, Bayside Breaker, Lagoon Loop, Harbour Deep

static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static void say(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
static void say(const char* fmt, ...) { if (quiet) return; va_list ap; va_start(ap, fmt); vprintf(fmt, ap); va_end(ap); printf("\n"); fflush(stdout); }
static uint32_t rnd() { static uint32_t x = (uint32_t)time(nullptr) * 2654435761u ^ (uint32_t)(now() * 1e6); x ^= x << 13; x ^= x >> 17; x ^= x << 5; return x; }
static int people() { int n = 0; for (auto& p : P) if (p.used) n++; return n; }
static int aliveN() { int n = 0; for (int i = 0; i < players; i++) if (S[i].pid != BR_EMPTY && S[i].alive) n++; return n; }
static int findAddr(const sockaddr_in& a) { for (int i = 0; i < BR_MAX; i++) if (P[i].used && sameAddr(P[i].addr, a)) return i; return -1; }
static void pickHost() {   // the bots' game: the host stays while it is here; else the first person with a place, else anyone
    if (host >= 0 && P[host].used) return;
    host = -1;
    for (int i = 0; i < BR_MAX && host < 0; i++) if (P[i].used && P[i].slot >= 0) host = i;
    for (int i = 0; i < BR_MAX && host < 0; i++) if (P[i].used) host = i;
    if (host >= 0) say("%s runs the bots now", P[host].name);
}

// a place is down: its place in the order, and the kill to whoever did it
static void down(int sl, int by) {
    Slot& s = S[sl]; if (!s.alive) return; s.place = (uint8_t)aliveN(); s.alive = false;
    if (by >= 0 && by < players && by != sl) { S[by].kills++; }
    const char* who = s.pid == BR_BOT ? BOTNAMES[sl] : s.pid < BR_MAX ? P[s.pid].name : "?";
    if (by >= 0 && by < players && by != sl) { const char* k = S[by].pid == BR_BOT ? BOTNAMES[by] : S[by].pid < BR_MAX ? P[S[by].pid].name : "?"; say("  #%d %s, downed by %s", s.place, who, k); }
    else say("  #%d %s, the fog (or left)", s.place, who);
}

static void startMatch() {
    seed = cfgSeed ? cfgSeed + (uint32_t)matches : (rnd() | 1u); track = cfgTrack >= 0 ? cfgTrack : POOL[rnd() % 4]; weather = (rnd() % 100) < 75 ? 0 : (int)(rnd() % 4); matches++;
    for (auto& s : S) s = Slot();
    int n = 0; for (int i = 0; i < BR_MAX; i++) { P[i].slot = -1; P[i].ready = false; if (P[i].used) { S[n].pid = (uint8_t)i; P[i].slot = n; n++; } }
    players = cfgBots ? std::max(n, cfgPlayers) : n;
    for (int i = n; i < players; i++) S[i].pid = BR_BOT;
    for (int i = 0; i < players; i++) { S[i].alive = true; S[i].s.flags = FF_ON | FF_ALIVE; }
    memset(opened, 0, sizeof opened); ngrants = 0; memset(grants, 0, sizeof grants);
    stage = BR_MATCH; matchT = 0; winner = -1; host = -1; pickHost();
    say("match %d: island %d, weather %d, seed %u, %d people and %d bots", matches, track, weather, seed, n, players - n);
}
static void toLobby() { stage = BR_LOBBY; lobbyT = -1; players = 0; for (auto& p : P) { p.slot = -1; p.ready = false; } for (auto& s : S) s = Slot(); say("back to the lobby (%d here)", people()); }

static void leave(int i, const char* why) {
    Person& p = P[i]; if (!p.used) return; say("%s left (%s)", p.name, why);
    if (stage == BR_MATCH && p.slot >= 0) { S[p.slot].pid = BR_EMPTY; down(p.slot, -1); }
    p.used = false; p.slot = -1; if (host == i) { host = -1; pickHost(); }
}

// what a game says about one of its fighters: where it is, what it has dealt, a crate it is at, whether it is down
static void takeFoot(int sl, const BrFoot& f, const uint16_t* dealt, uint16_t claim, uint8_t killedBy) {
    if (sl < 0 || sl >= players || stage == BR_LOBBY || !(f.flags & FF_ON)) return;   // (FF_ON: a real report, not a game still in its lobby or building the island)
    Slot& s = S[sl];
    if (!(saneF(f.x, 1e5f) && saneF(f.y, 1e5f) && saneF(f.z, 1e5f) && saneF(f.vx, 2000) && saneF(f.vy, 2000) && saneF(f.vz, 2000) && saneF(f.yaw, 1e3f))) return;
    s.s = f; s.heard = true;
    for (int v = 0; v < players; v++) { if (v == sl) continue; if ((uint16_t)(dealt[v] - s.dealt[v]) > 0 && (uint16_t)(dealt[v] - s.dealt[v]) < 30000) S[v].hitBy = (uint8_t)sl; s.dealt[v] = dealt[v]; }
    if (stage != BR_MATCH) return;
    if (s.alive && !(f.flags & FF_ALIVE)) down(sl, killedBy < players ? killedBy : -1);
    if (claim != 0xFFFF && claim < BR_CRATEBYTES * 8 && s.alive && !(opened[claim >> 3] >> (claim & 7) & 1)) {   // the first to claim a crate gets it
        opened[claim >> 3] |= (uint8_t)(1 << (claim & 7)); grants[ngrants % BR_GRANTS] = { claim, (uint8_t)sl, 0 }; ngrants++;
    }
}

static void sendState() {
    BrState m; memset(&m, 0, sizeof m); m.h = header(S_BR, 0xFF); m.tick = ++tick; m.seed = stage == BR_LOBBY ? 0 : seed; m.stage = stage; m.track = (uint8_t)track; m.weather = (uint8_t)weather;
    m.players = (uint8_t)players; m.alive = (uint8_t)aliveN(); m.winner = winner >= 0 ? (uint8_t)winner : NOBODY; m.host = host >= 0 ? (uint8_t)host : NOBODY; m.people = (uint8_t)people();
    m.matchT = (float)matchT; m.lobbyT = (float)lobbyT; m.ngrants = ngrants; memcpy(m.opened, opened, sizeof opened); memcpy(m.g, grants, sizeof grants);
    for (int i = 0; i < BR_MAX; i++) {
        BrSlot& o = m.p[i]; const Slot& s = S[i]; o.pid = i < players ? s.pid : BR_EMPTY; o.place = s.place; o.kills = s.kills; o.hitBy = s.hitBy; o.s = s.s;
        uint32_t t = 0; for (int k = 0; k < players; k++) if (k != i) t += S[k].dealt[i]; o.taken = t;
        if (!s.alive) o.s.flags &= (uint8_t)~FF_ALIVE;
    }
    for (auto& p : P) if (p.used) sendTo(sock, p.addr, &m, sizeof m);
}
static void sendNames() {
    BrNames m; memset(&m, 0, sizeof m); m.h = header(S_BRNAMES, 0xFF); m.seed = stage == BR_LOBBY ? 0 : seed;
    if (stage == BR_LOBBY) for (int i = 0; i < BR_MAX; i++) { if (!P[i].used) continue; memcpy(m.name[i], P[i].name, NAMELEN); m.paint[i] = P[i].paint; m.ready[i] = P[i].ready; }
    else for (int i = 0; i < players; i++) {
        const Slot& s = S[i]; const char* n = s.pid == BR_BOT ? BOTNAMES[i] : s.pid < BR_MAX ? P[s.pid].name : "GONE";
        memcpy(m.name[i], n, std::min(strlen(n), (size_t)NAMELEN)); m.paint[i] = s.pid < BR_MAX ? P[s.pid].paint : (uint8_t)((i * 3 + 1) % PAINTS);
    }
    for (auto& p : P) if (p.used) sendTo(sock, p.addr, &m, sizeof m);
}

static void handle(const uint8_t* buf, int n, const sockaddr_in& from, double t) {
    if (!valid(buf, n, sizeof(Header))) return;
    Header h; memcpy(&h, buf, sizeof h);
    if (h.type == C_QUERY && n >= (int)sizeof(Query)) {   // the server list asks what we run (answered whatever its version)
        Query q; memcpy(&q, buf, sizeof q); Info in; memset(&in, 0, sizeof in); in.h = header(S_INFO, 0xFF); in.nonce = q.nonce; in.track = (uint8_t)track; in.phase = stage; in.weather = (uint8_t)weather;
        in.count = (uint8_t)people(); in.maxp = BR_MAX; memcpy(in.name, srvName, sizeof in.name - 1); sendTo(sock, from, &in, sizeof in); return;
    }
    if (h.proto != PROTO) { if (h.type == C_JOIN) { Reject r; r.h = header(S_REJECT, 0xFF); r.reason = R_VERSION; sendTo(sock, from, &r, sizeof r); } return; }
    int id = findAddr(from);
    if (h.type == C_JOIN && n >= (int)sizeof(Join)) {
        if (id < 0) {
            for (int i = 0; i < BR_MAX && id < 0; i++) if (!P[i].used) id = i;
            if (id < 0) { Reject r; r.h = header(S_REJECT, 0xFF); r.reason = R_FULL; sendTo(sock, from, &r, sizeof r); return; }
            Join j; memcpy(&j, buf, sizeof j); Person& p = P[id]; p = Person(); p.used = true; p.addr = from; p.lastHeard = t; memcpy(p.name, j.name, NAMELEN); p.name[NAMELEN] = 0;
            for (char* c = p.name; *c; c++) if ((unsigned char)*c < 32 || (unsigned char)*c > 126) *c = '?';
            if (!p.name[0]) snprintf(p.name, sizeof p.name, "PLAYER");
            p.paint = (uint8_t)(j.paint % PAINTS); say("%s joined (%d here)%s", p.name, people(), stage == BR_MATCH ? ": watching until the next drop" : "");
            pickHost(); sendNames();
        }
        Welcome w; memset(&w, 0, sizeof w); w.h = header(S_WELCOME, (uint8_t)id); w.yourId = (uint8_t)id; w.track = (uint8_t)track; w.phase = stage; w.weather = (uint8_t)weather; sendTo(sock, from, &w, sizeof w);
        return;
    }
    if (id < 0) return;
    Person& p = P[id]; p.lastHeard = t;
    if (h.type == C_LEAVE) { leave(id, "quit"); return; }
    if (h.type == C_BRME && n >= (int)sizeof(BrMe)) {
        BrMe m; memcpy(&m, buf, sizeof m); if (m.seq <= p.seq && p.seq - m.seq < 1000) return; p.seq = m.seq;
        if (m.ready == 2) { p.graceUntil = t + 40; return; }
        if (stage == BR_LOBBY) { p.ready = m.ready != 0; return; }
        takeFoot(p.slot, m.s, m.dealt, m.claim, m.killedBy);
    } else if (h.type == C_BRBOTS && n >= (int)offsetof(BrBots, b) && id == host) {
        BrBots m; memset(&m, 0, sizeof m); memcpy(&m, buf, std::min(n, (int)sizeof m));
        for (int k = 0; k < m.n && k < BR_BOTPACK && (int)offsetof(BrBots, b) + (k + 1) * (int)sizeof(BrBotOne) <= n; k++) {
            const BrBotOne& b = m.b[k]; if (b.slot >= players || S[b.slot].pid != BR_BOT) continue;
            takeFoot(b.slot, b.s, b.dealt, b.claim, b.killedBy);
        }
    }
}

static void step(double dt) {
    int ppl = people();
    if (stage == BR_LOBBY) {
        if (ppl < cfgMin) lobbyT = -1;
        else {
            if (lobbyT < 0) { lobbyT = cfgLobby; say("the drop in %.0f seconds", cfgLobby); }
            bool all = true; for (auto& p : P) if (p.used && !p.ready) all = false;
            if (all && lobbyT > cfgReady) lobbyT = cfgReady;
            lobbyT -= dt; if (lobbyT <= 0) { startMatch(); sendNames(); }
        }
    } else if (stage == BR_MATCH) {
        matchT += dt;
        bool anyone = false; for (auto& p : P) if (p.used) anyone = true;
        if (!anyone) { say("everyone left: the match is off"); toLobby(); return; }
        int n = aliveN();
        if ((n <= 1 && matchT > 5) || matchT > cfgMaxMatch) {
            stage = BR_OVER; overT = 0; winner = -1; for (int i = 0; i < players; i++) if (S[i].alive && S[i].pid != BR_EMPTY) { winner = i; S[i].place = 1; }
            if (winner >= 0) say("match %d over in %.0f s: %s shouts the bar", matches, matchT, S[winner].pid == BR_BOT ? BOTNAMES[winner] : P[S[winner].pid].name);
            else say("match %d over in %.0f s: nobody standing", matches, matchT);
        }
    } else if (stage == BR_OVER) { matchT += dt; overT += dt; if (overT >= cfgOver) toLobby(); }
}

static void usage() {
    printf("pubdicksbg-server: the battle royale's dedicated server (UDP)\n"
           "  --port N       UDP port (default %d)\n"
           "  --name TEXT    the name in the server list (default \"PUB DICK'S BG\")\n"
           "  --players N    places in a match, people and bots (default %d)\n"
           "  --nobots       no bots: only the people here\n"
           "  --min N        people needed before the drop counts down (default 1)\n"
           "  --lobby S      seconds from enough people to the drop (default 45; 5 once everyone is ready: --ready S)\n"
           "  --over S       seconds the winner is shown before the lobby (default 12)\n"
           "  --track N      always this island (0 Hilltop Heights, 1 Bayside Breaker, 5 Lagoon Loop, 4 Harbour Deep)\n"
           "  --rate N       state packets a second (default 15)\n"
           "  --timeout S    drop a player not heard from for S seconds (default 6)\n"
           "  --seed N       the matches' seeds from N (tests)\n"
           "  --quiet        no log\n", BR_PORT, BR_MAX);
}
static void onSignal(int) { running = false; }

int main(int argc, char** argv) {
    int port = BR_PORT;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i]; bool more = i + 1 < argc;
        if (a == "--port" && more) port = atoi(argv[++i]);
        else if (a == "--name" && more) snprintf(srvName, sizeof srvName, "%s", argv[++i]);
        else if (a == "--players" && more) cfgPlayers = std::max(2, std::min(BR_MAX, atoi(argv[++i])));
        else if (a == "--nobots") cfgBots = false;
        else if (a == "--min" && more) cfgMin = std::max(1, std::min(BR_MAX, atoi(argv[++i])));
        else if (a == "--lobby" && more) cfgLobby = std::max(0.0, atof(argv[++i]));
        else if (a == "--ready" && more) cfgReady = std::max(0.0, atof(argv[++i]));
        else if (a == "--over" && more) cfgOver = std::max(1.0, atof(argv[++i]));
        else if (a == "--track" && more) cfgTrack = std::max(0, std::min(TRACKS - 1, atoi(argv[++i])));
        else if (a == "--rate" && more) cfgRate = std::max(5.0, std::min(30.0, atof(argv[++i])));
        else if (a == "--timeout" && more) cfgTimeout = std::max(1.0, atof(argv[++i]));
        else if (a == "--maxmatch" && more) cfgMaxMatch = std::max(10.0, atof(argv[++i]));
        else if (a == "--seed" && more) cfgSeed = (uint32_t)strtoul(argv[++i], nullptr, 10);
        else if (a == "--quiet") quiet = true;
        else if (a == "--help" || a == "-h") { usage(); return 0; }
        else { printf("unknown option %s\n", a.c_str()); usage(); return 1; }
    }
    for (char* c = srvName; *c; c++) *c = (char)toupper((unsigned char)*c);
    net::init(); sock = openUdp(port); if (sock < 0) { printf("cannot open UDP port %d\n", port); return 1; }
    signal(SIGINT, onSignal); signal(SIGTERM, onSignal);
    say("pubdicksbg-server \"%s\" on UDP %d: %d places a match%s, the drop %.0f s after %d %s in", srvName, port, cfgPlayers, cfgBots ? " (bots fill the rest)" : "", cfgLobby, cfgMin, cfgMin == 1 ? "player is" : "players are");
    double last = now(), sendAcc = 0, namesAcc = 0; uint8_t buf[2048]; sockaddr_in from;
    while (running) {
        double t = now(), dt = std::min(0.25, t - last); last = t;
        for (int guard = 0; guard < 4000; guard++) { int n = recvFrom(sock, buf, sizeof buf, from); if (n <= 0) break; handle(buf, n, from, t); }
        for (int i = 0; i < BR_MAX; i++) if (P[i].used && t - P[i].lastHeard > cfgTimeout && t > P[i].graceUntil) leave(i, "timed out");
        pickHost(); step(dt);
        sendAcc += dt; if (sendAcc >= 1 / cfgRate) { sendAcc = 0; sendState(); }
        namesAcc += dt; if (namesAcc >= 1.0) { namesAcc = 0; sendNames(); }
        sleepMs(5);
    }
    say("stopping"); closeSock(sock); return 0;
}
