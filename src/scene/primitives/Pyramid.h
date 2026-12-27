#pragma once
#include "glm/vec3.hpp"
#include "scene/primitives/Transform.h"
#include "scene/acceleration/AABB.h"
#include "scene/material/Material.h"

// Regular n-sided pyramid aligned to Y, with a polygon base and a centered apex.
class Pyramid {
public:
    Transform transform{};
    float radius = 0.8f;
    float height = 1.6f;
    int sides = 4;
    Material material{};

    AABB getAABB() const {
        const float r = glm::max(radius, 0.0f), h = glm::max(height, 0.0f) * 0.5f;
        return AABB(transform.position + glm::vec3(-r, -h, -r), transform.position + glm::vec3(r, h, r));
    }
};
