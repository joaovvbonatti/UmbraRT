#pragma once

#include "core/Camera.h"
#include "glad/gl.h"
#include "renderer/AccumulationBuffer.h"
#include "scene/Scene.h"

struct RenderContext {
    Camera& camera;
    Scene& scene;
    AccumulationBuffer& accumulation;
    GLuint fullscreenVAO;
    int width;
    int height;
    int frameIndex;
};

class RenderPass {
public:
    virtual ~RenderPass() = default;
    virtual GLuint execute(RenderContext& context, GLuint inputTexture) = 0;
    virtual void resize(int, int) {}
};
