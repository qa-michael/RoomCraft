#include "roomcraft/core/Application.hpp"

#include "roomcraft/persistence/ProjectSerializer.hpp"
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <algorithm>
#include <cmath>

namespace rc {
namespace {

std::filesystem::path fontPath(const std::filesystem::path& resources) {
    const auto nearResources = resources / "assets/fonts/Roboto-Medium.ttf";
    if (std::filesystem::is_regular_file(nearResources)) return nearResources;
    return ROOMCRAFT_FALLBACK_FONT;
}

}

Application::Application(const std::filesystem::path& resources)
    : demo_(resources / "examples/demo_room.json"), window_(), catalog_(resources / "assets/models"),
      scene_(catalog_), input_(window_), renderer_(catalog_, resources),
      ui_(window_.handle(), fontPath(resources)) {
    ProjectSerializer::load(demo_, scene_, cameras_);
}

void Application::run() {
    while (!window_.shouldClose()) {
        glfwPollEvents();
        const auto [framebufferWidth, framebufferHeight] = window_.framebufferSize();
        if (framebufferWidth == 0 || framebufferHeight == 0) {
            input_.cancel();
            glfwWaitEventsTimeout(.05);
            continue;
        }
        ui_.beginFrame();
        const Viewport viewport = ui_.draw(scene_, cameras_, selection_, renderer_.colorTexture());
        const auto scale = ImGui::GetIO().DisplayFramebufferScale;
        const int width = std::max(1, static_cast<int>(std::lround(viewport.size.x * scale.x)));
        const int height = std::max(1, static_cast<int>(std::lround(viewport.size.y * scale.y)));

        if (ui_.projectDialog(scene_, cameras_, selection_, demo_)) {
            input_.cancel();
            renderer_.invalidateShadows();
        }
        const auto action = input_.update(viewport, static_cast<float>(width) / height,
                                          scene_, cameras_, selection_);
        ui_.request(action);
        renderer_.render(scene_, cameras_, selection_.selected(), width, height);
        ui_.endFrame(framebufferWidth, framebufferHeight);
        window_.swapBuffers();
    }
}

}
