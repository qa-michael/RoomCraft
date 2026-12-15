#include "roomcraft/scene/Scene.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

namespace rc {

Catalog::Catalog(const std::filesystem::path& modelDirectory) {
    for (std::size_t index = 0; index < furniture.size(); ++index) {
        models_[index] = ModelData::load(modelDirectory / (std::string(furniture[index].key) + ".obj"));
    }
}

std::size_t Catalog::index(std::string_view key) const {
    for (std::size_t i = 0; i < furniture.size(); ++i) {
        if (key == furniture[i].key) return i;
    }
    throw std::runtime_error("Modelo desconocido: " + std::string(key));
}

const SceneObject* Scene::find(ObjectId id) const {
    const auto it = std::find_if(objects_.begin(), objects_.end(),
                                 [id](const SceneObject& obj) { return obj.id == id; });
    return it == objects_.end() ? nullptr : &*it;
}

SceneObject* Scene::findMutable(ObjectId id) {
    return const_cast<SceneObject*>(std::as_const(*this).find(id));
}

ObjectId Scene::add(std::size_t model, const glm::vec2& position) {
    SceneObject object;
    object.id = nextAvailableId();
    object.model = model;
    object.transform.position = {position.x, 0.0f, position.y};
    restore(object);
    return object.id;
}

ObjectId Scene::duplicate(ObjectId id) {
    const auto* source = find(id);
    if (!source) return 0;
    SceneObject object = *source;
    object.id = nextAvailableId();
    object.transform.position += glm::vec3(0.35f, 0.0f, 0.35f);
    restore(object);
    return object.id;
}

void Scene::remove(ObjectId id) {
    const auto match = [id](const SceneObject& obj) { return obj.id == id; };
    if (find(id)) ++geometryRevision_;
    objects_.erase(std::remove_if(objects_.begin(), objects_.end(), match), objects_.end());
}

void Scene::setTransform(ObjectId id, const Transform& transform) {
    if (auto* object = findMutable(id)) {
        const auto before = object->transform;
        object->transform = transform;
        constrain(*object);
        const auto& after = object->transform;
        if (before.position != after.position || before.yaw != after.yaw || before.scale != after.scale) {
            ++geometryRevision_;
        }
    }
}

void Scene::setFinish(ObjectId id, const Finish& finish) {
    if (auto* object = findMutable(id)) object->finish = finish;
}

void Scene::resize(const glm::vec3& size) {
    const auto constrained = glm::clamp(size, Room::minSize, Room::maxSize);
    if (room.size == constrained) return;
    room.size = constrained;
    ++geometryRevision_;
    for (auto& object : objects_) constrain(object);
}

void Scene::clear() {
    room = Room{};
    light = PointLight{};
    objects_.clear();
    ++geometryRevision_;
    nextId_ = 1;
}

void Scene::restore(SceneObject object) {
    if (object.id == 0 || find(object.id)) {
        throw std::runtime_error("Identificador de mueble inválido o duplicado.");
    }
    constrain(object);
    objects_.push_back(object);
    ++geometryRevision_;
    if (object.id >= nextId_) {
        nextId_ = object.id == std::numeric_limits<ObjectId>::max() ? 1 : object.id + 1;
    }
}

ObjectId Scene::nextAvailableId() const {
    ObjectId id = nextId_;
    while (find(id)) {
        if (++id == 0) id = 1;
    }
    return id;
}

void Scene::constrain(SceneObject& object) const {
    auto& transform = object.transform;
    const Bounds& local = catalog().model(object.model).bounds;
    const glm::vec3 minimumScale(0.15f);
    transform.yaw = std::remainder(transform.yaw, 360.0f);
    transform.scale = glm::clamp(transform.scale, minimumScale, glm::vec3(5.0f));

    // Derive translation limits from all eight corners after rotation and scaling.
    Transform centered = transform;
    centered.position = glm::vec3(0.0f);
    Bounds bounds = transformBounds(local, centered.matrix());
    const glm::vec3 extent = bounds.max - bounds.min;
    if (glm::any(glm::greaterThan(extent, room.size))) {
        // At fixed rotation, the AABB extent is linear in the positive scale components.
        const glm::vec3 requested = centered.scale;
        centered.scale = minimumScale;
        const Bounds smallest = transformBounds(local, centered.matrix());
        const glm::vec3 minimumExtent = smallest.max - smallest.min;
        float amount = 1.0f;
        for (int axis = 0; axis < 3; ++axis) {
            if (extent[axis] > room.size[axis]) {
                amount = std::min(amount, (room.size[axis] - minimumExtent[axis]) /
                                           (extent[axis] - minimumExtent[axis]));
            }
        }
        centered.scale = glm::mix(minimumScale, requested, glm::clamp(amount, 0.0f, 1.0f));
        transform.scale = centered.scale;
        bounds = transformBounds(local, centered.matrix());
    }

    const glm::vec3 half = room.halfSize();
    for (int axis : {0, 2}) {
        const float low = -half[axis] - bounds.min[axis];
        const float high = half[axis] - bounds.max[axis];
        transform.position[axis] = glm::clamp(transform.position[axis], low, std::max(low, high));
    }
    transform.position.y = -bounds.min.y;
}

}
