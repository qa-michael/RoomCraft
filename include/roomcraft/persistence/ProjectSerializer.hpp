#pragma once

#include "roomcraft/camera/Camera.hpp"
#include "roomcraft/scene/Scene.hpp"

namespace rc {

class ProjectSerializer {
public:
    static constexpr int version = 1;
    static void save(const std::filesystem::path& path, const Scene& scene, const Cameras& cameras);
    static void load(const std::filesystem::path& path, Scene& scene, Cameras& cameras);
};

}
