#pragma once
#include "glm/vec3.hpp"
#include "scene/primitives/Transform.h"
#include "scene/acceleration/AABB.h"
#include "scene/material/Material.h"

class Sphere {
public:
    Transform transform{};
    float radius = 1.0f;

    Material material;

    AABB getAABB() const {
        glm::vec3 r(radius);

        return AABB(
            transform.position - r,
            transform.position + r
        );
    }
};
