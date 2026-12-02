#include "renderer/Rasterizer.hpp"

void DrawLine(Framebuffer& framebuffer, int x0, int y0, int x1, int y1, Color color) {
    int dx = std::abs(x1 - x0);
    int dy = std::abs(y1 - y0);
    // 符号
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;

    while (true) {
        framebuffer.SetPixel(x0, y0, color);

        if (x0 == x1 && y0 == y1) {
            break;
        }

        int e2 = err * 2;

        if (e2 > -dy) {
            err -= dy;
            x0 += sx;
        }

        if (e2 < dx) {
            err += dx;
            y0 += sy;
        }
    }
}

float EdgeFunction(float ax, float ay, float bx, float by, float px, float py) {
    // 判断点在边的哪一侧 (使用叉乘)
    return (px - ax) * (by - ay) - (py - ay) * (bx - ax);
}
