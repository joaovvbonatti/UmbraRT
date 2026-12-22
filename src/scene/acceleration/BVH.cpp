#include "BVH.h"

#include <algorithm>
#include <iostream>

namespace {
void printNode(const BVHNode* node, int depth) {
    if (node == nullptr)
        return;

    for (int i = 0; i < depth; ++i)
        std::cout << "  ";

    std::cout << (node->isLeaf() ? "Leaf" : "Node")
              << " | bounds min(" << node->bounds.min.x << ", "
              << node->bounds.min.y << ", " << node->bounds.min.z << ")"
              << " max(" << node->bounds.max.x << ", "
              << node->bounds.max.y << ", " << node->bounds.max.z << ")";

    if (node->isLeaf()) {
        const PrimitiveRef& primitive = node->primitives.front();
        const char* type = "Unknown";
        switch (primitive.type) {
            case PrimitiveType::Sphere: type = "Sphere"; break;
            case PrimitiveType::Box: type = "Box"; break;
            case PrimitiveType::Triangle: type = "Triangle"; break;
        }
        std::cout << " | " << type << " " << primitive.index;
    }
    std::cout << '\n';

    printNode(node->left.get(), depth + 1);
    printNode(node->right.get(), depth + 1);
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

    std::cout << "BVH structure (" << primitivesRefs.size() << " primitives):\n";
    if (root)
        printNode(root.get(), 0);
    else
        std::cout << "  <empty>\n";
}

std::vector<LinearBVHNode> BVH::linearize() const {
    std::vector<LinearBVHNode> nodes;
    if (root)
        linearizeNode(root.get(), nodes);
    return nodes;
}

int BVH::linearizeNode(const BVHNode* node, std::vector<LinearBVHNode>& nodes) const {
    const int nodeIndex = static_cast<int>(nodes.size());
    nodes.push_back({glm::vec4(node->bounds.min, 0.0f), glm::vec4(node->bounds.max, 0.0f), glm::ivec4(0)});

    if (node->isLeaf()) {
        const PrimitiveRef& primitive = node->primitives.front();
        nodes[nodeIndex].data = glm::ivec4(static_cast<int>(nodes.size()),
                                           static_cast<int>(primitive.index),
                                           static_cast<int>(primitive.type), -1);
    } else {
        const int leftIndex = linearizeNode(node->left.get(), nodes);
        const int rightIndex = linearizeNode(node->right.get(), nodes);
        const int escapeIndex = static_cast<int>(nodes.size());
        nodes[nodeIndex].data = glm::ivec4(leftIndex, rightIndex, -1, escapeIndex);
    }

    return nodeIndex;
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
    const uint32_t count = end - start;
    if (split == start || split == end || split - start < count / 4 || end - split < count / 4)
        split = start + (end - start) / 2;

    node->left = buildRecursive(start, split);
    node->right = buildRecursive(split, end);
    return node;
}
