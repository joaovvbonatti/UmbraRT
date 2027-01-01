#pragma once

#include "renderer/Renderer.h"

#include <string>

// Panel that exports the current display texture (exactly what the
// viewport shows, debug views included) as a PNG.
class ExportPanel {
public:
    ExportPanel();

    void draw(Renderer& renderer);

private:
    void resetDefaultPath();

    char path[512]{};
    std::string feedback;
    bool feedbackSuccess = false;
};
