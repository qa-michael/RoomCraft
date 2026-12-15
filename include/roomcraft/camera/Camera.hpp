#pragma once

#include "roomcraft/scene/Room.hpp"

namespace rc {

enum class CameraMode { Top, FirstPerson, Orbit };
const char* cameraName(CameraMode mode);

struct CameraFrame {
    glm::mat4 view{1.0f};
    glm::mat4 projection{1.0f};
    glm::vec3 eye{};
    glm::vec3 towardEye{}; // constant viewing vector for orthographic lighting
    bool orthographic = false;
};

struct TopCamera {
    glm::vec2 center{0.0f};
    float zoom = 1.0f;
    CameraFrame frame(const Room& room, float aspect) const;
    void pan(const glm::vec2& delta, float viewportHeight, const Room& room, float aspect);
};

struct FirstPersonCamera {
    glm::vec2 position{0.0f, 1.7f}; // X, Z in meters
    float yaw = -90.0f;
    float pitch = -8.0f;
    float fov = 66.0f;
    CameraFrame frame(const Room& room, float aspect) const;
    void move(const glm::vec2& direction, float dt, const Room& room);
    void constrain(const Room& room);
};

struct OrbitCamera {
    float yaw = 45.0f;
    float pitch = 34.0f;
    float zoom = 1.0f;
    CameraFrame frame(const Room& room, float aspect) const;
};

struct Cameras {
    CameraMode mode = CameraMode::Orbit;
    TopCamera top;
    FirstPersonCamera first;
    OrbitCamera orbit;

    CameraFrame frame(const Room& room, float aspect) const;
    void drag(const glm::vec2& delta, float viewportHeight, const Room& room, float aspect);
    void scroll(float steps);
};

}
