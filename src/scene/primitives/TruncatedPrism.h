#pragma once
#include "glm/vec3.hpp"
#include "scene/acceleration/AABB.h"
#include "scene/material/Material.h"

// Closed regular prism frustum aligned to Y, with independent base circumradii.
class TruncatedPrism {
public:
    glm::vec3 position{0.0f};
    float bottomRadius = 0.9f;
    float topRadius = 0.5f;
    float height = 1.6f;
    int sides = 6;
    Material material{};

    AABB getAABB() const {
        const float r = glm::max(glm::max(bottomRadius, topRadius), 0.0f);
        const float h = glm::max(height, 0.0f) * 0.5f;
        return AABB(position + glm::vec3(-r, -h, -r), position + glm::vec3(r, h, r));
    }
};
