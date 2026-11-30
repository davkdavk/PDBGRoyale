# Pub Dick's BG

A battle royale. 25 drop in; the last one standing shouts the bar.

- **The plane.** A transport crosses the island on a new line every match, with everyone aboard. The door opens once
  it is over land: jump when you like. At the far coast anyone still aboard is thrown out.
- **The drop.** Freefall: steer, push forward to dive. The canopy opens by itself low down, or press jump again to
  open it early and glide further.
- **The loot.** Crates beside the buildings and out in the countryside: walk into one and it bursts open with a gun
  (common to legendary), a box of rounds and maybe a medkit or body armour. You land with your fists. Twice a match a
  **supply drop** comes down on a parachute inside the safe zone, trailing red smoke, with epic and legendary gear.
- **The fog.** The safe zone is a circle; outside it is the fog, and it hurts more every phase. The map shows the
  next circle in white; after a wait the fog closes in to it. Seven phases, down to nothing.
- **The others.** 24 bots (16 on the Xbox 360) who pick their own landing spot, loot, fight (after Quake III's bots),
  run from the fog and chase you down.

Four islands in rotation (Hilltop Heights, Bayside Breaker, Lagoon Loop, Harbour Deep). Runs on Linux, Windows,
Android and the **Xbox 360**, on the A12 Engine. It is a fork of [Fog City Fury](https://github.com/davkdavk/fogcityfury),
and keeps its guns, its people on foot and its islands.

## Download

Every push to `main` builds Linux, Windows and Xbox 360 versions: open the newest run under
[Actions](https://github.com/davkdavk/PDBGRoyale/actions) and download **PubDicksBG-Windows**, **PubDicksBG-Linux** or
**PubDicksBG-Xbox360** from its Artifacts. The 360 one is a `PubDicksBG` folder with `default.xex` in it, for an RGH or
JTAG console. Pushing a version tag (`git tag v1.0 && git push origin v1.0`) publishes both as a Release.

## Build

    sudo apt install g++ make pkg-config libsdl2-dev libgl1-mesa-dev
    make
    ./pubdicksbg                 # add --fullscreen, or --size 1920 1080

**Windows** (cross-compiled from Linux with MinGW-w64, as `.github/workflows/builds.yml` does):

    make windows SDL2_MINGW=/path/to/SDL2-2.30.9/x86_64-w64-mingw32   # -> pubdicksbg.exe

**Xbox 360** (xsdk only, never the leaked XDK), with the same setup as Fog City Fury's 360 build:

    XSDK=~/xsdk XSDK_TOOLCHAIN=~/xsdk-gcc xenon/build_game.sh   # -> xenon/build/game/pubdicksbg.xex

Its own title ID (`0x50444247`, "PDBG") and dashboard name, so its saves stay apart from Fog City Fury's.

## Controls

| | Keyboard and mouse | Pad |
|---|---|---|
| Move / steer the fall | W A S D | Left stick |
| Look | Mouse | Right stick |
| Jump from the plane, open the canopy, jump | Space | A |
| Fire | Left mouse | Right trigger |
| Aim down the sights | Right mouse | Left trigger |
| Sprint | Shift | Left stick click |
| Crouch (slide when sprinting) | C / Ctrl | B |
| Reload | R | X |
| Guns | 1-5, wheel, Q | RB, Y, D-pad up |
| Pause | Esc | Start |

## Tests

    python3 tests/br_tests.py    # whole matches headless on every island, about half a minute

`./pubdicksbg --sim --br --brtrack 1 --footai --seconds 600` plays a match with a bot in your place and prints a JSON
report. `tests/run_tests.py` is Fog City Fury's and tests the racing game, much of which is no longer reachable here.

## Licence

GPL-3.0-or-later, as Fog City Fury ([LICENSE](LICENSE)); credits in [CREDITS.md](CREDITS.md).
