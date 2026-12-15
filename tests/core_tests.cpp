#include "roomcraft/interaction/ObjectManipulator.hpp"
#include "roomcraft/persistence/ProjectSerializer.hpp"

#include <nlohmann/json.hpp>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {

using namespace rc;
namespace fs = std::filesystem;

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

bool near(float a, float b) { return std::abs(a - b) < 0.0002f; }
bool near(glm::vec3 a, glm::vec3 b) { return glm::length(a - b) < 0.0002f; }

void transforms(const Catalog&) {
    const Transform transform{{5, 2, -1}, 90, {2, 3, 4}};
    const glm::vec3 projected = transform.matrix() * glm::vec4(1, 2, 3, 1);
    check(near(projected, {17, 8, -3}), "El orden de transformación debe ser T × R × S.");
}

void slabs(const Catalog&) {
    const Bounds box{{-1, -1, -1}, {1, 1, 1}};
    const auto fromLeft = intersectAabb({{-5, 0, 0}, {1, 0, 0}}, box);
    const auto fromRight = intersectAabb({{5, 0, 0}, {-1, 0, 0}}, box);
    check(fromLeft && near(*fromLeft, 4), "Entrada Slab desde la izquierda.");
    check(fromRight && near(*fromRight, 4), "Entrada Slab con dirección negativa.");
    check(!intersectAabb({{-5, 1.1f, 0}, {1, 0, 0}}, box), "Rayo paralelo fuera de un slab.");
    check(!intersectAabb({{-5, 0, 0}, {-1, 0, 0}}, box), "La caja queda detrás del rayo.");
    check(intersectAabb({{0, 0, 0}, {0, 1, 0}}, box) == 0.0f, "Rayo que nace dentro de la caja.");
}

void closest(const Catalog& catalog) {
    Scene scene(catalog);
    const ObjectId far = scene.add(catalog.index("chair"), {0, -1.35f});
    const ObjectId nearId = scene.add(catalog.index("chair"), {0, .9f});
    scene.setTransform(nearId, {{0, 0, .9f}, 58, {1.6f, .72f, .50f}});
    scene.setTransform(far, {{0, 0, -1.35f}, -32, {.55f, 1.8f, 1.6f}});
    const Ray ray{{0, .22f, 2.3f}, {0, 0, -1}};
    check(SelectionManager::pick(scene, ray) == nearId, "Selecciona primero la caja local más cercana.");
    scene.remove(nearId);
    check(SelectionManager::pick(scene, ray) == far, "Selecciona la caja restante tras borrar la cercana.");
    check(SelectionManager::pick(scene, {{2, .22f, 2.3f}, {0, 0, -1}}) == 0, "Un rayo sin impacto no selecciona.");
}

void floorIntersection(const Catalog&) {
    const auto hit = intersectFloor({{1, 4, -1}, {0, -2, 1}});
    check(hit && near(*hit, {1, 0, 1}), "Intersección de O + tD con Y = 0.");
    check(!intersectFloor({{0, 1, 0}, {1, 0, 0}}), "Un rayo paralelo al piso no lo corta.");
    check(!intersectFloor({{0, 1, 0}, {0, 1, 0}}), "Se descarta la intersección detrás del rayo.");
}

void unprojection(const Catalog&) {
    const Room room;
    const Viewport viewport{{34, 29}, {800, 400}, true};
    const glm::vec2 center = viewport.origin + viewport.size * .5f;
    TopCamera top;
    top.center = {1, -.5f};
    const auto camera = top.frame(room, 2);
    const auto ray = makeWorldRay(center, viewport, camera);
    const auto topLeft = makeWorldRay(viewport.origin, viewport, camera);
    check(near(ray.direction, topLeft.direction), "Los rayos ortográficos son paralelos.");
    check(near(*intersectFloor(ray), {1, 0, -.5f}), "El centro de la vista superior mapea al centro en XZ.");
    check(topLeft.origin.x < ray.origin.x && topLeft.origin.z < ray.origin.z,
          "El origen y el eje Y de pantalla se convierten correctamente a NDC.");
    const OrbitCamera orbit;
    const auto perspective = orbit.frame(room, 2);
    const auto middle = makeWorldRay(center, viewport, perspective);
    const auto corner = makeWorldRay(viewport.origin, viewport, perspective);
    const glm::vec3 target{0, room.size.y * .27f, 0};
    check(near(middle.direction, glm::normalize(target - perspective.eye)), "Rayo central en perspectiva.");
    check(glm::dot(middle.direction, corner.direction) < .99f, "Los rayos en perspectiva divergen.");
}

void movement(const Catalog& catalog) {
    Scene scene(catalog);
    const ObjectId id = scene.add(catalog.index("sofa"), {0, 0});
    const ObjectId reference = scene.add(catalog.index("lamp"), {0, 0});
    scene.setTransform(id, {{30, 4, -40}, 37, {4.8f, 3.8f, 2.3f}});
    scene.resize({3, 2, 3});
    const auto* sofa = scene.find(id);
    const Bounds bounds = transformBounds(catalog.model(sofa->model).bounds, sofa->transform.matrix());
    const glm::vec3 half = scene.room.halfSize();
    check(bounds.min.x >= -half.x - .0002f && bounds.max.x <= half.x + .0002f &&
          bounds.min.z >= -half.z - .0002f && bounds.max.z <= half.z + .0002f,
          "La caja transformada permanece dentro de las paredes al reducir el tamaño.");
    check(near(bounds.min.y, 0) && bounds.max.y < scene.room.size.y + .0002f, "Ajuste entre el piso y el techo.");
    check(near(scene.find(reference)->transform.position, glm::vec3(0)), "Cada objeto tiene su propia transformación.");

    Scene dragScene(catalog);
    const auto dragged = dragScene.add(catalog.index("plant"), {0, 0});
    ObjectManipulator drag;
    drag.begin(dragScene, dragged, {{.2f, 3, .3f}, {0, -1, 0}});
    drag.update(dragScene, {{1.2f, 3, 1.3f}, {0, -1, 0}});
    check(near(dragScene.find(dragged)->transform.position, {1, 0, 1}), "El arrastre conserva el punto de agarre.");

    FirstPersonCamera camera;
    camera.position = glm::vec2(0);
    camera.move({1, 1}, 100, scene.room);
    check(near(camera.position.x, 1.36f) && near(camera.position.y, -1.36f), "WASD respeta los límites.");
    check(near(camera.frame(scene.room, 1).eye.y, 1.65f), "Altura de primera persona.");
}

