#pragma once

#include "roomcraft/scene/Scene.hpp"
#include "roomcraft/interaction/RayCasting.hpp"

namespace rc {

class SelectionManager {
public:
    static ObjectId pick(const Scene& scene, const Ray& ray);
    ObjectId selected() const { return selected_; }
    void select(ObjectId id) { selected_ = id; }
    void clear() { select(0); }

private:
    ObjectId selected_ = 0;
};

}
