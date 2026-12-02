#pragma once

#include <vector>
#include "math/vec4.hpp"
#include "geometry/Vertex.hpp"

enum class ClipPlane { Left, Right, Bottom, Top, Near, Far };

float PlaneDistance(const vec4& v, ClipPlane plane);
std::vector<ClipVertex> ClipAgainstPlane(const std::vector<ClipVertex>& vertices, ClipPlane plane);
std::vector<ClipVertex> ClipFrustum(const std::vector<ClipVertex>& vertices);
