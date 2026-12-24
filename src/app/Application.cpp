#include "app/Application.h"

#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>

#include "scene/acceleration/BVH.h"
#include "scene/model/ModelLoader.h"

Application::Application()
    : window(1600, 900),
      scene(dragonScene()),
      input(window.getHandle(), scene.camera),
      ui(window.getHandle()),
      lastFrame(static_cast<float>(glfwGetTime())),
      renderer() {
    Model dragon = ModelLoader::load("assets/dragon.obj");
    dragon.material.type = Material::DIELECTRIC;
    dragon.material.albedo = glm::vec3(0.98f, 0.995f, 1.0f);
    dragon.material.roughness = 0.0f;
    dragon.material.ior = 1.5f;
    dragon.overrideMeshMaterials = true;
    dragon.transform = glm::translate(glm::mat4(1.0f), glm::vec3(5.0f, 2.3f, 0.0f))
        * glm::scale(glm::mat4(1.0f), glm::vec3(0.05f));
    scene.models.push_back(std::move(dragon));
    scene.buildTriangles();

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
