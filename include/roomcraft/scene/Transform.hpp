#pragma once

#include <glm/glm.hpp>

namespace rc {

struct Bounds {
    glm::vec3 min;
    glm::vec3 max;
};

struct Transform {
    glm::vec3 position{0.0f};
    float yaw = 0.0f; // degrees around +Y
    glm::vec3 scale{1.0f};

    glm::mat4 matrix() const;
};

Bounds transformBounds(const Bounds& bounds, const glm::mat4& matrix);

}
