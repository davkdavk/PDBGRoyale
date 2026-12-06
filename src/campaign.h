// campaign.h - 3.6.10.40 the campaign: take Fog City back from the Wardens, district by district.
// Part of game.cpp, which includes it after career.h: one translation unit, so this uses whatever is declared above it.
//
// ENTER on the title opens the district map (the CAMPMAP state). Six districts, each a track, then the finale on the
// Space Ring. A district has three events, each opened by the one before it:
//   1. RACE      finish in the top three
//   2. ROAM      take down six mini Wardens in free roam (minis.h); done, the portal opens (portal.h): through it, the map
//   3. RAMPAGE   the race with guns, then win the showdown on foot (on the water, where there is no showdown: win the race)
// Taking a district (its third event) opens the next; all six open the finale, a race on the Space Ring to win. The
// map's last row is FREE PLAY: the old menus (the car, the track, every mode). Progress is saved in
// fogcityfury.campaign next to the save (not on the 360, which keeps no files).
#pragma once
namespace camp {
static const int ND = 7, NE = 3, FINALE = 6;
struct District { const char* name; const char* blurb; int builtIn; const char* file; };   // builtIn: a track number; else file (a bundled track's, -1); -2: the Space Ring
static const District DS[ND] = {
    { "HILLTOP HEIGHTS", "WHERE THE WARDENS FIRST TOOK THE STREETS",  0, "" },
    { "BAYSIDE BREAKER", "THE CAUSEWAY AND THE BAY",                  1, "" },
    { "MIDNIGHT MILE",   "THE CITY AFTER DARK",                       3, "" },
    { "DUST BOWL",       "OUT IN THE DESERT, SOMETHING STIRS",       -1, "dust-bowl" },
    { "FROSTBITE",       "THE FROZEN NORTH",                         -1, "frostbite" },
    { "MARINE MAYHEM",   "THE WATER: JETSKIS ONLY",                  -1, "marine-mayhem" },
    { "SPACE RING",      "THE WARDENS' LAST STAND",                  -2, "" } };
static int KILLS = 6;   // the roam event: mini Wardens to take down (--campkills N: tests)

static bool on = false;                 // on the map, or in an event from it
static int done[ND] = {};               // each district's events done (bit e)
static int sel = 0, row = 0;            // the district picked on the map; its event row (NE: FREE PLAY)
static int curD = -1, curE = -1;        // the event going on
static bool recorded = false; static int killStart = 0; static float goalT = -1;
static int events = 0, taken = 0;       // (tests) events done, districts taken this run
static const char* msg = ""; static float msgT = -99;

static int trackOf(int d) {             // the district's track (-1: not installed)
    if (d < 0 || d >= ND) return -1; const District& D = DS[d];
    if (D.builtIn >= 0) return D.builtIn < (int)TRACKS.size() ? D.builtIn : -1;
    if (D.builtIn == -2) return spaceTrack();
    for (int t = NTRACKS; t < (int)TRACKS.size(); t++) {
        if (TRACKS[t].file.empty() || TRACKS[t].space) continue;   // (hidden ones too: the copies made below)
        std::string n = TRACKS[t].file; size_t sl = n.find_last_of("/\\"); if (sl != std::string::npos) n = n.substr(sl + 1);
        size_t dot = n.rfind('.'); if (dot != std::string::npos) n = n.substr(0, dot);
        if (n == D.file) return t;
    }
    for (const BundledTrack& b : BUNDLED)   // (not in your tracks folder, deleted or never put there: the game's own copy)
        if (std::string(b.file) == std::string(D.file) + ".fcft") { TrackDef d; if (trackParse(b.text, d, TRACKS[0])) { d.file = b.file; d.deleted = true; return trackAdd(d); } }
    return -1;
}
static bool water(int d) { int t = trackOf(d); return t >= 0 && TRACKS[t].water; }
static int nEvents(int d) { return d == FINALE ? 1 : NE; }
static bool isTaken(int d) { return (done[d] >> (nEvents(d) - 1)) & 1; }
static bool unlocked(int d) {
    if (d == 0) return true;
    if (d == FINALE) { for (int k = 0; k < FINALE; k++) if (!isTaken(k)) return false; return true; }
    return isTaken(d - 1);
}
static bool evOpen(int d, int e) { return unlocked(d) && e < nEvents(d) && (e == 0 || ((done[d] >> (e - 1)) & 1)); }
static int nTaken() { int n = 0; for (int d = 0; d < FINALE; d++) n += isTaken(d); return n; }
static bool won() { return isTaken(FINALE); }
static const char* evName(int d, int e) {
    if (d == FINALE) return "THE FINAL RACE: WIN IT";
    if (e == 0) return "RACE: FINISH IN THE TOP THREE";
    if (e == 1) return "ROAM: TAKE DOWN SIX WARDENS";
    return water(d) ? "RAMPAGE: WIN THE RACE" : "RAMPAGE: WIN THE SHOWDOWN";
}

static std::string path() { std::string p = savePath(); return p.substr(0, p.size() - 3) + "campaign"; }
static void load() {
#ifndef FCF_GFX_XSDK
    if (noSave) return; FILE* f = fopen(path().c_str(), "r"); if (!f) return; int d, m;
    while (fscanf(f, " district %d %d", &d, &m) == 2) if (d >= 0 && d < ND) done[d] = m & 7;
    fclose(f);
#endif
}
static void save() {
#ifndef FCF_GFX_XSDK
    if (noSave) return; FILE* f = fopen(path().c_str(), "w"); if (!f) return;
    for (int d = 0; d < ND; d++) fprintf(f, "district %d %d\n", d, done[d]);
    fclose(f);
#endif
}
static bool noLoad = false;   // (--campdone: tests set the progress)
static void loadOnce() { static bool loaded = false; if (!loaded) { loaded = true; if (!noLoad) load(); } }

static void show(int d) {   // the district behind the map: its track, built in the background as the track screen does
    int t = trackOf(d); if (t < 0 || t == W.id) return; selTrack = t; pendingTrack = t; pendingT = 0.2f;
}
static void open() {   // the map: from the title, or back from an event
    loadOnce(); on = true; curD = curE = -1; goalT = -1; footReset(); showdownOn = false; exploreMode = rampage = trialMode = false; champOn = false; sayClear();
    if (!unlocked(sel)) sel = 0;
    for (int d = 0; d < ND; d++) if (unlocked(d) && !isTaken(d)) sel = d;   // (the furthest district still to take)
    row = 0; for (int e = 0; e < nEvents(sel); e++) if (evOpen(sel, e) && !((done[sel] >> e) & 1)) { row = e; break; }
    state = CAMPMAP; setupCars(false); show(sel);
}
static void leave() { on = false; curD = curE = -1; state = TITLE; setupCars(false); }
static void freePlay() { on = false; curD = curE = -1; selMode = 0; exploreMode = false; state = CARSEL; setupCars(false); }

static void start(int d, int e) {   // an event: its track, its mode, three laps
    int t = trackOf(d); if (t < 0 || !evOpen(d, e)) return;
    on = true; curD = d; curE = e; recorded = false; goalT = -1;
    selMode = d == FINALE ? 0 : e == 0 ? 0 : e == 1 ? 1 : 2; selLaps = 3; selWeather = TRACKS[t].wx; weather = selWeather;
    pendingTrack = -1; if (W.id != t || W.preview) loadTrack(t);
    startRace(); killStart = mini::killed + jetdrop::downed;   // (3.6.10.48 every Warden counts)
    char b[96]; snprintf(b, sizeof b, "%s  -  %s", DS[d].name, evName(d, e)); say(b, SAY_INFO, 5);
}
static void complete(const char* m) {
    bool was = isTaken(curD); done[curD] |= 1 << curE; events++; save();
    if (!was && isTaken(curD)) { taken++; msg = curD == FINALE ? "FOG CITY IS FREE" : "DISTRICT TAKEN"; } else msg = m;
    msgT = T; say(msg, SAY_GOOD, 4);
    if (isTaken(curD) && curD < FINALE) { int n = curD + 1 < FINALE && unlocked(curD + 1) ? curD + 1 : unlocked(FINALE) ? FINALE : -1;
        if (n >= 0) { char b[80]; snprintf(b, sizeof b, "%s IS OPEN", DS[n].name); say(b, SAY_COOL, 4); } }
}
static void step(float dt) {   // each frame (update.h)
    if (!on || curD < 0) return;
    if (curE == 1 && curD != FINALE && state == RACE && exploreMode) {   // the roam event: six Wardens down (3.6.10.46: then the portal opens, and through it, the map)
        if (goalT < 0 && mini::killed + jetdrop::downed - killStart >= KILLS) { goalT = 0; complete("WARDENS DOWN"); }
        return;
    }
    if (state == RESULTS && !recorded) {   // a race over: did it do what the event asks?
        recorded = true; bool ok = false;
        if (curD == FINALE || (curE == 2 && water(curD))) ok = !timeUp && finalPlace == 1;
        else if (curE == 0) ok = !timeUp && finalPlace >= 1 && finalPlace <= 3;
        else if (curE == 2) ok = shdResult && fighters[0].place == 1;
        if (ok) complete("EVENT DONE"); else { msg = curE == 2 && !water(curD) && curD != FINALE ? "THE WARDENS HOLD ON - TRY AGAIN" : "NOT THIS TIME - TRY AGAIN"; msgT = T; }
    }
}
static bool backFromResults() { if (!on || curD < 0) return false; open(); return true; }   // (input.h: ENTER or ESC on the results)
static bool backFromPause() { if (!on || curD < 0) return false; open(); return true; }     // (input.h: Q in the pause menu)

static void key(SDL_Keycode k) {
    auto blip = [] { tone(700, 0.08f, 0.3f, 2); };
    const int rows = nEvents(sel) + 1;   // (the last: FREE PLAY)
    if (k == SDLK_LEFT || k == SDLK_RIGHT) {
        int d = sel, s = k == SDLK_RIGHT ? 1 : -1;
        for (int i = 0; i < ND; i++) { d = (d + s + ND) % ND; if (unlocked(d)) break; }
        if (d != sel) { sel = d; blip(); show(sel); row = 0; for (int e = 0; e < nEvents(sel); e++) if (!((done[sel] >> e) & 1)) { row = e; break; } }
    }
    else if (k == SDLK_UP) { row = (row + rows - 1) % rows; blip(); }
    else if (k == SDLK_DOWN) { row = (row + 1) % rows; blip(); }
    else if (k == SDLK_RETURN || k == SDLK_SPACE) {
        if (row >= nEvents(sel)) { tone(520, 0.12f, 0.4f, 2); freePlay(); }
        else if (trackOf(sel) < 0) { msg = "THIS DISTRICT'S TRACK IS MISSING"; msgT = T; tone(200, 0.3f, 0.4f, 2); }
        else if (evOpen(sel, row)) { tone(520, 0.12f, 0.4f, 2); tone(1040, 0.2f, 0.4f, 2, 0, 0.08f); start(sel, row); }
        else { msg = "FINISH THE EVENT ABOVE FIRST"; msgT = T; tone(200, 0.3f, 0.4f, 2); }
    }
    else if (k == SDLK_ESCAPE) { blip(); leave(); }
}

static void draw(float Wd, float Hd) {
    char b[160]; V3 white(1, 1, 1), yel(1, 0.82f, 0.15f), org(1, 0.5f, 0.1f), dim(0.55f, 0.58f, 0.65f), green(0.4f, 1, 0.55f), red(1, 0.35f, 0.3f);
    ui.rect(0, 0, Wd, Hd, V3(0, 0, 0), 0.3f);
    ui.text(Wd / 2, 34, 5, yel, won() ? "FOG CITY IS FREE" : "TAKE BACK FOG CITY", 1, 1, 0.12f);
    snprintf(b, sizeof b, "%d OF 6 DISTRICTS TAKEN%s", nTaken(), won() ? "  -  THE WARDENS ARE BEATEN" : ""); ui.text(Wd / 2, 92, 2.4f, dim, b, 1);
    // the districts along the top, the picked one lit
    const float bw = std::min(170.0f, (Wd - 80) / ND), x0 = Wd / 2 - bw * ND / 2;
    for (int d = 0; d < ND; d++) {
        float x = x0 + d * bw; bool s = d == sel, u = unlocked(d), tk = isTaken(d);
        ui.rect(x + 4, 126, bw - 8, 70, s ? V3(0.10f, 0.32f, 0.55f) : V3(0.05f, 0.06f, 0.09f), s ? 0.92f : 0.72f);
        snprintf(b, sizeof b, "%d", d + 1); ui.text(x + bw / 2, 134, 2.6f, s ? yel : u ? white : dim, d == FINALE ? "FINALE" : b, 1);
        ui.text(x + bw / 2, 166, 1.9f, tk ? green : u ? (s ? white : V3(0.8f, 0.82f, 0.86f)) : dim, tk ? "TAKEN" : u ? "OPEN" : "LOCKED", 1);
        if (d < ND - 1) ui.rect(x + bw - 4, 159, 8, 4, isTaken(d) ? green : dim, 0.8f);
    }
    // the picked district: its name, what it is, its events
    const District& D = DS[sel]; float px = Wd / 2 - 430, py = 222;
    ui.rect(px, py, 860, 300, V3(0.02f, 0.03f, 0.06f), 0.78f);
    ui.text(px + 24, py + 16, 4.2f, unlocked(sel) ? white : dim, D.name);
    ui.text(px + 24, py + 62, 2.2f, V3(0.75f, 0.8f, 0.9f), unlocked(sel) ? D.blurb : "TAKE THE DISTRICT BEFORE IT TO OPEN THIS ONE");
    if (trackOf(sel) < 0) ui.text(px + 24, py + 88, 2.0f, red, "ITS TRACK IS MISSING FROM YOUR TRACKS FOLDER");
    for (int e = 0; e <= nEvents(sel); e++) {
        float y = py + 112 + e * 44; bool s = e == row, fp = e == nEvents(sel);
        ui.rect(px + 16, y, 828, 38, s ? V3(0.10f, 0.32f, 0.55f) : V3(0.05f, 0.06f, 0.09f), s ? 0.92f : 0.6f);
        if (fp) { ui.text(px + 40, y + 9, 2.5f, s ? yel : V3(0.5f, 0.9f, 1), "FREE PLAY  -  ANY CAR, ANY TRACK, ANY MODE"); continue; }
        bool dn = (done[sel] >> e) & 1, op = evOpen(sel, e);
        snprintf(b, sizeof b, "%d", e + 1); ui.text(px + 40, y + 9, 2.5f, s ? yel : dim, b, 1);
        ui.text(px + 66, y + 9, 2.5f, op ? (s ? white : V3(0.85f, 0.87f, 0.9f)) : dim, evName(sel, e));
        ui.text(px + 820, y + 9, 2.4f, dn ? green : op ? yel : dim, dn ? "DONE" : op ? "READY" : "LOCKED", 2);
    }
    if (T - msgT < 4) ui.text(Wd / 2, 548, 3.2f, org, msg, 1, clampf((4 - (T - msgT)) * 2, 0, 1));
    snprintf(b, sizeof b, "YOUR CAR: %s", SPECS[selCar].name); ui.text(Wd / 2, 590, 2.2f, dim, b, 1);
    if (!touchOn) ui.text(Wd / 2, Hd - 56, 2.3f, white, P("LEFT / RIGHT: DISTRICT     UP / DOWN: EVENT     ENTER: GO     ESC: TITLE", "{DPAD} DISTRICT AND EVENT     {A} GO     {B} TITLE"), 1);
}
}   // namespace camp
