#include "renderer/PostProcessPass.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

#include <algorithm>
#include <filesystem>
#include <vector>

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

bool PostProcessPass::exportPNG(const std::string& path, std::string& error) const {
    if (path.empty()) {
        error = "Export path is empty.";
        return false;
    }
    if (width <= 0 || height <= 0 || !displayTexture) {
        error = "No rendered frame available to export yet.";
        return false;
    }

    const std::filesystem::path destination(path);
    if (destination.has_parent_path()) {
        std::error_code ec;
        std::filesystem::create_directories(destination.parent_path(), ec);
        if (ec) {
            error = "Could not create folder for '" + destination.parent_path().string() + "'.";
            return false;
        }
    }

    // The display texture is RGBA8 and already tonemapped/sRGB-encoded,
    // so the readback is a straight WYSIWYG copy of what the viewport shows.
    std::vector<unsigned char> rgba(static_cast<size_t>(width) * height * 4);
    glBindTexture(GL_TEXTURE_2D, displayTexture.get());
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    glBindTexture(GL_TEXTURE_2D, 0);

    // GL rows are bottom-up; PNG expects top-down. Drop alpha while flipping.
    std::vector<unsigned char> rgb(static_cast<size_t>(width) * height * 3);
    const size_t srcStride = static_cast<size_t>(width) * 4;
    const size_t dstStride = static_cast<size_t>(width) * 3;
    for (int y = 0; y < height; ++y) {
        const unsigned char* src = rgba.data() + static_cast<size_t>(height - 1 - y) * srcStride;
        unsigned char* dst = rgb.data() + static_cast<size_t>(y) * dstStride;
        for (int x = 0; x < width; ++x)
            std::copy_n(src + static_cast<size_t>(x) * 4, 3, dst + static_cast<size_t>(x) * 3);
    }

    const int written = stbi_write_png(path.c_str(), width, height, 3, rgb.data(),
                                       static_cast<int>(dstStride));
    if (!written) {
        error = "Could not write PNG to '" + path + "'.";
        return false;
    }
    return true;
}
