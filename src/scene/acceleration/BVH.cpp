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

constexpr uint32_t maxLeafSize = 8;
// Above this many items a node is always split, even when the SAH cost
// model prefers a leaf: a few huge overlapping primitives are better
// tested as a leaf than traversed, but a giant leaf in a dense region
// would make every ray through it test everything.
constexpr uint32_t maxForcedLeafItems = 64;
// The shader traversal stacks are 64 entries deep; keep the tree well
// below that.
constexpr int maxDepthLimit = 48;
constexpr int binCount = 12;
constexpr float traversalCost = 0.125f;
constexpr float intersectCost = 1.0f;
} // namespace

void BVH::build(std::span<const BVHPrimitiveInput> primitives) {
    root.reset();

    std::vector<BuildItem> items;
    items.reserve(primitives.size());
    for (const BVHPrimitiveInput& primitive : primitives)
        items.push_back({{primitive.type, primitive.index}, primitive.bounds});

    if (!items.empty())
        root = buildRecursive(std::move(items), 0);
    maxDepth = measureDepth(root.get());

    std::cout << "BVH built for " << primitives.size() << " primitives.\n";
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

std::unique_ptr<BVHNode> BVH::buildRecursive(std::vector<BuildItem> items, int depth) {
    auto node = std::make_unique<BVHNode>();
    for (const BuildItem& item : items)
        node->bounds.expand(item.bounds);

    auto makeLeaf = [&]() {
        node->primitives.reserve(items.size());
        for (const BuildItem& item : items)
            node->primitives.push_back(item.ref);
        return std::move(node);
    };

    const uint32_t count = static_cast<uint32_t>(items.size());
    if (count <= maxLeafSize || depth >= maxDepthLimit)
        return makeLeaf();

    const float parentArea = node->bounds.surfaceArea();

    // Degenerate bounds (every primitive at the same place): no split
    // plane separates them, so halve the item set to guarantee progress.
    if (parentArea <= 0.0f) {
        std::vector<BuildItem> rightItems(items.begin() + count / 2, items.end());
        items.resize(count / 2);
        node->left = buildRecursive(std::move(items), depth + 1);
        node->right = buildRecursive(std::move(rightItems), depth + 1);
        return node;
    }

    enum class SplitMode { None, Object, Spatial };
    SplitMode bestMode = SplitMode::None;
    float bestCost = std::numeric_limits<float>::infinity();
    int bestAxis = -1;
    int bestSplitBin = -1;
    float spatialPlane = 0.0f;

    auto splitCost = [&](const AABB& leftBounds, uint32_t leftCount,
                         const AABB& rightBounds, uint32_t rightCount) {
        return traversalCost + intersectCost *
            (leftBounds.surfaceArea() * static_cast<float>(leftCount) +
             rightBounds.surfaceArea() * static_cast<float>(rightCount)) / parentArea;
    };

    // Object splits: bin primitive centroids and score bin boundaries
    // with the surface-area heuristic, as before but without the old
    // forced 40% rebalance afterwards (the leaf cost below is the real
    // guard against bad splits, and the depth cap bounds tree height).
    struct Bin {
        AABB bounds;
        uint32_t count = 0;
    };
    for (int axis = 0; axis < 3; ++axis) {
        float centroidMin = std::numeric_limits<float>::infinity();
        float centroidMax = -std::numeric_limits<float>::infinity();
        for (const BuildItem& item : items) {
            const float centroid = item.bounds.center()[axis];
            centroidMin = std::min(centroidMin, centroid);
            centroidMax = std::max(centroidMax, centroid);
        }
        const float centroidExtent = centroidMax - centroidMin;
        if (centroidExtent <= 1e-8f)
            continue;

        std::array<Bin, binCount> bins;
        for (const BuildItem& item : items) {
            const float normalized = (item.bounds.center()[axis] - centroidMin) / centroidExtent;
            const int binIndex = std::min(static_cast<int>(normalized * binCount), binCount - 1);
            ++bins[binIndex].count;
            bins[binIndex].bounds.expand(item.bounds);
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
            const float cost = splitCost(leftBounds[i], leftCounts[i], rightBounds[i + 1], rightCounts[i + 1]);
            if (cost < bestCost) {
                bestCost = cost;
                bestMode = SplitMode::Object;
                bestAxis = axis;
                bestSplitBin = i;
            }
        }
    }

    // Spatial splits: clip primitives at a plane and send the pieces to
    // both sides. Long triangles (the Sponza walls span the whole
    // building) otherwise smear one huge AABB across every node on the
    // path. Only accepted when strictly cheaper than the object split,
    // with bounded duplication, and when both sides shrink the item
    // count so recursion always makes progress.
    for (int axis = 0; axis < 3; ++axis) {
        const float extent = node->bounds.max[axis] - node->bounds.min[axis];
        if (extent <= 1e-8f)
            continue;
        for (int k = 1; k < binCount; ++k) {
            const float plane = node->bounds.min[axis] + extent * static_cast<float>(k) / binCount;
            AABB leftBounds;
            AABB rightBounds;
            uint32_t leftCount = 0;
            uint32_t rightCount = 0;
            for (const BuildItem& item : items) {
                const float lo = item.bounds.min[axis];
                const float hi = item.bounds.max[axis];
                if (hi <= plane) {
                    leftBounds.expand(item.bounds);
                    ++leftCount;
                } else if (lo >= plane) {
                    rightBounds.expand(item.bounds);
                    ++rightCount;
                } else {
                    AABB left = item.bounds;
                    left.max[axis] = plane;
                    leftBounds.expand(left);
                    ++leftCount;
                    AABB right = item.bounds;
                    right.min[axis] = plane;
                    rightBounds.expand(right);
                    ++rightCount;
                }
            }
            if (leftCount == 0 || rightCount == 0 || leftCount >= count || rightCount >= count)
                continue;
            if ((leftCount + rightCount - count) * 4 > count)
                continue;
            const float cost = splitCost(leftBounds, leftCount, rightBounds, rightCount);
            if (cost < bestCost) {
                bestCost = cost;
                bestMode = SplitMode::Spatial;
                bestAxis = axis;
                spatialPlane = plane;
            }
        }
    }

    if (bestMode == SplitMode::None) {
        // No plane separates the items (coincident centroids and bounds
        // spanning every candidate plane): halve the set by count.
        std::vector<BuildItem> rightItems(items.begin() + count / 2, items.end());
        items.resize(count / 2);
        node->left = buildRecursive(std::move(items), depth + 1);
        node->right = buildRecursive(std::move(rightItems), depth + 1);
        return node;
    }

    // Leaf when testing everything in the node is cheaper than splitting.
    const float leafCost = intersectCost * static_cast<float>(count);
    if (bestCost >= leafCost && count <= maxForcedLeafItems)
        return makeLeaf();

    std::vector<BuildItem> leftItems;
    std::vector<BuildItem> rightItems;
    leftItems.reserve(count);
    rightItems.reserve(count);
    if (bestMode == SplitMode::Object) {
        float centroidMin = std::numeric_limits<float>::infinity();
        float centroidMax = -std::numeric_limits<float>::infinity();
        for (const BuildItem& item : items) {
            const float centroid = item.bounds.center()[bestAxis];
            centroidMin = std::min(centroidMin, centroid);
            centroidMax = std::max(centroidMax, centroid);
        }
        const float centroidExtent = centroidMax - centroidMin;
        for (const BuildItem& item : items) {
            const float normalized = (item.bounds.center()[bestAxis] - centroidMin) / centroidExtent;
            const int binIndex = std::min(static_cast<int>(normalized * binCount), binCount - 1);
            (binIndex <= bestSplitBin ? leftItems : rightItems).push_back(item);
        }
    } else {
        for (const BuildItem& item : items) {
            const float lo = item.bounds.min[bestAxis];
            const float hi = item.bounds.max[bestAxis];
            if (hi <= spatialPlane) {
                leftItems.push_back(item);
            } else if (lo >= spatialPlane) {
                rightItems.push_back(item);
            } else {
                BuildItem left = item;
                left.bounds.max[bestAxis] = spatialPlane;
                leftItems.push_back(left);
                BuildItem right = item;
                right.bounds.min[bestAxis] = spatialPlane;
                rightItems.push_back(right);
            }
        }
    }
    if (leftItems.empty() || rightItems.empty())
        return makeLeaf();

    node->left = buildRecursive(std::move(leftItems), depth + 1);
    node->right = buildRecursive(std::move(rightItems), depth + 1);
    return node;
}
