#pragma once
#include <cmath>
#include <iostream>
#include <stdexcept>

class vec4 {

  private:
    float x;
    float y;
    float z;
    float w;

  public:
    vec4(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {
    }

    float GetX() const {
        return x;
    }

    float GetY() const {
        return y;
    }

    float GetZ() const {
        return z;
    }

    float GetW() const {
        return w;
    }

    vec4 operator+(const vec4& other) const {
        return vec4(x + other.x, y + other.y, z + other.z, w + other.w);
    }

    vec4 operator-(const vec4& other) const {
        return vec4(x - other.x, y - other.y, z - other.z, w - other.w);
    }

    vec4 operator*(float scalar) const {
        return vec4(x * scalar, y * scalar, z * scalar, w * scalar);
    }

    vec4 operator/(float scalar) const {
        return vec4(x / scalar, y / scalar, z / scalar, w / scalar);
    }

    float Length() const {
        return std::sqrt(x * x + y * y + z * z + w * w);
    }

    void Show() const {
        std::cout << "(" << x << ", " << y << ", " << z << ", " << w << ")" << std::endl;
    }

    float& operator[](int index) {
        switch (index) {
        case 0:
            return x;
        case 1:
            return y;
        case 2:
            return z;
        case 3:
            return w;
        default:
            throw std::out_of_range("Index out of range for vec4");
        }
    }
};
