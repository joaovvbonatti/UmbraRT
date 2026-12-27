#include "renderer/PostProcessPass.h"

PostProcessPass::PostProcessPass()
    : program("shaders/composite.comp") {
    const float black[4]{0.0f, 0.0f, 0.0f, 0.0f};
    glGenTextures(1, &dummyBlackTexture);
    glBindTexture(GL_TEXTURE_2D, dummyBlackTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, 1, 1, 0, GL_RGBA, GL_FLOAT, black);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
}

PostProcessPass::~PostProcessPass() {
    if (displayTexture != 0)
        glDeleteTextures(1, &displayTexture);
    if (dummyBlackTexture != 0)
        glDeleteTextures(1, &dummyBlackTexture);
}

void PostProcessPass::resize(int newWidth, int newHeight) {
    if (width == newWidth && height == newHeight)
        return;
    if (displayTexture != 0) {
        glDeleteTextures(1, &displayTexture);
        displayTexture = 0;
    }
    width = newWidth;
    height = newHeight;
    glGenTextures(1, &displayTexture);
    glBindTexture(GL_TEXTURE_2D, displayTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
}

GLuint PostProcessPass::execute(GLuint hdrTexture, GLuint bloomTexture, int newWidth,
                                int newHeight, float bloomStrength) {
    if (hdrTexture == 0 || newWidth <= 0 || newHeight <= 0)
        return displayTexture;
    resize(newWidth, newHeight);

    const bool useBloom = bloomTexture != 0;
    glUseProgram(program.id());
    glBindImageTexture(0, hdrTexture, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);
    glBindImageTexture(1, useBloom ? bloomTexture : dummyBlackTexture, 0, GL_FALSE, 0,
                       GL_READ_ONLY, GL_RGBA16F);
    glBindImageTexture(2, displayTexture, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA8);
    glUniform1f(program.uniformLocation("uBloomStrength"), bloomStrength);
    glUniform1i(program.uniformLocation("uUseBloom"), useBloom ? 1 : 0);
    glDispatchCompute((static_cast<GLuint>(width) + 15) / 16,
                      (static_cast<GLuint>(height) + 15) / 16, 1);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);
    glBindImageTexture(0, 0, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);
    glBindImageTexture(1, 0, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA16F);
    glBindImageTexture(2, 0, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA8);
    glUseProgram(0);
    return displayTexture;
}
