#pragma once
#include <vector>
#include <limits>
#include <algorithm>

class DepthBuffer {
    //深度：depth越小，离相机越近
  private:
    int width;
    int height;
    std::vector<float> depths;

  public:
    DepthBuffer(int width, int height) : width(width), height(height) {
        depths.resize(width * height);
        Clear();
    }

    void Clear() { // 清空深度缓冲区，设置为无穷大
        std::fill(depths.begin(), depths.end(), std::numeric_limits<float>::infinity());
    }

    int GetWidth() const {
        return width;
    }

    int GetHeight() const {
        return height;
    }

    float GetDepth(int x, int y) const {
        return depths[y * width + x];
    }

    bool TestAndSet(int x, int y, float depth) {
        if (x < 0 || x >= width || y < 0 || y >= height) {
            return false;
        }

        int index = y * width + x;

        if (depth < depths[index]) {
            depths[index] = depth;
            return true;
        }

        return false;
    }
};
