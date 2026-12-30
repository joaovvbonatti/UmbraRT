#include "renderer/PostProcessPass.h"

#include <algorithm>

PostProcessPass::PostProcessPass()
    : program("shaders/composite.comp") {
    const float black[4]{0.0f, 0.0f, 0.0f, 0.0f};
    GpuTexture::Params params;
    params.minFilter = GL_NEAREST;
    params.magFilter = GL_NEAREST;
    params.data = black;
    dummyBlackTexture = GpuTexture(1, 1, params);
    // Fallbacks for the debug-view bindings when no G-buffer is bound.
    GpuTexture::Params positionParams;
    positionParams.internalFormat = GL_RGBA32F;
    positionParams.minFilter = GL_NEAREST;
    positionParams.magFilter = GL_NEAREST;
    positionParams.data = black;
    dummyPositionTexture = GpuTexture(1, 1, positionParams);
    GpuTexture::Params normalParams;
    normalParams.minFilter = GL_NEAREST;
    normalParams.magFilter = GL_NEAREST;
    normalParams.data = black;
    dummyNormalTexture = GpuTexture(1, 1, normalParams);
}

void PostProcessPass::setChromaticAberration(float amount) {
    chromaticAberration = std::clamp(amount, 0.0f, 0.1f);
}

void PostProcessPass::setDepthFar(float value) {
    depthFar = std::clamp(value, 0.1f, 1000.0f);
}

void PostProcessPass::resize(int newWidth, int newHeight) {
    if (width == newWidth && height == newHeight)
        return;
    GpuTexture::Params params;
    params.internalFormat = GL_RGBA8;
    params.type = GL_UNSIGNED_BYTE;
    displayTexture = GpuTexture(newWidth, newHeight, params);
    width = newWidth;
    height = newHeight;
}

GLuint PostProcessPass::execute(GLuint hdrTexture, GLuint bloomTexture, int newWidth,
                                int newHeight, float bloomStrength, GLuint positionTexture,
                                GLuint normalTexture) {
    if (hdrTexture == 0 || newWidth <= 0 || newHeight <= 0)
        return displayTexture.get();
    resize(newWidth, newHeight);

    const bool useBloom = bloomTexture != 0;
    glUseProgram(program.id());
    glBindImageTexture(0, hdrTexture, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);
    glBindImageTexture(1, useBloom ? bloomTexture : dummyBlackTexture.get(), 0, GL_FALSE, 0,
                       GL_READ_ONLY, GL_RGBA16F);
    glBindImageTexture(2, displayTexture.get(), 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA8);
    glBindImageTexture(3, positionTexture != 0 ? positionTexture : dummyPositionTexture.get(), 0,
                       GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);
    glBindImageTexture(4, normalTexture != 0 ? normalTexture : dummyNormalTexture.get(), 0,
                       GL_FALSE, 0, GL_READ_ONLY, GL_RGBA16F);
    glUniform1f(program.uniformLocation("uBloomStrength"), bloomStrength);
    glUniform1i(program.uniformLocation("uUseBloom"), useBloom ? 1 : 0);
    glUniform1f(program.uniformLocation("uChromaticAberration"), chromaticAberration);
    glUniform1i(program.uniformLocation("uViewMode"), static_cast<int>(viewMode));
    glUniform1f(program.uniformLocation("uDepthFar"), depthFar);
    glDispatchCompute((static_cast<GLuint>(width) + 15) / 16,
                      (static_cast<GLuint>(height) + 15) / 16, 1);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);
    glBindImageTexture(0, 0, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);
    glBindImageTexture(1, 0, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA16F);
    glBindImageTexture(2, 0, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA8);
    glBindImageTexture(3, 0, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);
    glBindImageTexture(4, 0, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA16F);
    glUseProgram(0);
    return displayTexture.get();
}
