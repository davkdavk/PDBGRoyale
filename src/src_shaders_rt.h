#pragma once

namespace fcf::rt_shaders {

static constexpr const char* kShadowVisComp = R"GLSL(
#version 460
#extension GL_EXT_ray_query : require

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0) uniform sampler2D uDepth;
layout(set = 0, binding = 1) uniform accelerationStructureEXT uTlas;
layout(set = 0, binding = 2, r8) uniform writeonly image2D uVis;

layout(push_constant) uniform Push {
    mat4  invViewProj;
    vec3  sunDir;
    float sunAngle;
    vec2  depthSize;
    float tMax;
    float bias;
} pc;

vec3 worldFromDepth(vec2 uv, float d) {
    vec4 c = pc.invViewProj * vec4(uv * 2.0 - 1.0, d, 1.0);
    return c.xyz / c.w;
}

void main() {
    ivec2 pix = ivec2(gl_GlobalInvocationID.xy);
    ivec2 size = imageSize(uVis);
    if (pix.x >= size.x || pix.y >= size.y) return;

    vec2 uv = (vec2(pix) + 0.5) / vec2(size);
    float d = texture(uDepth, uv).r;
    if (d >= 1.0) { imageStore(uVis, pix, vec4(1.0)); return; }

    vec3 P = worldFromDepth(uv, d);
    vec3 origin = P + pc.sunDir * pc.bias;

    rayQueryEXT rq;
    rayQueryInitializeEXT(rq, uTlas, gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT,
                          0x3u, origin, 0.02, pc.sunDir, pc.tMax);
    rayQueryProceedEXT(rq);
    float vis = (rayQueryGetIntersectionTypeEXT(rq, true) == gl_RayQueryCommittedIntersectionNoneEXT) ? 1.0 : 0.0;
    imageStore(uVis, pix, vec4(vis));
}
)GLSL";

static constexpr const char* kDenoiseComp = R"GLSL(
#version 460
layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0) uniform sampler2D uCurrent;
layout(set = 0, binding = 1) uniform sampler2D uHistory;
layout(set = 0, binding = 2) uniform sampler2D uDepth;
layout(set = 0, binding = 3) uniform sampler2D uPrevDepth;
layout(set = 0, binding = 4, r8) uniform writeonly image2D uOut;

layout(push_constant) uniform Push {
    mat4 prevClipFromWorld;
    mat4 invViewProj;
    vec2 size;
} pc;

void main() {
    ivec2 pix = ivec2(gl_GlobalInvocationID.xy);
    ivec2 size = imageSize(uOut);
    if (pix.x >= size.x || pix.y >= size.y) return;
    vec2 uv = (vec2(pix) + 0.5) / vec2(size);
    float cur = texture(uCurrent, uv).r;

    float d = texture(uDepth, uv).r;
    vec4 c = pc.invViewProj * vec4(uv * 2.0 - 1.0, d, 1.0);
    vec3 P = c.xyz / c.w;
    vec4 prev = pc.prevClipFromWorld * vec4(P, 1.0);
    vec2 prevUv = prev.xy / prev.w * 0.5 + 0.5;

    float outv = cur;
    if (prev.w > 0.0 && prevUv.x > 0.0 && prevUv.x < 1.0 && prevUv.y > 0.0 && prevUv.y < 1.0 && d < 1.0) {
        float pd = texture(uPrevDepth, prevUv).r;
        float nd = prev.z / prev.w;
        if (abs(pd - nd) < 0.02) {
            vec2 t = 1.0 / pc.size;
            float h = texture(uHistory, prevUv).r;
            float mn = cur, mx = cur;
            for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
                float s = texture(uCurrent, uv + vec2(x, y) * t).r;
                mn = min(mn, s); mx = max(mx, s);
            }
            h = clamp(h, mn, mx);
            outv = mix(h, cur, 0.12);
        }
    }
    imageStore(uOut, pix, vec4(outv));
}
)GLSL";

} // namespace fcf::rt_shaders
