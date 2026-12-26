#pragma once
#include "glm/vec3.hpp"
#include "scene/material/Material.h"

class Disk {
public:
    glm::vec3 position{0.0f};
    glm::vec3 normal{0.0f, 1.0f, 0.0f};
    float radius = 1.0f;
    Material material{};
};
