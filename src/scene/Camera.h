#pragma once

#include <glm/glm.hpp>

class Camera {
public:
    Camera();

    bool operator==(const Camera&) const = default;

    void updateVectors();

    void processKeyboard(bool forward, bool backward, bool left, bool right, bool up, bool down, float deltaTime);

    void processMouse(float xOffset, float yOffset);

    glm::vec3 position;

    float fov = 60.f;

    // Thin-lens depth of field: radius of the lens disk in world units
    // (0 = pinhole) and distance from the camera to the focal plane,
    // measured along the forward axis.
    float apertureRadius = 0.0f;
    float focusDistance = 12.0f;

    glm::vec3 forward;
    glm::vec3 right;
    glm::vec3 up;

    float yaw;
    float pitch;

    float speed;
    float sensitivity;
};
