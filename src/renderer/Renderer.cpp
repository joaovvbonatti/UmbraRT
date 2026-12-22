#include "renderer/Renderer.h"

void Renderer::render(Scene& scene) {
    if (!hasLastCamera || scene.camera != lastCamera) {
        lastCamera = scene.camera;
        hasLastCamera = true;
        scene.markRenderDirty();
    }
    renderTexture = computePass.execute(scene, viewportWidth, viewportHeight);
    scene.markClean();
}

void Renderer::setViewportSize(int width, int height) {
    viewportWidth = width;
    viewportHeight = height;
}
