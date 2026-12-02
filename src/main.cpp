#include <chrono>
#include <filesystem>
#include <iostream>

#include "image/BMP.hpp"
#include "renderer/Renderer.hpp"
#include "scene/DemoScene.hpp"

namespace fs = std::filesystem;

int main() {

    const fs::path root = ".";
    const fs::path output = root / "output";

    RenderConfig config;
    config.width = 800;
    config.height = 800;
    config.ssaa = 1;
    config.mode = ShadingMode::BlinnPhong;
    config.shadows = true;

    EnsureDemoAssets(root);
    Scene scene = MakeDemoScene(root, {}, {}, 20.0f);
    scene.camera.eye = vec3(3.6f, 2.8f, 6.2f);
    scene.light.direction = SafeNormalize(vec3(-3.0f, 5.0f, 4.0f));

    for (auto& object : scene.instances) {
        object.material.metallic = 0.0f;
        object.material.roughness = 0.5f;
    }

    const auto start = std::chrono::steady_clock::now();
    const auto result = RenderScene(scene, config);

    fs::create_directories(output);
    if (!SaveBMP(result.color, output / "beauty.bmp")) {
        std::cerr << "保存 beauty.bmp 失败\n";
        return 1;
    }

    if (!SaveBMP(result.shadowDepth, output / "shadow_depth.bmp")) {
        std::cerr << "保存 shadow_depth.bmp 失败\n";
        return 1;
    }

    const auto seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();

    std::cout << "渲染完成：输入三角形 " << result.stats.inputTriangles << "，裁剪后三角形 "
              << result.stats.outputTriangles << "，耗时 " << seconds << " 秒\n";

    return 0;
}
