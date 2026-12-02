#pragma once
#include <cstdlib>
#include "image/Framebuffer.hpp"
#include "image/DepthBuffer.hpp"
#include "image/LinearImage.hpp"
#include "renderer/Fragment.hpp"

struct DepthPrepass {
    std::vector<std::size_t> owner;
    std::size_t primitive = 0;
    bool writing = true;
    DepthPrepass(int width, int height) : owner(static_cast<std::size_t>(width) * height) {
    }
};

// 颜色 pass 与阴影深度 pass 共享覆盖规则；color=nullptr 时只写深度。
void RasterizeTriangle(LinearImage* color, DepthBuffer& depth, ScreenVertex a, ScreenVertex b, ScreenVertex c,
                       const ShadeFunction& shade, RasterOptions options = {}, RasterStats* stats = nullptr,
                       DepthPrepass* prepass = nullptr);

// 四份颜色和深度分别保存四个覆盖样本。
void RasterizeTriangleMSAA(LinearImage* color[4], DepthBuffer* depth[4], ScreenVertex a, ScreenVertex b,
                           ScreenVertex c, const ShadeFunction& shade, RasterOptions options,
                           RasterStats* stats);

void DrawLine(Framebuffer& framebuffer, int x0, int y0, int x1, int y1, Color color);

float EdgeFunction(float ax, float ay, float bx, float by, float px, float py);
