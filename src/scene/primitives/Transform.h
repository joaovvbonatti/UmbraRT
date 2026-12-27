#pragma once
#include "glm/vec3.hpp"

// Shared placement for every primitive. Rotation is prepared here but not
// applied by the renderer yet (all primitives are axis-aligned on the GPU).
struct Transform {
    glm::vec3 position{0.0f};
    glm::vec3 rotationDegrees{0.0f};

    Transform() = default;
    explicit Transform(glm::vec3 position_) : position(position_) {}
};
