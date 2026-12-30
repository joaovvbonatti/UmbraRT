#pragma once

#include "renderer/GpuTexture.h"
#include "renderer/ShaderProgram.h"

#include <algorithm>
#include <array>

// Bilateral denoiser over the accumulated HDR radiance from ComputePass.
// Edge stopping is guided primarily by the primary-hit GBuffer written
// by ComputePass (position/distance, normal/roughness, albedo/emission
// -- noise-free geometry/material), with the radiance's own log
// luminance as a secondary term whose sigma widens with the per-pixel
// variance of the mean; the final result blends back toward the
// unfiltered accumulation where that variance has converged away (see
// denoise.comp). Runs as a dilated 3x3 à trous filter (step 1, 2, 4, ...)
// ping-ponging between two RGBA32F textures, so the output keeps the
// format downstream passes expect. The accumulated image is only read,
// never written back. Returns the input texture unchanged when disabled
// or when no G-buffer is available.
class DenoiserPass {
public:
    DenoiserPass();

    DenoiserPass(const DenoiserPass&) = delete;
    DenoiserPass& operator=(const DenoiserPass&) = delete;

    // Returns the denoised texture, or hdrTexture itself when disabled.
    GLuint execute(GLuint hdrTexture, GLuint positionTexture, GLuint normalTexture,
                   GLuint albedoTexture, GLuint varianceTexture, int width, int height);

    void setEnabled(bool value) { enabled = value; }
    bool isEnabled() const { return enabled; }
    void setSigmaColor(float value) { sigmaColor = std::clamp(value, 0.01f, 10.0f); }
    float getSigmaColor() const { return sigmaColor; }
    void setSigmaNormal(float value) { sigmaNormal = std::clamp(value, 0.01f, 10.0f); }
    float getSigmaNormal() const { return sigmaNormal; }
    void setSigmaPlane(float value) { sigmaPlane = std::clamp(value, 0.001f, 5.0f); }
    float getSigmaPlane() const { return sigmaPlane; }
    void setSigmaAlbedo(float value) { sigmaAlbedo = std::clamp(value, 0.001f, 5.0f); }
    float getSigmaAlbedo() const { return sigmaAlbedo; }
    void setSigmaRoughness(float value) { sigmaRoughness = std::clamp(value, 0.001f, 5.0f); }
    float getSigmaRoughness() const { return sigmaRoughness; }
    void setSigmaEmission(float value) { sigmaEmission = std::clamp(value, 0.01f, 10.0f); }
    float getSigmaEmission() const { return sigmaEmission; }
    void setVarianceScale(float value) { varianceScale = std::clamp(value, 0.0f, 10.0f); }
    float getVarianceScale() const { return varianceScale; }
    void setIterations(int value) { iterations = std::clamp(value, 1, 6); }
    int getIterations() const { return iterations; }

private:
    void resize(int newWidth, int newHeight);

    ShaderProgram program;
    std::array<GpuTexture, 2> textures;
    int width = 0;
    int height = 0;

    bool enabled = true;
    // Floor sigma of the color kernel; the variance term widens it where
    // the accumulated estimate is still noisy.
    float sigmaColor = 0.35f;
    float sigmaNormal = 0.5f;
    float sigmaPlane = 0.15f;
    float sigmaAlbedo = 0.25f;
    float sigmaRoughness = 0.25f;
    float sigmaEmission = 0.5f;
    float varianceScale = 1.0f;
    int iterations = 4;
};
