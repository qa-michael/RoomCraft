#include "roomcraft/rendering/Model.hpp"

namespace rc {

Model::Model(const ModelData& data) {
    batches_.reserve(data.parts.size());
    for (const auto& part : data.parts) {
        batches_.push_back({part.material, Mesh(part.vertices, part.indices)});
    }
}

}
