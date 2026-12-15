#include "roomcraft/interaction/RayCasting.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace rc {

Ray makeWorldRay(const glm::vec2& cursor, const Viewport& viewport, const CameraFrame& camera) {
    const glm::vec2 uv = (cursor - viewport.origin) / viewport.size;
    const glm::vec2 ndc{2.0f * uv.x - 1.0f, 1.0f - 2.0f * uv.y};
    const glm::mat4 inverseProjection = glm::inverse(camera.projection);
    const glm::mat4 inverseView = glm::inverse(camera.view);
    // OpenGL's near and far planes are z=-1 and z=+1 in NDC.
    // Undo P and V on both homogeneous points, then divide by w.
    const glm::vec4 near = inverseView * (inverseProjection * glm::vec4(ndc, -1.0f, 1.0f));
    const glm::vec4 far = inverseView * (inverseProjection * glm::vec4(ndc, 1.0f, 1.0f));
    const glm::vec3 origin = glm::vec3(near) / near.w;
    return {origin, glm::normalize(glm::vec3(far) / far.w - origin)};
}

std::optional<float> intersectAabb(const Ray& ray, const Bounds& bounds) {
    float enter = 0.0f;
    float exit = std::numeric_limits<float>::infinity();
    // Each slab restricts the t interval of O + tD. The common interval is the hit.
    for (int axis = 0; axis < 3; ++axis) {
        const float offset = ray.origin[axis];
        const float direction = ray.direction[axis];
        if (std::abs(direction) < 1.0e-7f) {
            if (offset < bounds.min[axis] || offset > bounds.max[axis]) return std::nullopt;
            continue;
        }
        float first = (bounds.min[axis] - offset) / direction;
        float last = (bounds.max[axis] - offset) / direction;
        if (first > last) std::swap(first, last);
        enter = std::max(enter, first);
        exit = std::min(exit, last);
        if (enter > exit) return std::nullopt;
    }
    return enter;
}

std::optional<glm::vec3> intersectFloor(const Ray& ray) {
    if (std::abs(ray.direction.y) < 1.0e-7f) return std::nullopt;
    const float t = -ray.origin.y / ray.direction.y; // solve O.y + t * D.y = 0
    if (t < 0.0f) return std::nullopt;
    return ray.origin + t * ray.direction;
}

}
