#pragma once
#include "math/vec2.hpp"
#include "math/vec3.hpp"
#include "math/vec4.hpp"
struct Vertex {
    vec3 position{0, 0, 0};
    vec3 normal{0, 1, 0};
    vec2 uv;
    vec3 color{1, 1, 1};
};

struct ClipVertex {
    vec4 clipPosition{0, 0, 0, 1};
    vec3 worldPosition{0, 0, 0};
    vec3 normal{0, 1, 0};
    vec2 uv;
    vec3 color{1, 1, 1};
};

inline ClipVertex LerpVertex(const ClipVertex& a, const ClipVertex& b, float t) {
    return {a.clipPosition + (b.clipPosition - a.clipPosition) * t,
            a.worldPosition + (b.worldPosition - a.worldPosition) * t, a.normal + (b.normal - a.normal) * t,
            a.uv + (b.uv - a.uv) * t, a.color + (b.color - a.color) * t};
}
