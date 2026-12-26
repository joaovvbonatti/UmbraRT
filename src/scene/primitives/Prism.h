#pragma once
#include "glm/vec3.hpp"
#include "scene/acceleration/AABB.h"
#include "scene/material/Material.h"

// Regular n-sided prism aligned to Y, described by its circumradius.
class Prism {
public:
    glm::vec3 position{0.0f};
    float radius = 0.75f;
    float height = 1.5f;
    int sides = 6;
    Material material{};

    AABB getAABB() const {
        const float r = glm::max(radius, 0.0f), h = glm::max(height, 0.0f) * 0.5f;
        return AABB(position + glm::vec3(-r, -h, -r), position + glm::vec3(r, h, r));
    }
};
