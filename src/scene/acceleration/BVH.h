#pragma once
#include <cstdint>
#include <memory>
#include <vector>

#include "BVHNode.h"
#include "scene/Scene.h"

class BVH {
    public:
    void build(const Scene& scene);

    const BVHNode* getRoot() const {
        return root.get();
    }

private:
    std::unique_ptr<BVHNode> root;

    std::vector<PrimitiveRef> primitivesRefs;

    std::vector<AABB> primitiveBounds;

    std::unique_ptr<BVHNode> buildRecursive(uint32_t start, uint32_t end);
};
