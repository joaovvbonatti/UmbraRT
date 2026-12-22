#pragma once
#include "scene/material/Material.h"
#include "glm/vec3.hpp"
#include "scene/acceleration/AABB.h"

class Box {
public:
    glm::vec3 position;
    glm::vec3 size;

    Material material;

    AABB getAABB() const {
        glm::vec3 halfSize = size * 0.5f;

        return AABB(
            position - halfSize,
            position + halfSize
        );
    }
};
