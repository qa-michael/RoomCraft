#pragma once

#include "roomcraft/interaction/SelectionManager.hpp"

namespace rc {

class ObjectManipulator {
public:
    void begin(const Scene& scene, ObjectId id, const Ray& ray);
    void update(Scene& scene, const Ray& ray) const;
    void end() { object_ = 0; }
    static void rotate(Scene& scene, ObjectId id, float degrees);

private:
    ObjectId object_ = 0;
    glm::vec2 offset_{};
};

}
