#pragma once
#include <stdexcept>
#include "image/Framebuffer.hpp"
#include "math/Math.hpp"
inline vec3 DecodeColor(Color c) {
    return {SRGBToLinear(c.r / 255.0f), SRGBToLinear(c.g / 255.0f), SRGBToLinear(c.b / 255.0f)};
}

inline Color EncodeColor(const vec3& c, bool srgb = true) {
    auto channel = [srgb](float x) {
        return static_cast<unsigned char>(std::lround(255 * (srgb ? LinearToSRGB(x) : Clamp01(x))));
    };

    return {channel(c.GetX()), channel(c.GetY()), channel(c.GetZ())};
}
// 先在线性浮点颜色中完成光照、SSAA，最后一次性编码为 sRGB。
class LinearImage {
    int width;
    int height;
    std::vector<vec3> pixels;

  public:
    LinearImage(int w, int h) : width(w), height(h) {
        if (w <= 0 || h <= 0) {
            throw std::invalid_argument("图像尺寸必须为正");
        }

        pixels.assign(static_cast<std::size_t>(w) * h, vec3(0, 0, 0));
    }

    int GetWidth() const {
        return width;
    }

    int GetHeight() const {
        return height;
    }

    const vec3& GetPixel(int x, int y) const {
        return pixels[y * width + x];
    }

    void SetPixel(int x, int y, const vec3& c) {
        pixels[y * width + x] = c;
    }

    void Clear(const vec3& c = vec3(0, 0, 0)) {
        std::fill(pixels.begin(), pixels.end(), c);
    }

    Framebuffer Resolve(int scale = 1, bool srgb = true) const {
        if (scale < 1 || width % scale || height % scale) {
            throw std::invalid_argument("SSAA 尺寸不匹配");
        }

        Framebuffer result(width / scale, height / scale);
        for (int y = 0; y < result.GetHeight(); ++y) {
            for (int x = 0; x < result.GetWidth(); ++x) {
                vec3 sum(0, 0, 0);
                for (int j = 0; j < scale; ++j) {
                    for (int i = 0; i < scale; ++i) {
                        sum = sum + GetPixel(x * scale + i, y * scale + j);
                    }
                }

                result.SetPixel(x, y, EncodeColor(sum / static_cast<float>(scale * scale), srgb));
            }
        }

        return result;
    }
};
