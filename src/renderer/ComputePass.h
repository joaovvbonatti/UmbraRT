#pragma once

#include "renderer/GpuBuffer.h"
#include "renderer/GpuTexture.h"
#include "renderer/ShaderProgram.h"
#include "glad/gl.h"
#include "scene/acceleration/BVH.h"
#include "scene/Scene.h"

#include <array>

class ComputePass {
public:
    ComputePass();

    ComputePass(const ComputePass&) = delete;
    ComputePass& operator=(const ComputePass&) = delete;

    GLuint execute(Scene& scene, int width, int height);
    void setMaxSampleLuminance(float luminance);
    float getMaxSampleLuminance() const { return maxSampleLuminance; }
    void setUseBVH(bool enabled);
    bool getUseBVH() const { return useBVH; }
    void setRenderScale(float scale);
    float getRenderScale() const { return renderScale; }
    void setMaxPathDepth(int depth);
    int getMaxPathDepth() const { return maxPathDepth; }
    const BVHNode* getBVHRoot() const { return bvh.getRoot(); }
    int getBVHMaxDepth() const { return bvh.getMaxDepth(); }
    int getWidth() const { return width; }
    int getHeight() const { return height; }

private:
    // SSBO bindings in the shader, in upload order.
    enum SceneBuffer {
        BufferPrimitives = 0,
        BufferPlanes = 1,
        BufferTriangles = 2,
        BufferBVHNodes = 3,
        BufferEmitters = 4,
        BufferBVHPrimitives = 5,
        BufferCount
    };

    enum UniformIndex {
        UResolution, UPrimitiveCount, UPlaneCount, UTriangleCount,
        UBVHNodeCount, UEmitterCount, UUseBVH, UFrame, USampleCount,
        UMaxSampleLuminance, UCameraPosition, UCameraForward, UCameraRight,
        UCameraUp, UCameraScale, USkyColor, USkyHorizon, USkyIntensity, UMaxPathDepth,
        UFogEnabled, UFogColor, UFogStart, UFogEnd,
        UniformCount
    };
    void resize(int width, int height);
    void uploadScene(const Scene& scene);

    ShaderProgram program;
    GLint uniformLocations[UniformCount]{};
    std::array<GpuTexture, 2> accumulationTextures;
    std::array<GpuBuffer, BufferCount> sceneBuffers;
    BVH bvh;
    int bvhNodeCount = 0;
    int primitiveCount = 0;
    int planeCount = 0;
    int triangleCount = 0;
    int emitterCount = 0;
    bool sceneUploaded = false;
    bool useBVH = true;
    int width = 0;
    int height = 0;
    int currentAccumulationIndex = 0;
    int sampleCount = 0;
    float maxSampleLuminance = 10.0f;
    float renderScale = 0.5f;
    int maxPathDepth = 6;
};
