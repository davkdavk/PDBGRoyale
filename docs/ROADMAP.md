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
| 2.9.9.31 | No stray AI rockets in free roam; in races only with a clear line |
| 2.9.9.30 | Harbour Deep off the track screen (Dust Bowl races its roads); the AK automatic; scopes 2.5x and 5x; proper gun sounds |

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
