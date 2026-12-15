#pragma once

#include "roomcraft/core/Input.hpp"
#include "roomcraft/rendering/Renderer.hpp"
#include "roomcraft/ui/EditorUI.hpp"

namespace rc {

class Application {
public:
    explicit Application(const std::filesystem::path& resources);
    void run();

private:
    std::filesystem::path demo_;
    Window window_;
    Catalog catalog_;
    Scene scene_;
    Cameras cameras_;
    SelectionManager selection_;
    Input input_;
    Renderer renderer_;
    EditorUI ui_;
};

}
