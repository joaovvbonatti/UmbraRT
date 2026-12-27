#pragma once
#include "glm/vec3.hpp"
#include "scene/primitives/Transform.h"
#include "scene/acceleration/AABB.h"
#include "scene/material/Material.h"

// Regular n-sided prism aligned to Y, described by its circumradius.
class Prism {
public:
    Transform transform{};
    float radius = 0.75f;
    float height = 1.5f;
    int sides = 6;
    Material material{};

    AABB getAABB() const {
        const float r = glm::max(radius, 0.0f), h = glm::max(height, 0.0f) * 0.5f;
        return AABB(transform.position + glm::vec3(-r, -h, -r), transform.position + glm::vec3(r, h, r));
    }
};
