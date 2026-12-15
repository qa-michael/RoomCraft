#pragma once

#include "roomcraft/rendering/Lighting.hpp"
#include "roomcraft/rendering/ModelData.hpp"
#include "roomcraft/scene/Room.hpp"

#include <array>
#include <cstdint>
#include <string_view>

namespace rc {

struct Furniture {
    const char* key;
    const char* name;
    const char* category;
};

inline constexpr std::array<Furniture, 8> furniture{{
    {"bed", "Cama", "Dormitorio"},
    {"desk", "Escritorio", "Trabajo"},
    {"chair", "Silla", "Asientos"},
    {"sofa", "Sofá", "Asientos"},
    {"table", "Mesa", "Superficies"},
    {"shelf", "Estante", "Almacenaje"},
    {"lamp", "Lámpara", "Iluminación"},
    {"plant", "Planta", "Decoración"},
}};

class Catalog {
public:
    explicit Catalog(const std::filesystem::path& modelDirectory);
    const ModelData& model(std::size_t index) const { return models_.at(index); }
    std::size_t index(std::string_view key) const;

private:
    std::array<ModelData, furniture.size()> models_;
};

using ObjectId = std::uint64_t;

struct SceneObject {
    ObjectId id = 0;
    std::size_t model = 0;
    Transform transform;
    Finish finish;
};

class Scene {
public:
    explicit Scene(const Catalog& catalog) : catalog_(&catalog) {}

    Room room;
    PointLight light;

    std::uint64_t geometryRevision() const { return geometryRevision_; }
    const Catalog& catalog() const { return *catalog_; }
    const std::vector<SceneObject>& objects() const { return objects_; }
    const SceneObject* find(ObjectId id) const;
    ObjectId add(std::size_t model, const glm::vec2& position);
    ObjectId duplicate(ObjectId id);
    void remove(ObjectId id);
    void setTransform(ObjectId id, const Transform& transform);
    void setFinish(ObjectId id, const Finish& finish);
    void resize(const glm::vec3& size);
    void clear();
    void restore(SceneObject object);

private:
    SceneObject* findMutable(ObjectId id);
    void constrain(SceneObject& object) const;
    ObjectId nextAvailableId() const;
    const Catalog* catalog_;
    std::vector<SceneObject> objects_;
    std::uint64_t geometryRevision_ = 0;
    ObjectId nextId_ = 1;
};

}
