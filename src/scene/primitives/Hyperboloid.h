#pragma once
#include "glm/vec2.hpp"
#include "glm/vec3.hpp"
#include "scene/acceleration/AABB.h"
#include "scene/material/Material.h"

// One-sheet hyperboloid around Y, clipped and capped at +/- halfHeight.
class Hyperboloid {
public:
    glm::vec3 position{0.0f};
    glm::vec2 radii{0.8f, 0.8f}; // X and Z waist radii
    float verticalRadius = 1.0f;
    float halfHeight = 1.5f;
    Material material{};

    AABB getAABB() const {
        const glm::vec2 r = glm::max(radii, glm::vec2(0.001f));
        const float h = glm::max(halfHeight, 0.0f);
        const float vertical = glm::max(verticalRadius, 0.001f);
        const float x = r.x * glm::sqrt(1.0f + h*h/(vertical*vertical));
        const float z = r.y * glm::sqrt(1.0f + h*h/(vertical*vertical));
        return AABB(position + glm::vec3(-x, -h, -z), position + glm::vec3(x, h, z));
    }
};
