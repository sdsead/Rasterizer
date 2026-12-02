#include "scene/DemoScene.hpp"
#include "geometry/ObjLoader.hpp"
#include "geometry/Primitives.hpp"
#include "image/BMP.hpp"

namespace {
Mat4 TRS(float x, float y, float z, float sx, float sy, float sz) {
    return Mat4::Translation(x, y, z) * Mat4::Scaling(sx, sy, sz);
}

Material Paint(Color color, float specular = 0.25f, float shininess = 48) {
    Material m;
    m.albedo = DecodeColor(color);
    m.specular = vec3(specular, specular, specular);
    m.shininess = shininess;
    return m;
}

void Add(Scene& scene, Mesh mesh, Mat4 model, Material material) {
    scene.instances.push_back({std::move(mesh), model, std::move(material)});
}
}

void EnsureDemoAssets(const std::filesystem::path& root) {
    const auto meshes = root / "assets/meshes", textures = root / "assets/textures";
    std::filesystem::create_directories(meshes);
    std::filesystem::create_directories(textures);

    if (!std::filesystem::exists(meshes / "guardian.obj")) {
        Mesh guardian;
        guardian.name = "月环守卫";
        auto sphere = MakeSphere(32, 20);
        AppendMesh(guardian, sphere, TRS(0, 0.95f, 0, 0.62f, 0.63f, 0.36f));
        AppendMesh(guardian, sphere, TRS(0, 1.75f, 0, 0.52f, 0.5f, 0.44f));
        AppendMesh(guardian, sphere, TRS(-0.42f, 2.2f, 0, 0.13f, 0.48f, 0.14f));
        AppendMesh(guardian, sphere, TRS(0.42f, 2.2f, 0, 0.13f, 0.48f, 0.14f));
        AppendMesh(guardian, sphere, TRS(-0.62f, 1.05f, 0, 0.18f, 0.38f, 0.2f));
        AppendMesh(guardian, sphere, TRS(0.62f, 1.05f, 0, 0.18f, 0.38f, 0.2f));
        SaveOBJ(guardian, meshes / "guardian.obj");
    }

    if (!std::filesystem::exists(meshes / "cube.obj")) {
        SaveOBJ(MakeCube(), meshes / "cube.obj");
    }

    if (!std::filesystem::exists(meshes / "ground.obj")) {
        SaveOBJ(MakeGround(), meshes / "ground.obj");
    }

    if (!std::filesystem::exists(textures / "checker.bmp")) {
        Framebuffer image(257, 257); // 故意选择需 padding 的宽度。
        for (int y = 0; y < 257; ++y) {
            for (int x = 0; x < 257; ++x) {
                image.SetPixel(x, y, ((x / 16 + y / 16) % 2) ? Color{224, 210, 185} : Color{48, 80, 94});
            }
        }

        if (!SaveBMP(image, textures / "checker.bmp")) {
            throw std::runtime_error("保存棋盘格失败");
        }
    }

    if (!std::filesystem::exists(textures / "tiles.bmp")) {
        Framebuffer image(257, 257);
        for (int y = 0; y < 257; ++y) {
            for (int x = 0; x < 257; ++x) {
                bool line = x % 32 < 1 || y % 32 < 1;
                image.SetPixel(x, y,
                               line ? Color{54, 73, 82}
                                    : ((x / 32 + y / 32) % 2 ? Color{115, 136, 145} : Color{104, 123, 133}));
            }
        }

        if (!SaveBMP(image, textures / "tiles.bmp")) {
            throw std::runtime_error("保存地面贴图失败");
        }
    }
}

