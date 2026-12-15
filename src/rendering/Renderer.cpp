#include "roomcraft/rendering/Renderer.hpp"

#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

namespace rc {
namespace {

Mesh makeQuad() {
    const glm::vec3 n(0, 1, 0);
    return Mesh({{{-.5f, 0, -.5f}, n, {0, 0}}, {{-.5f, 0, .5f}, n, {0, 1}},
                 {{.5f, 0, .5f}, n, {1, 1}}, {{.5f, 0, -.5f}, n, {1, 0}}},
                {0, 1, 2, 0, 2, 3});
}

Mesh makeBoxLines() {
    return Mesh({{{-.5f, -.5f, -.5f}}, {{.5f, -.5f, -.5f}},
                 {{.5f, -.5f, .5f}}, {{-.5f, -.5f, .5f}},
                 {{-.5f, .5f, -.5f}}, {{.5f, .5f, -.5f}},
                 {{.5f, .5f, .5f}}, {{-.5f, .5f, .5f}}},
                {0, 1, 1, 2, 2, 3, 3, 0, 4, 5, 5, 6, 6, 7, 7, 4, 0, 4, 1, 5, 2, 6, 3, 7}, GL_LINES);
}

Mesh makeSphere() {
    constexpr int rings = 12;
    constexpr int segments = 24;
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
    for (int i = 0; i <= rings; ++i) {
        const float phi = glm::pi<float>() * i / rings;
        for (int j = 0; j <= segments; ++j) {
            const float theta = glm::two_pi<float>() * j / segments;
            const glm::vec3 p{std::sin(phi) * std::cos(theta), std::cos(phi),
                              std::sin(phi) * std::sin(theta)};
            vertices.push_back({p, p, {float(j) / segments, float(i) / rings}});
        }
    }
    for (int i = 0; i < rings; ++i) {
        for (int j = 0; j < segments; ++j) {
            const std::uint32_t a = i * (segments + 1) + j;
            const std::uint32_t b = a + segments + 1;
            indices.insert(indices.end(), {a, a + 1, b, a + 1, b + 1, b});
        }
    }
    return Mesh(vertices, indices);
}

Mesh makeGrid(const glm::vec2& size) {
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
    const glm::vec2 half = size * 0.5f;
    auto line = [&](glm::vec3 a, glm::vec3 b) {
        const auto index = static_cast<std::uint32_t>(vertices.size());
        vertices.push_back({a});
        vertices.push_back({b});
        indices.insert(indices.end(), {index, index + 1});
    };
    constexpr float y = 0.0025f;
    for (float x = std::ceil(-half.x * 2) * .5f; x <= half.x; x += .5f) {
        line({x, y, -half.y}, {x, y, half.y});
    }
    for (float z = std::ceil(-half.y * 2) * .5f; z <= half.y; z += .5f) {
        line({-half.x, y, z}, {half.x, y, z});
    }
    return Mesh(vertices, indices, GL_LINES);
}

glm::mat4 panel(glm::vec3 center, float width, float length, float angle, glm::vec3 axis) {
    const auto translation = glm::translate(glm::mat4(1.0f), center);
    return glm::scale(glm::rotate(translation, glm::radians(angle), axis),
                      glm::vec3(width, 1.0f, length));
}

std::array<glm::mat4, 6> roomPanels(const Room& room) {
    const float w = room.size.x, h = room.size.y, d = room.size.z;
    const auto half = room.halfSize();
    constexpr glm::vec3 x(1, 0, 0), z(0, 0, 1);
    // Floor, then north/east/south/west with inward normals, then the ceiling.
    return {
        panel({0, 0, 0}, w, d, 0, x),
        panel({0, half.y, -half.z}, w, h, 90, x),
        panel({half.x, half.y, 0}, h, d, 90, z),
        panel({0, half.y, half.z}, w, h, -90, x),
        panel({-half.x, half.y, 0}, h, d, -90, z),
        panel({0, h, 0}, w, d, 180, x),
    };
}

bool showWall(std::size_t wall, CameraMode mode, const glm::vec3& eye) {
    if (mode == CameraMode::FirstPerson) return true;
    if (mode == CameraMode::Top) return false;
    const std::array<bool, 4> behind{{eye.z >= 0, eye.x < 0, eye.z < 0, eye.x >= 0}};
    return behind[wall];
}

glm::vec3 srgbToLinear(glm::vec3 color) {
    color = glm::clamp(color, glm::vec3(0), glm::vec3(1));
    for (int i = 0; i < 3; ++i) {
        color[i] = color[i] <= .04045f ? color[i] / 12.92f
                                      : std::pow((color[i] + .055f) / 1.055f, 2.4f);
    }
    return color;
}

}

Renderer::Renderer(const Catalog& catalog, const std::filesystem::path& resources)
    : lighting_(resources / "shaders/lighting.vert", resources / "shaders/lighting.frag"),
      depth_(resources / "shaders/shadow.vert", resources / "shaders/shadow.frag"),
      flat_(resources / "shaders/outline.vert", resources / "shaders/outline.frag"),
      quad_(makeQuad()), boxLines_(makeBoxLines()), sphere_(makeSphere()) {
    models_.reserve(furniture.size());
    for (std::size_t index = 0; index < furniture.size(); ++index) {
        models_.emplace_back(catalog.model(index));
        for (const auto& batch : models_.back().batches()) {
            const auto& path = batch.material.diffuseTexture;
            if (!path.empty() && textures_.find(path) == textures_.end()) {
                textures_.emplace(path, std::make_unique<Texture>(path));
            }
        }
    }
    for (std::size_t i = 0; i < floorStyles.size(); ++i) {
        floors_[i] = std::make_unique<Texture>(resources / "assets/textures" / floorStyles[i].file);
    }
}

void Renderer::drawShadowFaces(const Scene& scene, const std::array<glm::mat4, 6>& panels) {
    const ShadowState state{scene.geometryRevision(), scene.light.position, scene.room.size,
                            scene.room.ceiling};
    if (shadowState_ && shadowState_->geometry == state.geometry && shadowState_->light == state.light &&
        shadowState_->size == state.size && shadowState_->ceiling == state.ceiling) return;

    const glm::vec3 half = scene.room.halfSize();
    const glm::vec3 reach{half.x + std::abs(state.light.x),
                          glm::max(std::abs(state.light.y), std::abs(state.size.y - state.light.y)),
                          half.z + std::abs(state.light.z)};
    shadowFar_ = glm::length(reach) + 1.0f;

    depth_.use();
    depth_.set("lightPosition", state.light);
    depth_.set("shadowFar", shadowFar_);
    glDisable(GL_CULL_FACE);
    for (int face = 0; face < 6; ++face) {
        depth_.set("lightViewProjection", shadows_.beginFace(face, state.light, shadowFar_));
        for (std::size_t i = 0; i < (scene.room.ceiling ? panels.size() : panels.size() - 1); ++i) {
            depth_.set("model", panels[i]);
            quad_.draw();
        }
        for (const auto& object : scene.objects()) {
            depth_.set("model", object.transform.matrix());
            for (const auto& batch : models_.at(object.model).batches()) batch.mesh.draw();
        }
    }
    glEnable(GL_CULL_FACE);
    shadowState_ = state;
}

void Renderer::drawLit(const Mesh& mesh, const glm::mat4& model, const Material& material,
                       const Finish& finish, GLuint texture, glm::vec2 repeat) {
    lighting_.set("model", model);
    lighting_.set("normalMatrix", glm::transpose(glm::inverse(glm::mat3(model))));
    lighting_.set("uvRepeat", repeat);
    lighting_.set("baseColor", srgbToLinear(material.color * finish.tint));
    lighting_.set("ka", material.ambient * finish.ambient);
    lighting_.set("kd", material.diffuse * finish.diffuse);
    lighting_.set("ks", material.specular * finish.specular);
    lighting_.set("shininess", glm::max(1.0f, material.shininess * finish.gloss));
    if (!material.diffuseTexture.empty()) texture = textures_.at(material.diffuseTexture)->id();
    lighting_.set("textured", texture != 0 ? 1 : 0);
    // Keep the sampler complete even for a material that skips its texture sample.
    glBindTexture(GL_TEXTURE_2D, texture ? texture : floors_.front()->id());
    mesh.draw();
}

void Renderer::drawOverlays(const Scene& scene, const CameraFrame& camera, ObjectId selected) {
    flat_.use();
    flat_.set("view", camera.view);
    flat_.set("projection", camera.projection);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    if (scene.room.grid) {
        const glm::vec2 size{scene.room.size.x, scene.room.size.z};
        if (!grid_ || gridSize_ != size) {
            grid_.emplace(makeGrid(size));
            gridSize_ = size;
        }
        flat_.set("model", glm::mat4(1.0f));
        flat_.set("color", glm::vec3(.16f, .18f, .15f));
        flat_.set("opacity", camera.orthographic ? .34f : .22f);
        grid_->draw();
    }

    if (const auto* object = scene.find(selected)) {
        const auto& bounds = scene.catalog().model(object->model).bounds;
        glm::mat4 localBox = glm::translate(glm::mat4(1.0f), (bounds.min + bounds.max) * .5f);
        localBox = glm::scale(localBox, bounds.max - bounds.min + glm::vec3(.025f));
        flat_.set("model", object->transform.matrix() * localBox);
        flat_.set("color", glm::vec3(.96f, .77f, .42f));
        glDisable(GL_DEPTH_TEST);
        flat_.set("opacity", .22f);
        boxLines_.draw();
        glEnable(GL_DEPTH_TEST);
        flat_.set("opacity", 1.0f);
        boxLines_.draw();
    }

    auto marker = glm::translate(glm::mat4(1.0f), scene.light.position);
    marker = glm::scale(marker, glm::vec3(.079f));
    flat_.set("model", marker);
    flat_.set("opacity", 1.0f);
    flat_.set("color", scene.light.enabled ? glm::mix(scene.light.color, glm::vec3(1), .35f)
                                          : glm::vec3(.45f));
    glDisable(GL_CULL_FACE);
    sphere_.draw();
    glEnable(GL_CULL_FACE);
    glDisable(GL_BLEND);
}

void Renderer::render(const Scene& scene, const Cameras& cameras, ObjectId selected, int width, int height) {
    const auto panels = roomPanels(scene.room);
    const auto camera = cameras.frame(scene.room, static_cast<float>(width) / height);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    glDisable(GL_BLEND);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_FRAMEBUFFER_SRGB);
    glClearDepth(1.0);

