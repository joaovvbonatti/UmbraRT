#pragma once
#include "glm/vec3.hpp"
#include "scene/primitives/Transform.h"
#include "scene/acceleration/AABB.h"
#include "scene/material/Material.h"

class RoundedBox {
public:
    Transform transform{};
    glm::vec3 size{1.5f};
    float cornerRadius = 0.2f;
    Material material{};

    AABB getAABB() const {
        const glm::vec3 halfSize = glm::max(size, glm::vec3(0.0f)) * 0.5f;
        return AABB(transform.position - halfSize, transform.position + halfSize);
    }
};
