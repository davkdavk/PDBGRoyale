# Fog City Fury

An arcade street racer with big air, exploding wrecks, shortcuts, hidden keys, a Warden that drops buildings on
you, and weather that turns mid-race. Online lobbies for up to ten, a track and event editor, your own music or an
internet radio station in the races. Original code, names, tracks and cars; no assets: everything is generated at
start-up.

Runs on **Linux, Windows, Android, the Xbox 360** and **in the browser** (online only). C++17 and SDL2, OpenGL 3.3
(WebGL 2 in the browser), on the in-house A12 Engine.

- **Just want to play?** The **[Player's Guide](docs/PLAYING.md)**: downloads, controls, modes, online play, the
  editors, troubleshooting. How it all works: **[docs/GAME.md](docs/GAME.md)**.
- **Make tracks and events:** **[fcfedit](docs/FCFEDIT.md)** (the whole editor: tracks, events, test drives).
- **Every release's notes:** **[docs/RELEASES.md](docs/RELEASES.md)**.

## The A12 Engine

Fog City Fury runs on the **A12 Engine**, which is in this repository too: generated island worlds with roads,
towns and weather, a track editor, vehicle and on-foot physics, synthesised sound and music, online play, and
a headless test harness. No dependencies beyond SDL2 and OpenGL, and it runs on Linux, Windows, Android and the
Xbox 360. To make a different game from it, start with `docs/ENGINE.md`.

## Build and run

    # Debian / Ubuntu / Mint
    sudo apt install g++ make pkg-config libsdl2-dev libgl1-mesa-dev
    # Fedora
    sudo dnf install gcc-c++ make pkgconf-pkg-config SDL2-devel mesa-libGL-devel
    # Arch
    sudo pacman -S gcc make pkgconf sdl2 mesa

    make
    ./fogcityfury              # add --fullscreen, or --size 1920 1080

Download prebuilt binaries from the [Actions tab](https://github.com/davkdavk/fogcityfury/actions) —
every push builds them automatically (or click **"Run workflow"** to rebuild). Choose the artifact
that matches your system:

- **Linux client** (`FogCityFury-LinuxClient`): needs a distro with glibc 2.31+ and libstdc++ 7+.
  Run `./fogcityfury --fullscreen`, or add `--size WIDTH HEIGHT`. If it does not start on your
  distro, run `make` (see below). Progress is saved in `~/.fogcityfury.sav`.
- **Linux server** (`FogCityFuryServer`): static x86-64 binary. Start with `./fogcityfury-server`; it
  listens on UDP port 27015. Needs no graphics. For Raspberry Pi / SBCs, download the ARM64 build.
- **Windows client** + **server** (`.exe`): single files, nothing to install. Needs 64-bit Windows
  and a graphics driver with OpenGL 3.3. Progress is saved in `%APPDATA%\fogcityfury.sav`.
- **ARM64 server** (`FogCityFury-ARM64Server`): statically linked for Raspberry Pi and other ARM
  boards running Linux.

### Build from source

    sudo apt install g++ make pkg-config libsdl2-dev libgl1-mesa-dev   # Debian / Ubuntu / Mint
    make                                                               # builds fogcityfury + fogcityfury-server
    ./fogcityfury                                                      # add --fullscreen, or --size 1920 1080

Fedora: `sudo dnf install gcc-c++ make pkgconf-pkg-config SDL2-devel mesa-libGL-devel`.
Arch: `sudo pacman -S gcc make pkgconf sdl2 mesa`.

### Windows

Cross-compiled from Linux with MinGW-w64 (see `AGENTS.md`). Windows and Linux players can race each
other on a server running on either platform.

## Android

The source builds for Android too (OpenGL ES 3.0, on-screen buttons): see `docs/ANDROID.md`. There
is no prebuilt APK yet - it has to be built with GitHub Actions (nothing to install) or Android
Studio, and it has not been run on a device.

Touchscreens on Windows and Linux get the same on-screen buttons the moment the screen is touched
(or start with `--touch` to try them with the mouse).

## Controls

| Action            | Keyboard            | Gamepad            |
|-------------------|---------------------|--------------------|
| Steer             | Left / Right, A / D | Left stick         |
| Accelerate        | Up, W               | Right trigger or A |
| Brake / reverse   | Down, S             | Left trigger or B  |
| Nitro boost       | Shift               | Right shoulder     |
| Fire a rocket     | F (or E)            | Left shoulder      |
| Handbrake (drift) | Space               | X                  |
| Back on track     | R (or Backspace)    | Back               |
| Change camera     | C                   | Y                  |
| Music on / off    | M                   |                    |
| Online race       | O (title screen)    |                    |
| Pause             | Esc                 | Start              |
| Fullscreen        | F11                 |                    |
| Options           | F1 (title or pause) | X (in the menus)   |

The keyboard keys above are the defaults; every driving key can be changed
in the options.

> **Game or engine?** [CHANGELOG.md](CHANGELOG.md) sorts every version into what you play and what it is built on.

## What's new in 3.6.10.66

- **Cars with weight.** The body is on springs: it dives under braking and rocks back as the brakes come off, squats
  under power, and rolls into corners and over through a flick. Braking shifts a little more weight forward, so the
  nose bites on the way into a corner. The handbrake eases on and lets go over a third of a second, so you can hold a
  drift and catch it instead of snapping straight.
- **Tyres with a voice.** The wheels roll: a low roar on the road that rises with speed, gravel crackling in town
  lots, a swish on grass, a crunch in sand and snow, a slosh in water, fading from one to the next. A skid on the road
  squeals, a tone that climbs the further you slide. Smaller landings thump the suspension.
- **Volumetric fog (PC, HIGH).** Fog now lies in banks that drift down the streets on the wind, thickest at street
  level and gone 30 m up. The sun throws shafts through it between buildings, and at night the street lamps, the other
  cars' beams and your headlights glow in it. In foggy weather the streets close in. It's worked out once a frame at
  half size, so it's cheaper than the old light in the air, which every surface worked out for itself.
  `--novolfog` turns it off.
- **Fog by height everywhere.** On phones, the web and the 360 the fog now thins with height as on the PC, so
  hilltops and rooftops stand out of it and streets sit in it.
- **Water races in the editor.** **W** makes any track a water race. On one, the ROAD tool's 9 and 0 set how wide
  the course's channel is at each point, from a 16 m canal to an 80 m strait.
- **Shoals.** The new **SHOALS** tool (F9) lays sandbars, reefs and rocks in the sea at a depth you choose. The swell
  dies and foams over them, cars can wade across, and a jetski scrapes and slows over shallows and grounds on anything
  under 35 cm. A shoal across a race course is kept skimmable. The SEA, ISLETS and SHOALS tools are now on the touch
  toolbar too.
- **360: façades.** The building façades (shop signs, shutters at night, posters, air conditioners) now appear on the
  360. They're drawn at start-up as on the PC and packed into one texture, since the 360 has no texture arrays.
- **Two old slips fixed.** Since 3.6.10.52 a landing no longer rumbled the controller, and a jump placed in the
  editor no longer kept buildings and props off its run-up: in each case a note in the code had swallowed the line
  after it. Both are back, and the test that guards against it now catches these forms too.
- **360: better water.** A finer ripple up close, light glowing through the wave crests, a broad path of sunlight
  under the glint, and foam in streaks at the shore, over shoals and on whitecaps.

## For developers and AI models

Start with `AGENTS.md` (the rules and the map), then `docs/` (architecture, handling, network, testing, the
engine). The tests:

    python3 tests/run_tests.py            # everything, about 20 minutes, no display or sound card needed
    python3 tests/run_tests.py radio mp3  # just the tests whose names contain these

`./fogcityfury --sim ...` runs the simulation with no window and prints a JSON report. To apply a set of patches,
build and test in one go: `bash tools/apply-patches.sh <folder with the patches>`.

## Licence and credits

Fog City Fury is free software under the **GNU General Public License, version 3 or later** ([LICENSE](LICENSE)).
You may copy, change and share it, as long as what you share stays under the same licence with its source.

- "Dolphin" by **Tarnyloo** (Blend Swap #83681), CC-BY 3.0: the dolphins. See [models/dolphin/README.md](models/dolphin/README.md).
- **Rajdhani** Bold by Indian Type Foundry, SIL Open Font License 1.1: the game's text. See [assets/fonts](assets/fonts).
- SDL 2 (zlib) and xsdk (MIT) carry the PC, Android and Xbox 360 builds. Recast & Detour (zlib) finds the way on foot; minimp3 (CC0) plays your mp3s; the showdown bots' fighting is adapted from Quake III Arena's bots (Id Software, GPL).
- Everything the game is built on, and the rules for bringing in other projects' code, are in [CREDITS.md](CREDITS.md).
