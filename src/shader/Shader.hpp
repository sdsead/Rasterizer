#pragma once
#include "renderer/Fragment.hpp"
#include "scene/Scene.hpp"
#include "image/DepthBuffer.hpp"

struct ShadowMap {
    DepthBuffer depth;
    Mat4 viewProjection;
    float bias;
    ShadowFilter filter;
    ShadowMap(int size, const Mat4& vp, float bias_, ShadowFilter filter_ = ShadowFilter::PCF3x3)
        : depth(size, size), viewProjection(vp), bias(bias_), filter(filter_) {
    }

    float Visibility(const vec3& position, const vec3& normal, const vec3& lightDirection) const;
};

struct ShaderContext {
    const Material& material;
    const Camera& camera;
    const DirectionalLight& light;
    const RenderConfig& config;
    const ShadowMap* shadow = nullptr;
};

class Shader {
  public:
    virtual ~Shader() = default;
    virtual vec3 Shade(const Fragment& fragment, const ShaderContext& context) const = 0;
};

class FlatColorShader final : public Shader {
  public:
    vec3 Shade(const Fragment& f, const ShaderContext& c) const override;
};

class BlinnPhongShader final : public Shader {
  public:
    vec3 Shade(const Fragment& f, const ShaderContext& c) const override;
};

class ToonShader final : public Shader {
  public:
    vec3 Shade(const Fragment& f, const ShaderContext& c) const override;
};

vec3 ShadeFragment(const Fragment& f, const ShaderContext& context);
