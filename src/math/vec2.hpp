#pragma once
#include <cmath>
#include <stdexcept>
struct vec2 {
    float x = 0;
    float y = 0;
    vec2() = default;
    vec2(float a, float b) : x(a), y(b) {
    }

    vec2 operator+(const vec2& v) const {
        return {x + v.x, y + v.y};
    }

    vec2 operator-(const vec2& v) const {
        return {x - v.x, y - v.y};
    }

    vec2 operator*(float s) const {
        return {x * s, y * s};
    }

    vec2 operator/(float s) const {
        return {x / s, y / s};
    }

    float Dot(const vec2& v) const {
        return x * v.x + y * v.y;
    }

    float Length() const {
        return std::sqrt(Dot(*this));
    }

    vec2 Normalize() const {
        float length = Length();
        if (length < 1e-6f) {
            throw std::runtime_error("Cannot normalize a zero-length vector");
        }

        return *this / length;
    }
};
