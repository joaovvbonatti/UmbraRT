#pragma once
#include "glm/vec2.hpp"
#include "scene/primitives/Transform.h"
#include "glm/vec3.hpp"
#include "scene/acceleration/AABB.h"
#include "scene/material/Material.h"

// Saddle patch y = height * (x^2/radiusX^2 - z^2/radiusZ^2), clipped to its footprint.
class HyperbolicParaboloid {
public:
    Transform transform{};
    glm::vec2 footprint{1.0f}; // X and Z half extents
    float height = 1.0f;
    Material material{};

    AABB getAABB() const {
        const glm::vec2 extent = glm::max(footprint, glm::vec2(0.001f));
        const float h = glm::max(height, 0.0f);
        return AABB(transform.position + glm::vec3(-extent.x, -h, -extent.y),
                    transform.position + glm::vec3(extent.x, h, extent.y));
    }
};
