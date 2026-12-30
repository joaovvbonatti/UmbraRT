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

GLuint DenoiserPass::execute(GLuint hdrTexture, int newWidth, int newHeight) {
    if (!enabled || hdrTexture == 0 || newWidth <= 0 || newHeight <= 0)
        return hdrTexture;
    resize(newWidth, newHeight);

    glUseProgram(program.id());
    glUniform1f(program.uniformLocation("uSigmaColor"), sigmaColor);

    int sourceIndex = 0; // textures[sourceIndex] holds the latest result
    for (int iteration = 0; iteration < iterations; ++iteration) {
        const GLuint source = iteration == 0 ? hdrTexture : textures[sourceIndex].get();
        const int destIndex = 1 - sourceIndex;
        glBindImageTexture(0, source, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);
        glBindImageTexture(1, textures[destIndex].get(), 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
        glUniform1i(program.uniformLocation("uStep"), 1 << iteration);
        glDispatchCompute((static_cast<GLuint>(width) + 15) / 16,
                          (static_cast<GLuint>(height) + 15) / 16, 1);
        glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);
        glBindImageTexture(0, 0, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);
        glBindImageTexture(1, 0, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
        sourceIndex = destIndex;
    }
    glUseProgram(0);
    return textures[sourceIndex].get();
}
