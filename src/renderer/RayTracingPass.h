#pragma once

#include "renderer/RenderPass.h"
#include "renderer/Shader.h"
#include "renderer/TriangleBuffer.h"

class RayTracingPass final : public RenderPass {
public:
    RayTracingPass();
    ~RayTracingPass() override;
    GLuint execute(RenderContext& context, GLuint inputTexture) override;

private:
    void sendToGPU(Scene& scene);

    Shader shader;
    GLuint sphereUBO = 0;
    GLuint boxUBO = 0;
    GLuint planeUBO = 0;
    TriangleBuffer triangleBuffer;
};
