#include "BVH.h"

#include <algorithm>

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
}

std::unique_ptr<BVHNode> BVH::buildRecursive(uint32_t start, uint32_t end) {
    auto node = std::make_unique<BVHNode>();
    for (uint32_t i = start; i < end; ++i)
        node->bounds.expand(primitiveBounds[i]);

    if (end - start == 1) {
        node->primitives.push_back(primitivesRefs[start]);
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
    if (split == start || split == end)
        split = start + (end - start) / 2;

    node->left = buildRecursive(start, split);
    node->right = buildRecursive(split, end);
    return node;
}
