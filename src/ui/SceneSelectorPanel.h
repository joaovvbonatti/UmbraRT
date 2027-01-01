#pragma once

#include "scene/Scene.h"

#include <string>

// Panel that loads one of the built-in scenes from sceneCatalog(),
// replacing the current scene (and its camera) wholesale.
class SceneSelectorPanel {
public:
    SceneSelectorPanel();

    void draw(Scene& scene);

private:
    int selectedIndex = 0;
    int loadedIndex = -1;
    int seed = 42;
    std::string error;
};
