#pragma once

#include "roomcraft/rendering/Mesh.hpp"

namespace rc {

struct ModelBatch {
    Material material;
    Mesh mesh;
};

class Model {
public:
    explicit Model(const ModelData& data);
    const std::vector<ModelBatch>& batches() const { return batches_; }

private:
    std::vector<ModelBatch> batches_;
};

}
