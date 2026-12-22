#pragma once
#include "glm/vec3.hpp"
#include "scene/acceleration/AABB.h"
#include "scene/material/Material.h"

class Sphere {
public:
    glm::vec3 position;
    float radius;

    Material material;

    AABB getAABB() const {
        glm::vec3 r(radius);

        return AABB(
            position - r,
            position + r
        );
    }
};
