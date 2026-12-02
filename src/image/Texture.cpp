#include "image/Texture.hpp"
#include <cstdint>
#include <fstream>

namespace {
std::uint32_t U32(const std::vector<unsigned char>& bytes, std::size_t p) {
    if (p + 4 > bytes.size()) {
        throw std::runtime_error("BMP 头被截断");
    }

    return std::uint32_t(bytes[p]) | (std::uint32_t(bytes[p + 1]) << 8) |
           (std::uint32_t(bytes[p + 2]) << 16) | (std::uint32_t(bytes[p + 3]) << 24);
}

std::uint16_t U16(const std::vector<unsigned char>& bytes, std::size_t p) {
    if (p + 2 > bytes.size()) {
        throw std::runtime_error("BMP 头被截断");
    }

    return static_cast<std::uint16_t>(bytes[p] | (bytes[p + 1] << 8));
}
}

Framebuffer LoadBMP(const std::filesystem::path& filename) {
    std::ifstream file(filename, std::ios::binary);
    if (!file) {
        throw std::runtime_error("无法打开 BMP: " + filename.u8string());
    }

    std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(file)), {});
    if (bytes.size() < 54 || bytes[0] != 'B' || bytes[1] != 'M') {
        throw std::runtime_error("不是 BMP 文件");
    }

    const auto offset = U32(bytes, 10), header = U32(bytes, 14);
    int w = static_cast<std::int32_t>(U32(bytes, 18));
    int signedHeight = static_cast<std::int32_t>(U32(bytes, 22));

    if (header < 40 || U16(bytes, 26) != 1 || U16(bytes, 28) != 24 || U32(bytes, 30) != 0) {
        throw std::runtime_error("仅支持无压缩 24 位 BMP");
    }

    if (w <= 0 || signedHeight == 0 || signedHeight == INT32_MIN || w > 16384 ||
        std::abs(signedHeight) > 16384) {
        throw std::runtime_error("BMP 尺寸无效");
    }

    const int h = std::abs(signedHeight);
    const std::size_t stride = (static_cast<std::size_t>(w) * 3 + 3) & ~std::size_t(3);

    if (offset < 14ull + header || static_cast<std::size_t>(offset) + stride * h > bytes.size()) {
        throw std::runtime_error("BMP 像素数据不完整");
    }

    Framebuffer result(w, h);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const std::size_t p = offset + (signedHeight > 0 ? h - 1 - y : y) * stride + x * 3;
            result.SetPixel(x, y, Color{bytes[p + 2], bytes[p + 1], bytes[p]});
        }
    }

    return result;
}

vec3 Texture::Sample(vec2 uv, TextureFilter filter) const {
    // OBJ 的 v 向上；图像的行号向下。
    float x = Clamp01(uv.x) * (image.GetWidth() - 1);
    float y = (1 - Clamp01(uv.y)) * (image.GetHeight() - 1);

    if (filter == TextureFilter::Nearest) {
        return DecodeColor(
            image.GetPixel(static_cast<int>(std::lround(x)), static_cast<int>(std::lround(y))));
    }

    int x0 = static_cast<int>(std::floor(x));
    int y0 = static_cast<int>(std::floor(y));

    int x1 = std::min(x0 + 1, image.GetWidth() - 1);
    int y1 = std::min(y0 + 1, image.GetHeight() - 1);

    float tx = x - x0;
    float ty = y - y0;

    vec3 a = DecodeColor(image.GetPixel(x0, y0)) * (1 - tx) + DecodeColor(image.GetPixel(x1, y0)) * tx;
    vec3 b = DecodeColor(image.GetPixel(x0, y1)) * (1 - tx) + DecodeColor(image.GetPixel(x1, y1)) * tx;

    return a * (1 - ty) + b * ty;
}
