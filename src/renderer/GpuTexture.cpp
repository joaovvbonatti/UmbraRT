#include "renderer/GpuTexture.h"

#include <utility>

GpuTexture::GpuTexture(int newWidth, int newHeight, const Params& params) {
    glGenTextures(1, &id);
    width = newWidth;
    height = newHeight;
    glBindTexture(GL_TEXTURE_2D, id);
    glTexImage2D(GL_TEXTURE_2D, 0, params.internalFormat, width, height, 0,
                 params.format, params.type, params.data);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, params.minFilter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, params.magFilter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, params.wrapS);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, params.wrapT);
    glBindTexture(GL_TEXTURE_2D, 0);
}

GpuTexture::~GpuTexture() {
    reset();
}

GpuTexture::GpuTexture(GpuTexture&& other) noexcept
    : id(other.release()), width(other.width), height(other.height) {
    other.width = 0;
    other.height = 0;
}

GpuTexture& GpuTexture::operator=(GpuTexture&& other) noexcept {
    if (this != &other) {
        reset();
        id = other.release();
        width = other.width;
        height = other.height;
        other.width = 0;
        other.height = 0;
    }
    return *this;
}

void GpuTexture::resize(int newWidth, int newHeight, const Params& params) {
    GpuTexture replacement(newWidth, newHeight, params);
    *this = std::move(replacement);
}

void GpuTexture::reset() noexcept {
    if (id != 0) {
        glDeleteTextures(1, &id);
        id = 0;
    }
    width = 0;
    height = 0;
}

GLuint GpuTexture::release() noexcept {
    const GLuint released = id;
    id = 0;
    return released;
}
