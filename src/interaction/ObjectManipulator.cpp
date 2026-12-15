#include "roomcraft/interaction/ObjectManipulator.hpp"

namespace rc {

void ObjectManipulator::begin(const Scene& scene, ObjectId id, const Ray& ray) {
    end();
    const auto* object = scene.find(id);
    const auto floor = intersectFloor(ray);
    if (object && floor) {
        object_ = id;
        const auto& p = object->transform.position;
        offset_ = {p.x - floor->x, p.z - floor->z};
    }
}

void ObjectManipulator::update(Scene& scene, const Ray& ray) const {
    const auto* object = scene.find(object_);
    const auto floor = intersectFloor(ray);
    if (object && floor) {
        Transform transform = object->transform;
        transform.position.x = floor->x + offset_.x;
        transform.position.z = floor->z + offset_.y;
        scene.setTransform(object_, transform);
    }
}

void ObjectManipulator::rotate(Scene& scene, ObjectId id, float degrees) {
    if (const auto* object = scene.find(id)) {
        Transform transform = object->transform;
        transform.yaw += degrees;
        scene.setTransform(id, transform);
    }
}

}
