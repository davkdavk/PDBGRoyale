# Fog City Fury — Ultra / RT overview

**Scope:** Desktop-only optional Vulkan path. OpenGL, browser/WebGL, Android and Xbox 360 builds remain untouched.

Vulkan hybrid lighting intended to remain playable on an RX 6650 XT. Rasterization still draws the frame; rays answer only whether a visibility pixel is in sunlight.

## Presets

First launch on a ray-query device selects Low, not High. An RX 6650 XT has 32 ray accelerators; full-screen reflections and global illumination are out of the first version.

| Preset | Lighting | Aim | Hardware floor |
| --- | --- | --- | --- |
| Off | Shadow map + cubemap | Every current build | GL / 360 / web |
| Low | 0.5× sun rays, 1 spp, temporal | 1080p, 60 fps target | RX 6650 XT |
| Med | Full-resolution rays + short contact AO | 1080p, 60 fps | RX 6800 class |
| High | Full-resolution + AO + car and wet-road rays | 1440p | 7900 / 4070 class |

## Frame order when Ultra is on

1. **Depth prepass:** Existing depth program at the RT resolution, outside the 4× MSAA pass.
2. **TLAS:** Static BLAS retained from track load; cars and wrecks refit. Water, grass and particles stay out.
3. **Shadow rays:** One opaque ray toward the sun per visibility pixel. A miss means lit.
4. **Denoise:** Reproject, reject on depth, clamp history to the current 3×3 neighbourhood, and lerp 12% toward the new sample.
5. **Main pass:** `shadow()` in `FS_COMMON` samples the visibility buffer when `uRtShadows` is set. Everything else is unchanged.

## Shadow contract summary

Callers of `shadow()` do not change. When `uRtShadows` is set, the function samples a single-channel visibility image at `vScreenUv` instead of the PCF shadow map. The shadow map stays bound for the Off path.

```glsl
float shadow(vec3 worldPos, vec3 N) {
    if (uRtShadows != 0) return texture(uShadowVis, vScreenUv).r;
    // existing PCF against uShadow
}
```

Do not divide `gl_FragCoord` by the MSAA buffer size. The visibility target is single-sample and half resolution on Low. Screen UV comes from the vertex shader. The overview describes the ray origin as the reconstructed position plus 5 cm along the sun direction and `tMax` as 400 m; see `SHADOW_CONTRACT.md` for the detailed ray/shader definitions.

## Source/build note

`gfx_vk.h` brings up the device but leaves the draw path empty. Its texture, target and `Prog` functions must be implemented from `gfx_gl.h`, then built with `-DFCF_GFX_VK`. Headless `--sim` does not create a device, so existing tests should remain valid.
