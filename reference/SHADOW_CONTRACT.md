# Shadow contract

The lit shaders already call `shadow()` inside `FS_COMMON`. Ultra does not replace that function's callers. It adds one branch.

## Textures and units

Existing units stay: 0 shadow map, 1 reflection cube, 2 height, 3 font, 4 post, 5 bloom, 6 ground detail, 7 360 noise.

New, Vulkan Ultra only:

| Unit | Name | Format | Meaning |
| --- | --- | --- | --- |
| 8 | `uShadowVis` | R8, linear, clamp | Denoised visibility. 1 = lit, 0 = shadowed. |
| 9 | `uShadowHist` | R8 + the depth used for rejection lives in a second attachment or a separate R16F at unit 10 if the backend prefers | Previous frame, for the compute denoise. Not sampled by scene shaders. |

`uShadow` (unit 0) stays bound. Off and the GL path still PCF it.

## Uniforms

A missing uniform is ignored (`Prog` already does that). Scene shaders may set these on every lit program; GL ignores the names.

| Uniform | Type | Set by |
| --- | --- | --- |
| `uRtShadows` | int | 0 off, 1 on |
| `uShadowVisSize` | vec2 | Width and height of `uShadowVis` in pixels |
| `uSunDir` | vec3 | Already used for lighting; the ray pass uses the same vector, world space, pointing **toward** the sun |
| `uSunAngle` | float | Angular radius in radians. Low uses 0.004 (~0.25°). 0 is a hard ray. |

## `shadow()` branch

Screen UV must come from the vertex shader (`vScreenUv = gl_Position.xy / gl_Position.w * 0.5 + 0.5`, flipped to match the visibility buffer's origin). Do not use `gl_FragCoord` divided by the MSAA framebuffer size: the visibility buffer is single-sample and may be half resolution.

```glsl
uniform int uRtShadows;
uniform sampler2D uShadowVis;
uniform vec2 uShadowVisSize;

float shadowRt(vec2 screenUv) {
    vec2 texel = 1.0 / uShadowVisSize;
    // one bilinear sample is enough after the temporal pass; the 3x3 is for High only
    return texture(uShadowVis, screenUv).r;
}

float shadow(vec3 worldPos, vec3 N) {
    if (uRtShadows != 0) return shadowRt(vScreenUv);
    // existing PCF against uShadow — unchanged
}
```

`vScreenUv` is a new interpolant on the world, car, and depth-receiving shaders. Water can keep the shadow-map path; it is not in the AS.

Night: the sun ray still runs (moon / dim sun on night tracks). Headlight cones stay in `headlights()`.

## Ray

For each visibility pixel, after reconstructing `P` and `N` from the depth prepass:

```
origin    = P + N * 0.05          // 5 cm, metres, matches the game
direction = uSunDir               // normalized, toward the light
tMin      = 0.02
tMax      = 400.0                 // island is ~1200 m across; 400 m covers the useful shadow length
flags     = Opaque | TerminateOnFirstHit
mask      = 0x3
```

Miss → 1. Hit → 0. No closest-hit shader and no any-hit alpha. Grass and trees are not in the AS in v1, so they do not cast RT shadows (same as a missing shadow-caster, not a hole in the road).

## Denoise (Low)

- History reprojection uses the previous frame's camera and the current depth.
- Reject if the reprojected depth differs by more than 0.02 in NDC, or the normal dot product with the previous normal is below 0.9 (store previous normals in a small RG8 octahedron target, or skip normal rejection on Low and accept a little ghosting on the car).
- `vis = lerp(history, current, historyValid ? 0.12 : 1.0)`.
- Clamp the history to the current frame's 3×3 neighbourhood (min/max) before the lerp. That is the whole spatial filter on Low. High adds a variance clip; it is not required for the 6650.

Reset history on camera cuts, pause→race, and `rtInvalidateStatic()`.

## Preset numbers

| Preset | Visibility size | spp | tMax | AO | `uRtShadows` |
| --- | --- | --- | --- | --- | --- |
| Off | — | — | — | — | 0 |
| Low | 0.5 × internal | 1 | 400 | off | 1 |
| Med | 1 × internal | 1 | 400 | 0.5 ×, tMax 1.5 m, normal bias 0.08 | 1 |
| High | 1 × internal | 1 | 600 | 1 ×, tMax 2 m | 1, plus car/wet reflection rays in those shaders only |

Internal resolution is the main pass size before MSAA, not the MSAA sample count.
