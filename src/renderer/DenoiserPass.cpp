#include "renderer/DenoiserPass.h"

#include <algorithm>

DenoiserPass::DenoiserPass()
    : program("shaders/denoise.comp") {
}

void DenoiserPass::resize(int newWidth, int newHeight) {
    if (width == newWidth && height == newHeight && textures[0])
        return;

    // Allocate the replacement pair first; move-assigning it destroys the old ones.
    GpuTexture::Params params;
    params.internalFormat = GL_RGBA32F;
    std::array<GpuTexture, 2> replacement;
    replacement[0] = GpuTexture(newWidth, newHeight, params);
    replacement[1] = GpuTexture(newWidth, newHeight, params);
    textures = std::move(replacement);

    width = newWidth;
    height = newHeight;
}

GLuint DenoiserPass::execute(GLuint hdrTexture, GLuint positionTexture, GLuint normalTexture,
                             GLuint albedoTexture, GLuint varianceTexture, int width, int height) {
    if (!enabled || hdrTexture == 0 || positionTexture == 0 || normalTexture == 0 ||
        albedoTexture == 0 || varianceTexture == 0 || width <= 0 || height <= 0)
        return hdrTexture;
    resize(width, height);

    glUseProgram(program.id());
    glUniform1f(program.uniformLocation("uSigmaColor"), sigmaColor);
    glUniform1f(program.uniformLocation("uSigmaNormal"), sigmaNormal);
    glUniform1f(program.uniformLocation("uSigmaPlane"), sigmaPlane);
    glUniform1f(program.uniformLocation("uSigmaAlbedo"), sigmaAlbedo);
    glUniform1f(program.uniformLocation("uSigmaRoughness"), sigmaRoughness);
    glUniform1f(program.uniformLocation("uSigmaEmission"), sigmaEmission);
    glUniform1f(program.uniformLocation("uVarianceScale"), varianceScale);
    // G-buffer/variance guides and the unfiltered original are the same
    // for every iteration; bind once.
    glBindImageTexture(2, positionTexture, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);
    glBindImageTexture(3, normalTexture, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA16F);
    glBindImageTexture(4, albedoTexture, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA16F);
    glBindImageTexture(5, varianceTexture, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);
    glBindImageTexture(6, hdrTexture, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);

    int sourceIndex = 0; // textures[sourceIndex] holds the latest result
    for (int iteration = 0; iteration < iterations; ++iteration) {
        const GLuint source = iteration == 0 ? hdrTexture : textures[sourceIndex].get();
        const int destIndex = 1 - sourceIndex;
        glBindImageTexture(0, source, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);
        glBindImageTexture(1, textures[destIndex].get(), 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
        glUniform1i(program.uniformLocation("uStep"), 1 << iteration);
        glUniform1i(program.uniformLocation("uFinalIteration"),
                    iteration == iterations - 1 ? 1 : 0);
        glDispatchCompute((static_cast<GLuint>(width) + 15) / 16,
                          (static_cast<GLuint>(height) + 15) / 16, 1);
        glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);
        glBindImageTexture(0, 0, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);
        glBindImageTexture(1, 0, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
        sourceIndex = destIndex;
    }
    glBindImageTexture(2, 0, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);
    glBindImageTexture(3, 0, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA16F);
    glBindImageTexture(4, 0, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA16F);
    glBindImageTexture(5, 0, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);
    glBindImageTexture(6, 0, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);
    glUseProgram(0);
    return textures[sourceIndex].get();
}
