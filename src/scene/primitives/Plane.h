#pragma once
#include "scene/material/Material.h"
#include "glm/vec3.hpp"

class Plane {
public:
    glm::vec3 point;
    glm::vec3 normal;

    Material material;
    bool checkerEnabled = false;
    float checkerScale = 1.0f;
    Material checkerMaterial;
};
