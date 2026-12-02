#pragma once
#include <memory>
#include "geometry/Mesh.hpp"
#include "image/Texture.hpp"

struct Camera {
    vec3 eye{4, 3, 6}, target{0, 1, 0}, up{0, 1, 0};
    float fov = 40;
    float nearPlane = 0.1f;
    float farPlane = 30;
    Mat4 View() const {
        return Mat4::LookAt(eye, target, up);
    }

    Mat4 Projection(float aspect) const {
        return Mat4::Perspective(fov, aspect, nearPlane, farPlane);
    }
};

struct DirectionalLight {
    // 指向光源的方向。
    vec3 direction = SafeNormalize(vec3(-3, 5, 4));
    vec3 color{1.0f, 0.91f, 0.78f};
    float intensity = 1.05f;
    vec3 ambient{0.14f, 0.18f, 0.24f};
    vec3 shadowTarget{0, 1, 0};
    float shadowExtent = 5;
    Mat4 ViewProjection() const {
        vec3 directionUnit = SafeNormalize(direction);
        vec3 up = std::abs(directionUnit.GetY()) > 0.99f ? vec3(0, 0, 1) : vec3(0, 1, 0);
        return Mat4::Orthographic(-shadowExtent, shadowExtent, -shadowExtent, shadowExtent, 0.1f, 25) *
               Mat4::LookAt(shadowTarget + directionUnit * 10, shadowTarget, up);
    }
};

struct Material {
    vec3 albedo{0.8f, 0.8f, 0.8f};
    vec3 specular{0.25f, 0.25f, 0.25f};
    float shininess = 48;
    std::shared_ptr<Texture> texture;
    float metallic = 0;
    float roughness = 0.5f;
};

struct Instance {
    Mesh mesh;
    Mat4 model;
    Material material;
};

struct Scene {
    Camera camera;
    DirectionalLight light;
    std::vector<Instance> instances;
};

enum class ShadingMode { BlinnPhong, Toon, Flat, Normal, UV, Depth, Wireframe, PBR };

enum class ShadowFilter { Hard, PCF3x3 };

struct RenderConfig {
    int width = 800;
    int height = 800;
    int ssaa = 2;
    int shadowResolution = 2048;
    bool msaa = false;
    bool depthPrepass = false;
    float shadowBias = 0.0012f;
    bool shadows = true;
    bool cullBackFaces = true;
    bool perspectiveCorrect = true;
    bool ambient = true;
    bool diffuse = true;
    bool specular = true;
    TextureFilter filter = TextureFilter::Bilinear;
    ShadowFilter shadowFilter = ShadowFilter::PCF3x3;
    ShadingMode mode = ShadingMode::BlinnPhong;
};
