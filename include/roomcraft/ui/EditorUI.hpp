#pragma once

#include "roomcraft/core/Input.hpp"

#include <glad/gl.h>
#include <array>
#include <filesystem>
#include <string>

struct ImFont;

namespace rc {

class EditorUI {
public:
    EditorUI(GLFWwindow* window, const std::filesystem::path& font);
    ~EditorUI();
    EditorUI(const EditorUI&) = delete;
    EditorUI& operator=(const EditorUI&) = delete;

    void beginFrame();
    Viewport draw(Scene& scene, Cameras& cameras, SelectionManager& selection, GLuint texture);
    void endFrame(int framebufferWidth, int framebufferHeight);
    void request(ProjectAction action);
    bool projectDialog(Scene& scene, Cameras& cameras, SelectionManager& selection,
                       const std::filesystem::path& demo);

private:
    void toolbar(Scene& scene, Cameras& cameras);
    void catalog(Scene& scene, SelectionManager& selection);
    void inspector(Scene& scene, Cameras& cameras, SelectionManager& selection);
    void roomPanel(Scene& scene, Cameras& cameras);
    void objectPanel(Scene& scene, SelectionManager& selection);
    void lightPanel(PointLight& light);
    void status(const Scene& scene, const Cameras& cameras, ObjectId selected);

    ImFont* heading_{};
    ProjectAction action_ = ProjectAction::None;
    bool openDialog_ = false;
    bool focusPath_ = false;
    ObjectId lastSelection_ = 0;
    std::array<char, 4096> path_{};
    std::filesystem::path projectPath_;
    std::string error_;
    std::string notice_;
    double noticeUntil_ = 0.0;
};

}
