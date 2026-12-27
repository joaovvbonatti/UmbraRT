#pragma once
#include "scene/material/Material.h"
#include "glm/vec3.hpp"
#include "scene/primitives/Transform.h"
#include "scene/acceleration/AABB.h"

class Box {
public:
    Transform transform{};
    glm::vec3 size{1.0f};

    Material material;

    AABB getAABB() const {
        glm::vec3 halfSize = size * 0.5f;

        return AABB(
            transform.position - halfSize,
            transform.position + halfSize
        );
    }
};
