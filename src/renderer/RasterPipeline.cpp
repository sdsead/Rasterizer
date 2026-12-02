#include "renderer/Rasterizer.hpp"
#include <cmath>

namespace {
bool IsTopLeft(const ScreenVertex& a, const ScreenVertex& b) {
    const float dx = b.x - a.x;
    const float dy = b.y - a.y;
    return dy > 0 || (dy == 0 && dx < 0);
}

bool Covered(float e, bool topLeft) {
    return e > 0 || (e == 0 && topLeft);
}

Fragment InterpolateFragment(int x, int y, float z, float w0, float w1, float w2, const ScreenVertex& a,
                             const ScreenVertex& b, const ScreenVertex& c, bool perspectiveCorrect) {
    if (perspectiveCorrect) {
        w0 *= a.invW;
        w1 *= b.invW;
        w2 *= c.invW;
        float sum = w0 + w1 + w2;
        w0 /= sum;
        w1 /= sum;
        w2 /= sum;
    }

    Fragment f;
    f.x = x;
    f.y = y;
    f.depth = z;
    f.worldPosition = a.worldPosition * w0 + b.worldPosition * w1 + c.worldPosition * w2;
    f.normal = SafeNormalize(a.normal * w0 + b.normal * w1 + c.normal * w2);
    f.uv = a.uv * w0 + b.uv * w1 + c.uv * w2;
    f.color = a.color * w0 + b.color * w1 + c.color * w2;
    return f;
}
}

void RasterizeTriangle(LinearImage* color, DepthBuffer& depth, ScreenVertex a, ScreenVertex b, ScreenVertex c,
                       const ShadeFunction& shade, RasterOptions options, RasterStats* stats,
                       DepthPrepass* prepass) {
    float area = EdgeFunction(a.x, a.y, b.x, b.y, c.x, c.y);
    if (!std::isfinite(area) || std::abs(area) < 1e-8f) {
        return;
    }
    // 原 EdgeFunction 符号为标准叉积的相反数；Y 翻转后正面 area>0。
    if (options.cullBackFaces && area <= 0) {
        return;
    }

    if (area < 0) {
        std::swap(b, c);
        area = -area;
    }

    const int width = depth.GetWidth();
    const int height = depth.GetHeight();
    int minX = std::max(0, static_cast<int>(std::ceil(std::min({a.x, b.x, c.x}) - 0.5f)));
    int maxX = std::min(width - 1, static_cast<int>(std::floor(std::max({a.x, b.x, c.x}) - 0.5f)));
    int minY = std::max(0, static_cast<int>(std::ceil(std::min({a.y, b.y, c.y}) - 0.5f)));
    int maxY = std::min(height - 1, static_cast<int>(std::floor(std::max({a.y, b.y, c.y}) - 0.5f)));
    const bool t0 = IsTopLeft(b, c);
    const bool t1 = IsTopLeft(c, a);
    const bool t2 = IsTopLeft(a, b);

    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            const float px = x + 0.5f;
            const float py = y + 0.5f;
            float e0 = EdgeFunction(b.x, b.y, c.x, c.y, px, py);
            float e1 = EdgeFunction(c.x, c.y, a.x, a.y, px, py);
            float e2 = EdgeFunction(a.x, a.y, b.x, b.y, px, py);

            if (!Covered(e0, t0) || !Covered(e1, t1) || !Covered(e2, t2)) {
                continue;
            }

            float w0 = e0 / area;
            float w1 = e1 / area;
            float w2 = e2 / area;
            float z = w0 * a.depth + w1 * b.depth + w2 * c.depth;

            if (!std::isfinite(z) || z < -1e-5f || z > 1.00001f) {
                continue;
            }
            // NDC 深度直接线性插值。其他属性才需要除以插值后的 1/w。
            if (stats) {
                ++stats->coveredSamples;
            }

            const auto index = static_cast<std::size_t>(y) * width + x;
            bool passed;

            if (prepass && !prepass->writing) {
                passed = prepass->owner[index] == prepass->primitive;
            } else {
                passed = depth.TestAndSet(x, y, Clamp01(z));
            }

            if (!passed) {
                if (stats) {
                    ++stats->depthRejected;
                }

                continue;
            }

            if (prepass && prepass->writing) {
                prepass->owner[index] = prepass->primitive;
            }

            if (stats) {
                ++stats->depthPassed;
            }

            if (!color) {
                continue;
            }

            Fragment f = InterpolateFragment(x, y, z, w0, w1, w2, a, b, c, options.perspectiveCorrect);
            if (stats) {
                ++stats->shadedFragments;
            }

            color->SetPixel(x, y, shade(f));
        }
    }
}

