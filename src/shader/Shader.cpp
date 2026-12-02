#include "shader/Shader.hpp"

float ShadowMap::Visibility(const vec3& position, const vec3& normal, const vec3& lightDirection) const {
    const auto p = viewProjection * vec4(position.GetX(), position.GetY(), position.GetZ(), 1);
    if (p.GetW() <= 0) {
        return 1;
    }

    const float x = p.GetX() / p.GetW();
    const float y = p.GetY() / p.GetW();
    const float z = p.GetZ() / p.GetW();

    if (x < -1 || x > 1 || y < -1 || y > 1 || z < -1 || z > 1) {
        return 1;
    }

    const int sx = static_cast<int>((x + 1) * 0.5f * depth.GetWidth());
    const int sy = static_cast<int>((1 - y) * 0.5f * depth.GetHeight());

    if (sx < 0 || sx >= depth.GetWidth() || sy < 0 || sy >= depth.GetHeight()) {
        return 1;
    }

    const float slope = 1 - Clamp01(normal.Dot(lightDirection));
    const float receiverDepth = z * 0.5f + 0.5f - bias * (1 + 2 * slope);

    if (filter == ShadowFilter::Hard) {
        return receiverDepth <= depth.GetDepth(sx, sy) ? 1.0f : 0.0f;
    }

    float visible = 0;
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            const int xSample = std::clamp(sx + dx, 0, depth.GetWidth() - 1);
            const int ySample = std::clamp(sy + dy, 0, depth.GetHeight() - 1);
            // PCF 先做九次深度比较，再平均可见性；不能先平均深度。
            visible += receiverDepth <= depth.GetDepth(xSample, ySample) ? 1.0f : 0.0f;
        }
    }

    return visible / 9.0f;
}

namespace {
vec3 Albedo(const Fragment& f, const ShaderContext& c) {
    vec3 base = Multiply(c.material.albedo, f.color);
    return c.material.texture ? Multiply(base, c.material.texture->Sample(f.uv, c.config.filter)) : base;
}

float Visibility(const Fragment& f, const ShaderContext& c, const vec3& direction) {
    return c.shadow ? c.shadow->Visibility(f.worldPosition, f.normal, direction) : 1;
}

vec3 PBR(const Fragment& f, const ShaderContext& c) {
    constexpr float pi = 3.14159265358979323846f;
    vec3 base = Albedo(f, c);
    vec3 n = f.normal;
    vec3 l = SafeNormalize(c.light.direction);
    vec3 v = SafeNormalize(c.camera.eye - f.worldPosition);
    vec3 h = SafeNormalize(l + v);
    float nl = Clamp01(n.Dot(l));
    float nv = Clamp01(n.Dot(v));
    float nh = Clamp01(n.Dot(h));
    float vh = Clamp01(v.Dot(h));
    float metal = Clamp01(c.material.metallic);
    float rough = std::clamp(c.material.roughness, 0.04f, 1.0f);
    vec3 result = c.config.ambient ? Multiply(base, c.light.ambient) * (1 - metal) : vec3(0, 0, 0);

    if (nl <= 0 || nv <= 0) {
        return result;
    }

    float alpha = rough * rough;
    float alpha2 = alpha * alpha;
    float denom = nh * nh * (alpha2 - 1) + 1;
    float d = alpha2 / (pi * denom * denom);
    auto smith = [alpha2](float nx) {
        return 2 * nx / (nx + std::sqrt(alpha2 + (1 - alpha2) * nx * nx));
    };

    float g = smith(nl) * smith(nv);
    vec3 f0 = vec3(0.04f, 0.04f, 0.04f) * (1 - metal) + base * metal;
    vec3 fresnel = f0 + (vec3(1, 1, 1) - f0) * std::pow(1 - vh, 5.0f);
    vec3 spec = fresnel * (d * g / std::max(4 * nl * nv, 1e-6f));
    vec3 diffuse = Multiply(vec3(1, 1, 1) - fresnel, base) * ((1 - metal) / pi);
    vec3 direct(0, 0, 0);

    if (c.config.diffuse) {
        direct = direct + diffuse;
    }

    if (c.config.specular) {
        direct = direct + spec;
    }

    return result + Multiply(direct, c.light.color) * (nl * Visibility(f, c, l) * c.light.intensity);
}
}

