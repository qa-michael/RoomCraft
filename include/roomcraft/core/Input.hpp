#pragma once

#include "roomcraft/core/Window.hpp"
#include "roomcraft/interaction/ObjectManipulator.hpp"

namespace rc {

enum class ProjectAction { None, New, Save, Load };

class Input {
public:
    explicit Input(Window& window) : window_(window) {}
    ProjectAction update(const Viewport& viewport, float pixelAspect, Scene& scene, Cameras& cameras,
                         SelectionManager& selection);
    void cancel();

private:
    Window& window_;
    ObjectManipulator manipulator_;
    glm::vec2 lastCursor_{};
    CameraMode dragMode_ = CameraMode::Orbit;
    bool rotating_ = false;
    bool captured_ = false;
};

}
