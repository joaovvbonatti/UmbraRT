#include "renderer/GpuBuffer.h"

GpuBuffer::GpuBuffer() {
    glGenBuffers(1, &id);
}

GpuBuffer::~GpuBuffer() {
    reset();
}

GpuBuffer::GpuBuffer(GpuBuffer&& other) noexcept
    : id(other.release()) {
}

GpuBuffer& GpuBuffer::operator=(GpuBuffer&& other) noexcept {
    if (this != &other) {
        reset();
        id = other.release();
    }
    return *this;
}

void GpuBuffer::allocate(size_t bytes, const void* data, GLuint binding) {
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, id);
    glBufferData(GL_SHADER_STORAGE_BUFFER, static_cast<GLsizeiptr>(bytes), data, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, binding, id);
}

void GpuBuffer::reset() noexcept {
    if (id != 0) {
        glDeleteBuffers(1, &id);
        id = 0;
    }
}

GLuint GpuBuffer::release() noexcept {
    const GLuint released = id;
    id = 0;
    return released;
}
