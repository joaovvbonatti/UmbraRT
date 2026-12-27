#pragma once
#include "glm/vec3.hpp"
#include "scene/primitives/Transform.h"
#include "scene/material/Material.h"

class Disk {
public:
    Transform transform{};
    glm::vec3 normal{0.0f, 1.0f, 0.0f};
    float radius = 1.0f;
    Material material{};
};
