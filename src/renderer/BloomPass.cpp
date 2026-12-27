#include "renderer/BloomPass.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr int MAX_LEVELS = 5;

GLuint createTexture(int width, int height) {
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
    return texture;
}

void memoryBarrier() {
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);
}

void dispatch(int width, int height) {
    glDispatchCompute((static_cast<GLuint>(width) + 15) / 16,
                      (static_cast<GLuint>(height) + 15) / 16, 1);
    memoryBarrier();
}
}

BloomPass::BloomPass()
    : brightpassProgram("shaders/bloom_brightpass.comp"),
      blurProgram("shaders/bloom_blur.comp"),
      downsampleProgram("shaders/bloom_downsample.comp"),
      upsampleProgram("shaders/bloom_upsample.comp") {
}

BloomPass::~BloomPass() {
    releaseTextures();
}

void BloomPass::setThreshold(float value) { threshold = std::clamp(value, 0.0f, 10.0f); }
void BloomPass::setStrength(float value) { strength = std::clamp(value, 0.0f, 5.0f); }
void BloomPass::setRadius(float value) { radius = std::clamp(value, 0.25f, 3.0f); }

void BloomPass::releaseTextures() {
    for (Level& level : levels)
        glDeleteTextures(2, level.textures);
    levels.clear();
    if (bloomTexture != 0) {
        glDeleteTextures(1, &bloomTexture);
        bloomTexture = 0;
    }
    width = 0;
    height = 0;
}

void BloomPass::resize(int newWidth, int newHeight) {
    if (width == newWidth && height == newHeight && !levels.empty())
        return;
    releaseTextures();
    width = newWidth;
    height = newHeight;

    int levelWidth = newWidth;
    int levelHeight = newHeight;
    for (int i = 0; i < MAX_LEVELS; ++i) {
        levelWidth = std::max(1, levelWidth / 2);
        levelHeight = std::max(1, levelHeight / 2);
        Level level;
        level.width = levelWidth;
        level.height = levelHeight;
        glGenTextures(2, level.textures);
        for (GLuint texture : level.textures) {
            glBindTexture(GL_TEXTURE_2D, texture);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, levelWidth, levelHeight, 0,
                         GL_RGBA, GL_FLOAT, nullptr);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        }
        glBindTexture(GL_TEXTURE_2D, 0);
        levels.push_back(level);
        if (levelWidth <= 1 && levelHeight <= 1)
            break;
    }
    bloomTexture = createTexture(levels.front().width, levels.front().height);
}

GLuint BloomPass::execute(GLuint hdrTexture, int newWidth, int newHeight) {
    if (!enabled || hdrTexture == 0 || newWidth <= 0 || newHeight <= 0)
        return 0;
    resize(newWidth, newHeight);

    // Brightpass + downsample: HDR (full res) -> level 0 ping.
    const Level& level0 = levels.front();
    glUseProgram(brightpassProgram.id());
    glBindImageTexture(0, hdrTexture, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);
    glBindImageTexture(1, level0.textures[0], 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA16F);
    glUniform1f(brightpassProgram.uniformLocation("uThreshold"), threshold);
    glUniform1f(brightpassProgram.uniformLocation("uSoftKnee"), 0.5f);
    dispatch(level0.width, level0.height);
    glBindImageTexture(0, 0, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);
    glBindImageTexture(1, 0, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA16F);

    // Per level: separable blur (ping), then downsample into the next level.
    for (size_t i = 0; i < levels.size(); ++i) {
        Level& level = levels[i];
        glUseProgram(blurProgram.id());
        glUniform1f(blurProgram.uniformLocation("uRadius"), radius);
        for (int pass = 0; pass < 2; ++pass) {
            const int directionX = pass == 0 ? 1 : 0;
            const int directionY = pass == 0 ? 0 : 1;
            glBindImageTexture(0, level.textures[pass], 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA16F);
            glBindImageTexture(1, level.textures[1 - pass], 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA16F);
            glUniform2i(blurProgram.uniformLocation("uDirection"), directionX, directionY);
            dispatch(level.width, level.height);
            glBindImageTexture(0, 0, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA16F);
            glBindImageTexture(1, 0, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA16F);
        }
        if (i + 1 >= levels.size())
            break;
        Level& next = levels[i + 1];
        glUseProgram(downsampleProgram.id());
        glBindImageTexture(0, level.textures[0], 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA16F);
        glBindImageTexture(1, next.textures[0], 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA16F);
        dispatch(next.width, next.height);
        glBindImageTexture(0, 0, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA16F);
        glBindImageTexture(1, 0, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA16F);
    }

    // Upsample smallest-to-largest, accumulating into the bloom texture.
    // First step overwrites (initialize); following steps add.
    glUseProgram(upsampleProgram.id());
    for (int i = static_cast<int>(levels.size()) - 1; i >= 0; --i) {
        const Level& level = levels[static_cast<size_t>(i)];
        const bool first = i == static_cast<int>(levels.size()) - 1;
        glBindImageTexture(0, level.textures[0], 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA16F);
        glBindImageTexture(1, bloomTexture, 0, GL_FALSE, 0, GL_READ_WRITE, GL_RGBA16F);
        glUniform1f(upsampleProgram.uniformLocation("uInitialize"), first ? 1.0f : 0.0f);
        dispatch(level0.width, level0.height);
        glBindImageTexture(0, 0, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA16F);
        glBindImageTexture(1, 0, 0, GL_FALSE, 0, GL_READ_WRITE, GL_RGBA16F);
    }
    glUseProgram(0);
    return bloomTexture;
}
