#pragma once

#include "glm/vec3.hpp"
#include "scene/acceleration/AABB.h"
#include "scene/material/Material.h"

// Finite cylinder with circular caps, aligned to the Y axis.
class Cylinder {
public:
    glm::vec3 position{0.0f};
    float radius = 0.5f;
    float height = 1.0f;
    Material material{};

    AABB getAABB() const {
        const float r = glm::max(radius, 0.0f);
        const float h = glm::max(height, 0.0f) * 0.5f;
        return AABB(position + glm::vec3(-r, -h, -r), position + glm::vec3(r, h, r));
    }
};
