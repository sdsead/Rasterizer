#pragma once
#include "scene/Scene.hpp"
void EnsureDemoAssets(const std::filesystem::path& root);
Scene MakeDemoScene(const std::filesystem::path& root, const std::filesystem::path& model = {},
                    const std::filesystem::path& texture = {}, float angle = 20);
Scene MakeCheckerScene(const std::filesystem::path& root);
