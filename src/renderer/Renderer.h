#pragma once

#include "renderer/AccumulationBuffer.h"
#include "renderer/RenderPass.h"
#include "glad/gl.h"
#include <memory>
#include <vector>

class Renderer {
public:
    Renderer();
    ~Renderer();
    void render(Scene& scene);

    GLuint getRenderTexture() const { return renderTexture; }
    void setViewportSize(int width, int height);
    int viewportWidth = 1;
    int viewportHeight = 1;

    void resetAccumulation();

private:
    GLuint VAO = 0;
    int frameCount = 0;
    GLuint renderTexture = 0;
    AccumulationBuffer accumulation;
    Camera lastCamera{};
    bool hasLastCamera = false;
    std::vector<std::unique_ptr<RenderPass>> passes;
};
