#pragma once

#include "renderer/GpuScene.h"
#include "renderer/GpuTexture.h"
#include "renderer/ShaderProgram.h"
#include "glad/gl.h"
#include "scene/Scene.h"

#include <array>

// Path-tracing stage: dispatches compute.comp (1 sample/pixel/frame) over
// the resident GpuScene and progressively accumulates HDR radiance into a
// ping-pong pair of RGBA32F textures. Scene upload and its dirty checks
// live in Renderer + GpuScene; this pass only binds and traces. Camera,
// sky and fog uniforms are read from the Scene.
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

private:
    enum UniformIndex {
        UResolution, UPrimitiveCount, UPlaneCount, UTriangleCount,
        UBVHNodeCount, UEmitterCount, UUseBVH, UFrame, USampleCount,
        UMaxSampleLuminance, UCameraPosition, UCameraForward, UCameraRight,
        UCameraUp, UCameraScale, USkyColor, USkyHorizon, USkyIntensity, UMaxPathDepth,
        UFogEnabled, UFogColor, UFogStart, UFogEnd,
        UApertureRadius, UFocusDistance,
        UniformCount
    };
    void resize(int width, int height);

    ShaderProgram program;
    GLint uniformLocations[UniformCount]{};
    std::array<GpuTexture, 2> accumulationTextures;
    bool useBVH = true;
    int width = 0;
    int height = 0;
    int currentAccumulationIndex = 0;
    int sampleCount = 0;
    float maxSampleLuminance = 10.0f;
    float renderScale = 0.5f;
    int maxPathDepth = 6;
};
