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

private:
    void resize(int width, int height);
    void uploadScene(const Scene& scene);

    GLuint program = 0;
    GLuint accumulationTextures[2]{};
    GLuint displayTexture = 0;
    GLuint sceneBuffers[5]{};
    BVH bvh;
    int width = 0;
    int height = 0;
    int currentAccumulationIndex = 0;
    int sampleCount = 0;
    float maxSampleLuminance = 10.0f;
};
