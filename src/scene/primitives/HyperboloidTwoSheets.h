#pragma once
#include "glm/vec2.hpp"
#include "scene/primitives/Transform.h"
#include "glm/vec3.hpp"
#include "scene/acceleration/AABB.h"
#include "scene/material/Material.h"

// Two-sheet hyperboloid around Y, clipped and capped at +/- halfHeight.
class HyperboloidTwoSheets {
public:
    Transform transform{};
    glm::vec2 radii{0.55f, 0.55f};
    float verticalRadius = 0.7f;
    float halfHeight = 1.6f;
    Material material{};

    AABB getAABB() const {
        const glm::vec2 r = glm::max(radii, glm::vec2(0.001f));
        const float b = glm::max(verticalRadius, 0.001f);
        const float h = glm::max(halfHeight, b);
        const float scale = glm::sqrt(glm::max(h*h/(b*b) - 1.0f, 0.0f));
        return AABB(transform.position + glm::vec3(-r.x*scale, -h, -r.y*scale),
                    transform.position + glm::vec3(r.x*scale, h, r.y*scale));
    }
};
