#pragma once

#include "glad/gl.h"

// Compiles and links a single compute shader from disk, throwing
// std::runtime_error with the compiler/linker log on failure.
class ShaderProgram {
public:
    explicit ShaderProgram(const char* path);
    ~ShaderProgram();

    ShaderProgram(const ShaderProgram&) = delete;
    ShaderProgram& operator=(const ShaderProgram&) = delete;

    GLuint id() const { return program; }
    GLint uniformLocation(const char* name) const;

private:
    GLuint program = 0;
};
