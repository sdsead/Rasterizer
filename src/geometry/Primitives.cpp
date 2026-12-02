#include "math/Math.hpp"
#include <filesystem>
#include "geometry/Primitives.hpp"
#include <fstream>
#include <iomanip>

namespace {
    constexpr float pi = 3.14159265358979323846f;
    void Face(Mesh& mesh, std::size_t a, std::size_t b, std::size_t c) {
        const auto& p = mesh.vertices[a].position;
        auto cross = (mesh.vertices[b].position - p).Cross(mesh.vertices[c].position - p);

        if (cross.Length() > 1e-8f) {
            mesh.triangles.push_back({a, b, c});
        }
    }
}

Mesh MakeSphere(int slices, int stacks) {
    Mesh mesh;
    mesh.name = "参数曲面球";

    for (int j = 0; j <= stacks; ++j) {
        for (int i = 0; i <= slices; ++i) {
            float u = static_cast<float>(i) / slices;
            float v = static_cast<float>(j) / stacks;
            float theta = u * 2 * pi;
            float phi = v * pi;
            vec3 p(std::sin(phi) * std::cos(theta), std::cos(phi), std::sin(phi) * std::sin(theta));
            mesh.vertices.push_back({p, p, vec2(u, 1 - v), vec3(1, 1, 1)});
        }
    }

    for (int j = 0; j < stacks; ++j) {
        for (int i = 0; i < slices; ++i) {
            std::size_t a = j * (slices + 1) + i;
            std::size_t b = a + 1;
            std::size_t c = a + slices + 1;
            std::size_t d = c + 1;
            Face(mesh, a, b, c);
            Face(mesh, b, d, c);
        }
    }

    return mesh;
}

Mesh MakeCube() {
    Mesh mesh;
    mesh.name = "立方体";
    const vec3 p[] = {vec3(-1, -1, -1), vec3(1, -1, -1), vec3(1, 1, -1), vec3(-1, 1, -1),
                      vec3(-1, -1, 1),  vec3(1, -1, 1),  vec3(1, 1, 1),  vec3(-1, 1, 1)};
    const int faces[6][4] = {{4, 5, 6, 7}, {1, 0, 3, 2}, {0, 4, 7, 3},
                             {5, 1, 2, 6}, {3, 7, 6, 2}, {0, 1, 5, 4}};
    const vec2 uv[] = {vec2(0, 0), vec2(1, 0), vec2(1, 1), vec2(0, 1)};

    for (const auto& face : faces) {
        vec3 n = SafeNormalize((p[face[1]] - p[face[0]]).Cross(p[face[2]] - p[face[0]]));
        auto base = mesh.vertices.size();

        for (int i = 0; i < 4; ++i) {
            mesh.vertices.push_back({p[face[i]], n, uv[i], vec3(1, 1, 1)});
        }

        Face(mesh, base, base + 1, base + 2);
        Face(mesh, base, base + 2, base + 3);
    }

    return mesh;
}

Mesh MakeGround(float extent) {
    Mesh mesh;
    mesh.name = "地面";
    mesh.vertices = {{vec3(-extent, 0, -extent), vec3(0, 1, 0), vec2(0, 0), vec3(1, 1, 1)},
                     {vec3(-extent, 0, extent), vec3(0, 1, 0), vec2(0, 1), vec3(1, 1, 1)},
                     {vec3(extent, 0, extent), vec3(0, 1, 0), vec2(1, 1), vec3(1, 1, 1)},
                     {vec3(extent, 0, -extent), vec3(0, 1, 0), vec2(1, 0), vec3(1, 1, 1)}};
    mesh.triangles = {{0, 1, 2}, {0, 2, 3}};
    return mesh;
}

Mesh MakeTorus(float majorRadius, float minorRadius, int slices, int sides) {
    Mesh mesh;
    mesh.name = "环";

    for (int i = 0; i <= slices; ++i) {
        for (int j = 0; j <= sides; ++j) {
            float u = static_cast<float>(i) / slices;
            float v = static_cast<float>(j) / sides;
            float theta = 2 * pi * u;
            float phi = 2 * pi * v;
            vec3 normal(std::cos(theta) * std::cos(phi), std::sin(phi), std::sin(theta) * std::cos(phi));
            vec3 p(std::cos(theta) * (majorRadius + minorRadius * std::cos(phi)), minorRadius * std::sin(phi),
                   std::sin(theta) * (majorRadius + minorRadius * std::cos(phi)));
            mesh.vertices.push_back({p, normal, vec2(u, v), vec3(1, 1, 1)});
        }
    }

    for (int i = 0; i < slices; ++i) {
        for (int j = 0; j < sides; ++j) {
            auto a = static_cast<std::size_t>(i * (sides + 1) + j), b = a + sides + 1;
            Face(mesh, a, a + 1, b);
            Face(mesh, a + 1, b + 1, b);
        }
    }

    return mesh;
}

void AppendMesh(Mesh& destination, const Mesh& source, const Mat4& transform) {
    auto base = destination.vertices.size();
    for (auto v : source.vertices) {
        v.position = XYZ(transform * vec4(v.position.GetX(), v.position.GetY(), v.position.GetZ(), 1));
        v.normal = TransformNormal(transform, v.normal);
        destination.vertices.push_back(v);
    }

    for (const auto& t : source.triangles) {
        destination.triangles.push_back({base + t[0], base + t[1], base + t[2]});
    }
}

void SaveOBJ(const Mesh& mesh, const std::filesystem::path& path) {
    std::ofstream out(path);
    if (!out) {
        throw std::runtime_error("无法保存示例 OBJ");
    }

    out << "# 本项目原创程序化模型，可按 MIT 许可使用。\n" << std::setprecision(9);
    for (const auto& v : mesh.vertices) {
        out << "v " << v.position.GetX() << ' ' << v.position.GetY() << ' ' << v.position.GetZ() << '\n';
    }

    for (const auto& v : mesh.vertices) {
        out << "vt " << v.uv.x << ' ' << v.uv.y << '\n';
    }

    for (const auto& v : mesh.vertices) {
        out << "vn " << v.normal.GetX() << ' ' << v.normal.GetY() << ' ' << v.normal.GetZ() << '\n';
    }

    for (const auto& t : mesh.triangles) {
        out << "f";
        for (auto index : t) {
            auto n = index + 1;
            out << ' ' << n << '/' << n << '/' << n;
        }

        out << '\n';
    }

    if (!out) {
        throw std::runtime_error("保存示例 OBJ 失败");
    }
}