void RasterizeTriangleMSAA(LinearImage* color[4], DepthBuffer* depth[4], ScreenVertex a, ScreenVertex b,
                           ScreenVertex c, const ShadeFunction& shade, RasterOptions options,
                           RasterStats* stats) {
    float area = EdgeFunction(a.x, a.y, b.x, b.y, c.x, c.y);
    if (!std::isfinite(area) || std::abs(area) < 1e-8f) {
        return;
    }

    if (options.cullBackFaces && area <= 0) {
        return;
    }

    if (area < 0) {
        std::swap(b, c);
        area = -area;
    }

    const int width = depth[0]->GetWidth();
    const int height = depth[0]->GetHeight();
    const int minX = std::max(0, static_cast<int>(std::floor(std::min({a.x, b.x, c.x}))));
    const int maxX = std::min(width - 1, static_cast<int>(std::floor(std::max({a.x, b.x, c.x}))));
    const int minY = std::max(0, static_cast<int>(std::floor(std::min({a.y, b.y, c.y}))));
    const int maxY = std::min(height - 1, static_cast<int>(std::floor(std::max({a.y, b.y, c.y}))));
    const bool t0 = IsTopLeft(b, c);
    const bool t1 = IsTopLeft(c, a);
    const bool t2 = IsTopLeft(a, b);
    // 固定旋转网格，使用通过深度测试的首个样本作为着色位置。
    const float offsets[4][2] = {{0.375f, 0.125f}, {0.875f, 0.375f}, {0.125f, 0.625f}, {0.625f, 0.875f}};
    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            bool passed[4] = {};
            int first = -1;
            float weights[3] = {};
            float fragmentDepth = 0;

            for (int s = 0; s < 4; ++s) {
                float px = x + offsets[s][0];
                float py = y + offsets[s][1];
                float e0 = EdgeFunction(b.x, b.y, c.x, c.y, px, py);
                float e1 = EdgeFunction(c.x, c.y, a.x, a.y, px, py);
                float e2 = EdgeFunction(a.x, a.y, b.x, b.y, px, py);

                if (!Covered(e0, t0) || !Covered(e1, t1) || !Covered(e2, t2)) {
                    continue;
                }

                float w0 = e0 / area;
                float w1 = e1 / area;
                float w2 = e2 / area;
                float z = w0 * a.depth + w1 * b.depth + w2 * c.depth;

                if (!std::isfinite(z) || z < -1e-5f || z > 1.00001f) {
                    continue;
                }

                if (stats) {
                    ++stats->coveredSamples;
                }

                if (!depth[s]->TestAndSet(x, y, Clamp01(z))) {
                    if (stats) {
                        ++stats->depthRejected;
                    }

                    continue;
                }

                if (stats) {
                    ++stats->depthPassed;
                }

                passed[s] = true;
                if (first < 0) {
                    first = s;
                    weights[0] = w0;
                    weights[1] = w1;
                    weights[2] = w2;
                    fragmentDepth = z;
                }
            }

            if (first < 0) {
                continue;
            }

            Fragment f = InterpolateFragment(x, y, fragmentDepth, weights[0], weights[1], weights[2], a, b, c,
                                             options.perspectiveCorrect);
            if (stats) {
                ++stats->shadedFragments;
            }

            vec3 value = shade(f);
            for (int s = 0; s < 4; ++s) {
                if (passed[s]) {
                    color[s]->SetPixel(x, y, value);
                }
            }
        }
    }
}
