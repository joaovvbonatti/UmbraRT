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
    } else if (scene.isMaterialsDirty()) {
        gpuScene.updateMaterials(scene);
    }
    if (uploaded || scene.isDirty())
        computePass.resetAccumulation();

    const GLuint hdrTexture = computePass.execute(gpuScene, scene, viewportWidth, viewportHeight);
    const int width = computePass.getWidth();
    const int height = computePass.getHeight();
    // Debug views (Radiance/Depth/Normal) show the buffers as traced:
    // skip the denoiser and bloom entirely and feed PostProcessPass the
    // raw accumulation plus the G-buffer textures it visualizes.
    const bool showFinal = postProcessPass.getViewMode() == PostProcessPass::ViewMode::Final;
    GLuint denoisedTexture = hdrTexture;
    GLuint bloomTexture = 0;
    if (showFinal) {
        denoisedTexture = denoiserPass.execute(
            hdrTexture, computePass.getPrimaryPositionTexture(),
            computePass.getPrimaryNormalTexture(), computePass.getPrimaryAlbedoTexture(),
            computePass.getVarianceTexture(), width, height);
        bloomTexture = bloomPass.execute(denoisedTexture, width, height);
    }
    renderTexture = postProcessPass.execute(
        denoisedTexture, bloomTexture, width, height, bloomPass.getStrength(),
        computePass.getPrimaryPositionTexture(), computePass.getPrimaryNormalTexture());
    scene.markClean();
}

void Renderer::setViewportSize(int width, int height) {
    viewportWidth = width;
    viewportHeight = height;
}
