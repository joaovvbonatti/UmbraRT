#pragma once

#include "renderer/ComputePass.h"
#include "glad/gl.h"

class Renderer {
public:
    void render(Scene& scene);

    GLuint getRenderTexture() const { return renderTexture; }
    void setViewportSize(int width, int height);
    void setMaxSampleLuminance(float luminance) { computePass.setMaxSampleLuminance(luminance); }
    float getMaxSampleLuminance() const { return computePass.getMaxSampleLuminance(); }
    void setComputeBVHEnabled(bool enabled) { computePass.setUseBVH(enabled); }
    bool isComputeBVHEnabled() const { return computePass.getUseBVH(); }
    void setRenderScale(float scale) { computePass.setRenderScale(scale); }
    float getRenderScale() const { return computePass.getRenderScale(); }
    void setMaxPathDepth(int depth) { computePass.setMaxPathDepth(depth); }
    int getMaxPathDepth() const { return computePass.getMaxPathDepth(); }
    double getComputeGpuTimeMs(bool withBVH) const { return computePass.getAverageGpuTimeMs(withBVH); }
    uint64_t getComputeGpuSampleCount(bool withBVH) const { return computePass.getGpuSampleCount(withBVH); }
    const BVHNode* getBVHRoot() const { return computePass.getBVHRoot(); }
    int getBVHMaxDepth() const { return computePass.getBVHMaxDepth(); }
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

private:
    GLuint renderTexture = 0;
    ComputePass computePass;
    bool showBVH = false;
    int bvhMinimumLevel = 0;
    int bvhMaximumLevel = 32;
    Camera lastCamera{};
    bool hasLastCamera = false;
};
