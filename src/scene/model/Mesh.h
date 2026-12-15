#pragma once
#include <vector>

#include "scene/model/Vertex.h"

class Mesh {
public:
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
};
