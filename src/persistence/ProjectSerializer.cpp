#include "roomcraft/persistence/ProjectSerializer.hpp"

#include <nlohmann/json.hpp>
#include <chrono>
#include <cmath>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <utility>

namespace rc {
namespace {

using Json = nlohmann::json;
namespace fs = std::filesystem;

Json array(const glm::vec2& value) { return {value.x, value.y}; }
Json array(const glm::vec3& value) { return {value.x, value.y, value.z}; }

float number(const Json& value, float min, float max) {
    if (!value.is_number()) throw std::runtime_error("Se esperaba un número.");
    const float result = value.get<float>();
    if (!std::isfinite(result) || result < min || result > max) {
        throw std::runtime_error("Número fuera del rango permitido.");
    }
    return result;
}

glm::vec2 vec2(const Json& values, const glm::vec2& min, const glm::vec2& max) {
    if (!values.is_array() || values.size() != 2) throw std::runtime_error("Se esperaba un vector de dos componentes.");
    return {number(values[0], min.x, max.x), number(values[1], min.y, max.y)};
}

glm::vec3 vec3(const Json& values, const glm::vec3& min, const glm::vec3& max) {
    if (!values.is_array() || values.size() != 3) throw std::runtime_error("Se esperaba un vector de tres componentes.");
    return {number(values[0], min.x, max.x), number(values[1], min.y, max.y),
            number(values[2], min.z, max.z)};
}

glm::vec3 rgb(const Json& values) { return vec3(values, glm::vec3(0), glm::vec3(1)); }

const char* cameraKey(CameraMode mode) {
    switch (mode) {
        case CameraMode::Top: return "top";
        case CameraMode::FirstPerson: return "first_person";
        case CameraMode::Orbit: return "orbit";
    }
    throw std::runtime_error("Cámara inválida.");
}

CameraMode cameraMode(const std::string& key) {
    for (auto mode : {CameraMode::Top, CameraMode::FirstPerson, CameraMode::Orbit}) {
        if (key == cameraKey(mode)) return mode;
    }
    throw std::runtime_error("Cámara desconocida: " + key);
}

Json encode(const Scene& scene, const Cameras& cameras) {
    const auto& room = scene.room;
    const auto& light = scene.light;
    Json walls = Json::array();
    for (const auto& wall : room.wallColors) walls.push_back(array(wall));
    Json objects = Json::array();
    for (const auto& object : scene.objects()) {
        const auto& t = object.transform;
        const auto& f = object.finish;
        objects.push_back({
            {"id", object.id}, {"model", furniture.at(object.model).key},
            {"position", array(t.position)}, {"yaw_deg", t.yaw}, {"scale", array(t.scale)},
            {"finish", {{"tint", array(f.tint)}, {"ambient", f.ambient}, {"diffuse", f.diffuse},
                        {"specular", f.specular}, {"gloss", f.gloss}}}
        });
    }
    return {
        {"version", ProjectSerializer::version},
        {"room", {{"size_xyz", array(room.size)}, {"wall_colors_nesw", walls},
                  {"floor", floorStyles.at(room.floorStyle).file}, {"ceiling", room.ceiling},
                  {"grid", room.grid}}},
        {"light", {{"position", array(light.position)}, {"color", array(light.color)},
                   {"intensity", light.intensity}, {"attenuation", array(light.attenuation)},
                   {"ambient", light.ambient}, {"enabled", light.enabled}, {"shadows", light.shadows}}},
        {"cameras", {{"active", cameraKey(cameras.mode)},
                     {"top", {{"center_xz", array(cameras.top.center)}, {"zoom", cameras.top.zoom}}},
                     {"first_person", {{"position_xz", array(cameras.first.position)},
                                       {"yaw_deg", cameras.first.yaw}, {"pitch_deg", cameras.first.pitch},
                                       {"fov_deg", cameras.first.fov}}},
                     {"orbit", {{"yaw_deg", cameras.orbit.yaw}, {"pitch_deg", cameras.orbit.pitch},
                                {"zoom", cameras.orbit.zoom}}}}},
        {"objects", std::move(objects)}
    };
}

void decodeRoom(const Json& data, Scene& scene) {
    scene.resize(vec3(data.at("size_xyz"), Room::minSize, Room::maxSize));
    auto& room = scene.room;
    const auto& walls = data.at("wall_colors_nesw");
    if (!walls.is_array() || walls.size() != room.wallColors.size()) {
        throw std::runtime_error("Se esperaban cuatro colores de pared.");
    }
    for (std::size_t i = 0; i < walls.size(); ++i) room.wallColors[i] = rgb(walls[i]);
    const auto floor = data.at("floor").get<std::string>();
    room.floorStyle = -1;
    for (std::size_t i = 0; i < floorStyles.size(); ++i) {
        if (floor == floorStyles[i].file) room.floorStyle = static_cast<int>(i);
    }
    if (room.floorStyle < 0) throw std::runtime_error("Textura de piso desconocida: " + floor);
    room.grid = data.at("grid").get<bool>();
    room.ceiling = data.at("ceiling").get<bool>();
}

PointLight decodeLight(const Json& data) {
    PointLight light;
    light.position = vec3(data.at("position"), glm::vec3(-25), glm::vec3(25));
    light.color = rgb(data.at("color"));
    light.intensity = number(data.at("intensity"), 0, 30);
    light.attenuation = vec3(data.at("attenuation"), {0.01f, 0, 0}, glm::vec3(8));
    light.ambient = number(data.at("ambient"), 0, 1.5f);
    light.enabled = data.at("enabled").get<bool>();
    light.shadows = data.at("shadows").get<bool>();
    return light;
}

Cameras decodeCameras(const Json& data, const Room& room) {
    Cameras cameras;
    cameras.mode = cameraMode(data.at("active").get<std::string>());
    const auto& top = data.at("top");
    cameras.top.center = vec2(top.at("center_xz"), glm::vec2(-20), glm::vec2(20));
    cameras.top.zoom = number(top.at("zoom"), .35f, 5);
    const auto& first = data.at("first_person");
    cameras.first.position = vec2(first.at("position_xz"), glm::vec2(-20), glm::vec2(20));
    cameras.first.yaw = number(first.at("yaw_deg"), -360, 360);
    cameras.first.pitch = number(first.at("pitch_deg"), -88, 88);
    cameras.first.fov = number(first.at("fov_deg"), 30, 92);
    cameras.first.constrain(room);
    const auto& orbit = data.at("orbit");
    cameras.orbit.yaw = number(orbit.at("yaw_deg"), -360, 360);
    cameras.orbit.pitch = number(orbit.at("pitch_deg"), 8, 86);
    cameras.orbit.zoom = number(orbit.at("zoom"), .38f, 2.8f);
    return cameras;
}

SceneObject decodeObject(const Json& data, const Catalog& catalog) {
    const auto& id = data.at("id");
    if (!id.is_number_unsigned()) throw std::runtime_error("ID de mueble inválido.");
    SceneObject object;
    object.id = id.get<ObjectId>();
    object.model = catalog.index(data.at("model").get<std::string>());
    object.transform.position = vec3(data.at("position"), glm::vec3(-25), glm::vec3(25));
    object.transform.yaw = number(data.at("yaw_deg"), -180, 180);
    object.transform.scale = vec3(data.at("scale"), glm::vec3(.15f), glm::vec3(5));
    const auto& finish = data.at("finish");
    object.finish.tint = rgb(finish.at("tint"));
    object.finish.ambient = number(finish.at("ambient"), 0, 2);
    object.finish.diffuse = number(finish.at("diffuse"), 0, 2);
    object.finish.specular = number(finish.at("specular"), 0, 4);
    object.finish.gloss = number(finish.at("gloss"), .1f, 4);
    return object;
}

// Save next to the final path so the final rename uses the same filesystem.
class StagingDirectory {
public:
    explicit StagingDirectory(const fs::path& parent) {
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        for (int i = 0; i < 32; ++i) {
            path_ = parent / (".roomcraft-" + std::to_string(stamp) + "-" + std::to_string(i));
            if (fs::create_directory(path_)) return;
        }
        throw std::runtime_error("No se pudo crear un archivo temporal.");
    }
    ~StagingDirectory() {
        std::error_code error;
        fs::remove(path_ / "project.json", error);
        fs::remove(path_, error);
    }
    fs::path file() const { return path_ / "project.json"; }

private:
    fs::path path_;
};

}

void ProjectSerializer::save(const fs::path& path, const Scene& scene, const Cameras& cameras) {
    if (path.empty() || path.filename().empty()) throw std::runtime_error("Especifica un archivo JSON.");
    const auto bytes = encode(scene, cameras).dump(2);
    StagingDirectory staging(path.parent_path());
    const auto temporary = staging.file();
    std::ofstream out(temporary, std::ios::binary);
    if (!(out << bytes << '\n')) throw std::runtime_error("No se pudo escribir el proyecto.");
    out.close();
    if (!out) throw std::runtime_error("No se pudo cerrar el archivo guardado.");
    fs::rename(temporary, path);
}

void ProjectSerializer::load(const fs::path& path, Scene& scene, Cameras& cameras) {
    std::ifstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error("No se pudo abrir: " + path.u8string());
    try {
        const auto data = Json::parse(file);
        if (!data.at("version").is_number_integer() || data.at("version") != version) {
            throw std::runtime_error("La versión del formato es incompatible.");
        }
        Scene candidate(scene.catalog());
        decodeRoom(data.at("room"), candidate);
        candidate.light = decodeLight(data.at("light"));
        const auto candidateCameras = decodeCameras(data.at("cameras"), candidate.room);
        const auto& objects = data.at("objects");
        if (!objects.is_array()) throw std::runtime_error("Se esperaba una lista de muebles.");
        for (const auto& object : objects) candidate.restore(decodeObject(object, candidate.catalog()));
        scene = std::move(candidate);
        cameras = candidateCameras;
    } catch (const std::exception& error) {
        throw std::runtime_error("Proyecto inválido (" + path.u8string() + "): " + error.what());
    }
}

}
