#include "roomcraft/core/Input.hpp"

#include <GLFW/glfw3.h>
#include <imgui.h>
#include <algorithm>

namespace rc {

void Input::cancel() {
    manipulator_.end();
    rotating_ = false;
    if (captured_) {
        window_.setCursorCaptured(false);
        captured_ = false;
    }
}

ProjectAction Input::update(const Viewport& viewport, float pixelAspect, Scene& scene,
                            Cameras& cameras, SelectionManager& selection) {
    const ImGuiIO& io = ImGui::GetIO();
    const bool modal = ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId |
                                                 ImGuiPopupFlags_AnyPopupLevel);
    const bool focused = glfwGetWindowAttrib(window_.handle(), GLFW_FOCUSED) == GLFW_TRUE;
    if (modal || !focused || viewport.size.x < 1 || viewport.size.y < 1) {
        cancel();
        return ProjectAction::None;
    }

    const bool keyboard = !io.WantTextInput && !ImGui::IsAnyItemActive();
    const glm::vec2 cursor{io.MousePos.x, io.MousePos.y};
    const float dt = std::min(io.DeltaTime, 0.08f);
    if (keyboard) {
        auto pressed = [](ImGuiKey key) { return ImGui::IsKeyPressed(key, false); };
        if (pressed(ImGuiKey_Escape)) {
            if (!rotating_) selection.clear();
            cancel();
            return ProjectAction::None;
        }
        const bool shortcut = io.KeyCtrl || io.KeySuper;
        if (shortcut && pressed(ImGuiKey_S)) return ProjectAction::Save;
        if (shortcut && pressed(ImGuiKey_O)) return ProjectAction::Load;
        if (pressed(ImGuiKey_1)) cameras.mode = CameraMode::Top;
        if (pressed(ImGuiKey_2)) cameras.mode = CameraMode::FirstPerson;
        if (pressed(ImGuiKey_3)) cameras.mode = CameraMode::Orbit;
        if (pressed(ImGuiKey_G) && !shortcut) scene.room.grid = !scene.room.grid;
        if (pressed(ImGuiKey_Backspace) || pressed(ImGuiKey_Delete)) {
            scene.remove(selection.selected());
            selection.clear();
        }
        if (shortcut && pressed(ImGuiKey_D) && selection.selected()) {
            selection.select(scene.duplicate(selection.selected()));
        }
        if (!shortcut && selection.selected()) {
            const int turn = static_cast<int>(ImGui::IsKeyDown(ImGuiKey_E)) -
                             static_cast<int>(ImGui::IsKeyDown(ImGuiKey_Q));
            if (turn) ObjectManipulator::rotate(scene, selection.selected(), turn * 100.0f * dt);
        }
        if (cameras.mode == CameraMode::FirstPerson && !shortcut) {
            const auto axis = [](ImGuiKey positive, ImGuiKey negative) {
                return float(ImGui::IsKeyDown(positive)) - float(ImGui::IsKeyDown(negative));
            };
            cameras.first.move({axis(ImGuiKey_D, ImGuiKey_A), axis(ImGuiKey_W, ImGuiKey_S)},
                               dt, scene.room);
        }
    }

    if (rotating_ && (dragMode_ != cameras.mode || !ImGui::IsMouseDown(ImGuiMouseButton_Right))) cancel();
    if (viewport.hovered && io.MouseWheel) cameras.scroll(io.MouseWheel);
    if (viewport.hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
        manipulator_.end();
        rotating_ = true;
        dragMode_ = cameras.mode;
        if (cameras.mode == CameraMode::FirstPerson) {
            window_.setCursorCaptured(true);
            double x, y;
            glfwGetCursorPos(window_.handle(), &x, &y);
            lastCursor_ = {x, y};
            captured_ = true;
        } else {
            lastCursor_ = cursor;
        }
    }
    if (rotating_) {
        glm::vec2 current = cursor;
        if (captured_) {
            double x, y;
            glfwGetCursorPos(window_.handle(), &x, &y);
            current = {x, y};
        }
        if (captured_ || ImGui::IsMousePosValid()) {
            cameras.drag(current - lastCursor_, viewport.size.y, scene.room, pixelAspect);
            lastCursor_ = current;
        }
        return ProjectAction::None;
    }

    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) manipulator_.end();
    const auto rayAtCursor = [&] {
        return makeWorldRay(cursor, viewport, cameras.frame(scene.room, pixelAspect));
    };
    if (viewport.hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        const Ray ray = rayAtCursor();
        selection.select(SelectionManager::pick(scene, ray));
        manipulator_.begin(scene, selection.selected(), ray);
    }
    if (ImGui::IsMousePosValid() && ImGui::IsMouseDragging(ImGuiMouseButton_Left, 2.0f)) {
        manipulator_.update(scene, rayAtCursor());
    }
    return ProjectAction::None;
}

}
