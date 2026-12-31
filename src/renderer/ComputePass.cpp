#include "renderer/ComputePass.h"

#include <glm/vec4.hpp>
#include <algorithm>
#include <cmath>

ComputePass::ComputePass()
    : program("shaders/compute.comp") {
    static constexpr const char* uniformNames[UniformCount] = {
        "uResolution", "uPrimitiveCount", "uPlaneCount", "uTriangleCount",
        "uBVHNodeCount", "uEmitterCount", "uUseBVH", "uFrame", "uSampleCount",
        "uMaxSampleLuminance", "uCameraPosition", "uCameraForward", "uCameraRight",
        "uCameraUp", "uCameraScale", "uSkyColor", "uSkyHorizon", "uSkyIntensity",
        "uMaxPathDepth", "uFogEnabled", "uFogColor", "uFogStart", "uFogEnd",
        "uApertureRadius", "uFocusDistance", "uTileOffset"
    };
    for (int i = 0; i < UniformCount; ++i)
        uniformLocations[i] = program.uniformLocation(uniformNames[i]);
}

void ComputePass::resetAccumulation() {
    sampleCount = 0;
    currentAccumulationIndex = 0;
}

void ComputePass::setUseBVH(bool enabled) {
    if (useBVH == enabled)
        return;
    useBVH = enabled;
    resetAccumulation();
}

void ComputePass::setRenderScale(float scale) {
    scale = glm::clamp(scale, 0.25f, 1.0f);
    if (renderScale == scale)
        return;
    renderScale = scale;
    width = 0;
    height = 0;
    resetAccumulation();
}

void ComputePass::setMaxPathDepth(int depth) {
    depth = std::clamp(depth, 2, 10);
    if (maxPathDepth == depth)
        return;
    maxPathDepth = depth;
    resetAccumulation();
}

void ComputePass::setMaxSampleLuminance(float luminance) {
    if (maxSampleLuminance == luminance)
        return;
    maxSampleLuminance = luminance;
    resetAccumulation();
}

void ComputePass::resize(int newWidth, int newHeight) {
    if (width == newWidth && height == newHeight)
        return;

    // Allocate the replacement pair first; move-assigning it destroys the old one.
    GpuTexture::Params params;
    params.internalFormat = GL_RGBA32F;
    std::array<GpuTexture, 2> replacement;
    replacement[0] = GpuTexture(newWidth, newHeight, params);
    replacement[1] = GpuTexture(newWidth, newHeight, params);
    accumulationTextures = std::move(replacement);

    std::array<GpuTexture, 2> secondMomentReplacement;
    secondMomentReplacement[0] = GpuTexture(newWidth, newHeight, params);
    secondMomentReplacement[1] = GpuTexture(newWidth, newHeight, params);
    secondMomentTextures = std::move(secondMomentReplacement);

    // G-buffer AOVs and the variance share the accumulation size
    // (see compute.comp bindings 2-4 and 7).
    primaryPositionTexture = GpuTexture(newWidth, newHeight, params);
    primaryNormalTexture = GpuTexture(newWidth, newHeight);
    primaryAlbedoTexture = GpuTexture(newWidth, newHeight);
    varianceTexture = GpuTexture(newWidth, newHeight, params);

    width = newWidth;
    height = newHeight;
    resetAccumulation();
}

