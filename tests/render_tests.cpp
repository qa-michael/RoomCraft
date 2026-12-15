#include "roomcraft/core/Window.hpp"
#include "roomcraft/persistence/ProjectSerializer.hpp"
#include "roomcraft/rendering/Renderer.hpp"

#include <algorithm>
#include <array>
#include <iostream>
#include <numeric>
#include <stdexcept>

namespace {

using namespace rc;
constexpr int width = 640, height = 480;
using Pixel = std::array<GLubyte, 4>;

std::vector<Pixel> snapshot(GLuint texture) {
    std::vector<Pixel> pixels(width * height);
    glBindTexture(GL_TEXTURE_2D, texture);
    glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    if (glGetError() != GL_NO_ERROR) throw std::runtime_error("Error al leer la vista 3D.");
    return pixels;
}

std::vector<int> shadowDelta(const std::vector<Pixel>& lit, const std::vector<Pixel>& shadow) {
    std::vector<int> result(lit.size());
    for (std::size_t i = 0; i < lit.size(); ++i) {
        result[i] = int(lit[i][0]) - int(shadow[i][0]);
    }
    return result;
}

void expect(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

}

int main() {
    try {
        const Window window(false);
        const std::filesystem::path root = ROOMCRAFT_SOURCE_DIR;
        const Catalog catalog(root / "assets/models");
        Renderer renderer(catalog, root);
        Scene scene(catalog);
        Cameras cameras;
        ProjectSerializer::load(root / "examples/demo_room.json", scene, cameras);
        scene.room.grid = false;

        auto render = [&] {
            renderer.render(scene, cameras, 0, width, height);
            return snapshot(renderer.colorTexture());
        };
        auto verifyShadows = [&] {
            scene.light.shadows = true;
            const auto shadowed = render();
            scene.light.shadows = false;
            const auto lit = render();
            auto delta = shadowDelta(lit, shadowed);
            const auto changed = std::count_if(delta.begin(), delta.end(), [](int d) { return d > 5; });
            expect(changed > 120, "Se esperaban sombras visibles sobre el piso.");
            return delta;
        };

        cameras.mode = CameraMode::Top;
        const auto reference = verifyShadows();
        scene.light.position.x -= 1.8f;
        const auto movedLight = verifyShadows();
        expect(reference != movedLight, "La profundidad del cubemap debe cambiar al mover la luz.");
        const auto* sofa = scene.find(4);
        expect(sofa != nullptr, "El diseño de demostración debe incluir un sofá.");
        auto transform = sofa->transform;
        transform.position.x -= 1.3f;
        scene.setTransform(4, transform);
        const auto movedObject = verifyShadows();
        const auto different = std::inner_product(movedLight.begin(), movedLight.end(), movedObject.begin(),
                                                  0, std::plus<>(), [](int a, int b) { return std::abs(a-b) > 5; });
        expect(different > 120, "La profundidad del cubemap debe cambiar al mover un mueble.");

        scene.light.shadows = true;
        const auto top = render();
        cameras.mode = CameraMode::Orbit;
        const auto orbit = render();
        cameras.mode = CameraMode::FirstPerson;
        const auto first = render();
        expect(top != orbit && orbit != first && first != top, "Cada cámara debe producir una vista distinta.");

        scene.room.floorStyle = 3;
        expect(first != render(), "Cambiar la textura debe alterar la escena.");
        std::cout << glGetString(GL_VERSION) << '\n';
        std::cout << "OK  Renderizado de las tres cámaras, texturas y cubemap dinámico\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
