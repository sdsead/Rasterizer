#pragma once
#include <cmath>
#include <iostream>
#include <stdexcept>

class vec3 {

  private:
    float x;
    float y;
    float z;

  public:
    vec3(float x, float y, float z) : x(x), y(y), z(z) {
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

    vec3 operator+(const vec3& other) const {
        return vec3(x + other.x, y + other.y, z + other.z);
    }

    vec3 operator-(const vec3& other) const {
        return vec3(x - other.x, y - other.y, z - other.z);
    }

    vec3 operator*(float scalar) const {
        return vec3(x * scalar, y * scalar, z * scalar);
    }

    vec3 operator/(float scalar) const {
        return vec3(x / scalar, y / scalar, z / scalar);
    }

    float Length() const { //模长
        return std::sqrt(x * x + y * y + z * z);
    }

    void Show() const {
        std::cout << "vec3(" << x << ", " << y << ", " << z << ")" << std::endl;
    }

    float Dot(const vec3& other) const {
        return x * other.x + y * other.y + z * other.z;
    }

    vec3 Normalize() const {
        float len = Length();

        if (len < 1e-6) {
            throw std::runtime_error("Cannot normalize a zero-length vector");
        }

        return vec3(x / len, y / len, z / len);
    }

    vec3 Cross(const vec3& other) const {
        return vec3(y * other.z - z * other.y, z * other.x - x * other.z, x * other.y - y * other.x);
    }
};