GLuint ComputePass::execute(const GpuScene& gpuScene, const Scene& scene, int newWidth, int newHeight) {
    if (newWidth <= 0 || newHeight <= 0)
        return accumulationTextures[currentAccumulationIndex].get();

    newWidth = std::max(1, static_cast<int>(std::lround(newWidth * renderScale)));
    newHeight = std::max(1, static_cast<int>(std::lround(newHeight * renderScale)));
    resize(newWidth, newHeight);

    glUseProgram(program.id());
    gpuScene.bind();
    const int outputIndex = 1 - currentAccumulationIndex;
    glBindImageTexture(0, accumulationTextures[outputIndex].get(), 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
    glBindImageTexture(1, accumulationTextures[currentAccumulationIndex].get(), 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);
    glBindImageTexture(2, primaryPositionTexture.get(), 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
    glBindImageTexture(3, primaryNormalTexture.get(), 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA16F);
    glBindImageTexture(4, primaryAlbedoTexture.get(), 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA16F);
    glBindImageTexture(5, secondMomentTextures[currentAccumulationIndex].get(), 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);
    glBindImageTexture(6, secondMomentTextures[outputIndex].get(), 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
    glBindImageTexture(7, varianceTexture.get(), 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
    glUniform2i(uniformLocations[UResolution], width, height);
    glUniform1i(uniformLocations[UPrimitiveCount], gpuScene.getPrimitiveCount());
    glUniform1i(uniformLocations[UPlaneCount], gpuScene.getPlaneCount());
    glUniform1i(uniformLocations[UTriangleCount], gpuScene.getTriangleCount());
    glUniform1i(uniformLocations[UBVHNodeCount], gpuScene.getBVHNodeCount());
    glUniform1i(uniformLocations[UEmitterCount], gpuScene.getEmitterCount());
    glUniform1i(uniformLocations[UUseBVH], useBVH ? 1 : 0);
    glUniform1i(uniformLocations[UFrame], sampleCount);
    glUniform1i(uniformLocations[USampleCount], sampleCount + 1);
    glUniform1f(uniformLocations[UMaxSampleLuminance], maxSampleLuminance);
    glUniform3f(uniformLocations[UCameraPosition], scene.camera.position.x, scene.camera.position.y, scene.camera.position.z);
    glUniform3f(uniformLocations[UCameraForward], scene.camera.forward.x, scene.camera.forward.y, scene.camera.forward.z);
    glUniform3f(uniformLocations[UCameraRight], scene.camera.right.x, scene.camera.right.y, scene.camera.right.z);
    glUniform3f(uniformLocations[UCameraUp], scene.camera.up.x, scene.camera.up.y, scene.camera.up.z);
    glUniform1f(uniformLocations[UCameraScale], std::tan(scene.camera.fov * 0.00872664625997f));
    glUniform3f(uniformLocations[USkyColor], scene.skyColor.x, scene.skyColor.y, scene.skyColor.z);
    glUniform3f(uniformLocations[USkyHorizon], scene.skyHorizon.x, scene.skyHorizon.y, scene.skyHorizon.z);
    glUniform1f(uniformLocations[USkyIntensity], scene.skyIntensity);
    glUniform1i(uniformLocations[UMaxPathDepth], maxPathDepth);
    glUniform1i(uniformLocations[UFogEnabled], scene.fogEnabled ? 1 : 0);
    glUniform3f(uniformLocations[UFogColor], scene.fogColor.x, scene.fogColor.y, scene.fogColor.z);
    glUniform1f(uniformLocations[UFogStart], scene.fogStart);
    glUniform1f(uniformLocations[UFogEnd], scene.fogEnd);
    glUniform1f(uniformLocations[UApertureRadius], std::max(scene.camera.apertureRadius, 0.0f));
    glUniform1f(uniformLocations[UFocusDistance], std::max(scene.camera.focusDistance, 0.001f));
    // Dispatch in horizontal bands with a finish between them: each band
    // is its own short GPU job, so a heavy scene at full render scale
    // cannot keep the GPU busy in one dispatch long enough to trip the
    // driver watchdog (which presents as a crash). Bands write disjoint
    // rows, so the accumulated result is identical to a full dispatch.
    for (int y = 0; y < height; y += kTileRows) {
        const int bandHeight = std::min(kTileRows, height - y);
        glUniform2i(uniformLocations[UTileOffset], 0, y);
        glDispatchCompute((static_cast<GLuint>(width) + 15) / 16,
                          (static_cast<GLuint>(bandHeight) + 15) / 16, 1);
        glFinish();
    }
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);
    glBindImageTexture(0, 0, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
    glBindImageTexture(1, 0, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);
    glBindImageTexture(2, 0, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
    glBindImageTexture(3, 0, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA16F);
    glBindImageTexture(4, 0, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA16F);
    glBindImageTexture(5, 0, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);
    glBindImageTexture(6, 0, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
    glBindImageTexture(7, 0, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
    currentAccumulationIndex = outputIndex;
    ++sampleCount;
    return accumulationTextures[currentAccumulationIndex].get();
}
