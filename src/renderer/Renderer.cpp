#include "renderer/Renderer.h"

void Renderer::render(Scene& scene) {
    if (!hasLastCamera || scene.camera != lastCamera) {
        lastCamera = scene.camera;
        hasLastCamera = true;
        scene.markRenderDirty();
    }

    bool uploaded = false;
    if (!gpuScene.isUploaded() || scene.isGeometryDirty()) {
        gpuScene.upload(scene);
        uploaded = true;
    }
    if (uploaded || scene.isDirty())
        computePass.resetAccumulation();

    const GLuint hdrTexture = computePass.execute(gpuScene, scene, viewportWidth, viewportHeight);
    const int width = computePass.getWidth();
    const int height = computePass.getHeight();
    const GLuint bloomTexture = bloomPass.execute(hdrTexture, width, height);
    renderTexture = postProcessPass.execute(hdrTexture, bloomTexture, width, height,
                                             bloomPass.getStrength());
    scene.markClean();
}

void Renderer::setViewportSize(int width, int height) {
    viewportWidth = width;
    viewportHeight = height;
}
