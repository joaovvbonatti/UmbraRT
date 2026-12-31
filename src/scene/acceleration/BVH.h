#pragma once
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

#include "glm/vec4.hpp"
#include "BVHNode.h"

// data: internal node = (left child, right child, -1, escape node);
// leaf = (escape node, primitive index, primitive type, -1).
struct LinearBVHNode {
    glm::vec4 boundsMin;
    glm::vec4 boundsMax;
    glm::ivec4 data;
};

struct LinearBVHPrimitive {
    int type;
    int index;
};

// One bounded primitive prepared for BVH construction by the caller
// (ComputePass): its bounds plus the GPU reference the shader will use.
struct BVHPrimitiveInput {
    AABB bounds;
    GpuPrimitiveKind type;
    uint32_t index;
};

class BVH {
    public:
    void build(std::span<const BVHPrimitiveInput> primitives);
    std::vector<LinearBVHNode> linearize(std::vector<LinearBVHPrimitive>& primitives) const;

    const BVHNode* getRoot() const {
        return root.get();
    }
    int getMaxDepth() const { return maxDepth; }

private:
    // One primitive to place during construction. Spatial splits may
    // push the same primitive into both children with clipped bounds,
    // so bounds travel per item instead of being indexed in a shared
    // array partitioned in place.
    struct BuildItem {
        PrimitiveRef ref;
        AABB bounds;
    };

    std::unique_ptr<BVHNode> root;
    int maxDepth = 0;

    std::unique_ptr<BVHNode> buildRecursive(std::vector<BuildItem> items, int depth);
    int linearizeNode(const BVHNode* node, std::vector<LinearBVHNode>& nodes,
                      std::vector<LinearBVHPrimitive>& primitives) const;
};
