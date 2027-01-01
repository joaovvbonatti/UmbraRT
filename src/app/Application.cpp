#include "app/Application.h"

#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>


Application::Application()
    : window(1600, 900),
      scene(sceneCatalog()[defaultSceneIndex()].load(42)),
      input(window.getHandle(), scene.camera),
      ui(window.getHandle()),
      lastFrame(static_cast<float>(glfwGetTime())),
      renderer() {
}

int Application::run() {
    while (!window.shouldClose()) {
        const float currentFrame = static_cast<float>(glfwGetTime());
        const float deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        input.update(deltaTime);

        renderer.render(scene);

        ui.beginFrame();
        ui.drawCameraPanel(scene.camera);
        ui.drawSceneSelectorPanel(scene);
        ui.drawSceneEditorPanel(scene);
        ui.drawRenderPanel(renderer);
        ui.drawPostProcessPanel(renderer);
        ui.drawExportPanel(renderer);
        ui.drawViewport(renderer);
        ui.endFrame();

        window.swapBuffers();
        window.pollEvents();
    }

    return 0;
}