Scene MakeDemoScene(const std::filesystem::path& root, const std::filesystem::path& model,
                    const std::filesystem::path& texture, float angle) {
    Scene scene;
    scene.camera.eye = vec3(3.6f, 2.8f, 6.2f);
    scene.camera.target = vec3(0, 1.22f, 0);
    Mat4 rotation = Mat4::RotationY(angle);
    Material ground = Paint(Color{255, 255, 255}, 0.05f);
    ground.texture = std::make_shared<Texture>(root / "assets/textures/tiles.bmp");
    Add(scene, LoadOBJ(root / "assets/meshes/ground.obj"), Mat4::Identity(), ground);

    if (!model.empty()) {
        auto mesh = LoadOBJ(model);
        vec3 min = mesh.vertices.front().position;
        vec3 max = min;

        for (const auto& v : mesh.vertices) {
            min = vec3(std::min(min.GetX(), v.position.GetX()), std::min(min.GetY(), v.position.GetY()),
                       std::min(min.GetZ(), v.position.GetZ()));
            max = vec3(std::max(max.GetX(), v.position.GetX()), std::max(max.GetY(), v.position.GetY()),
                       std::max(max.GetZ(), v.position.GetZ()));
        }

        float size = std::max({max.GetX() - min.GetX(), max.GetY() - min.GetY(), max.GetZ() - min.GetZ()});
        if (size < 1e-8f) {
            throw std::runtime_error("模型尺寸为零");
        }

        float scale = 2.4f / size;
        vec3 center = (min + max) * 0.5f;
        Material m = Paint(Color{220, 216, 205});

        if (!texture.empty()) {
            m.albedo = vec3(1, 1, 1);
            m.texture = std::make_shared<Texture>(texture);
        }

        Add(scene, std::move(mesh),
            rotation * Mat4::Scaling(scale, scale, scale) *
                Mat4::Translation(-center.GetX(), -min.GetY(), -center.GetZ()),
            m);
        return scene;
    }

    Material ivory = Paint(Color{220, 226, 216}, 0.34f, 72);
    if (!texture.empty()) {
        ivory.albedo = vec3(1, 1, 1);
        ivory.texture = std::make_shared<Texture>(texture);
    }

    Add(scene, LoadOBJ(root / "assets/meshes/guardian.obj"), rotation, ivory);
    Add(scene, MakeCube(), TRS(0, 0.13f, 0, 0.87f, 0.13f, 0.67f), Paint(Color{46, 68, 80}, 0.22f));
    Add(scene, MakeCube(), TRS(0, 0.29f, 0, 0.69f, 0.035f, 0.49f), Paint(Color{204, 155, 70}, 0.7f, 96));
    auto sphere = MakeSphere();
    Add(scene, sphere, rotation * TRS(0, 1.75f, 0.36f, 0.42f, 0.205f, 0.15f),
        Paint(Color{22, 53, 66}, 0.8f, 120));
    Add(scene, sphere, rotation * TRS(-0.18f, 1.76f, 0.486f, 0.045f, 0.055f, 0.025f),
        Paint(Color{246, 181, 58}, 0.5f));
    Add(scene, sphere, rotation * TRS(0.18f, 1.76f, 0.486f, 0.045f, 0.055f, 0.025f),
        Paint(Color{246, 181, 58}, 0.5f));
    Add(scene, sphere, rotation * TRS(0, 1.0f, 0.34f, 0.12f, 0.12f, 0.06f),
        Paint(Color{58, 185, 185}, 0.6f, 80));
    Add(scene, MakeTorus(0.9f, 0.035f), rotation * Mat4::Translation(0, 1.7f, -0.35f) * Mat4::RotationX(90),
        Paint(Color{92, 181, 186}, 0.55f, 80));
    Add(scene, MakeTorus(0.35f, 0.025f), Mat4::Translation(1.3f, 0.95f, 0.3f) * Mat4::RotationZ(30),
        Paint(Color{224, 174, 87}, 0.65f, 90));
    Add(scene, MakeSphere(10, 8), TRS(1.3f, 0.95f, 0.3f, 0.17f, 0.28f, 0.17f),
        Paint(Color{63, 172, 189}, 0.7f));
    return scene;
}

Scene MakeCheckerScene(const std::filesystem::path& root) {
    Scene scene;
    scene.camera.eye = vec3(0, 1.8f, 3);
    scene.camera.target = vec3(0, 0, -2);
    Material checker;
    checker.albedo = vec3(1, 1, 1);
    checker.texture = std::make_shared<Texture>(root / "assets/textures/checker.bmp");
    Mesh plane = MakeGround(2.6f);
    Add(scene, std::move(plane), Mat4::Translation(0, 0, -1.2f), checker);
    return scene;
}
