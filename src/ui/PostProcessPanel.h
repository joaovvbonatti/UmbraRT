#pragma once

#include "renderer/Renderer.h"

// Dedicated panel for post-processing effects applied over the final HDR
// image (bloom first). Unlike the Renderer panel, these settings do not
// invalidate the accumulated samples, so they can be tweaked live.
class PostProcessPanel {
public:
    void draw(Renderer& renderer);
};
