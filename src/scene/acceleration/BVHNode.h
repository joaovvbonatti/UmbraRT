#pragma once
#include <cstdint>
#include <memory>
#include <vector>

#include "AABB.h"

// Which GPU buffer a BVH leaf reference points into. Resolved once during
// scene upload (ComputePass), so the shader never recomputes offsets.
enum class GpuPrimitiveKind : int {
    Primitive = 0, // unified PrimitiveShape buffer (spheres, boxes, parametric)
    Triangle = 1,  // dedicated Triangle buffer
};

struct PrimitiveRef {
    GpuPrimitiveKind type;
    uint32_t index;
};

class BVHNode {
public:
    AABB bounds;

    std::unique_ptr<BVHNode> left;
    std::unique_ptr<BVHNode> right;

    std::vector<PrimitiveRef> primitives;

    bool isLeaf() const {
        return left == nullptr && right == nullptr;
    }
};