    const auto& light = scene.light;
    if (light.enabled && light.shadows) drawShadowFaces(scene, panels);

    glActiveTexture(GL_TEXTURE0);
    target_.bind(width, height);
    glClearColor(.101f, .132f, .126f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    lighting_.use();
    lighting_.set("view", camera.view);
    lighting_.set("projection", camera.projection);
    lighting_.set("eye", camera.eye);
    lighting_.set("towardEye", camera.towardEye);
    lighting_.set("orthographic", camera.orthographic ? 1 : 0);
    lighting_.set("lightPosition", light.position);
    lighting_.set("lightColor", srgbToLinear(light.color));
    lighting_.set("lightIntensity", light.intensity);
    lighting_.set("attenuation", light.attenuation);
    lighting_.set("ambientStrength", light.ambient);
    lighting_.set("lightEnabled", light.enabled ? 1 : 0);
    lighting_.set("shadowsEnabled", light.shadows ? 1 : 0);
    lighting_.set("shadowFar", shadowFar_);
    lighting_.set("diffuseTexture", 0);
    lighting_.set("shadowDepth", 1);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_CUBE_MAP, shadows_.texture());
    glActiveTexture(GL_TEXTURE0);

    Material material;
    material.specular = glm::vec3(.12f);
    const auto floor = scene.room.floorStyle;
    const auto& size = scene.room.size;
    drawLit(quad_, panels[0], material, {}, floors_.at(floor)->id(),
            glm::vec2(size.x, size.z) / floorStyles.at(floor).metersPerRepeat);

    material.specular = glm::vec3(.035f);
    for (std::size_t wall = 0; wall < scene.room.wallColors.size(); ++wall) {
        if (!showWall(wall, cameras.mode, camera.eye)) continue;
        material.color = scene.room.wallColors[wall];
        drawLit(quad_, panels[wall + 1], material);
    }
    if (scene.room.ceiling && cameras.mode != CameraMode::Top) {
        material.color = glm::vec3(.87f, .86f, .82f);
        if (cameras.mode == CameraMode::Orbit) glDisable(GL_CULL_FACE);
        drawLit(quad_, panels.back(), material);
        glEnable(GL_CULL_FACE);
    }

    for (const auto& object : scene.objects()) {
        const auto matrix = object.transform.matrix();
        for (const auto& batch : models_.at(object.model).batches()) {
            drawLit(batch.mesh, matrix, batch.material, object.finish);
        }
    }
    drawOverlays(scene, camera, selected);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindVertexArray(0);
}

}
