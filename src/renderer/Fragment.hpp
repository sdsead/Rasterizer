#pragma once
#include <functional>
#include <cstdint>
#include "renderer/Viewport.hpp"
struct Fragment {
    int x = 0;
    int y = 0;
    float depth = 0;
    vec3 worldPosition{0, 0, 0};
    vec3 normal{0, 1, 0};
    vec2 uv;
    vec3 color{1, 1, 1};
};

using ShadeFunction = std::function<vec3(const Fragment&)>;
struct RasterStats {
    std::uint64_t coveredSamples = 0, depthPassed = 0, depthRejected = 0, shadedFragments = 0;
};

struct RasterOptions {
    bool cullBackFaces = true;
    bool perspectiveCorrect = true;
};
