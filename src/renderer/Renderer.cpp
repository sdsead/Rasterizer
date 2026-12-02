#include "renderer/Renderer.hpp"
#include "renderer/Clipper.hpp"
#include <chrono>

namespace {
void DrawInstance(const Instance& object, const Mat4& vp, LinearImage* color, DepthBuffer& depth,
                  const ShadeFunction& shade, RasterOptions options, RenderStats* stats,
                  LinearImage** sampleColors = nullptr, DepthBuffer** sampleDepths = nullptr,
                  DepthPrepass* prepass = nullptr) {
    std::vector<ClipVertex> vertices;
    vertices.reserve(object.mesh.vertices.size());

    for (const auto& v : object.mesh.vertices) {
        auto world = object.model * vec4(v.position.GetX(), v.position.GetY(), v.position.GetZ(), 1);
        ClipVertex out;
        out.clipPosition = vp * world;
        out.worldPosition = XYZ(world);
        out.normal = TransformNormal(object.model, v.normal);
        out.uv = v.uv;
        out.color = v.color;
        vertices.push_back(out);
    }

    for (const auto& triangle : object.mesh.triangles) {
        if (stats) {
            ++stats->inputTriangles;
        }

        auto polygon = ClipFrustum({vertices[triangle[0]], vertices[triangle[1]], vertices[triangle[2]]});
        for (std::size_t i = 1; i + 1 < polygon.size(); ++i) {
            if (polygon[0].clipPosition.GetW() <= 1e-8f || polygon[i].clipPosition.GetW() <= 1e-8f ||
                polygon[i + 1].clipPosition.GetW() <= 1e-8f) {
                continue;
            }

            if (stats) {
                ++stats->outputTriangles;
            }

            auto a = ToScreen(polygon[0], depth.GetWidth(), depth.GetHeight());
            auto b = ToScreen(polygon[i], depth.GetWidth(), depth.GetHeight());
            auto c = ToScreen(polygon[i + 1], depth.GetWidth(), depth.GetHeight());

            if (sampleColors) {
                RasterizeTriangleMSAA(sampleColors, sampleDepths, a, b, c, shade, options, &stats->raster);
            } else {
                if (prepass) {
                    ++prepass->primitive;
                }

                RasterStats* counters =
                    stats ? (prepass && prepass->writing ? &stats->prepass : &stats->raster) : nullptr;
                RasterizeTriangle(color, depth, a, b, c, shade, options, counters, prepass);
            }
        }
    }
}

Framebuffer DepthPicture(const DepthBuffer& depth) {
    float min = 1;
    float max = 0;

    for (int y = 0; y < depth.GetHeight(); ++y) {
        for (int x = 0; x < depth.GetWidth(); ++x) {
            float z = depth.GetDepth(x, y);
            if (std::isfinite(z)) {
                min = std::min(min, z);
                max = std::max(max, z);
            }
        }
    }

    Framebuffer result(depth.GetWidth(), depth.GetHeight());
    for (int y = 0; y < depth.GetHeight(); ++y) {
        for (int x = 0; x < depth.GetWidth(); ++x) {
            float z = depth.GetDepth(x, y);
            float value = std::isfinite(z) ? 1 - (z - min) / std::max(max - min, 1e-6f) : 0;
            result.SetPixel(x, y, EncodeColor(vec3(value, value, value), false));
        }
    }

    return result;
}
}

