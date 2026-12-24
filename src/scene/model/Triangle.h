#pragma once
#include "glm/vec3.hpp"
#include "scene/acceleration/AABB.h"
#include "scene/material/Material.h"

class Triangle {
public:
    glm::vec3 v0;
    glm::vec3 v1;
    glm::vec3 v2;

    glm::vec3 n0;
    glm::vec3 n1;
    glm::vec3 n2;
    Material material;

    AABB getAABB() const {
        glm::vec3 min = glm::min(v0, glm::min(v1, v2));
        glm::vec3 max = glm::max(v0, glm::max(v1, v2));

        constexpr float padding = 1e-5f;

        glm::vec3 pad(padding);

        return AABB(min - pad, max + pad);
    }
};
