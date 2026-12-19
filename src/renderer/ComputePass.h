#pragma once

#include "glad/gl.h"

class ComputePass {
public:
    ComputePass();
    ~ComputePass();

    ComputePass(const ComputePass&) = delete;
    ComputePass& operator=(const ComputePass&) = delete;

    GLuint execute(int width, int height);

private:
    void resize(int width, int height);

    GLuint program = 0;
    GLuint texture = 0;
    int width = 0;
    int height = 0;
};
