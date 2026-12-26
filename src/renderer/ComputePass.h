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
    void setRenderScale(float scale);
    float getRenderScale() const { return renderScale; }
    void setMaxPathDepth(int depth);
    int getMaxPathDepth() const { return maxPathDepth; }
    const BVHNode* getBVHRoot() const { return bvh.getRoot(); }
    int getBVHMaxDepth() const { return bvh.getMaxDepth(); }

private:
    enum UniformIndex {
        UResolution, USphereCount, UBoxCount, UCylinderCount, UConeCount, UCapsuleCount, UTorusCount,
        UParaboloidCount, UEllipsoidCount, UPlaneCount, UTriangleCount,
        UHyperbolicParaboloidCount, UHyperboloidCount, UEllipticParaboloidCount, UHyperboloidTwoSheetsCount,
        UPrismCount, UPyramidCount,
        UConeFrustumCount, UTruncatedPrismCount,
        URoundedBoxCount,
        UBVHNodeCount, UEmitterCount, UUseBVH, UFrame, USampleCount,
        UMaxSampleLuminance, UCameraPosition, UCameraForward, UCameraRight,
        UCameraUp, UCameraScale, USkyColor, USkyHorizon, USkyIntensity, UMaxPathDepth,
        UniformCount
    };
    void resize(int width, int height);
    void uploadScene(const Scene& scene);

    GLuint program = 0;
    GLint uniformLocations[UniformCount]{};
    GLuint accumulationTextures[2]{};
    GLuint displayTexture = 0;
    GLuint sceneBuffers[8]{};
    BVH bvh;
    int bvhNodeCount = 0;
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
