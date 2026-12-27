#pragma once
#include "glm/vec3.hpp"
#include "scene/primitives/Transform.h"
#include "scene/acceleration/AABB.h"
#include "scene/material/Material.h"

class Ellipsoid {
public:
    Transform transform{};
    glm::vec3 radii{1.0f};
    Material material{};

    AABB getAABB() const {
        const glm::vec3 r = glm::max(radii, glm::vec3(0.001f));
        return AABB(transform.position - r, transform.position + r);
    }
};
