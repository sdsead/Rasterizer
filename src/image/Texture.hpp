#pragma once
#include <filesystem>
#include "image/LinearImage.hpp"
#include "math/vec2.hpp"
enum class TextureFilter { Nearest, Bilinear };
Framebuffer LoadBMP(const std::filesystem::path& filename);
class Texture {
    Framebuffer image;

  public:
    explicit Texture(Framebuffer source) : image(std::move(source)) {
    }

    explicit Texture(const std::filesystem::path& file) : image(LoadBMP(file)) {
    }

    const Framebuffer& Pixels() const {
        return image;
    }

    vec3 Sample(vec2 uv, TextureFilter filter = TextureFilter::Bilinear) const;
};
