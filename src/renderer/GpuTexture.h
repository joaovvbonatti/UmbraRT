#pragma once

#include "glad/gl.h"

struct GpuTextureParams {
    GLenum internalFormat = GL_RGBA16F;
    GLenum format = GL_RGBA;
    GLenum type = GL_FLOAT;
    GLenum minFilter = GL_LINEAR;
    GLenum magFilter = GL_LINEAR;
    GLenum wrapS = GL_CLAMP_TO_EDGE;
    GLenum wrapT = GL_CLAMP_TO_EDGE;
    const void* data = nullptr;
};

// Owning RAII handle for a GL_TEXTURE_2D: construction allocates the
// texture storage, destruction deletes it. Move-only (copying would
// double-delete); a default-constructed texture is empty (id == 0).
class GpuTexture {
public:
    using Params = GpuTextureParams;

    GpuTexture() = default;
    GpuTexture(int width, int height, const Params& params = Params{});
    ~GpuTexture();

    GpuTexture(const GpuTexture&) = delete;
    GpuTexture& operator=(const GpuTexture&) = delete;
    GpuTexture(GpuTexture&& other) noexcept;
    GpuTexture& operator=(GpuTexture&& other) noexcept;

    // Allocates a replacement first, then swaps it in, so the current
    // texture stays valid if allocation of the new one fails.
    void resize(int width, int height, const Params& params = Params{});
    void reset() noexcept;

    GLuint get() const { return id; }
    int getWidth() const { return width; }
    int getHeight() const { return height; }
    explicit operator bool() const { return id != 0; }

private:
    GLuint release() noexcept;

    GLuint id = 0;
    int width = 0;
    int height = 0;
};
