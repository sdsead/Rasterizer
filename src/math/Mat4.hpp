#pragma once
#include <cmath>
#include <stdexcept>
#include "math/vec4.hpp"
#include <assert.h>
#include "math/vec3.hpp"

class Mat4 {
  private:
    float m[4][4]; // [row][column]

  public:
    Mat4() {
        for (int i = 0; i < 4; ++i) {
            for (int j = 0; j < 4; ++j) {
                m[i][j] = (i == j) ? 1.0f : 0.0f;
            }
        }
    }

    static Mat4 Zero() {
        Mat4 result;

        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                result.m[i][j] = 0;
            }
        }

        return result;
    }

    static Mat4 Identity() {
        Mat4 result;
        for (int i = 0; i < 4; ++i) {
            for (int j = 0; j < 4; ++j) {
                result.m[i][j] = (i == j) ? 1.0f : 0.0f;
            }
        }

        return result;
    }

    static Mat4 Translation(float tx, float ty, float tz) {
        Mat4 result = Identity();
        result.m[0][3] = tx;
        result.m[1][3] = ty;
        result.m[2][3] = tz;
        return result;
    }

    static Mat4 RotationX(float angle) {
        Mat4 result = Identity();
        float rad = angle * (3.14159265358979323846f / 180.0f);
        float c = std::cos(rad);
        float s = std::sin(rad);
        result.m[1][1] = c;
        result.m[1][2] = -s;
        result.m[2][1] = s;
        result.m[2][2] = c;
        return result;
    }

    static Mat4 RotationY(float angle) {
        Mat4 result = Identity();
        float rad = angle * (3.14159265358979323846f / 180.0f);
        float c = std::cos(rad);
        float s = std::sin(rad);
        result.m[0][0] = c;
        result.m[0][2] = s;
        result.m[2][0] = -s;
        result.m[2][2] = c;
        return result;
    }

    static Mat4 RotationZ(float angle) {
        Mat4 result = Identity();
        float rad = angle * (3.14159265358979323846f / 180.0f);
        float c = std::cos(rad);
        float s = std::sin(rad);
        result.m[0][0] = c;
        result.m[0][1] = -s;
        result.m[1][0] = s;
        result.m[1][1] = c;
        return result;
    }

    static Mat4 Scaling(float sx, float sy, float sz) {
        Mat4 result = Identity();
        result.m[0][0] = sx;
        result.m[1][1] = sy;
        result.m[2][2] = sz;
        return result;
    }

    Mat4 operator+(const Mat4& other) const {

        Mat4 result;
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                result.m[i][j] = m[i][j] + other.m[i][j];
            }
        }

        return result;
    }

    Mat4 operator-(const Mat4& other) const {
        Mat4 result;
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                result.m[i][j] = m[i][j] - other.m[i][j];
            }
        }

        return result;
    }

    Mat4 operator*(const Mat4& other) const {
        Mat4 result;
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                result.m[i][j] = 0;
                for (int k = 0; k < 4; k++) {
                    result.m[i][j] += m[i][k] * other.m[k][j];
                }
            }
        }

        return result;
    }

    Mat4 operator*(float scalar) const {
        Mat4 result;
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                result.m[i][j] = m[i][j] * scalar;
            }
        }

        return result;
    }

    Mat4 operator/(float scalar) const {
        Mat4 result;
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                result.m[i][j] = m[i][j] / scalar;
            }
        }

        return result;
    }

    vec4 operator*(const vec4& vec) const {
        vec4 result(0, 0, 0, 0);
        for (int i = 0; i < 4; ++i) {
            result[i] =
                m[i][0] * vec.GetX() + m[i][1] * vec.GetY() + m[i][2] * vec.GetZ() + m[i][3] * vec.GetW();
        }

        return result;
    }

    float* operator[](int row) {

        if (row < 0 || row >= 4) {
            throw std::out_of_range("Row index out of range for Mat4");
        }

        return m[row];
    }

    const float* operator[](int row) const {
        if (row < 0 || row >= 4) {
            throw std::out_of_range("Mat4 行越界");
        }

        return m[row];
    }

    static Mat4 Orthographic(float left, float right, float bottom, float top, float nearPlane,
                             float farPlane) {
        Mat4 result = Identity();
        result[0][0] = 2.0f / (right - left);
        result[1][1] = 2.0f / (top - bottom);
        result[2][2] = -2.0f / (farPlane - nearPlane);
        result[0][3] = -(right + left) / (right - left);
        result[1][3] = -(top + bottom) / (top - bottom);
        result[2][3] = -(farPlane + nearPlane) / (farPlane - nearPlane);
        return result;
    }

    static Mat4 Perspective(float fovDegrees, float aspect,    //宽高比
                            float nearPlane, float farPlane) { //透视投影矩阵
        assert(fovDegrees > 0.0f && fovDegrees < 180.0f);
        assert(aspect > 0.0f);
        assert(nearPlane > 0.0f);
        assert(farPlane > nearPlane);

        constexpr float pi = 3.14159265358979323846f;

        float radians = fovDegrees * pi / 180.0f;
        float focalLength = 1.0f / std::tan(radians * 0.5f);

        Mat4 result = Zero();
        //x
        result.m[0][0] = focalLength / aspect;
        //y
        result.m[1][1] = focalLength;
        //z
        result.m[2][2] = (farPlane + nearPlane) / (nearPlane - farPlane);

        result.m[2][3] = (2.0f * farPlane * nearPlane) / (nearPlane - farPlane);

        result.m[3][2] = -1.0f;

        return result;
    }

    static Mat4 LookAt(const vec3& eye, const vec3& target, const vec3& up) {
        //世界坐标->视图坐标

        vec3 zaxis = (eye - target).Normalize();  // 前
        vec3 xaxis = up.Cross(zaxis).Normalize(); // 右
        vec3 yaxis = zaxis.Cross(xaxis);          // 上

        Mat4 result = Identity();
        result.m[0][0] = xaxis.GetX();
        result.m[0][1] = xaxis.GetY();
        result.m[0][2] = xaxis.GetZ();
        result.m[1][0] = yaxis.GetX();
        result.m[1][1] = yaxis.GetY();
        result.m[1][2] = yaxis.GetZ();
        result.m[2][0] = zaxis.GetX();
        result.m[2][1] = zaxis.GetY();
        result.m[2][2] = zaxis.GetZ();

        result.m[0][3] = -xaxis.Dot(eye);
        result.m[1][3] = -yaxis.Dot(eye);
        result.m[2][3] = -zaxis.Dot(eye);
        return result;
    }
};
