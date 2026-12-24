#include "BVH.h"

#include <algorithm>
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

    const int axis = node->bounds.longestAxis();
    const float middle = (node->bounds.min[axis] + node->bounds.max[axis]) * 0.5f;
    uint32_t split = start;
    uint32_t right = end;

    while (split < right) {
        if (primitiveBounds[split].center()[axis] < middle) {
            ++split;
        } else {
            --right;
            std::swap(primitiveBounds[split], primitiveBounds[right]);
            std::swap(primitivesRefs[split], primitivesRefs[right]);
        }
    }

    // When all centers fall on one side, split the range in half to keep progress.
    const uint32_t count = end - start;
    // Keep the deepest branch under roughly 60% of its parent's range. This
    // bounds traversal depth for large, spatially skewed meshes.
    const uint32_t minimumChildSize = (count * 2) / 5;
    if (split == start || split == end || split - start < minimumChildSize || end - split < minimumChildSize)
        split = start + (end - start) / 2;

    node->left = buildRecursive(start, split);
    node->right = buildRecursive(split, end);
    return node;
}
