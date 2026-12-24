#pragma once
#include <string>
#include <stdexcept>

#include "scene/model/Model.h"

class ModelLoader {
public:
    static Model load(const std::string& path);
};
