# Fog City Fury: the plan

What's being built, in order. Each step is one patch and one release; tick it off here when it's out.

## Out since the last update

> **Handoff (2026-12-02, for a fresh session).** Where the track cache stands: 3.6.9 / 3.6.9.1 are in (src/trackcache.h,
> bgbuild in src/combat.h: body reads or builds-and-keeps, fill() keeps tracks in the menus, buildOrLoad for one-go
> loads; proofs: tests/run_tests.py render_the_track_cache_keeps_reads_and_rebuilds, --viacache races identical). Not
> yet seen on a real 360: the next console log answers it. Look for "probe:" (can it write, MB/s, which place),
> "cache:" (tracks kept, read and unpack ms, MB per file), "load: the uploads: ... MB" and "load: ... at most N a frame"
> (3.6.6: is the swoop hitch gone). Then 3.6.9.2 (resident previews: the 360's ceiling from those MB figures) and 3.6.10
> (the 360's frame, from its perf-top lines). The user tags and builds the XEX through OpenCode with copy-paste
> directives (this sandbox cannot push tags or run gh).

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

## The plan (one list: release numbers only, each row done or not done)

Done and released: loading on every core (3.6.2), the 360's sky and world shaders at half the cost (3.6.1), the
PC's HIGH graphics: textured guns, fog with light in it, night lights, wet streaks, ambient occlusion (3.4-3.6).
History of how we got here: CHANGELOG.md and docs/RELEASES.md.

| Release | What | Done when | State |
|---|---|---|---|
| 3.6.3 | The 360's frame measured properly: perf-top's parts of a frame end with the frame (the HUD's ran on into the next one: the 5-8 ms was that), the particles' moving and drawing named apart, and timed on the CPU's time base (50 MHz) instead of a clock that moves once a millisecond | a console log with perf-top lines from 3.6.3 | done (released when tagged) |
| 3.6.4 | Tracks built in the background: a preview of the track you rest on on the track select (meshes only round the start), stopped when you move on; the full map during the fly-in. And the console's proof: worker start lines, a load line with each thread's work and the 360's memory | the track select never freezes on the console, and its log shows the workers working | done (released when tagged) |
| 3.6.5 | Handing a built track to the game: the 360's log showed 1-2 s a preview and 2.8 s for the full map on the game thread, nearly all graphics uploads. The per-allocation log lines (a drive write each) gone; the chunk cutting on a flat table and on the build thread | the console's "load: ... on the game thread" line well under a second | done: about half a second less on the console, but the fly-in got a hitch (fixed in 3.6.6) |
| 3.6.6 | No hitch in the handover: 3.6.5 still uploaded a built track in one frame (about 300 ms in the 360's fly-in). Spread over frames, a few ms each; a stopped build's queued uploads dropped | the console's load line: no frame of the handover over a few ms | done (released when tagged; waits for the console log) |
| 3.6.7 | The other guns textured on HIGH: the Makarov, the Suomi and the shotgun, from the same CC0 pack | all six guns on HIGH from their own maps | done |
| 3.6.8 | The drive probe: can the 360 write a folder of files where it runs, read them back intact, replace one safely, and how fast (the track cache's first step; the 360 build had never written a file) | the console's "probe:" lines: every byte right, the MB/s | done (waits for the console log) |
| 3.6.9 | The track cache: the seven tracks built once per build of the game in the menus and kept on the drive compressed (the 360: in its own chunks); previews, full maps and the boot track read instead of built; a server's tracks kept as remix tracks and read when the server names it; a loaded world exactly the built one (20 races); stale or damaged files built again | the console's "cache:" lines: a track read in well under a second | done (waits for the console log) |
| 3.6.9.1 | The cache on every platform but the web, with size limits (the user's figures: the 360 800 MB of the eMMC, 8+ GB free on its hard disk; Android 6+ GB RAM, 64 GB; PC 32 GB, 2.5 TB): server tracks least recently used first over it | limits kept | done |
| 3.6.9.2 | All seven previews kept in graphics memory from boot, so the track select never waits: PC and Android always; the 360 while its graphics memory stays under a safe ceiling (measured), the rest read from the drive | flicking through tracks instant | not done |
| 3.6.10 | The 360's frame: whatever the console log shows the game thread's drawing (9-13 ms) goes on, made cheaper or moved to the worker threads (with VMX where it is maths) | perf-top shows it gone, and races faster on the console | not done (waits for the log) |
| 3.6.11 | The 360's GPU: occlusion queries, so buildings hidden behind others aren't drawn (the GPU took 18 ms a frame) | races hold 60 fps on the console, or as near as it gets | not done |
| 3.6.12 | The 360's fog: in slices blended in its eDRAM, like the PC's fog | the 360 has fog like the PC's | not done |
| 3.6.13 | The cars and the people textured on HIGH. They are original procedural models with no texture source (the guns came from a CC0 pack), so their maps have to be made: in code (paint, tyre tread, cloth) or painted | everything on HIGH is textured | not done |
| 3.7 onwards | Car damage, animation, the streamed city (4.0) | only after everything above | not started |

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
