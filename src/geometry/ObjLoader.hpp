#pragma once
#include <filesystem>
#include <istream>
#include "geometry/Mesh.hpp"

Mesh LoadOBJ(std::istream& input, const std::string& name = "OBJ");

Mesh LoadOBJ(const std::filesystem::path& filename);
