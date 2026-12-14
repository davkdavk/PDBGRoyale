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

## What's new in 0.68

The engine brought up to **Fog City Fury 4.5.3**:

- **Walk into every building:** a ground floor in each, lobbies you can enter, and real rooms behind every street
  window on every floor, lit by light probes.
- **Ray tracing works again,** with a contact shadow under every car; cars sit right on wet roads.
- **More screens:** 4:3, 5:4, 16:10 and ultrawide resolutions, and a camera lens option.

## What's new in 0.67

The engine brought up to **Fog City Fury 4.4**:

- **The whole world is solid on foot:** rocks and tree trunks you can climb and stand on, and everything that is drawn
  stops you.
- **Things to knock about:** bins, crates, drums and cones, shot or run into.
- **Shops with real interiors**, lit as rooms, with stock rooms and light switches.
- **A new sound engine:** reverb and echo by where you are, walls muffling what is behind them, far sounds arriving
  late, a levelled mix.
- **Ray tracing** denoised across the picture, better on High, and no flicker on roofs and walls.
- **Bots climb ladders,** up and down.

## What's new in 0.66

The engine brought up to **Fog City Fury 3.9.7**:

- **Ray-traced lighting on Windows** as well as Linux (Vulkan, a card with ray queries; the RAY TRACED LIGHTING row in
  the video options; without it the game runs as before), and cleaner on High.
- **A rocket launcher:** the grenade launcher now fires a rocket, straight and fast, where you aim or at whoever you
  are locked on to. In the battle royale its rounds are its own, from the loot.
- **The jetski rider** sits on the seat and holds the grips.

## What's new in 0.65

The engine brought up to **Fog City Fury 3.9.5**:

- **Cleaner high ray tracing** (PC, Vulkan).
- **A natural carry:** the gun held at rest the way a person would.
- **Ladders both ways:** down as well as up.
- **Open shop doors.**
- **Town ground laid from the buildings:** pavement and aprons follow each building's real footprint, with straight
  edges.

## What's new in 0.64

The player brought up to **Fog City Fury 3.9.4**:

- **Proper weapon handling:** guns held and aimed the way they should be, with hands that grip them.
- **Eight-way strafing and backpedalling:** you move in any direction with the body moving to match.
- **Ladders and rooftop boardwalks:** climb up onto the roofs and cross between them.

## What's new in 0.63

The engine is brought up to **Fog City Fury 3.9.2**:

- **People move like people:** one skinned body moved by real animation clips (walking, jogging and sprinting blended
  by speed, crouching, jumps and landings, rolls, going down), backing away plays the run backwards; snappier
  movement (at speed in a tenth of a second, stopped as fast), higher, floatier jumps you can steer, and the camera in
  closer over the shoulder with a dip as you land.
- **Ray-traced lighting (PC, Vulkan):** sun and sky light that knows what is overhead, contact-sharp shadows, light
  through the fog, lamps, neon and headlights, light bouncing off surfaces, and refraction through the sea. Turn it
  on in the video options where the card supports it; without Vulkan the game runs as before.
- **Towns that look lived in:** buildings line the roads with service lanes and side streets, houses that look like
  houses, modelled window sills, real rooms behind street windows, real textures on the walls, and shops you can walk
  into.
- **Captures:** F12 saves a screenshot.

## What's new in 0.62

- **Cars and jetskis:** eight cars parked by the roads and five jetskis at the shore of every island (green and blue
  dots on the map). Walk up and press **G** (pad: d-pad down) to drive or ride; G again to get out, and it stays where
  you left it. In a car you can still be shot through it, and a wreck throws you out hurt; on a jetski your gun comes
  out with Q. Online everyone sees who is driving what.

## What's new in 0.61

- **Medkits and body armour lying about:** a hundred on each island, by the buildings and out in the open.
- **The downed drop what they carried:** every gun, a box of rounds, and their armour, round where they fell.
- **A new parachute:** a ram-air canopy of nine cells, its lines gathered to the risers over your shoulders. And no
  more stutter as you fall (the camera kept snapping back to you).
- **No more surprise restarts:** going down no longer jumps to the results after 20 seconds (where the next A or ENTER
  started a new match): you watch on until ENTER, and the results wait a moment before taking a key.

## What's new in 0.6

**Online: 25 a match.** Press **O** on the title (pad: **Y**) for the server list, and join one of the four lobbies at
thadav.com (UDP 27019-27022). The drop starts once you are in, after a short countdown (sooner when everyone is
ready); the places nobody has are bots. Come in during a match and you watch it, then drop in with the next one. Host
your own with **pubdicksbg-server** (Linux x64, ARM64 and ARMv7 in the release; `sudo ./pdbg-lobbies.sh install 4`
sets up four lobbies as services, beside Fog City Fury's if that machine runs them too).

The engine is brought up to **Fog City Fury 3.6.10.68** (it was on 2.9.9.27), so the islands look and sound as they
do there:

- **Graphics.** Lit towns at night and light on wet roads, fog that lies in the streets with shafts of light in it,
  ambient occlusion, reflections and refraction in the sea (with fish in the shallows), motion blur, depth of field
  (OpenGL 4), building façades with rooms and floors behind the windows, walls of brick, stone, concrete and steel,
  finer models, textured guns, and Rajdhani for every word on screen. The PC uses OpenGL 4.6 where it can (down to
  3.3 as before). The **DETAIL** setting (HIGH / LEAN) picks between the full look and the 360's and phones' one.
- **Guns and feel.** Real gun sounds, an automatic AK, scopes at 2.5x and 5x, a **sniper rifle** (rare in crates,
  likelier in supply drops), **hand grenades** (a box of rounds brings one), and Fog City Fury's new on-foot movement.
- **The battle royale, kept in step.** From the plane and under the canopy the fog lies on the island below, not at
  your height, so you can see where you are landing. The fog moves a fifth sooner, as fights end sooner with the
  automatic AK. Once the match is decided nothing can hurt the winner (a shell still in the air used to take the
  win away).
- **Under the hood.** A job system and wide maths, built tracks cached on the drive, track loads off the game thread,
  and the 360's out-of-memory crash, slow track change and fly-down hang fixed.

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
| Guns | 1-6, wheel, Q | RB, Y |
| Throw a grenade | G | D-pad up |
| Other shoulder | H | D-pad right |
| Pause | Esc | Start |

## Tests

    python3 tests/br_tests.py    # whole matches headless on every island, about half a minute

`./pubdicksbg --sim --br --brtrack 1 --footai --seconds 600` plays a match with a bot in your place and prints a JSON
report. `tests/run_tests.py` is Fog City Fury's and tests the racing game, much of which is no longer reachable here.

## Licence

GPL-3.0-or-later, as Fog City Fury ([LICENSE](LICENSE)); credits in [CREDITS.md](CREDITS.md).
