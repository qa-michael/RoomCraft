#include "roomcraft/scene/Transform.hpp"

#include <glm/gtc/matrix_transform.hpp>
#include <limits>
#include <initializer_list>

namespace rc {

glm::mat4 Transform::matrix() const {
    const glm::mat4 identity(1.0f);
    const auto translation = glm::translate(identity, position);
    const auto rotation = glm::rotate(identity, glm::radians(yaw), glm::vec3(0, 1, 0));
    const auto scaling = glm::scale(identity, scale);
    // Column vectors encounter scale first, then rotation, then translation.
    return translation * rotation * scaling;
}

Bounds transformBounds(const Bounds& bounds, const glm::mat4& matrix) {
    const float infinity = std::numeric_limits<float>::infinity();
    Bounds result{glm::vec3(infinity), glm::vec3(-infinity)};
    for (float x : {bounds.min.x, bounds.max.x}) {
        for (float y : {bounds.min.y, bounds.max.y}) {
            for (float z : {bounds.min.z, bounds.max.z}) {
                const glm::vec3 point = matrix * glm::vec4(x, y, z, 1.0f);
                result.min = glm::min(result.min, point);
                result.max = glm::max(result.max, point);
            }
        }
    }
    return result;
}

}
