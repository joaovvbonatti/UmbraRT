#pragma once

#include "renderer/GpuTexture.h"
#include "renderer/ShaderProgram.h"

// Final stage of the pipeline: adds the bloom texture (if any) to the HDR
// radiance, applies chromatic aberration to the HDR channels, then the
// Reinhard tonemap + sRGB conversion that used to live in compute.comp, and
// writes the LDR texture shown in the viewport.
// Future per-pixel effects (exposure, vignette, grain, ...) belong here.
class PostProcessPass {
public:
    PostProcessPass();

    PostProcessPass(const PostProcessPass&) = delete;
    PostProcessPass& operator=(const PostProcessPass&) = delete;

    GLuint execute(GLuint hdrTexture, GLuint bloomTexture, int width, int height,
                   float bloomStrength);
    GLuint getDisplayTexture() const { return displayTexture.get(); }

    // Lateral chromatic aberration strength as a fraction of the image
    // size (0 = disabled). Applied in the composite shader, so changing it
    // does not invalidate the accumulated samples.
    void setChromaticAberration(float amount);
    float getChromaticAberration() const { return chromaticAberration; }

private:
    void resize(int width, int height);

    ShaderProgram program;
    GpuTexture displayTexture;
    GpuTexture dummyBlackTexture;
    int width = 0;
    int height = 0;
    float chromaticAberration = 0.0f;
};
