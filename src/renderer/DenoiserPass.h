#pragma once

#include "renderer/GpuTexture.h"
#include "renderer/ShaderProgram.h"

#include <algorithm>
#include <array>

// Bilateral denoiser over the accumulated HDR radiance from ComputePass.
// Self-guided for now: the range kernel uses the radiance itself (relative
// log luminance, see denoise.comp). Runs as a dilated 3x3 à trous filter
// (step 1, 2, 4, ...) ping-ponging between two RGBA32F textures, so the
// output keeps the format downstream passes expect. The accumulated image
// is only read, never written back. Returns the input texture unchanged
// when disabled.
class DenoiserPass {
public:
    DenoiserPass();

    DenoiserPass(const DenoiserPass&) = delete;
    DenoiserPass& operator=(const DenoiserPass&) = delete;

    // Returns the denoised texture, or hdrTexture itself when disabled.
    GLuint execute(GLuint hdrTexture, int width, int height);

    void setEnabled(bool value) { enabled = value; }
    bool isEnabled() const { return enabled; }
    void setSigmaColor(float value) { sigmaColor = std::clamp(value, 0.01f, 5.0f); }
    float getSigmaColor() const { return sigmaColor; }
    void setIterations(int value) { iterations = std::clamp(value, 1, 6); }
    int getIterations() const { return iterations; }

private:
    void resize(int newWidth, int newHeight);

    ShaderProgram program;
    std::array<GpuTexture, 2> textures;
    int width = 0;
    int height = 0;

    bool enabled = true;
    float sigmaColor = 0.5f;
    int iterations = 4;
};
