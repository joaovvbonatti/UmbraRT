#pragma once

#include "renderer/BloomPass.h"
#include "renderer/ComputePass.h"
#include "renderer/DenoiserPass.h"
#include "renderer/GpuScene.h"
#include "renderer/PostProcessPass.h"
#include "glad/gl.h"

#include <string>

class Renderer {
public:
    using ViewMode = PostProcessPass::ViewMode;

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
    void setDenoiserEnabled(bool enabled) { denoiserPass.setEnabled(enabled); }
    bool isDenoiserEnabled() const { return denoiserPass.isEnabled(); }
    void setDenoiserSigmaColor(float sigma) { denoiserPass.setSigmaColor(sigma); }
    float getDenoiserSigmaColor() const { return denoiserPass.getSigmaColor(); }
    void setDenoiserSigmaNormal(float sigma) { denoiserPass.setSigmaNormal(sigma); }
    float getDenoiserSigmaNormal() const { return denoiserPass.getSigmaNormal(); }
    void setDenoiserSigmaPlane(float sigma) { denoiserPass.setSigmaPlane(sigma); }
    float getDenoiserSigmaPlane() const { return denoiserPass.getSigmaPlane(); }
    void setDenoiserSigmaAlbedo(float sigma) { denoiserPass.setSigmaAlbedo(sigma); }
    float getDenoiserSigmaAlbedo() const { return denoiserPass.getSigmaAlbedo(); }
    void setDenoiserSigmaRoughness(float sigma) { denoiserPass.setSigmaRoughness(sigma); }
    float getDenoiserSigmaRoughness() const { return denoiserPass.getSigmaRoughness(); }
    void setDenoiserSigmaEmission(float sigma) { denoiserPass.setSigmaEmission(sigma); }
    float getDenoiserSigmaEmission() const { return denoiserPass.getSigmaEmission(); }
    void setDenoiserVarianceScale(float scale) { denoiserPass.setVarianceScale(scale); }
    float getDenoiserVarianceScale() const { return denoiserPass.getVarianceScale(); }
    void setDenoiserIterations(int iterations) { denoiserPass.setIterations(iterations); }
    int getDenoiserIterations() const { return denoiserPass.getIterations(); }
    void setBloomEnabled(bool enabled) { bloomPass.setEnabled(enabled); }
    bool isBloomEnabled() const { return bloomPass.isEnabled(); }
    void setBloomThreshold(float threshold) { bloomPass.setThreshold(threshold); }
    float getBloomThreshold() const { return bloomPass.getThreshold(); }
    void setBloomStrength(float strength) { bloomPass.setStrength(strength); }
    float getBloomStrength() const { return bloomPass.getStrength(); }
    void setBloomRadius(float radius) { bloomPass.setRadius(radius); }
    float getBloomRadius() const { return bloomPass.getRadius(); }
    void setChromaticAberration(float amount) { postProcessPass.setChromaticAberration(amount); }
    float getChromaticAberration() const { return postProcessPass.getChromaticAberration(); }
    void setViewMode(ViewMode mode) { postProcessPass.setViewMode(mode); }
    ViewMode getViewMode() const { return postProcessPass.getViewMode(); }
    void setDepthFar(float value) { postProcessPass.setDepthFar(value); }
    float getDepthFar() const { return postProcessPass.getDepthFar(); }
    int getRenderWidth() const { return postProcessPass.getWidth(); }
    int getRenderHeight() const { return postProcessPass.getHeight(); }
    int getSampleCount() const { return computePass.getSampleCount(); }
    bool exportRenderPNG(const std::string& path, std::string& error) const {
        return postProcessPass.exportPNG(path, error);
    }
    const BVHNode* getBVHRoot() const { return gpuScene.getBVHRoot(); }
    int getBVHMaxDepth() const { return gpuScene.getBVHMaxDepth(); }
    const Camera& getCamera() const { return lastCamera; }
    void setShowBVH(bool show) { showBVH = show; }
    bool isBVHShown() const { return showBVH; }
    void setBVHMinimumLevel(int minimum) { bvhMinimumLevel = minimum; }
    void setBVHMaximumLevel(int maximum) { bvhMaximumLevel = maximum; }
    int getBVHMinimumLevel() const { return bvhMinimumLevel; }
    int getBVHMaximumLevel() const { return bvhMaximumLevel; }
    int viewportWidth = 1;
    int viewportHeight = 1;

private:
    GLuint renderTexture = 0;
    GpuScene gpuScene;
    ComputePass computePass;
    DenoiserPass denoiserPass;
    BloomPass bloomPass;
    PostProcessPass postProcessPass;
    bool showBVH = false;
    int bvhMinimumLevel = 0;
    int bvhMaximumLevel = 10;
    Camera lastCamera{};
    bool hasLastCamera = false;
};