RenderResult RenderScene(const Scene& scene, const RenderConfig& config) {
    if (config.width < 1 || config.height < 1 || config.width > 4096 || config.height > 4096 ||
        (config.ssaa != 1 && config.ssaa != 2 && config.ssaa != 4) || (config.msaa && config.ssaa != 1) ||
        config.shadowResolution < 16 || config.shadowResolution > 4096) {
        throw std::invalid_argument("渲染尺寸、SSAA 或阴影分辨率不支持");
    }

    if (config.msaa && config.depthPrepass) {
        throw std::invalid_argument("深度预通道暂不支持 MSAA");
    }

    LinearImage color(config.width * config.ssaa, config.height * config.ssaa);
    const bool diagnostic = config.mode == ShadingMode::Normal || config.mode == ShadingMode::UV ||
                            config.mode == ShadingMode::Depth || config.mode == ShadingMode::Wireframe;
    if (diagnostic) {
        color.Clear();
    } else {
        for (int y = 0; y < color.GetHeight(); ++y) {
            for (int x = 0; x < color.GetWidth(); ++x) {
                float t = static_cast<float>(y) / std::max(1, color.GetHeight() - 1);
                // 渐变背景作为展示背景，数值已经在线性空间。
                float vignette =
                    1 - 0.18f * std::pow((x - color.GetWidth() * 0.5f) / (color.GetWidth() * 0.5f), 2.0f);
                color.SetPixel(x, y,
                               (vec3(0.018f, 0.035f, 0.065f) * (1 - t) + vec3(0.16f, 0.22f, 0.28f) * t) *
                                   vignette);
            }
        }
    }

    DepthBuffer depth(color.GetWidth(), color.GetHeight());
    std::unique_ptr<LinearImage> msColors[4];
    std::unique_ptr<DepthBuffer> msDepths[4];
    LinearImage* sampleColors[4]{};
    DepthBuffer* sampleDepths[4]{};

    if (config.msaa) {
        for (int s = 0; s < 4; ++s) {
            msColors[s] = std::make_unique<LinearImage>(color);
            msDepths[s] = std::make_unique<DepthBuffer>(color.GetWidth(), color.GetHeight());
            sampleColors[s] = msColors[s].get();
            sampleDepths[s] = msDepths[s].get();
        }
    }

    ShadowMap shadow(config.shadowResolution, scene.light.ViewProjection(), config.shadowBias,
                     config.shadowFilter);
    if (config.shadows) {
        for (const auto& object : scene.instances) {
            DrawInstance(object, shadow.viewProjection, nullptr, shadow.depth, {}, RasterOptions{false, true},
                         nullptr);
        }
    }

    RenderStats stats;
    const auto vp =
        scene.camera.Projection(static_cast<float>(config.width) / config.height) * scene.camera.View();
    std::unique_ptr<DepthPrepass> prepass;

    if (config.depthPrepass) {
        prepass = std::make_unique<DepthPrepass>(depth.GetWidth(), depth.GetHeight());
        const auto start = std::chrono::steady_clock::now();

        for (const auto& object : scene.instances) {
            DrawInstance(object, vp, nullptr, depth, {},
                         RasterOptions{config.cullBackFaces, config.perspectiveCorrect}, &stats, nullptr,
                         nullptr, prepass.get());
        }

        stats.prepassSeconds =
            std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        stats.inputTriangles = stats.outputTriangles = 0;
        prepass->writing = false;
        prepass->primitive = 0;
    }

    const auto mainStart = std::chrono::steady_clock::now();
    for (const auto& object : scene.instances) {
        ShaderContext context{object.material, scene.camera, scene.light, config,
                              config.shadows ? &shadow : nullptr};
        ShadeFunction shade = [&](const Fragment& f) {
            ++stats.shadedFragments;
            return ShadeFragment(f, context);
        };

        DrawInstance(object, vp, &color, depth, shade,
                     RasterOptions{config.cullBackFaces, config.perspectiveCorrect}, &stats,
                     config.msaa ? sampleColors : nullptr, config.msaa ? sampleDepths : nullptr,
                     prepass.get());
    }

    stats.mainSeconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - mainStart).count();
    if (config.msaa) {
        for (int y = 0; y < color.GetHeight(); ++y) {
            for (int x = 0; x < color.GetWidth(); ++x) {
                vec3 sum(0, 0, 0);
                for (int s = 0; s < 4; ++s) {
                    sum = sum + sampleColors[s]->GetPixel(x, y);
                }

                color.SetPixel(x, y, sum / 4.0f);
            }
        }
    }

    Framebuffer resolved = color.Resolve(config.ssaa, !diagnostic);
    if (config.mode == ShadingMode::Wireframe) {
        for (const auto& object : scene.instances) {
            for (const auto& triangle : object.mesh.triangles) {
                std::vector<ClipVertex> input;
                for (auto index : triangle) {
                    const auto& p = object.mesh.vertices[index].position;
                    ClipVertex v;
                    v.clipPosition = vp * object.model * vec4(p.GetX(), p.GetY(), p.GetZ(), 1);
                    input.push_back(v);
                }

                auto polygon = ClipFrustum(input);
                if (polygon.size() < 3) {
                    continue;
                }
                // 教学线框模式显示全部网格边，包括背面；不是隐藏线算法。
                for (std::size_t i = 0; i < polygon.size(); ++i) {
                    auto a = ToScreen(polygon[i], config.width, config.height);
                    auto b = ToScreen(polygon[(i + 1) % polygon.size()], config.width, config.height);
                    DrawLine(resolved, static_cast<int>(a.x), static_cast<int>(a.y), static_cast<int>(b.x),
                             static_cast<int>(b.y), Color{55, 190, 220});
                }
            }
        }
    }

    return {std::move(resolved), DepthPicture(shadow.depth), stats};
}
