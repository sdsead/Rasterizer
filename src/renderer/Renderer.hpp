#pragma once
#include <cstdint>
#include "renderer/Rasterizer.hpp"
#include "shader/Shader.hpp"

struct RenderStats {
    std::uint64_t inputTriangles = 0, outputTriangles = 0, shadedFragments = 0;
    RasterStats raster;
    RasterStats prepass;
    double prepassSeconds = 0;
    double mainSeconds = 0;
};

struct RenderResult {
    Framebuffer color;
    Framebuffer shadowDepth;
    RenderStats stats;
};

RenderResult RenderScene(const Scene& scene, const RenderConfig& config);