class Scratch {
public:
    Scratch()
        : path(fs::temp_directory_path() / ("roomcraft-tests-" +
              std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))) {
        if (!fs::create_directory(path)) throw std::runtime_error("Directorio temporal ocupado.");
    }
    ~Scratch() {
        std::error_code error;
        fs::remove_all(path, error);
    }
    fs::path path;
};

nlohmann::json read(const fs::path& path) {
    std::ifstream input(path);
    return nlohmann::json::parse(input);
}

void persistence(const Catalog& catalog) {
    Scratch temp;
    const auto file = temp.path / "design.json";
    const auto second = temp.path / "roundtrip.json";
    Scene source(catalog), loaded(catalog);
    Cameras sourceCameras, loadedCameras;
    ProjectSerializer::load(ROOMCRAFT_SOURCE_DIR "/examples/demo_room.json", source, sourceCameras);
    check(source.objects().size() == furniture.size(), "La demostración debe contener todo el catálogo.");
    source.resize({6.9f, 3.1f, 8.0f});
    source.room.wallColors[0] = {.11f, .21f, .51f};
    source.room.floorStyle = 4;
    source.room.ceiling = true;
    source.room.grid = false;
    source.light = {{-1, 2, 1.2f}, {.8f, .9f, 1}, 8.4f, {.01f, .6f, .9f}, .27f, false, false};
    sourceCameras.mode = CameraMode::Top;
    sourceCameras.top = {{.2f, .3f}, .35f};
    sourceCameras.first = {{0, -.7f}, -72, -19, 74};
    sourceCameras.orbit = {103, 72, 2.8f};
    const auto id = source.duplicate(source.objects().front().id);
    source.setFinish(id, {{.8f, .7f, .6f}, .7f, .3f, 2, .1f});
    source.setTransform(id, {{1, 0, 1}, -10, {.15f, .20f, .23f}});
    ProjectSerializer::save(file, source, sourceCameras);
    ProjectSerializer::save(file, source, sourceCameras);
    check(read(file).at("version") == ProjectSerializer::version, "Versión serializada.");
    ProjectSerializer::load(file, loaded, loadedCameras);
    ProjectSerializer::save(second, loaded, loadedCameras);
    check(read(file) == read(second), "Todas las propiedades deben sobrevivir un ciclo JSON.");
    check(loaded.find(id) != nullptr && loaded.duplicate(id) > id, "Los IDs se restauran y avanzan sin colisiones.");
    auto edge = read(file);
    edge["objects"][0]["id"] = std::numeric_limits<ObjectId>::max();
    std::ofstream(file) << edge;
    ProjectSerializer::load(file, loaded, loadedCameras);
    const auto idAtLimit = loaded.add(0, {0, 0});
    check(idAtLimit != 0 && loaded.find(idAtLimit) != nullptr, "El contador de ID admite el límite del formato.");
}

void invalidProjects(const Catalog& catalog) {
    Scratch temp;
    const auto file = temp.path / "invalid.json";
    Scene scene(catalog);
    Cameras cameras;
    const auto object = scene.add(1, {0, 0});
    cameras.mode = CameraMode::Top;
    auto checkError = [&] {
        bool failed = false;
        try {
            ProjectSerializer::load(file, scene, cameras);
        } catch (const std::runtime_error&) {
            failed = true;
        }
        check(failed, "Se esperaba un error de carga.");
        check(scene.find(object) && scene.objects().size() == 1 && cameras.mode == CameraMode::Top,
              "Una carga fallida mantiene la escena y la cámara activas.");
    };
    checkError();
    std::ofstream(file) << "{";
    checkError();
    std::ofstream(file) << R"({"version":55})";
    checkError();
    auto valid = read(ROOMCRAFT_SOURCE_DIR "/examples/demo_room.json");
    valid["objects"][1]["id"] = valid["objects"][0]["id"];
    std::ofstream(file) << valid;
    checkError();
}

}

int main() {
    try {
        const rc::Catalog catalog(ROOMCRAFT_SOURCE_DIR "/assets/models");
        const std::pair<const char*, void(*)(const rc::Catalog&)> tests[] = {
            {"Transformación T × R × S", transforms}, {"Intersección Ray-AABB", slabs},
            {"Selección cercana con cajas locales", closest}, {"Intersección con el piso", floorIntersection},
            {"Desproyección de cámaras", unprojection}, {"Arrastre y límites", movement},
            {"Guardado y restauración JSON", persistence}, {"Errores de carga JSON", invalidProjects}
        };
        for (const auto& [name, test] : tests) {
            try {
                test(catalog);
                std::cout << "OK  " << name << '\n';
            } catch (const std::exception& error) {
                std::cerr << name << ": " << error.what() << '\n';
                return 1;
            }
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
