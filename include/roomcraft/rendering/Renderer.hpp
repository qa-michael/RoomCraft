#pragma once

#include "roomcraft/camera/Camera.hpp"
#include "roomcraft/rendering/Model.hpp"
#include "roomcraft/rendering/RenderTarget.hpp"
#include "roomcraft/rendering/Shader.hpp"
#include "roomcraft/rendering/ShadowMap.hpp"
#include "roomcraft/rendering/Texture.hpp"
#include "roomcraft/scene/Scene.hpp"

#include <map>
#include <memory>
#include <optional>

namespace rc {

class Renderer {
public:
    Renderer(const Catalog& catalog, const std::filesystem::path& resources);
    void render(const Scene& scene, const Cameras& cameras, ObjectId selected, int width, int height);
    GLuint colorTexture() const { return target_.color(); }
    void invalidateShadows() { shadowState_.reset(); }

private:
    struct ShadowState {
        std::uint64_t geometry;
        glm::vec3 light;
        glm::vec3 size;
        bool ceiling;
    };

    void drawShadowFaces(const Scene& scene, const std::array<glm::mat4, 6>& panels);
    void drawLit(const Mesh& mesh, const glm::mat4& model, const Material& material,
                 const Finish& finish = {}, GLuint texture = 0, glm::vec2 repeat = glm::vec2(1.0f));
    void drawOverlays(const Scene& scene, const CameraFrame& camera, ObjectId selected);

    RenderTarget target_;
    ShadowMap shadows_;
    Shader lighting_;
    Shader depth_;
    Shader flat_;
    Mesh quad_;
    Mesh boxLines_;
    Mesh sphere_;
    std::optional<Mesh> grid_;
    glm::vec2 gridSize_{0.0f};
    std::vector<Model> models_;
    std::array<std::unique_ptr<Texture>, floorStyles.size()> floors_;
    std::map<std::filesystem::path, std::unique_ptr<Texture>> textures_;
    std::optional<ShadowState> shadowState_;
    float shadowFar_ = 20.0f;
};

}
