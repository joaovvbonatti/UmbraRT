#pragma once
#include <cstdint>
#include <memory>
#include <vector>

#include "glm/vec4.hpp"
#include "BVHNode.h"
#include "scene/Scene.h"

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

class BVH {
    public:
    void build(const Scene& scene);
    std::vector<LinearBVHNode> linearize(std::vector<LinearBVHPrimitive>& primitives) const;

    const BVHNode* getRoot() const {
        return root.get();
    }
    int getMaxDepth() const { return maxDepth; }

private:
    std::unique_ptr<BVHNode> root;

    std::vector<PrimitiveRef> primitivesRefs;

    std::vector<AABB> primitiveBounds;
    int maxDepth = 0;

    std::unique_ptr<BVHNode> buildRecursive(uint32_t start, uint32_t end);
    int linearizeNode(const BVHNode* node, std::vector<LinearBVHNode>& nodes,
                      std::vector<LinearBVHPrimitive>& primitives) const;
};
