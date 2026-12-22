#pragma once

#include "glad/gl.h"
#include "scene/acceleration/BVH.h"
#include "scene/Scene.h"

class ComputePass {
public:
    ComputePass();
    ~ComputePass();

    ComputePass(const ComputePass&) = delete;
    ComputePass& operator=(const ComputePass&) = delete;

    GLuint execute(Scene& scene, int width, int height);
    void setMaxSampleLuminance(float luminance);
    float getMaxSampleLuminance() const { return maxSampleLuminance; }
    void setUseBVH(bool enabled);
    bool getUseBVH() const { return useBVH; }
    double getAverageGpuTimeMs(bool withBVH) const;
    uint64_t getGpuSampleCount(bool withBVH) const;
    const BVHNode* getBVHRoot() const { return bvh.getRoot(); }

private:
    enum UniformIndex {
        UResolution, USphereCount, UBoxCount, UPlaneCount, UTriangleCount,
        UBVHNodeCount, UEmitterCount, UUseBVH, UFrame, USampleCount,
        UMaxSampleLuminance, UCameraPosition, UCameraForward, UCameraRight,
        UCameraUp, UCameraScale, USkyColor, USkyHorizon, USkyIntensity,
        UniformCount
    };
    void resize(int width, int height);
    void uploadScene(const Scene& scene);

    GLuint program = 0;
    GLint uniformLocations[UniformCount]{};
    GLuint accumulationTextures[2]{};
    GLuint displayTexture = 0;
    GLuint sceneBuffers[6]{};
    BVH bvh;
    int bvhNodeCount = 0;
    int emitterCount = 0;
    bool sceneUploaded = false;
    bool useBVH = true;
    static constexpr int queryCount = 8;
    GLuint timeQueries[queryCount]{};
    bool queryPending[queryCount]{};
    bool queryUsedBVH[queryCount]{};
    int nextQuery = 0;
    double gpuTimeTotalMs[2]{};
    uint64_t gpuSampleCount[2]{};
    int width = 0;
    int height = 0;
    int currentAccumulationIndex = 0;
    int sampleCount = 0;
    float maxSampleLuminance = 10.0f;
};
