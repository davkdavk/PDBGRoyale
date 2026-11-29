# Fog City Fury: the plan

What's being built, in order. Each step is one patch and one release; tick it off here when it's out.

## In flight

| Release | What | State |
|---|---|---|
| 2.9.9.13 | The editor in the downloads; rockets lock on only ahead, minis first | being applied |
| 2.9.9.14 | Engine sounds: every car its own engine; the three nearest cars heard, panned, doppler | patch sent |
| 2.9.9.15 | Combat: rockets 30%, crates back in 3 s, Wardens shoot buildings, bots fight minis and use shields, editor minis fix | patch sent |
| 2.9.9.16 | The sea: real swells, growing out to sea, per-track size; race minis can be run down | patch sent |
| 2.9.9.17 | The desert: Dust Bowl, sand, cacti, ruins, dust devils; any track by its theme line | patch sent |
| 2.9.9.18 | Two new cars: Banana Racer, Cubano GT | patch sent |
| 2.9.9.19 | The ice: Frostbite, snow, polar bears and their ice cubes | patch sent |
| 2.9.9.20 | The Sand Elemental and the desert's sand minis | released |
| 2.9.9.21 | Desert and ice tracks come with the game; the 360 has them and keeps online tracks; the banana sits right | patch sent |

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

- Which track becomes the desert race (or a new one)?
- Fewer release files: yes or no?
- Shrink the history: yes or no?
