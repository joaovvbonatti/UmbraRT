#pragma once

#include "glad/gl.h"

#include <cstddef>

// Owning RAII handle for a GL buffer: construction generates the buffer,
// destruction deletes it. Move-only (copying would double-delete).
class GpuBuffer {
public:
    GpuBuffer();
    ~GpuBuffer();

    GpuBuffer(const GpuBuffer&) = delete;
    GpuBuffer& operator=(const GpuBuffer&) = delete;
    GpuBuffer(GpuBuffer&& other) noexcept;
    GpuBuffer& operator=(GpuBuffer&& other) noexcept;

    // Reallocates the storage and (re)binds it at the given binding point.
    void allocate(size_t bytes, const void* data, GLuint binding);
    void reset() noexcept;

    GLuint get() const { return id; }
    explicit operator bool() const { return id != 0; }

private:
    GLuint release() noexcept;

    GLuint id = 0;
};
