#include "BVH.h"

#include <algorithm>
#include <array>
#include <limits>
#include <iostream>

namespace {
int measureDepth(const BVHNode* node, int depth = 0) {
    if (node == nullptr || node->isLeaf())
        return depth;
    return std::max(measureDepth(node->left.get(), depth + 1),
                    measureDepth(node->right.get(), depth + 1));
}
}

void BVH::build(const Scene& scene) {
    root.reset();
    primitivesRefs.clear();
    primitiveBounds.clear();

    for (uint32_t i = 0; i < scene.spheres.size(); ++i) {
        primitivesRefs.push_back({PrimitiveType::Sphere, i});
        primitiveBounds.push_back(scene.spheres[i].getAABB());
    }
    for (uint32_t i = 0; i < scene.boxes.size(); ++i) {
        primitivesRefs.push_back({PrimitiveType::Box, i});
        primitiveBounds.push_back(scene.boxes[i].getAABB());
    }
    for (uint32_t i = 0; i < scene.cylinders.size(); ++i) {
        primitivesRefs.push_back({PrimitiveType::Cylinder, i});
        primitiveBounds.push_back(scene.cylinders[i].getAABB());
    }
    for (uint32_t i = 0; i < scene.cones.size(); ++i) {
        primitivesRefs.push_back({PrimitiveType::Cone, i});
        primitiveBounds.push_back(scene.cones[i].getAABB());
    }
    for (uint32_t i = 0; i < scene.capsules.size(); ++i) {
        primitivesRefs.push_back({PrimitiveType::Capsule, i});
        primitiveBounds.push_back(scene.capsules[i].getAABB());
    }
    for (uint32_t i = 0; i < scene.tori.size(); ++i) {
        primitivesRefs.push_back({PrimitiveType::Torus, i});
        primitiveBounds.push_back(scene.tori[i].getAABB());
    }
    for (uint32_t i = 0; i < scene.paraboloids.size(); ++i) {
        primitivesRefs.push_back({PrimitiveType::Paraboloid, i});
        primitiveBounds.push_back(scene.paraboloids[i].getAABB());
    }
    for (uint32_t i = 0; i < scene.ellipsoids.size(); ++i) {
        primitivesRefs.push_back({PrimitiveType::Ellipsoid, i});
        primitiveBounds.push_back(scene.ellipsoids[i].getAABB());
    }
    for (uint32_t i = 0; i < scene.hyperbolicParaboloids.size(); ++i) {
        primitivesRefs.push_back({PrimitiveType::HyperbolicParaboloid, i});
        primitiveBounds.push_back(scene.hyperbolicParaboloids[i].getAABB());
    }
    for (uint32_t i = 0; i < scene.hyperboloids.size(); ++i) {
        primitivesRefs.push_back({PrimitiveType::Hyperboloid, i});
        primitiveBounds.push_back(scene.hyperboloids[i].getAABB());
    }
    for (uint32_t i = 0; i < scene.ellipticParaboloids.size(); ++i) {
        primitivesRefs.push_back({PrimitiveType::EllipticParaboloid, i});
        primitiveBounds.push_back(scene.ellipticParaboloids[i].getAABB());
    }
    for (uint32_t i = 0; i < scene.hyperboloidsTwoSheets.size(); ++i) {
        primitivesRefs.push_back({PrimitiveType::HyperboloidTwoSheets, i});
        primitiveBounds.push_back(scene.hyperboloidsTwoSheets[i].getAABB());
    }
    for (uint32_t i = 0; i < scene.prisms.size(); ++i) {
        primitivesRefs.push_back({PrimitiveType::Prism, i});
        primitiveBounds.push_back(scene.prisms[i].getAABB());
    }
    for (uint32_t i = 0; i < scene.pyramids.size(); ++i) {
        primitivesRefs.push_back({PrimitiveType::Pyramid, i});
        primitiveBounds.push_back(scene.pyramids[i].getAABB());
    }
    for (uint32_t i = 0; i < scene.coneFrustums.size(); ++i) {
        primitivesRefs.push_back({PrimitiveType::ConeFrustum, i});
        primitiveBounds.push_back(scene.coneFrustums[i].getAABB());
    }
    for (uint32_t i = 0; i < scene.truncatedPrisms.size(); ++i) {
        primitivesRefs.push_back({PrimitiveType::TruncatedPrism, i});
        primitiveBounds.push_back(scene.truncatedPrisms[i].getAABB());
    }
    for (uint32_t i = 0; i < scene.roundedBoxes.size(); ++i) {
        primitivesRefs.push_back({PrimitiveType::RoundedBox, i});
        primitiveBounds.push_back(scene.roundedBoxes[i].getAABB());
    }
    for (uint32_t i = 0; i < scene.triangles.size(); ++i) {
        primitivesRefs.push_back({PrimitiveType::Triangle, i});
        primitiveBounds.push_back(scene.triangles[i].getAABB());
    }

    if (!primitivesRefs.empty())
        root = buildRecursive(0, static_cast<uint32_t>(primitivesRefs.size()));
    maxDepth = measureDepth(root.get());

    std::cout << "BVH built for " << primitivesRefs.size() << " primitives.\n";
}

std::vector<LinearBVHNode> BVH::linearize(std::vector<LinearBVHPrimitive>& primitives) const {
    std::vector<LinearBVHNode> nodes;
    primitives.clear();
    if (root)
        linearizeNode(root.get(), nodes, primitives);
    return nodes;
}

