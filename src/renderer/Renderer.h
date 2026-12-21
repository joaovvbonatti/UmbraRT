#pragma once

#include "renderer/AccumulationBuffer.h"
#include "renderer/RenderPass.h"
#include "renderer/ComputePass.h"
#include "glad/gl.h"
#include <memory>
#include <vector>

class Renderer {
public:
    Renderer();
    ~Renderer();
    void render(Scene& scene);

    GLuint getRenderTexture() const { return renderTexture; }
    void setViewportSize(int width, int height);
    void setComputeMode(bool enabled);
    bool isComputeMode() const { return computeMode; }
    void setMaxSampleLuminance(float luminance) { computePass.setMaxSampleLuminance(luminance); }
    float getMaxSampleLuminance() const { return computePass.getMaxSampleLuminance(); }
    int viewportWidth = 1;
    int viewportHeight = 1;

    void resetAccumulation();

private:
    GLuint VAO = 0;
    int frameCount = 0;
    GLuint renderTexture = 0;
    AccumulationBuffer accumulation;
    ComputePass computePass;
    bool computeMode = false;
    Camera lastCamera{};
    bool hasLastCamera = false;
    bool hasLastRenderMode = false;
    bool lastRenderModeWasCompute = false;
    std::vector<std::unique_ptr<RenderPass>> passes;
};
