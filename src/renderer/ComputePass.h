#pragma once

#include "renderer/GpuScene.h"
#include "renderer/GpuTexture.h"
#include "renderer/ShaderProgram.h"
#include "glad/gl.h"
#include "scene/Scene.h"

#include <array>

// Path-tracing stage: dispatches compute.comp (1 sample/pixel/frame) over
// the resident GpuScene and progressively accumulates HDR radiance into a
// ping-pong pair of RGBA32F textures, along with its second moment E[x^2]
// (same ping-pong lifecycle). It also writes the primary-hit G-buffer
// (position+distance, normal+roughness, albedo+emission -- overwritten
// every frame, not accumulated) and the per-pixel variance of the mean,
// consumed by DenoiserPass. Scene upload and its dirty checks live in
// Renderer + GpuScene; this pass only binds and traces. Camera, sky and
// fog uniforms are read from the Scene.
class ComputePass {
public:
    ComputePass();

    ComputePass(const ComputePass&) = delete;
    ComputePass& operator=(const ComputePass&) = delete;

    GLuint execute(const GpuScene& gpuScene, const Scene& scene, int width, int height);
    void resetAccumulation();

    void setMaxSampleLuminance(float luminance);
    float getMaxSampleLuminance() const { return maxSampleLuminance; }
    void setUseBVH(bool enabled);
    bool getUseBVH() const { return useBVH; }
    void setRenderScale(float scale);
    float getRenderScale() const { return renderScale; }
    void setMaxPathDepth(int depth);
    int getMaxPathDepth() const { return maxPathDepth; }
    int getWidth() const { return width; }
    int getHeight() const { return height; }
    // Primary-hit G-buffer textures (position xyz + ray distance alpha,
    // -1 on miss; normal xyz + roughness alpha; albedo rgb + emission
    // alpha) and the per-channel variance of the accumulated mean,
    // valid after execute().
    GLuint getPrimaryPositionTexture() const { return primaryPositionTexture.get(); }
    GLuint getPrimaryNormalTexture() const { return primaryNormalTexture.get(); }
    GLuint getPrimaryAlbedoTexture() const { return primaryAlbedoTexture.get(); }
    GLuint getVarianceTexture() const { return varianceTexture.get(); }
    int getSampleCount() const { return sampleCount; }

private:
    enum UniformIndex {
        UResolution, UPrimitiveCount, UPlaneCount, UTriangleCount,
        UBVHNodeCount, UEmitterCount, UUseBVH, UFrame, USampleCount,
        UMaxSampleLuminance, UCameraPosition, UCameraForward, UCameraRight,
        UCameraUp, UCameraScale, USkyColor, USkyHorizon, USkyIntensity, UMaxPathDepth,
        UFogEnabled, UFogColor, UFogStart, UFogEnd,
        UApertureRadius, UFocusDistance, UTileOffset,
        UniformCount
    };
    void resize(int width, int height);

    ShaderProgram program;
    GLint uniformLocations[UniformCount]{};
    std::array<GpuTexture, 2> accumulationTextures;
    std::array<GpuTexture, 2> secondMomentTextures;
    GpuTexture primaryPositionTexture;
    GpuTexture primaryNormalTexture;
    GpuTexture primaryAlbedoTexture;
    GpuTexture varianceTexture;
    bool useBVH = true;
    int width = 0;
    int height = 0;
    int currentAccumulationIndex = 0;
    int sampleCount = 0;
    float maxSampleLuminance = 10.0f;
    float renderScale = 0.5f;
    // Rows are dispatched in kTileRows bands with a glFinish between
    // bands, so no single GPU job runs long enough to trip the driver
    // watchdog.
    static constexpr int kTileRows = 64;
    int maxPathDepth = 6;
};
