#pragma once
#include "geometry/Vertex.hpp"

struct ScreenVertex {
    float x;
    float y;
    float depth;
    float invW = 1;
    vec3 worldPosition{0, 0, 0};
    vec3 normal{0, 1, 0};
    vec2 uv;
    vec3 color{1, 1, 1};
};

inline ScreenVertex ViewportTransform(float ndcX, float ndcY, float ndcZ, int width, int height) {
    ScreenVertex result;

    result.x = (ndcX + 1.0f) * 0.5f * width;

    result.y = (1.0f - ndcY) * 0.5f * height;

    result.depth = ndcZ * 0.5f + 0.5f;

    return result;
}

inline ScreenVertex ToScreen(const ClipVertex& v, int width, int height) {
    const float q = 1 / v.clipPosition.GetW();
    auto result = ViewportTransform(v.clipPosition.GetX() * q, v.clipPosition.GetY() * q,
                                    v.clipPosition.GetZ() * q, width, height);
    result.invW = q;
    result.worldPosition = v.worldPosition;
    result.normal = v.normal;
    result.uv = v.uv;
    result.color = v.color;
    return result;
}
