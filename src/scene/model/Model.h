#pragma once
#include "scene/model/Mesh.h"
#include <glm/glm.hpp>
#include <string>

class Model {
public:
    std::vector<Mesh> meshes;
    std::string sourcePath;
    std::string name;
    glm::vec3 rotationDegrees{0.0f};
    Material material;
    bool overrideMeshMaterials = false;

    glm::mat4 transform {1.0f};
};
