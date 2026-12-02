#pragma once
#include <array>
#include <string>
#include <vector>
#include "geometry/Vertex.hpp"

struct Mesh {
    std::string name;
    std::vector<Vertex> vertices;
    std::vector<std::array<std::size_t, 3>> triangles;
};
