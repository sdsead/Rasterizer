#pragma once
#include <algorithm>
#include <cmath>
#include "math/Mat4.hpp"
inline float Clamp01(float x) {
    return std::clamp(x, 0.0f, 1.0f);
}

inline vec3 Multiply(const vec3& a, const vec3& b) {
    return {a.GetX() * b.GetX(), a.GetY() * b.GetY(), a.GetZ() * b.GetZ()};
}

inline vec3 SafeNormalize(const vec3& v) {
    float length = v.Length();
    return length > 1e-8f ? v / length : vec3(0, 0, 0);
}

inline vec3 XYZ(const vec4& v) {
    return {v.GetX(), v.GetY(), v.GetZ()};
}

inline bool IsFinite(const vec4& v) {
    return std::isfinite(v.GetX()) && std::isfinite(v.GetY()) && std::isfinite(v.GetZ()) &&
           std::isfinite(v.GetW());
}
// 法线用模型矩阵 3x3 的逆转置，正确处理非均匀缩放。
inline vec3 TransformNormal(const Mat4& m, const vec3& n) {
    vec3 a(m[0][0], m[1][0], m[2][0]), b(m[0][1], m[1][1], m[2][1]), c(m[0][2], m[1][2], m[2][2]);
    float determinant = a.Dot(b.Cross(c));

    if (std::abs(determinant) < 1e-8f) {
        throw std::invalid_argument("模型缩放矩阵不可逆");
    }

    return SafeNormalize((b.Cross(c) * n.GetX() + c.Cross(a) * n.GetY() + a.Cross(b) * n.GetZ()) /
                         determinant);
}

inline float SRGBToLinear(float c) {
    return c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f);
}

inline float LinearToSRGB(float c) {
    c = Clamp01(c);
    return c <= 0.0031308f ? c * 12.92f : 1.055f * std::pow(c, 1.0f / 2.4f) - 0.055f;
}
