#include "roomcraft/camera/Camera.hpp"

#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

namespace rc {
namespace {

constexpr glm::vec3 up{0, 1, 0};

glm::vec3 heading(float yaw, float pitch) {
    const float y = glm::radians(yaw);
    const float p = glm::radians(pitch);
    return {std::cos(y) * std::cos(p), std::sin(p), std::sin(y) * std::cos(p)};
}

float topHalfHeight(const Room& room, float aspect, float zoom) {
    return 0.58f * std::max(room.size.z, room.size.x / aspect) / zoom;
}

}

const char* cameraName(CameraMode mode) {
    switch (mode) {
        case CameraMode::Top: return "Superior";
        case CameraMode::FirstPerson: return "Primera persona";
        case CameraMode::Orbit: return "Orbital";
    }
    return "";
}

CameraFrame TopCamera::frame(const Room& room, float aspect) const {
    const float half = topHalfHeight(room, aspect, zoom);
    const glm::vec3 eye{center.x, room.size.y + 10.0f, center.y};
    return {glm::lookAt(eye, eye - up, glm::vec3(0, 0, -1)),
            glm::ortho(-half * aspect, half * aspect, -half, half, 0.05f, 100.0f),
            eye, up, true};
}

void TopCamera::pan(const glm::vec2& delta, float viewportHeight, const Room& room, float aspect) {
    center -= delta * (2.0f * topHalfHeight(room, aspect, zoom) / viewportHeight);
    center = glm::clamp(center, -glm::vec2(room.size.x, room.size.z),
                        glm::vec2(room.size.x, room.size.z));
}

CameraFrame FirstPersonCamera::frame(const Room& room, float aspect) const {
    const glm::vec3 eye{position.x, std::min(1.65f, room.size.y - 0.12f), position.y};
    return {glm::lookAt(eye, eye + heading(yaw, pitch), up),
            glm::perspective(glm::radians(fov), aspect, 0.06f, 100.0f), eye, {}, false};
}

void FirstPersonCamera::constrain(const Room& room) {
    const glm::vec2 limit = glm::vec2(room.size.x, room.size.z) * 0.5f - glm::vec2(0.14f);
    position = glm::clamp(position, -limit, limit);
}

void FirstPersonCamera::move(const glm::vec2& direction, float dt, const Room& room) {
    const auto front = heading(yaw, 0.0f);
    const glm::vec2 forward{front.x, front.z};
    const glm::vec2 right{-front.z, front.x};
    const glm::vec2 motion = forward * direction.y + right * direction.x;
    const float length = glm::length(motion);
    if (length > 0.0f) position += motion / std::max(1.0f, length) * (2.4f * dt);
    constrain(room);
}

CameraFrame OrbitCamera::frame(const Room& room, float aspect) const {
    constexpr float fov = 44.0f;
    const float fit = glm::length(room.size) * 0.5f / std::tan(glm::radians(fov * 0.5f));
    const glm::vec3 target{0, room.size.y * 0.27f, 0};
    const glm::vec3 eye = target + heading(yaw, pitch) * (fit / (zoom * std::min(aspect, 1.0f)));
    return {glm::lookAt(eye, target, up),
            glm::perspective(glm::radians(fov), aspect, 0.08f, 300.0f), eye, {}, false};
}

CameraFrame Cameras::frame(const Room& room, float aspect) const {
    switch (mode) {
        case CameraMode::Top: return top.frame(room, aspect);
        case CameraMode::FirstPerson: return first.frame(room, aspect);
        case CameraMode::Orbit: return orbit.frame(room, aspect);
    }
    return {};
}

void Cameras::drag(const glm::vec2& delta, float viewportHeight, const Room& room, float aspect) {
    switch (mode) {
        case CameraMode::Top:
            top.pan(delta, viewportHeight, room, aspect);
            break;
        case CameraMode::FirstPerson:
            first.yaw = std::remainder(first.yaw + delta.x * 0.16f, 360.0f);
            first.pitch = glm::clamp(first.pitch - delta.y * 0.16f, -88.0f, 88.0f);
            break;
        case CameraMode::Orbit:
            orbit.yaw = std::remainder(orbit.yaw - delta.x * 0.28f, 360.0f);
            orbit.pitch = glm::clamp(orbit.pitch + delta.y * 0.25f, 8.0f, 86.0f);
            break;
    }
}

void Cameras::scroll(float steps) {
    const float factor = std::exp(glm::clamp(steps, -20.0f, 20.0f) * 0.12f);
    switch (mode) {
        case CameraMode::Top: top.zoom = glm::clamp(top.zoom * factor, 0.35f, 5.0f); break;
        case CameraMode::FirstPerson: first.fov = glm::clamp(first.fov / factor, 30.0f, 92.0f); break;
        case CameraMode::Orbit: orbit.zoom = glm::clamp(orbit.zoom * factor, 0.38f, 2.8f); break;
    }
}

}
