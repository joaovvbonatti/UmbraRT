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
    void setComputeBVHEnabled(bool enabled) { computePass.setUseBVH(enabled); }
    bool isComputeBVHEnabled() const { return computePass.getUseBVH(); }
    double getComputeGpuTimeMs(bool withBVH) const { return computePass.getAverageGpuTimeMs(withBVH); }
    uint64_t getComputeGpuSampleCount(bool withBVH) const { return computePass.getGpuSampleCount(withBVH); }
    const BVHNode* getBVHRoot() const { return computePass.getBVHRoot(); }
    const Camera& getCamera() const { return lastCamera; }
    void setShowBVH(bool show) { showBVH = show; }
    bool isBVHShown() const { return showBVH; }
    void setBVHLevelRange(int minimum, int maximum) {
        bvhMinimumLevel = minimum;
        bvhMaximumLevel = maximum;
    }
    int getBVHMinimumLevel() const { return bvhMinimumLevel; }
    int getBVHMaximumLevel() const { return bvhMaximumLevel; }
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
    bool showBVH = false;
    int bvhMinimumLevel = 0;
    int bvhMaximumLevel = 32;
    Camera lastCamera{};
    bool hasLastCamera = false;
    bool hasLastRenderMode = false;
    bool lastRenderModeWasCompute = false;
    std::vector<std::unique_ptr<RenderPass>> passes;
};
