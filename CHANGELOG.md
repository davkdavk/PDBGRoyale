# Fog City Fury changelog

Fog City Fury is two things growing together: **the game** (an arcade street racer where the top five fight it out on
foot) and **the A12 Engine** under it (PC, Android and a homebrew Xbox 360 build, editors, AI and effects).
Every change below is marked **Game** (what you play) or **Engine** (what it is built on). Newest first; the GitHub
releases keep these milestones only. Full notes for each version are in the README's "What's new" sections.

| Version | Game | Engine |
| --- | --- | --- |
| 3.6.1 | 3.3 finished: the 360's world shaders by day without the headlights (ground 113 to 49, road 117 to 53, walls 99 to 40, misc 88 to 36, wet road 219 to 109); by night without the if (ground 64, planet 163 to 86) | lean_shaders _TAIL_DAY and ..._n programs (ground_n, road_n, roadwet_n, wall_n, misc_n), picked in scene.h by W.def->night; prof.h (PROF, prof::mark via traceDraw, --prof N, the 360's perf-top log line); test every_360_shader holds the day and night counts |
| 3.6 | HIGH: street lamps light surfaces and the fog at night; the four nearest other cars' headlights; lamp and headlight streaks on wet ground; wet pavements reflect the cube; ambient occlusion at walls' feet and corners | shaders.h FCF_HIGH: lampAt/nightLights (World::lampY as a 49x49 RGBA16F table, unit 14; uCarL/uCarLD[4]), wetGlints, aoAt (768x768 occupancy and foot height, blurred, unit 15, made in scene.h when HIGH first needs it), aoHigh/highOn; the fake lamp pools off on HIGH; test render_high_detail_lights_the_night_town |
| 3.5 | HIGH: height fog (thickest where you are, half every 17 m up) and light in it: the sun's shadow map marched along each pixel's view (14 steps, Henyey-Greenstein g 0.7), stronger in fog and rain; headlight beams in the air at night | shaders.h FS_COMMON under FCF_HIGH (FCF_GLSL_HIGH: not on the 360, phones, web): fogDepth, fogLight, sunVis; uVol / uFogBase from scene.h setCommon (needs the shadow pass, not the cube's); sky gets fogLight too; sim field volFog; test render_high_detail_fog_carries_light |
| 3.4 | DETAIL on the VIDEO page (HIGH / LEAN; settings line `detail`); on HIGH the AK, sniper and grenade wear their own textures (colour, normal, roughness and metal) | settings.h optDetail / detailHigh() / FCF_TEX_LEAN (360, phones, web: no texture data); foot.h gtex (DXT1/DXT5 decoded to RGBA8, units 11-13) and gunTexMB; FS_CAR material 6 under FCF_TEXMAT (normal map from screen derivatives, GGX highlight); `--detail N`; tests options_video (detail kept), render_high_detail_puts_textures_on_the_guns |
| 3.3 | The 360's space sky a program of its own (lean_shaders SKY_SPACE, 'skyspace'; pSkySpace): the plain sky 215 to 56 instructions, 5 to 1 texture reads | test every_360_shader_compiles_with_the_real_xsc checks the sky stays short |
| 3.2 | 3.1 jobs.h (parallelFor; SDL threads, std::thread pinned with xsdk_thread_move on the 360, none on the web): World::build's height field, road stamp and terrain mesh, and the detail texture, in row bands; buildMs, buildSum; --threads. 3.2 simd.h (vector_size F4/I4/U4, vnoise4), fbm with a lane an octave; --nosimd; particle drag hoisted. ROADMAP: the road to 4.0 | test the_world_is_the_same_on_any_number_of_threads |
| 2.9.9.31 | No AI rockets in free roam (combat.h botWeapons: botAmmo 0 in exploreMode); in races, only with a clear line (rayWorld) | test no_ai_rockets_in_free_roam |
| 2.9.9.30 | Harbour Deep hidden from the track screen (world.h deleted, as Space Ring); tracks/harbour-deep-remix.fcft removed; PLAYING.md and ROADMAP.md brought up to date; the AK automatic (GUNS cd 0.10, 12 a round, MAG 30, FEEL climb 0.014); scopes 2.5x and 5x (scopeFovOf 24 and 12 degrees); proper gun sounds: real recordings (Snake's Authentic Gun Sounds; tools/sounds/fcf_gunsounds.py to sounds_guns.h, 4-bit ADPCM; gunsfx.h plays them placed in stereo, duller with distance; per-gun reload and rack; --gunsounds) | tests harbour_deep_is_off_the_track_screen, every_gun_has_its_own_sound |
| 2.9.9.29 | The sniper (G_SNIPER, last in Gun; model_guns sniper with its own scope, scopeFovOf); hand grenades (grenade.h, FragGrenade model, G / D-pad up / NADE); the skinned polar bear (ice.h buildBear/bearBones, --bearpose); skinning on the graphics card (skin.h upload/gpuDraw, VS_MESH and lean WORLD_VS uB0..uB29 and uSkin, --cpuskin); touch AIM and NADE; H / D-pad right swaps shoulders | tests the_sniper_rifle, hand_grenades, skinning_on_the_graphics_card, render_skinned_on_the_gpu_matches_the_cpu |
| 2.9.9.28 | Free-roam roof snipers (jetdrop.h roamRoof/spawnRoam, M::roam leaving; minis.h roofT, --roofnow); looking up to 83 degrees (FOOT_PITCH_UP; footCamera out to the side; touch tilts at the screen's top and bottom); the real xsc in the tests (every_360_shader_compiles_with_the_real_xsc, xenon/get_xsdk.sh, PORT.md's standard); the 360 scope's bend up front (SCOPE_360_BEND): post.frag 63 to 58 registers | tests free_roam_puts_snipers_on_the_roofs, on_foot_you_can_look_nearly_straight_up, every_360_shader_compiles_with_the_real_xsc |
| 2.9.9.27 | The AK's scope (foot.h addScope, gunSightY): through it from your eye when aiming (showdown.h scopeK, scopeEye, the overlay); you hidden from your own view (shadow kept); the optics in the post pass (shaders.h FS_POST uScope: refraction, colour fringes, rim light, ghosts, the eye-relief shadow, scopeRing the 3D eyepiece; hud.h a small blurred wide pass round it) | tests the_ak_has_a_scope, the_360_post_shader_uses_only_what_its_compiler_takes (the scope shader kept to what the 360's compiler lowers: no atan/cos, no early return) |
| 2.9.9.26 | ik2: the thigh's angle wrapped to +-pi (a foot under the hip gave a whole turn, and the crouch swung the leg round); optShoulder (Options, CONTROLS: ON FOOT, YOU STAND), saved as the shoulder line, --shoulder | character_model_poses_are_sound: poseLegTurn < 3.2 (5.2 without the fix) |
| 2.9.9.25 | Real gun models (src/model_guns.h from tools/blender/fcf_guns.py; CC0 pack): pistol, rifle, SMG, shotgun in place of boxes; gunFore from the models | people_on_foot_bend_like_skin: gunModelTris; character_model_poses_are_sound still holds |
| 2.9.9.24 | Eyeball Nate in free roam (src/eyeball.h, src/model_eyeball.h from tools/blender/fcf_eyeball.py): rises from sand with a puff and a growl, watches you, writhes (CPU), sinks; rocket target | test eyeball_nate_comes_up_out_of_the_sand |
| 2.9.9.23 | The Sand Elemental skinned (elemental.h, skin::Body): seven bones, one body (sand tube, arm tubes, rock pieces), postures for rising, wading, punching, throwing; wades to its ruin; 360 keeps the boxes | the_sand_elemental: elemBodyVerts, elemWaded |
| 2.9.9.22 | Skinned people on foot (src/skin.h): one body, continuous limb tubes weighted across the joints, bent by bodyMats' ten bones on the CPU each frame (rigid beyond 60 m; 360 rigid); --noskin, --shotpose; workflow: manual runs publish the newest version | test people_on_foot_bend_like_skin |
| 2.9.9.21 | Bundled tracks (src/tracks_bundled.h): Dust Bowl and Frostbite put into the player's tracks folder once (marker file); 360: bundled tracks from the game, online tracks kept beside the save file and listed in fcf-tracks.txt; the banana straightened and lowered | test bundled_tracks_match |
| 2.9.9.20 | The Sand Elemental (src/elemental.h): rises beside the road, punches ruins down (fall::collapse), throws boulders, rocket target (400 hp); sand minis on desert tracks (ice.h, rocks dent the car) | test the_sand_elemental |
| 2.9.9.19 | Ice theme (theme ice): snow ground, snowy pines, snow roofs, snowfall; polar bears that throw ice cubes and spin you out (src/ice.h), rocket targets; tracks/frostbite.fcft | test the_ice_and_its_polar_bears |
| 2.9.9.18 | Two added cars, BANANA RACER and CUBANO GT (models/*/car.json, src/model_*.h; procedural, original); the banana curves up; tyre sidewalls | cars_extra.h / cars_extra_spec.inc regenerated by fcf_car.py --registry |
| 2.9.9.17 | Desert theme (TrackDef::theme, a track file's theme line): sand ground, no grass, cacti for trees, ruined buildings; dust devils (src/desert.h); tracks/dust-bowl.fcft | test the_desert_theme |
| 2.9.9.16 | Sea: four Gerstner swells (VS_WATER, seaY), swell weight grows with distance from land (World::landD), the moving sheet out to 2 km (25 m grid past 800 m), TrackDef::waves and the track file's waves line; race minis run down by cars | test the_sea_has_real_waves; --pos holds for --shot after --skip |
| 2.9.9.15 | Rockets take 30% health (wreck at 30% or less), offline and online; crates back 3 s after taken; Wardens shoot nearby buildings after their first misfire (events.h wardenShots); bots fire at minis and Wardens, raise a shield a lap; editor draws chained minis | --bothp, --cardmg scales bots too; tests bots_fight_minis_and_raise_shields, wardens_shoot_buildings_after_a_misfire |
| 2.9.9.14 | Synthesised engines (src/engine_snd.h): firing pulses into exhaust resonances, per-car engines, crackles, turbo, shift cut, limiter; the three nearest other cars, panned with doppler | Test engines_sound_like_engines |
| 2.9.9.13 | The releases carry the editor: FCFEdit-Linux and FCFEdit-Windows.exe (the workflow builds fcfedit) | Workflow only |
| 2.9.9.12 | Rockets lock on only ahead (180 degrees), a mini Warden before any car; the editors are fcfedit's alone: the game is built without them (FCF_EDITOR only with FCF_EVEDIT_APP) | Tests run editor flags on fcfedit |
| 2.9.9.11 | Tidy: a short README (older release notes to docs/RELEASES.md, the game reference to docs/GAME.md); a short AGENTS.md with the rules (the old guide is docs/DEVELOPING.md); a full .gitignore; tools/apply-patches.sh; `make test` mentions fixed | Docs and repo only: no code changes |
| 2.9.9.10 | Web: shadows and reflections round the car (textures put back after each pass); the web build fixed (no backslashes in EM_JS); Android: NITRO accelerates too, GAS sticky and forgiving, speedometer above GAS | Page ?arg= command line |
| 2.9.9.9 | Options AUDIO page: master, music, engines, effects, weather volumes; music source; race song from the mp3s in music/ (`--song`). fcfedit opens on the track screen as the hub: F4/F6 track editor, F7 events; F7 between the editors; M in the track editor picks the track's mp3 | |
| 2.9.9.8 | The radio on the 360 (http; game:\\music\\radio.txt); RB paused or on the title cycles the music; the radio's status on screen and in the log; the web game reads a .pls address; a non-MP3 stream is named | |
| 2.9.9.7 | https stations through curl (hidden on Windows); music/radio.pls or .m3u (or the playlist pasted in radio.txt), each entry tried in turn; the built-in G-funk songs off (cfg `gfunk 1`) | Web: the playlist's first entry |
| 2.9.9.6 | Internet radio in the races (music/radio.txt or --radio URL; ICY/HTTP MP3 streams, .pls/.m3u, redirects; M: RADIO / OWN / OFF) | The menus keep main.mp3; the web game plays https streams in the browser |
| 2.9.9.5 | Your own music: music/<track>.mp3 per track (main for the menus, showdown, custom tracks by name), or a `music NAME` line in the event file; looped, cross-faded; the web game fetches them beside its page | The lobby's event files pick each track's song for everyone (minimp3, CC0) |
| 2.9.9.4 | A race starts in the weather its event file starts it in (no snap at the green light) | The lobby waits in that sky; the server sets it before the countdown |
| 2.9.9.3 | Bots get one rocket a lap and pick up nothing; wrecks are ghosts you drive through (flicker, gone in 5 s); no more fling at the road's edge; AI drivers Easy / Medium / Hard (Options, sticks page; Hard = as before); the web game is online only | Lobbies play the events' weather online (server-driven, blended on clients); `deploy/lobbies.conf` per-lobby flags, tracks rotate, `--events`; lobbies.sh restart loop |
| 2.9.9.2 | | Browser players in the lobbies: `fogcityfury-wsbridge` (WebSocket to the lobbies' UDP), the web game online over WebSockets, Apache `ProxyPass /fcf/lobby/`; lobbies.sh starts the bridge |
| 2.9.9.1 | | `deploy/fcf-lobbies.sh`: eight 10-player lobbies as systemd services (UDP 27015-27022); the game lists all eight |
| 2.9.9 | | The game in a web page (3.0, step 1): `make web`, WebAssembly + WebGL2, saves in the browser; docs/WEB.md |
| 2.9.8.6 | | `tools/blender/fcf_car.py`: any car model (any format, a zip) into the game in one command; added cars can be hidden behind a code typed on the main menu |
| 2.9.8.5 | Wardens stand facing their first misfire, cannon on it, then walk | fcfedit: the track's own crates, shields and ghosts can be moved and deleted; each can come out from a set lap |
| 2.9.8.4 | | The track editor edits a built-in track itself (saved as `events/trackN.fcft`, read on PC and 360), not a copy; buildings coming down no longer choke the 360 |
| **2.9.8.3** | **The career: five races per track, you start where you last finished; ghosts; held shields and ghosts; rockets held by level** | fcfedit edits each track's five race files |
| 2.9.8.2 | | The 360 finds the events folder beside the XEX on the console |
| 2.9.8.1 | The car drives itself at the results until you roam; RACE OVER | |
| 2.9.8 | | The Xbox 360 reads an events folder beside the XEX |
| 2.9.7 | | fcfedit: ROAM MINIS on/off per track |
| **2.9.6** | Machine-gun mini Wardens | fcfedit places rocket crates, shields and single mini Wardens |
| **2.9.5** | Android steering stick; steering and aim sensitivity for pads and touch | Options get a STICKS page |
| **2.9.4** | | fcfedit's preview tape: pause, rewind, step and 0.1x–4x playback, events marked on the race clock; races replay exactly |
| **2.9.3** | Roam on after the race: the race's world carries on as free roam, after a rampage's showdown too | |
| **2.9.2** | Rival cars take damage, show their health, smoke, burn and get wrecked; hard knocks put them off the road | |
| **2.9.1** | Rival drivers back to the 2.8 feel, now steering through lane changes and overtaking cleanly; stock tracks left unscripted for your own events; guns only in the rampage ring; Android on-foot controls (weapon menu, finger to aim and fire, CROUCH) | Showdown cars sit on the road and pitch with the ground |
| 2.9 | *Withdrawn: racing-line drivers, replaced by 2.9.1* | |
| **2.8** | Showdown bots fight like Quake III's; circle-strafing | Recast & Detour pathfinding on foot; a small behaviour tree; GPL v3 licence and credits |
| 2.7.2 | Rampage bots take the quickest way to the ring | Time-costed route map for cars |
| 2.7.1 | Triggers as analog pedals; LB aims down the sights | 360 triggers read over their whole pull |
| **2.7** | Magazines, reloads, quick swaps, gun rarity; jump, crouch, slide, climb; the racer reworked; sniper lasers; mini Wardens in cover; armour plating | |
| **2.6.3** | Car damage; every weapon hurts mini Wardens; INCOMING! warnings; higher dolphin leaps | Car route map so rampage bots reach the ring |
| 2.6 – 2.6.2 | Gunplay hit feel (headshots, damage numbers, bloom, recoil); MANIC against your own ghost | |
| **2.5** | MANIC: a time trial with ghosts, splits and records | |
| **2.4** | Aim down the sights, strafing, rooftop snipers, ammo and medkits in town, dolphins that laugh | |
| **2.3** | Dolphins, mini Wardens jetting off roofs, storms rolling in | Swell and tide on the sea, weather that blends, the event editor complete, events shared online |
| **2.28 – 2.29.2** | Warden misfires that bring buildings down | The race director (scripted events) and fcfedit, the event editor |
| **2.27** | The Ronin 120 | The Blender conduit: textured models on every platform |
| **2.25 – 2.26** | | One Xbox 360 build, shader layouts from a table; the code split by job |
| 2.11 – 2.24 | A town that looks like one; a livelier Warden with a tracking minigun | Anti-aliasing, grass in rings, the 360 space track |
| **2.0 – 2.2** | The golden UFO and the secret space track | Touch and gamepad track editor, swaying grass, splash rings, beaches |
| **1.74** | | The Xbox 360 build plays online |
| **1.36** | Championship: four rounds on four tracks | |
| 1.31 – 1.35 | The showdown: top five fight on foot anywhere on the map; ten cars; keys unlock guns; online play | Multiplayer protocol |
| **1.0** | The first release | Release pipeline for every platform |

Versions in **bold** keep a GitHub release with downloads.
