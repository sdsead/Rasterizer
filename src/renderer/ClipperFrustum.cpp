#include "renderer/Clipper.hpp"
#include <algorithm>

float PlaneDistance(const vec4& v, ClipPlane plane) {
    switch (plane) {
    case ClipPlane::Left:
        return v.GetW() + v.GetX();
    case ClipPlane::Right:
        return v.GetW() - v.GetX();
    case ClipPlane::Bottom:
        return v.GetW() + v.GetY();
    case ClipPlane::Top:
        return v.GetW() - v.GetY();
    case ClipPlane::Near:
        return v.GetW() + v.GetZ();
    case ClipPlane::Far:
        return v.GetW() - v.GetZ();
    }

    return -1;
}

std::vector<ClipVertex> ClipAgainstPlane(const std::vector<ClipVertex>& vertices, ClipPlane plane) {
    std::vector<ClipVertex> result;

    if (vertices.empty()) {
        return result;
    }

    result.reserve(vertices.size() + 1);
    for (std::size_t i = 0; i < vertices.size(); ++i) {
        const auto& a = vertices[i];
        const auto& b = vertices[(i + 1) % vertices.size()];

        float da = PlaneDistance(a.clipPosition, plane);
        float db = PlaneDistance(b.clipPosition, plane);

        bool insideA = da >= 0;
        bool insideB = db >= 0;

        if (insideA != insideB) {
            result.push_back(LerpVertex(a, b, std::clamp(da / (da - db), 0.0f, 1.0f)));
        }

        if (insideB) {
            result.push_back(b);
        }
    }

    return result;
}

std::vector<ClipVertex> ClipFrustum(const std::vector<ClipVertex>& vertices) {
    auto polygon = vertices;
    for (auto plane : {ClipPlane::Near, ClipPlane::Far, ClipPlane::Left, ClipPlane::Right, ClipPlane::Bottom,
                       ClipPlane::Top}) {
        polygon = ClipAgainstPlane(polygon, plane);
        if (polygon.size() < 3) {
            return {};
        }
    }

    return polygon;
}
