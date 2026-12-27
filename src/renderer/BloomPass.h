#pragma once

#include "renderer/ShaderProgram.h"

#include <vector>

// Multi-level bloom over the accumulated HDR radiance from ComputePass.
// Brightpass + 2x2 downsample to half resolution, then per mip level a
// separable Gaussian blur (ping-pong). Levels are upsampled and added into
// a single bloom texture at level-0 size, consumed by PostProcessPass.
class BloomPass {
public:
    BloomPass();
    ~BloomPass();

    BloomPass(const BloomPass&) = delete;
    BloomPass& operator=(const BloomPass&) = delete;

    // Returns the bloom texture, or 0 when disabled / nothing to blur.
    GLuint execute(GLuint hdrTexture, int width, int height);

    void setEnabled(bool enabled) { this->enabled = enabled; }
    bool isEnabled() const { return enabled; }
    void setThreshold(float threshold);
    float getThreshold() const { return threshold; }
    void setStrength(float strength);
    float getStrength() const { return strength; }
    void setRadius(float radius);
    float getRadius() const { return radius; }

private:
    struct Level {
        int width = 0;
        int height = 0;
        GLuint textures[2]{};
    };

    void resize(int width, int height);
    void releaseTextures();

    ShaderProgram brightpassProgram;
    ShaderProgram blurProgram;
    ShaderProgram downsampleProgram;
    ShaderProgram upsampleProgram;

    std::vector<Level> levels;
    GLuint bloomTexture = 0;
    int width = 0;
    int height = 0;

    bool enabled = true;
    float threshold = 1.0f;
    float strength = 0.6f;
    float radius = 1.0f;
};
