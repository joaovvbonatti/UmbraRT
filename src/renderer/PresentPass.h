#pragma once

#include "renderer/RenderPass.h"
#include "renderer/Shader.h"

class PresentPass final : public RenderPass {
public:
    PresentPass();
    ~PresentPass() override;
    GLuint execute(RenderContext& context, GLuint inputTexture) override;
    void resize(int width, int height) override;

private:
    Shader shader;
    GLuint framebuffer = 0;
    GLuint texture = 0;
    int width = 0;
    int height = 0;
};
