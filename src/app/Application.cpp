#include "app/Application.h"

#include <GLFW/glfw3.h>

Application::Application()
    : window(1600, 900),
      input(window.getHandle(), camera),
      ui(window.getHandle()),
      lastFrame(static_cast<float>(glfwGetTime())),
      renderer(),
      scene(floatingGridScene(42)) {
    camera.position = glm::vec3(-10.0f, 5.0f, 0.0f);
    camera.yaw = 0.0f;
}

int Application::run() {
    while (!window.shouldClose()) {
        const float currentFrame = static_cast<float>(glfwGetTime());
        const float deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        input.update(deltaTime);

        renderer.render(camera, scene);

        bool changed = false;

        ui.beginFrame();
        changed |= ui.drawCameraPanel(camera);
        changed |= ui.drawScenePanel(scene);
        changed |= ui.drawRenderPanel(renderer);
        changed |= ui.drawSkyPanel(scene);
        ui.drawViewport(renderer);
        ui.endFrame();

        if (changed) {
            renderer.resetAccumulation();
        }

        window.swapBuffers();
        window.pollEvents();
    }

    return 0;
}
