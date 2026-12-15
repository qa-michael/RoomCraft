#include "roomcraft/interaction/SelectionManager.hpp"

#include <limits>

namespace rc {

ObjectId SelectionManager::pick(const Scene& scene, const Ray& ray) {
    float nearest = std::numeric_limits<float>::infinity();
    ObjectId selected = 0;
    for (const auto& object : scene.objects()) {
        const glm::mat4 inverseModel = glm::inverse(object.transform.matrix());
        // w=1 translates a point; w=0 keeps a direction free of translation.
        // Keep the transformed direction's length so t remains in world meters.
        const Ray local{inverseModel * glm::vec4(ray.origin, 1.0f),
                        inverseModel * glm::vec4(ray.direction, 0.0f)};
        const auto distance = intersectAabb(local, scene.catalog().model(object.model).bounds);
        if (distance && *distance < nearest) {
            nearest = *distance;
            selected = object.id;
        }
    }
    return selected;
}

}
