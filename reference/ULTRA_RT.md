# Fog City Fury — Ultra / RT (desktop)

Optional Vulkan path for high-end desktops. OpenGL 3.3 / GLES / WebGL / Xbox 360 stay the default. Ultra never appears on those builds.

Target: playable on an RX 6650 XT (Navi 23, 32 ray accelerators, RADV or AMDVLK/Windows) at 1080p, and a higher tier on RX 6800 / 7800 and RTX 4070-class cards.

## What ships in Ultra

Hybrid only. Primary visibility stays raster. Ray tracing is lighting.

| Effect | Ultra Low (6650 default) | Ultra Med | Ultra High |
| --- | --- | --- | --- |
| Sun shadows | Ray query, 0.5×, 1 spp, temporal denoise | 1×, 1 spp, temporal | 1×, 1 spp, temporal + spatial |
| Contact AO | Off | 0.5×, 1 short ray | 1× short ray |
| Reflections | Existing cubemap | Cubemap | Cubemap + 1 ray on car paint and wet road |
| GI / path tracing | No | No | No |
| Aim | 1080p ≥ 60 fps on 6650 XT | 1080p ≥ 60 on 6800-class | 1440p on 7900 / 4070-class |

If the device lacks `VK_KHR_acceleration_structure` + `VK_KHR_ray_query`, or the user turns Ultra off, the Vulkan backend (if selected) uses the existing orthographic shadow map and reflection cubemap. The GL backend is unchanged.

## Why ray queries, not a ray-tracing pipeline

The game is forward, one translation unit, shaders as GLSL strings, materials as a per-vertex float. Ray queries (`rayQueryEXT` / `GL_EXT_ray_query`) trace from a compute shader without a raygen/chit/miss pipeline. RADV enables ray queries by default on RDNA2. That is the whole RT surface for v1.

Do not trace inside the 4× MSAA main pass. A 6650 XT will not hold 60 fps if every sample of every lit fragment shoots a ray.

## Frame order (Ultra on)

Unchanged until after the camera:

1. Camera (existing).
2. **Depth prepass** at the RT resolution (half or full). Terrain, props, cars. The depth program already exists.
3. **TLAS update** (static BLAS reused; dynamic cars/wrecks refit or rebuilt).
4. **Shadow rays** (compute): reconstruct world position from depth, trace toward the sun, write R8 visibility.
5. **Temporal denoise** into a history buffer (reject on depth/normal discontinuity).
6. Optional contact AO, same pattern, much shorter `tMax`.
7. Main pass, sky, water, particles — `shadow()` samples the denoised visibility when `uRtShadows != 0`.
8. Existing post (resolve, bloom, ACES, vignette) and HUD.

The reflection cubemap pass stays. High replaces it only for car paint and wet road, and only if the preset says so.

## Acceleration structures

| BLAS | When built | Contents |
| --- | --- | --- |
| Static | Track load; again after a building collapse | Terrain, road, buildings, props. Not water, not grass, not particles. |
| Dynamic | Every frame, or every other frame if the car count is high | Cars and wreck shells. A handful of instances. |

One TLAS per frame. Instance custom index stores the material id only if High reflections need it; shadows are opaque and ignore material.

Cull masks: `0x1` static, `0x2` dynamic. Shadow rays use `0x3`. Rays are `gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT`.

Geometry comes from the existing `L_MESH` upload (`mesh` / `meshCommit`): position is the first 3 floats, stride 48, indices `uint32`. The backend keeps a device-local copy. Streamed `L_PART` / `L_UI` buffers are never in the AS.

Instance transforms: the backend snapshots the model matrix uniform set on the world and car programs before `drawMesh`. Confirm the uniform name in `shaders.h` (the GL path sets it with `Prog::m4`). Do not invent a second transform path in game code.

## What the game code changes

Almost nothing.

- `gfx.h` gains a third include branch, `-DFCF_GFX_VK`.
- Settings (`settings.h`): `rtPreset` 0..3 (Off, Low, Med, High), saved as one new line at the end of the cfg so old files still load.
- `render()` calls three new gfx functions if they exist. On the GL and 360 backends they are empty inlines:

```c++
void rtFrame(V3 sunDir, float sunAngularRadius); // before the main pass
int  rtPreset();                                  // 0 if this backend has no RT
void rtInvalidateStatic();                        // after a collapse rebuilds world meshes
```

`rtFrame` no-ops when the preset is Off. The sun direction is the track's `sun` (already on `TrackDef`).

## Preset defaults

- First launch on a device with ray query: **Low**, not High. 6650 XT is the floor.
- A card that reports ray query but `maxRayRecursionDepth` is irrelevant (queries do not recurse in v1).
- Headlights stay analytic (`headlights()` in `FS_COMMON`). A second ray toward each headlight is a later preset, not Low.

## Out of scope

Browser, Android, Xbox 360. Full path tracing. Denoising with a vendor library. Replacing the post chain. Changing simulation, net code, or materials.
