#pragma once
#include "glm/vec3.hpp"
#include "scene/primitives/Transform.h"
#include "scene/acceleration/AABB.h"
#include "scene/material/Material.h"

// Elliptic paraboloid of revolution around Y, closed by its bottom disk.
class Paraboloid {
public:
    Transform transform{};
    float baseRadius = 0.75f;
    float height = 1.5f;
    Material material{};

    AABB getAABB() const {
        const float r = glm::max(baseRadius, 0.0f);
        const float h = glm::max(height, 0.0f) * 0.5f;
        return AABB(transform.position + glm::vec3(-r, -h, -r), transform.position + glm::vec3(r, h, r));
    }
};
