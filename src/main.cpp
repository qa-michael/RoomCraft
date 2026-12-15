#include "roomcraft/core/Application.hpp"
// ./build/RoomCraft
#include <iostream>

int main(int argc, char** argv) {
    try {
        auto resources = std::filesystem::path(ROOMCRAFT_SOURCE_DIR);
        if (argc > 0) {
            const auto executable = std::filesystem::absolute(std::filesystem::u8path(argv[0]));
            if (std::filesystem::exists(executable.parent_path() / "shaders/lighting.vert")) {
                resources = executable.parent_path();
            }
        }
        rc::Application app(resources);
        app.run();
    } catch (const std::exception& error) {
        std::cerr << "RoomCraft: " << error.what() << '\n';
        return 1;
    }
}