int BVH::linearizeNode(const BVHNode* node, std::vector<LinearBVHNode>& nodes,
                       std::vector<LinearBVHPrimitive>& primitives) const {
    const int nodeIndex = static_cast<int>(nodes.size());
    nodes.push_back({glm::vec4(node->bounds.min, 0.0f), glm::vec4(node->bounds.max, 0.0f), glm::ivec4(0)});

    if (node->isLeaf()) {
        const int primitiveOffset = static_cast<int>(primitives.size());
        for (const PrimitiveRef& primitive : node->primitives)
            primitives.push_back({static_cast<int>(primitive.type), static_cast<int>(primitive.index)});
        nodes[nodeIndex].data = glm::ivec4(static_cast<int>(nodes.size()), primitiveOffset,
                                           -2, static_cast<int>(node->primitives.size()));
    } else {
        const int leftIndex = linearizeNode(node->left.get(), nodes, primitives);
        const int rightIndex = linearizeNode(node->right.get(), nodes, primitives);
        const int escapeIndex = static_cast<int>(nodes.size());
        nodes[nodeIndex].data = glm::ivec4(leftIndex, rightIndex, -1, escapeIndex);
    }

    return nodeIndex;
}

std::unique_ptr<BVHNode> BVH::buildRecursive(uint32_t start, uint32_t end) {
    auto node = std::make_unique<BVHNode>();
    for (uint32_t i = start; i < end; ++i)
        node->bounds.expand(primitiveBounds[i]);

    constexpr uint32_t maxLeafSize = 4;
    if (end - start <= maxLeafSize) {
        node->primitives.insert(node->primitives.end(), primitivesRefs.begin() + start, primitivesRefs.begin() + end);
        return node;
    }

    constexpr int binCount = 12;
    struct Bin {
        AABB bounds;
        uint32_t count = 0;
    };

    const float parentArea = node->bounds.surfaceArea();
    float bestCost = std::numeric_limits<float>::infinity();
    int bestAxis = -1;
    int bestSplitBin = -1;
    if (parentArea > 0.0f) {
        for (int axis = 0; axis < 3; ++axis) {
            float centroidMin = std::numeric_limits<float>::infinity();
            float centroidMax = -std::numeric_limits<float>::infinity();
            for (uint32_t i = start; i < end; ++i) {
                const float centroid = primitiveBounds[i].center()[axis];
                centroidMin = std::min(centroidMin, centroid);
                centroidMax = std::max(centroidMax, centroid);
            }
            const float centroidExtent = centroidMax - centroidMin;
            if (centroidExtent <= 1e-8f)
                continue;

            std::array<Bin, binCount> bins;
            for (uint32_t i = start; i < end; ++i) {
                const float normalized = (primitiveBounds[i].center()[axis] - centroidMin) / centroidExtent;
                const int binIndex = std::min(static_cast<int>(normalized * binCount), binCount - 1);
                ++bins[binIndex].count;
                bins[binIndex].bounds.expand(primitiveBounds[i]);
            }

            std::array<AABB, binCount> leftBounds;
            std::array<AABB, binCount> rightBounds;
            std::array<uint32_t, binCount> leftCounts{};
            std::array<uint32_t, binCount> rightCounts{};
            AABB accumulatedBounds;
            uint32_t accumulatedCount = 0;
            for (int i = 0; i < binCount; ++i) {
                if (bins[i].count > 0)
                    accumulatedBounds.expand(bins[i].bounds);
                accumulatedCount += bins[i].count;
                leftBounds[i] = accumulatedBounds;
                leftCounts[i] = accumulatedCount;
            }
            accumulatedBounds = AABB();
            accumulatedCount = 0;
            for (int i = binCount - 1; i >= 0; --i) {
                if (bins[i].count > 0)
                    accumulatedBounds.expand(bins[i].bounds);
                accumulatedCount += bins[i].count;
                rightBounds[i] = accumulatedBounds;
                rightCounts[i] = accumulatedCount;
            }

            for (int i = 0; i < binCount - 1; ++i) {
                if (leftCounts[i] == 0 || rightCounts[i + 1] == 0)
                    continue;
                const float cost = 1.0f +
                    (leftBounds[i].surfaceArea() * static_cast<float>(leftCounts[i]) +
                     rightBounds[i + 1].surfaceArea() * static_cast<float>(rightCounts[i + 1])) / parentArea;
                if (cost < bestCost) {
                    bestCost = cost;
                    bestAxis = axis;
                    bestSplitBin = i;
                }
            }
        }
    }

    uint32_t split = start;
    if (bestAxis >= 0) {
        float centroidMin = std::numeric_limits<float>::infinity();
        float centroidMax = -std::numeric_limits<float>::infinity();
        for (uint32_t i = start; i < end; ++i) {
            const float centroid = primitiveBounds[i].center()[bestAxis];
            centroidMin = std::min(centroidMin, centroid);
            centroidMax = std::max(centroidMax, centroid);
        }
        const float centroidExtent = centroidMax - centroidMin;
        uint32_t right = end;
        while (split < right) {
            const float normalized = (primitiveBounds[split].center()[bestAxis] - centroidMin) / centroidExtent;
            const int binIndex = std::min(static_cast<int>(normalized * binCount), binCount - 1);
            if (binIndex <= bestSplitBin) {
                ++split;
            } else {
                --right;
                std::swap(primitiveBounds[split], primitiveBounds[right]);
                std::swap(primitivesRefs[split], primitivesRefs[right]);
            }
        }
    }

    // Keep a balanced split when centroid bounds are degenerate, or when a
    // highly skewed SAH split could make GPU traversal stacks too deep.
    const uint32_t count = end - start;
    const uint32_t minimumChildSize = (count * 2) / 5;
    if (split == start || split == end || split - start < minimumChildSize || end - split < minimumChildSize)
        split = start + (end - start) / 2;

    node->left = buildRecursive(start, split);
    node->right = buildRecursive(split, end);
    return node;
}
