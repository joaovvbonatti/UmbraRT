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

void Renderer::render(Scene& scene) {
    if (!hasLastCamera || scene.camera != lastCamera) {
        lastCamera = scene.camera;
        hasLastCamera = true;
        scene.markRenderDirty();
    }
    if (hasLastRenderMode && lastRenderModeWasCompute != computeMode)
        scene.markRenderDirty();
    hasLastRenderMode = true;
    lastRenderModeWasCompute = computeMode;

    if (computeMode) {
        renderTexture = computePass.execute(scene, viewportWidth, viewportHeight);
        scene.markClean();
        return;
    }
    if (scene.isDirty())
        resetAccumulation();

    accumulation.resize(viewportWidth, viewportHeight);

    RenderContext context{
        scene, accumulation, VAO,
        viewportWidth, viewportHeight, frameCount
    };

    GLuint inputTexture = 0;
    for (const auto& pass : passes)
        inputTexture = pass->execute(context, inputTexture);

    renderTexture = inputTexture;
    scene.markClean();
    ++frameCount;
}

void Renderer::setComputeMode(bool enabled) {
    if (computeMode == enabled)
        return;
    computeMode = enabled;
    resetAccumulation();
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
