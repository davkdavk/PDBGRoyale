# Pub Dick's BG: read this first (people and AI models)

Pub Dick's BG is a fork of Fog City Fury: a battle royale on the same A12 Engine. The game is `src/br.h` (the plane,
the drop, the crates, the fog, the bots, its HUD); everything else is the engine and Fog City Fury's code it stands on
(on foot: `fighter.h`, `foot.h`, `showdown.h`). Its own tests: `python3 tests/br_tests.py`. The Fog City Fury notes
below still describe the engine.


An arcade racer on the in-house A12 Engine: C++17, SDL2, OpenGL 3.3 / WebGL 2. Linux, Windows, Android, Xbox 360
(xsdk) and the browser. The detailed developer guide is `docs/DEVELOPING.md` (parts of it predate 2.9: the source
layout has grown); the docs in `docs/` cover each part.

## Rules (never break these)

1. Never use or build on Microsoft's leaked XDK. The 360 is built with **xsdk only**.
2. Never run `make test`. The tests are `python3 tests/run_tests.py` (about 20 minutes; give it names to run a few).
3. Never commit built files (the `.gitignore` lists them). Never `git add -A` or `git add .`: add files by name.
4. Never rewrite pushed history: no `reset --hard` on master, `rebase` or `push --force`. Undo with `git revert`.
5. The Xenia gate (the new XEX runs 60 s in Xenia) must pass before anything is pushed.
6. A test that fails is rerun once by itself; if it fails twice, stop and report.
7. Any change to a shader (`src/shaders.h`, `xenon/lean_shaders.py`, `xenon/transform.py`) must pass
   `python3 tests/run_tests.py every_360_shader` before it is pushed. It runs the 360's real shader compiler (xsdk's
   xsc) on every 360 shader and prints each one's registers out of 64. See "Shaders and models on the 360" in
   `xenon/PORT.md`. New models need no shader work: they go through the standard model path there.
8. The test report (`printJSON` in `src/input.h`) is one `fprintf` per reading: its name and its values on one line.
   Never pack several readings into one format string; values matched by position slip.
9. Licensed models (the jetski: TurboSquid / 3DLowPoly) go into a build only compiled in: run
   `python3 tools/bake_models.py <the jetski zip>` before building, which writes `src/private/model_jetski.h`. Never
   commit `src/private/`, a model zip, OBJ or texture, never put one in a download or the web build, never add a
   button that fetches one. The release workflow bakes it from the private repo `davkdavk/fogcityfury-private`
   (secret `PRIVATE_MODELS_TOKEN`); for the 360's XEX, bake it from the owner's zip on this machine before building.

## If you are applying patches (not writing code)

    bash tools/apply-patches.sh <folder with the fcf-*.patch files>

It applies the patches that aren't in yet, builds, tests, and stops at the first problem. Report its last 20
lines. Don't open `.patch` files, source files or whole logs: read the last lines (`| tail -20`). Run anything
longer than 2 minutes in the background (`nohup ... > /tmp/job.log 2>&1 &`) and check it with `tail -3`. If
anything fails or isn't covered here: stop, change nothing, report.

## Where things are

    src/game.cpp      the one translation unit: includes every header; main(), the command line, the frame loop
    src/server.cpp    the dedicated server (lobbies, rotation, server-played weather)
    src/wsbridge.cpp  WebSocket bridge: browser players into the UDP lobbies
    src/world.h       tracks, terrain, the road ribbon (ground height), colliders
    src/driving.h     car physics and the AI drivers        src/combat.h   rockets, wrecks, bots' weapons
    src/events.h      the .fcfe event files (weather, Warden, minis, music)   src/evedit.h  the event editor
    src/editor.h      the track editor (fcfedit only: FCF_EVEDIT_APP)      src/trackfile.h  .fcft track files, stock track edits
    src/audio.h       mixer and synth       src/mp3music.h   mp3 playback + the radio decoder   src/radio.h  the radio fetch
    src/hud.h src/input.h src/settings.h   screens, input, options and the cfg file
    src/gfx_gl.h src/gfx_xsdk.h src/shaders.h   the GL / WebGL and 360 back ends, all GLSL
    tests/run_tests.py  every test     events/  stock event files     deploy/  lobby scripts     web/  the browser page
    xenon/            the 360 port tools        android/  the Android project     tools/  helper scripts

## Releasing

Each release: a top row in `CHANGELOG.md`, a "What's new in X" section at the top of `README.md` (the previous one
moves to `docs/RELEASES.md`), a tag `vX`, and a GitHub release with that section as its notes.
