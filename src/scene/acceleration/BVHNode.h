#pragma once
#include <cstdint>
#include <memory>
#include <vector>

#include "AABB.h"

enum class PrimitiveType : uint32_t {
    Sphere,
    Box,
    Cylinder,
    Cone,
    Capsule,
    Torus,
    Paraboloid,
    Ellipsoid,
    HyperbolicParaboloid,
    Hyperboloid,
    EllipticParaboloid,
    HyperboloidTwoSheets,
    Prism,
    Pyramid,
    ConeFrustum,
    TruncatedPrism,
    RoundedBox,
    Triangle
};

struct PrimitiveRef {
    PrimitiveType type;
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
