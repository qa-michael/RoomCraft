#pragma once

#include "roomcraft/rendering/Material.hpp"
#include "roomcraft/scene/Transform.hpp"

#include <cstdint>
#include <vector>

namespace rc {

struct Vertex {
    glm::vec3 position{};
    glm::vec3 normal{};
    glm::vec2 uv{};
};

struct ModelPart {
    Material material;
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
};

struct ModelData {
    Bounds bounds;
    std::vector<ModelPart> parts;

    static ModelData load(const std::filesystem::path& obj);
};

}
