#pragma once
#include "glm/vec3.hpp"
#include "scene/primitives/Transform.h"
#include "scene/acceleration/AABB.h"
#include "scene/material/Material.h"

// Torus centered on its transform position, symmetry axis aligned to Y.
class Torus {
public:
    Transform transform{};
    float majorRadius = 1.0f;
    float minorRadius = 0.25f;
    Material material{};

    AABB getAABB() const {
        const float major = glm::max(majorRadius, 0.0f);
        const float minor = glm::max(minorRadius, 0.0f);
        const float radial = major + minor;
        return AABB(transform.position + glm::vec3(-radial, -minor, -radial),
                    transform.position + glm::vec3(radial, minor, radial));
    }
};
