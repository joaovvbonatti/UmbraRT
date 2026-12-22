#include "app/Application.h"

#include <GLFW/glfw3.h>

#include "scene/acceleration/BVH.h"

Application::Application()
    : window(1600, 900),
      scene(floatingGridScene(999)),
      input(window.getHandle(), scene.camera),
      ui(window.getHandle()),
      lastFrame(static_cast<float>(glfwGetTime())),
      renderer() {
    scene.camera.position = glm::vec3(-10.0f, 5.0f, 0.0f);
    scene.camera.yaw = 0.0f;
    scene.camera.updateVectors();
}

int Application::run() {
    BVH BVH;
    BVH.build(scene);



    while (!window.shouldClose()) {
        const float currentFrame = static_cast<float>(glfwGetTime());
        const float deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        input.update(deltaTime);

        renderer.render(scene);

        ui.beginFrame();
        ui.drawCameraPanel(scene.camera);
        ui.drawSceneEditorPanel(scene);
        ui.drawRenderPanel(renderer);
        ui.drawViewport(renderer);
        ui.endFrame();

        window.swapBuffers();
        window.pollEvents();
    }

    return 0;
}
