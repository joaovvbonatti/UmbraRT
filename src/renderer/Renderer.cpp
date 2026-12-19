#include "renderer/Renderer.h"

#include "renderer/PresentPass.h"
#include "renderer/RayTracingPass.h"

Renderer::Renderer() {
    glGenVertexArrays(1, &VAO);
    passes.push_back(std::make_unique<RayTracingPass>());
    passes.push_back(std::make_unique<PresentPass>());
}

Renderer::~Renderer() {
    glDeleteVertexArrays(1, &VAO);
}

void Renderer::render(Camera& camera, Scene& scene) {
    if (scene.isDirty())
        resetAccumulation();

    accumulation.resize(viewportWidth, viewportHeight);
    if (accumulation.cameraChanged(camera)) {
        frameCount = 0;
        accumulation.reset();
    }

    RenderContext context{
        camera, scene, accumulation, VAO,
        viewportWidth, viewportHeight, frameCount
    };

    GLuint inputTexture = 0;
    for (const auto& pass : passes)
        inputTexture = pass->execute(context, inputTexture);

    renderTexture = inputTexture;
    ++frameCount;
}

void Renderer::setViewportSize(int width, int height) {
    viewportWidth = width;
    viewportHeight = height;
    accumulation.resize(width, height);
    for (const auto& pass : passes)
        pass->resize(width, height);
}

void Renderer::resetAccumulation() {
    accumulation.reset();
    frameCount = 0;
}
