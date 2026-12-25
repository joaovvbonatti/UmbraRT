#pragma once
#include "glm/vec3.hpp"
#include "scene/acceleration/AABB.h"
#include "scene/material/Material.h"

// Torus centered at position with its symmetry axis aligned to Y.
class Torus {
public:
    glm::vec3 position{0.0f};
    float majorRadius = 1.0f;
    float minorRadius = 0.25f;
    Material material{};

    AABB getAABB() const {
        const float major = glm::max(majorRadius, 0.0f);
        const float minor = glm::max(minorRadius, 0.0f);
        const float radial = major + minor;
        return AABB(position + glm::vec3(-radial, -minor, -radial),
                    position + glm::vec3(radial, minor, radial));
    }
};
