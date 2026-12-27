#pragma once
#include "glm/vec2.hpp"
#include "scene/primitives/Transform.h"
#include "glm/vec3.hpp"
#include "scene/acceleration/AABB.h"
#include "scene/material/Material.h"

// Elliptic paraboloid y = height * (x^2/radiusX^2 + z^2/radiusZ^2) - height/2,
// clipped at its widest section and closed by the top disk.
class EllipticParaboloid {
public:
    Transform transform{};
    glm::vec2 radii{0.8f, 0.5f};
    float height = 1.5f;
    Material material{};

    AABB getAABB() const {
        const glm::vec2 r = glm::max(radii, glm::vec2(0.001f));
        const float halfHeight = glm::max(height, 0.0f) * 0.5f;
        return AABB(transform.position + glm::vec3(-r.x, -halfHeight, -r.y),
                    transform.position + glm::vec3(r.x, halfHeight, r.y));
    }
};