vec3 FlatColorShader::Shade(const Fragment& f, const ShaderContext& c) const {
    return Albedo(f, c);
}

vec3 BlinnPhongShader::Shade(const Fragment& f, const ShaderContext& c) const {
    vec3 base = Albedo(f, c);
    vec3 l = SafeNormalize(c.light.direction);
    vec3 v = SafeNormalize(c.camera.eye - f.worldPosition);
    vec3 h = SafeNormalize(l + v);
    const float ndotl = std::max(0.0f, f.normal.Dot(l));
    const float visibility = Visibility(f, c, l);
    vec3 result(0, 0, 0);

    if (c.config.ambient) {
        result = Multiply(base, c.light.ambient);
    }

    if (c.config.diffuse) {
        result = result + Multiply(base, c.light.color) * (ndotl * visibility * c.light.intensity);
    }

    if (c.config.specular && ndotl > 0) {
        result = result + Multiply(c.material.specular, c.light.color) *
                              (std::pow(std::max(0.0f, f.normal.Dot(h)), c.material.shininess) * visibility *
                               c.light.intensity);
    }

    return result;
}

vec3 ToonShader::Shade(const Fragment& f, const ShaderContext& c) const {
    vec3 base = Albedo(f, c);
    vec3 l = SafeNormalize(c.light.direction);
    vec3 v = SafeNormalize(c.camera.eye - f.worldPosition);
    vec3 h = SafeNormalize(l + v);
    const float diffuse = std::max(0.0f, f.normal.Dot(l));
    const float visibility = Visibility(f, c, l);
    const float band = diffuse > 0.7f ? 0.95f : diffuse > 0.3f ? 0.65f : 0.24f;
    // 分层只作用于表面光照；阴影可见性另混合，避免把PCF再次量化成硬边。
    const float shadowedBand = 0.24f + (band - 0.24f) * visibility;
    vec3 result(0, 0, 0);

    if (c.config.ambient) {
        result = Multiply(base, c.light.ambient);
    }

    if (c.config.diffuse) {
        result = result + Multiply(base, c.light.color) * (shadowedBand * c.light.intensity);
    }

    if (c.config.specular && diffuse > 0 && f.normal.Dot(h) > 0.975f) {
        result = result + Multiply(c.material.specular, c.light.color) * (0.75f * visibility);
    }
    // 有方向约束的边缘光，避免整圈均匀发白。
    const float rim = std::pow(1 - Clamp01(f.normal.Dot(v)), 3.0f) * Clamp01(f.normal.Dot(l) + 0.25f);
    return result + vec3(0.15f, 0.35f, 0.4f) * rim;
}

vec3 ShadeFragment(const Fragment& f, const ShaderContext& c) {
    static const FlatColorShader flat;
    static const BlinnPhongShader blinn;
    static const ToonShader toon;

    switch (c.config.mode) {
    case ShadingMode::PBR:
        return PBR(f, c);
    case ShadingMode::Flat:
        return flat.Shade(f, c);
    case ShadingMode::Toon:
        return toon.Shade(f, c);
    case ShadingMode::Normal:
        return (f.normal + vec3(1, 1, 1)) * 0.5f;
    case ShadingMode::UV:
        return {Clamp01(f.uv.x), Clamp01(f.uv.y), 0};
    case ShadingMode::Depth: {
        float n = c.camera.nearPlane;
        float r = c.camera.farPlane;
        float distance = 2 * n * r / (r + n - (f.depth * 2 - 1) * (r - n));
        float value = 1 - Clamp01(distance / r);
        return {value, value, value};
    }

    case ShadingMode::Wireframe:
        return vec3(0.03f, 0.05f, 0.08f);
    default:
        return blinn.Shade(f, c);
    }
}
