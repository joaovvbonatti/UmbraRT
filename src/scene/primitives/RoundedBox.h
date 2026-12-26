#pragma once
#include "glm/vec3.hpp"
#include "scene/acceleration/AABB.h"
#include "scene/material/Material.h"

class RoundedBox {
public:
    glm::vec3 position{0.0f};
    glm::vec3 size{1.5f};
    float cornerRadius = 0.2f;
    Material material{};

    AABB getAABB() const {
        const glm::vec3 halfSize = glm::max(size, glm::vec3(0.0f)) * 0.5f;
        return AABB(position - halfSize, position + halfSize);
    }
};
