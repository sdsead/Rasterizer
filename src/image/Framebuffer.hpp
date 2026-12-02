#pragma once

#include "Color.hpp"
#include <vector>
#include <algorithm>

class Framebuffer {
  private:
    int width;
    int height;
    std::vector<Color> pixels;

  public:
    Framebuffer(int width, int height) : width(width), height(height) {
        pixels.resize(width * height);
    }

    void Clear() {
        std::fill(pixels.begin(), pixels.end(), Color{0, 0, 0});
    }

    void SetPixel(int x, int y, Color color) {
        if (x < 0 || x >= width || y < 0 || y >= height) {
            return;
        }

        pixels[y * width + x] = color;
    }

    Color GetPixel(int x, int y) const {
        return pixels[y * width + x];
    }

    int GetWidth() const {
        return width;
    }

    int GetHeight() const {
        return height;
    }
};