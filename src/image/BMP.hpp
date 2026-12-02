#pragma once

#include "Framebuffer.hpp"
#include <fstream>
#include <cstdint>
#include <filesystem>

bool SaveBMP(const Framebuffer& framebuffer, const std::filesystem::path& filename);
