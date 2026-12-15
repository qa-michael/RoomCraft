#pragma once

#include <array>
#include <glm/glm.hpp>

namespace rc {

enum class Wall { North, East, South, West };

struct FloorStyle {
    const char* name;
    const char* file;
    float metersPerRepeat;
};

inline constexpr std::array<FloorStyle, 5> floorStyles{{
    {"Madera clara", "light_wood.png", 1.4f},
    {"Madera oscura", "dark_wood.png", 1.4f},
    {"Cerámica", "ceramic.png", 1.2f},
    {"Mármol", "marble.png", 1.2f},
    {"Concreto", "concrete.png", 1.6f},
}};

struct Room {
    static constexpr glm::vec3 minSize{3.0f, 2.0f, 3.0f};
    static constexpr glm::vec3 maxSize{20.0f, 6.0f, 20.0f};

    glm::vec3 size{5.0f, 2.8f, 5.0f}; // width, height, depth on X, Y, Z
    std::array<glm::vec3, 4> wallColors{{
        {0.81f, 0.83f, 0.74f}, {0.88f, 0.85f, 0.78f},
        {0.90f, 0.88f, 0.83f}, {0.89f, 0.86f, 0.79f}
    }};
    int floorStyle = 0;
    bool ceiling = false;
    bool grid = true;

    glm::vec3 halfSize() const { return size * 0.5f; }
};

}
