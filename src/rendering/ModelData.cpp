#include "roomcraft/rendering/ModelData.hpp"

#define TINYOBJLOADER_IMPLEMENTATION
#include <tiny_obj_loader.h>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <limits>
#include <map>
#include <stdexcept>
#include <tuple>

namespace rc {

ModelData ModelData::load(const std::filesystem::path& obj) {
    tinyobj::ObjReaderConfig config;
    config.mtl_search_path = obj.parent_path().string();
    config.triangulate = true;
    tinyobj::ObjReader reader;
    if (!reader.ParseFromFile(obj.string(), config)) {
        throw std::runtime_error(obj.string() + ": " + reader.Error());
    }
    if (!reader.Warning().empty()) std::cerr << reader.Warning();

    const auto& source = reader.GetAttrib();
    auto position = [&](int index) {
        const auto offset = static_cast<std::size_t>(index) * 3;
        return glm::vec3(source.vertices.at(offset), source.vertices.at(offset + 1),
                         source.vertices.at(offset + 2));
    };
    const float infinity = std::numeric_limits<float>::infinity();
    ModelData data{{glm::vec3(infinity), glm::vec3(-infinity)}, {}};
    using VertexKey = std::tuple<int, int, int, std::size_t>;
    std::vector<std::map<VertexKey, std::uint32_t>> vertexMaps;
    std::map<int, std::size_t> parts;
    std::size_t faceNumber = 0;
    for (const auto& shape : reader.GetShapes()) {
        std::size_t offset = 0;
        for (std::size_t face = 0; face < shape.mesh.num_face_vertices.size(); ++face) {
            const auto count = shape.mesh.num_face_vertices[face];
            const auto start = offset;
            offset += count;
            ++faceNumber;
            if (count != 3) throw std::runtime_error("Cara OBJ sin triangular: " + obj.string());

            const auto& corner = shape.mesh.indices;
            const glm::vec3 a = position(corner[start].vertex_index);
            const glm::vec3 b = position(corner[start + 1].vertex_index);
            const glm::vec3 c = position(corner[start + 2].vertex_index);
            const glm::vec3 cross = glm::cross(b - a, c - a);
            if (glm::dot(cross, cross) < 1.0e-16f) continue;
            const glm::vec3 faceNormal = glm::normalize(cross);

            const int id = shape.mesh.material_ids[face];
            const auto [part, inserted] = parts.try_emplace(id, data.parts.size());
            if (inserted) {
                Material material;
                if (id >= 0) {
                    const auto& mtl = reader.GetMaterials().at(id);
                    material.color = glm::make_vec3(mtl.diffuse);
                    // Ka describes the ambient term. Kd supplies the sRGB base pigment.
                    material.ambient = glm::make_vec3(mtl.ambient);
                    material.specular = glm::make_vec3(mtl.specular);
                    material.shininess = glm::max(1.0f, mtl.shininess);
                    if (!mtl.diffuse_texname.empty()) {
                        material.diffuseTexture = obj.parent_path() / mtl.diffuse_texname;
                    }
                }
                data.parts.push_back({material, {}, {}});
                vertexMaps.emplace_back();
            }
            auto& batch = data.parts[part->second];
            auto& cache = vertexMaps[part->second];
            for (std::size_t i = start; i < offset; ++i) {
                const auto& index = corner[i];
                const VertexKey key{index.vertex_index, index.normal_index, index.texcoord_index,
                                    index.normal_index < 0 ? faceNumber : 0};
                const auto [vertex, fresh] = cache.try_emplace(key, batch.vertices.size());
                if (fresh) {
                    Vertex value;
                    value.position = position(index.vertex_index);
                    value.normal = faceNormal;
                    if (index.normal_index >= 0) {
                        const auto n = static_cast<std::size_t>(index.normal_index) * 3;
                        value.normal = glm::normalize(glm::make_vec3(&source.normals.at(n)));
                    }
                    if (index.texcoord_index >= 0) {
                        const auto uv = static_cast<std::size_t>(index.texcoord_index) * 2;
                        value.uv = glm::make_vec2(&source.texcoords.at(uv));
                    }
                    data.bounds.min = glm::min(data.bounds.min, value.position);
                    data.bounds.max = glm::max(data.bounds.max, value.position);
                    batch.vertices.push_back(value);
                }
                batch.indices.push_back(vertex->second);
            }
        }
    }
    if (data.parts.empty()) throw std::runtime_error("Modelo OBJ sin triángulos: " + obj.string());
    return data;
}

}
