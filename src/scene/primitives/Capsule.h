#pragma once
#include "glm/vec3.hpp"
#include "scene/primitives/Transform.h"
#include "scene/acceleration/AABB.h"
#include "scene/material/Material.h"

// Capsule aligned to Y. Height is the total end-to-end height and is clamped to 2*radius.
class Capsule {
public:
    Transform transform{};
    float radius = 0.5f;
    float height = 2.0f;
    Material material{};

    AABB getAABB() const {
        const float r = glm::max(radius, 0.0f);
        const float halfSegment = glm::max(glm::max(height, 2.0f * r) * 0.5f - r, 0.0f);
        return AABB(transform.position + glm::vec3(-r, -halfSegment - r, -r),
                    transform.position + glm::vec3(r, halfSegment + r, r));
    }
};
