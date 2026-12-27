#pragma once

#include "renderer/ShaderProgram.h"

// Final stage of the pipeline: adds the bloom texture (if any) to the HDR
// radiance, applies the Reinhard tonemap + sRGB conversion that used to
// live in compute.comp, and writes the LDR texture shown in the viewport.
// Future per-pixel effects (exposure, vignette, grain, ...) belong here.
class PostProcessPass {
public:
    PostProcessPass();
    ~PostProcessPass();

    PostProcessPass(const PostProcessPass&) = delete;
    PostProcessPass& operator=(const PostProcessPass&) = delete;

    GLuint execute(GLuint hdrTexture, GLuint bloomTexture, int width, int height,
                   float bloomStrength);
    GLuint getDisplayTexture() const { return displayTexture; }

private:
    void resize(int width, int height);

    ShaderProgram program;
    GLuint displayTexture = 0;
    GLuint dummyBlackTexture = 0;
    int width = 0;
    int height = 0;
};
