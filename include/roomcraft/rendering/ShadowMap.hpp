#pragma once

#include <glad/gl.h>
#include <glm/glm.hpp>

namespace rc {

class ShadowMap {
public:
    static constexpr int resolution = 1024;
    static constexpr float nearPlane = 0.025f;
    ShadowMap();
    ~ShadowMap();
    ShadowMap(const ShadowMap&) = delete;
    ShadowMap& operator=(const ShadowMap&) = delete;

    glm::mat4 beginFace(int face, const glm::vec3& lightPosition, float farPlane) const;
    GLuint texture() const { return cubemap_; }

private:
    GLuint framebuffer_{};
    GLuint cubemap_{};
};

}
