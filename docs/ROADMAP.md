# Fog City Fury: the plan

What's being built, in order. Each step is one patch and one release; tick it off here when it's out.

## Out since the last update

| Release | What |
|---|---|
| 2.9.9.22-23 | Skinned people on foot; the Sand Elemental as a skinned body with hands |
| 2.9.9.24 | Eyeball Nate comes up out of the sand in free roam |
| 2.9.9.25 | Real guns (the CC0 pack) |
| 2.9.9.26 | Crouch fix; stand left or right of the screen |
| 2.9.9.27 | The AK's scope |
| 2.9.9.28 | Roof snipers in free roam; look up; the 360's shaders checked by its own compiler in the tests |
| 2.9.9.29 | Sniper rifle, hand grenades, a skinned polar bear, skinning on the graphics card, touch AIM and NADE |
| 3.2 | The world built on all cores (3.1) with wide maths (3.2); `--threads`, `--nosimd` |
| 2.9.9.31 | No stray AI rockets in free roam; in races only with a clear line |
| 2.9.9.30 | Harbour Deep off the track screen (Dust Bowl races its roads); the AK automatic; scopes 2.5x and 5x; proper gun sounds |

## The road to 4.0: one living, foggy city

4.0 is one continuous, streamed city (downtown, the harbour, Dust Bowl at the desert's edge, Frostbite in the
mountains) that runs on everything, the 360 included. Each stage is a release of its own.

What a profile of a frame showed (3.1): the game's own CPU work a frame is tiny (the whole update is a fraction of a
millisecond on a PC); frame rate is the graphics card's on every platform, and on the 360 the sky's and terrain's pixel
shaders. The one CPU-heavy thing is building the world. So threads and wide maths go first to world building (which
the city's streaming needs anyway), and the 360's frame rate gets a stage of its own.

| Stage | Release | What | State |
|---|---|---|---|
| 1 | 3.1 | Job system (`jobs.h`): the world built on all cores, the same bytes on any number of threads. Done: the whole track load (ground, road, buildings, trees, lamps, sea, the 360's grass and cell sorting, terrain cells, the Wardens' routes) and the showdown's walking map (Recast in tiles), each checked byte for byte against the build before (3.6.2). Per-frame work is the next stage (below) | **done (3.6.2)** |
| 2 | 3.2 | Wide maths (`simd.h`): four at a time where loading does its heaviest sums, the same bytes as the plain maths (--nosimd). Done: the terrain noise (four octaves at once), the road stamp (four squares at once, squared distances); checked for the 360's VMX (no instructions Xenia lacks) | **done (3.6.2)** |
| 2b | 3.3 | The 360's frame rate: cheaper sky and terrain pixel shaders. Done: the sky 215 to 56 instructions (3.3); every world shader under half by day, the headlights out of them (ground 113 to 49; 3.6.1); the night programs without the branch (ground 64). Measured in Xenia at 40-60 fps after the sky alone; the real console's numbers come with the perf-top log line. Not part of it, noted for later: the car shader's material chain | **done (3.6.1)** |
| 2c | next | The 360's frame, from the real console's log (3.6.1, on its hard drive): a race at 30 fps, the game thread 15 ms a frame (drawing 11-13 ms: the HUD 5-8 ms, particles 3-4.5 ms; the game 1.5-3.5 ms) and the GPU 18 ms. First the HUD made cheap, then particles on the workers with VMX, then the GPU side (occlusion queries) | |
| 3 | 3.4 | Renderer tiers (Lean: 360, phones, the web; High: desktop) and real textures (DXT, vertex colours as Lean). Out: the DETAIL setting, and the AK, sniper and grenade textured on High. Still open: the other three guns, cars, people and the tracks; textures kept as DXT on the card (they are unpacked to RGBA8 now); High on newer phones | **part**: the setting, and three guns textured |
| 4 | 3.5-3.6 | Lighting: volumetric fog, many lights and a real night, materials, AO, wet-road reflections; Lean: fog in blended slices (cheap in the 360's eDRAM). Out in 3.5 (High): height fog, sunlit and shadowed air from the shadow map, headlight beams. Out in 3.6 (High): street lamps and other cars' headlights, light streaks on wet ground, ambient occlusion from a building map. Still open: lamps' own shadows, screen-space reflections and AO (need a depth pass), the 360's slice fog | **part**: HIGH out (3.5, 3.6); LEAN's slice fog for the 360 not started |
| 5 | 3.7 | Changing geometry (ring buffers and fences), car damage you can see, a tyre and suspension model | |
| 6 | 3.8 | Animation: CC0 motion capture, blend tree, upper-body layer, foot IK, ragdolls; more than 10 bones on the 360 | groundwork in progress |
| X | alongside | xsdk: occlusion queries, XMA, MSAA and predicated tiling, memexport | |
| 7 | 4.0 | The city: streaming cells on worker threads, districts, races on its streets, traffic, pedestrians, patrols, a shared online city | |

The critical path is 1, 3, 4, 7. The city's layout can be drawn in the editor from now on; its art is the long pole.
The old 3.0 items (a track editor in the browser, a faster web game) ride along: the web's speed with stage 3's tiers.

## 3.0: the world fights back

| Release | What |
|---|---|
| ~~2.9.9.15~~ | **Combat** (in flight, above). Rockets do 30% damage (not an instant wreck) and come back 3 s after you take them. Wardens fire at random buildings every so often after their first misfire. AI cars fire at Wardens and minis too, and raise shields when a rocket is coming. Fix: minis vanishing in the event editor. |
| ~~2.9.9.16~~ | **The sea** (in flight, above). Real waves: layered swells that grow further out, foam on the crests, light that moves with them; boats, wrecks and splashes ride them. Wave size set per track; storms make them bigger. |
| ~~2.9.9.17~~ | **The desert** (in flight, above; sunny, with dust devils rather than sandstorms). A desert theme any track can use: sand and dunes, cacti instead of trees, ruined post-apocalyptic buildings, sandstorms. One track made a desert race. |
| ~~2.9.9.20~~ | **The Sand Elemental** (in flight, above; the new roaming enemies are the sand minis and polar bears). An original sand-and-rock giant that rises from the dunes, punches the ruins down and throws grey rocks at cars; small ones as its minis. A couple of new enemy types roaming the maps. |
| ~~2.9.9.19~~ | **Ice** (in flight, above). An ice theme any track can use: snow and ice for ground, a frozen sea with floes, icy ruins, snow falling. Its minis are polar bears that lumber out and throw big ice cubes; one that hits spins your car out. One track made an ice race. |
| **3.0** | **The web game grows up.** Edit tracks in the browser and submit them; the web game made faster (reflections and shadows sized for the web, render scale, frame pacing). The 3.0 release. |

## After 3.0

- **Android driving:** auto-throttle, steering assist, tilt to steer, fewer buttons.
- **fcfedit on Android:** a touch layer for the editor.
- **release.sh:** one command for the whole release (needs the 360, Windows, Android and Xenia build commands).
- **Fewer release files:** drop the 32-bit ARM server and the emulator build of the APK.
- **The 360 saves its settings.**
- **Smaller:** the Rampage showdown's top-5 server option; AI difficulty on its own Game page; an original "CUBANO" coupé.
- **Optional, needs a force-push:** shrink the repo's history (41 MB, mostly old 360 builds) to a few MB.

## Decisions waiting

- ~~Which track becomes the desert race?~~ Dust Bowl on Harbour Deep's roads, which leaves the track screen (2.9.9.30).
- Fewer release files: yes or no?
- Shrink the history: yes or no?
