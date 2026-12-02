#include "geometry/ObjLoader.hpp"
#include "math/Math.hpp"
#include <fstream>
#include <sstream>
#include <charconv>

namespace {
int Index(const std::string& text, std::size_t count) {
    if (text.empty()) {
        return -1;
    }

    int raw = 0;
    const char* begin = text.data() + (text.front() == '+' ? 1 : 0);
    auto parsed = std::from_chars(begin, text.data() + text.size(), raw);

    if (parsed.ec != std::errc{} || parsed.ptr != text.data() + text.size() || raw == 0) {
        throw std::runtime_error("OBJ 索引格式错误");
    }

    int index = raw > 0 ? raw - 1 : static_cast<int>(count) + raw;
    if (index < 0 || static_cast<std::size_t>(index) >= count) {
        throw std::runtime_error("OBJ 索引越界");
    }

    return index;
}

struct Corner {
    int p = -1;
    int t = -1;
    int n = -1;
};

Corner ParseCorner(const std::string& token, std::size_t p, std::size_t t, std::size_t n) {
    std::string fields[3];
    std::size_t start = 0;

    for (int i = 0; i < 3; ++i) {
        auto slash = token.find('/', start);
        fields[i] = token.substr(start, slash == std::string::npos ? slash : slash - start);

        if (slash == std::string::npos) {
            break;
        }

        if (i == 2) {
            throw std::runtime_error("OBJ 面字段过多");
        }

        start = slash + 1;
    }

    Corner c{Index(fields[0], p), Index(fields[1], t), Index(fields[2], n)};
    if (c.p < 0) {
        throw std::runtime_error("OBJ 面缺少位置索引");
    }

    return c;
}
}

Mesh LoadOBJ(std::istream& input, const std::string& name) {
    Mesh mesh;
    mesh.name = name;
    std::vector<vec3> positions, normals;
    std::vector<vec2> uv;
    std::string line;
    int lineNumber = 0;

    while (std::getline(input, line)) {
        ++lineNumber;
        try {
            std::istringstream row(line);
            std::string type;
            row >> type;

            if (type.empty() || type[0] == '#') {
                continue;
            }

            float x;
            float y;
            float z;

            if (type == "v" || type == "vn") {
                if (!(row >> x >> y >> z) || !std::isfinite(x + y + z)) {
                    throw std::runtime_error("坐标无效");
                }

                if (type == "v") {
                    positions.emplace_back(x, y, z);
                } else {
                    normals.push_back(SafeNormalize(vec3(x, y, z)));
                }
            } else if (type == "vt") {
                if (!(row >> x >> y) || !std::isfinite(x + y)) {
                    throw std::runtime_error("UV 无效");
                }

                uv.emplace_back(x, y);
            } else if (type == "f") {
                std::vector<Corner> face;
                std::string token;

                while (row >> token) {
                    if (token[0] == '#') {
                        break;
                    }

                    face.push_back(ParseCorner(token, positions.size(), uv.size(), normals.size()));
                }

                if (face.size() < 3) {
                    throw std::runtime_error("面至少需要三个顶点");
                }

                for (std::size_t i = 1; i + 1 < face.size(); ++i) {
                    Corner corners[3] = {face[0], face[i], face[i + 1]};
                    vec3 normal =
                        SafeNormalize((positions[corners[1].p] - positions[corners[0].p])
                                          .Cross(positions[corners[2].p] - positions[corners[0].p]));
                    if (normal.Length() < 1e-8f) {
                        continue;
                    }

                    std::size_t base = mesh.vertices.size();
                    for (const auto& c : corners) {
                        Vertex v;
                        v.position = positions[c.p];
                        v.normal = c.n >= 0 ? normals[c.n] : normal;

                        if (v.normal.Length() < 1e-8f) {
                            throw std::runtime_error("OBJ 面引用了零法线");
                        }

                        if (c.t >= 0) {
                            v.uv = uv[c.t];
                        }

                        mesh.vertices.push_back(v);
                    }

                    mesh.triangles.push_back({base, base + 1, base + 2});
                }
            }
        } catch (const std::runtime_error& error) {
            throw std::runtime_error(name + ":" + std::to_string(lineNumber) + ": " + error.what());
        }
    }

    if (input.bad()) {
        throw std::runtime_error("读取 OBJ 失败: " + name);
    }

    if (mesh.triangles.empty()) {
        throw std::runtime_error("OBJ 没有可渲染三角形: " + name);
    }

    return mesh;
}

Mesh LoadOBJ(const std::filesystem::path& filename) {
    std::ifstream file(filename);
    
    if (!file) {
        throw std::runtime_error("无法打开 OBJ: " + filename.u8string());
    }
    
    return LoadOBJ(file, filename.u8string());
}
