#pragma once
#include <filesystem>
#include "math/Mat4.hpp"
#include "geometry/Mesh.hpp"
Mesh MakeSphere(int slices = 32, int stacks = 20);
Mesh MakeCube();
Mesh MakeGround(float extent = 5);
Mesh MakeTorus(float majorRadius = 1, float minorRadius = 0.05f, int slices = 64, int sides = 10);
void AppendMesh(Mesh& destination, const Mesh& source, const Mat4& transform);
void SaveOBJ(const Mesh& mesh, const std::filesystem::path& path);
