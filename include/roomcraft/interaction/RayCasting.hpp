#pragma once

#include "roomcraft/camera/Camera.hpp"
#include "roomcraft/scene/Transform.hpp"

#include <optional>

namespace rc {

struct Ray {
    glm::vec3 origin;
    glm::vec3 direction;
};

struct Viewport {
    glm::vec2 origin;
    glm::vec2 size;
    bool hovered = false;
};

Ray makeWorldRay(const glm::vec2& cursor, const Viewport& viewport, const CameraFrame& camera);
std::optional<float> intersectAabb(const Ray& ray, const Bounds& bounds);
std::optional<glm::vec3> intersectFloor(const Ray& ray);

}
