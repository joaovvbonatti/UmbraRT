#pragma once
#include "scene/material/Material.h"
#include "glm/vec3.hpp"
#include "scene/primitives/Transform.h"

class Plane {
public:
    Transform transform{};
    glm::vec3 normal{0.0f, 1.0f, 0.0f};

    Material material;
    bool checkerEnabled = false;
    float checkerScale = 1.0f;
    Material checkerMaterial;
};
