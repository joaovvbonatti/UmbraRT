#pragma once
#include <vector>

#include "scene/model/Vertex.h"
#include "scene/material/Material.h"

class Mesh {
public:
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    Material material;
};
