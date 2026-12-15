#pragma once

#include <filesystem>
#include <glm/glm.hpp>

namespace rc {

struct Material {
    glm::vec3 color{1.0f};
    glm::vec3 ambient{1.0f};
    glm::vec3 diffuse{1.0f};
    glm::vec3 specular{0.30f};
    float shininess = 32.0f;
    std::filesystem::path diffuseTexture;
};

struct Finish {
    glm::vec3 tint{1.0f};
    float ambient = 1.0f;
    float diffuse = 1.0f;
    float specular = 1.0f;
    float gloss = 1.0f;
};

}
