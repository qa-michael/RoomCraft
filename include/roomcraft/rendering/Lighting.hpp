#pragma once

#include <glm/glm.hpp>

namespace rc {

struct PointLight {
    glm::vec3 position{0.3f, 2.55f, 0.35f};
    glm::vec3 color{1.0f, 0.94f, 0.84f};
    float intensity = 4.3f;
    glm::vec3 attenuation{1.0f, 0.22f, 0.18f}; // constant, linear, quadratic
    float ambient = 0.48f;
    bool enabled = true;
    bool shadows = true;
};

}
