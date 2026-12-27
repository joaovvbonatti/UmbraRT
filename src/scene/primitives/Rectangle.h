#pragma once
#include "glm/vec2.hpp"
#include "scene/primitives/Transform.h"
#include "glm/vec3.hpp"
#include "scene/material/Material.h"

class Rectangle {
public:
    Transform transform{};
    glm::vec3 normal{0.0f, 1.0f, 0.0f};
    glm::vec2 halfSize{1.0f};
    Material material{};
};
