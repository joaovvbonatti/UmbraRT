#pragma once

#include "renderer/GpuTexture.h"
#include "renderer/ShaderProgram.h"

// Final stage of the pipeline: adds the bloom texture (if any) to the HDR
// radiance, applies chromatic aberration to the HDR channels, then the
// Reinhard tonemap + sRGB conversion that used to live in compute.comp, and
// writes the LDR texture shown in the viewport.
// Future per-pixel effects (exposure, vignette, grain, ...) belong here.
//
// It also implements the debug view modes (raw radiance / depth / normal
// G-buffer), selected by ViewMode; those bypass CA/bloom, and Depth uses
// a log scale against depthFar.
class PostProcessPass {
public:
    enum class ViewMode {
        Final = 0,   // normal composite (denoised + bloom + CA)
        Radiance = 1, // accumulated HDR radiance, tonemapped only
        Depth = 2,   // primary-hit ray distance, log-scaled
        Normal = 3   // primary-hit geometric normal remapped to [0,1]
    };

    PostProcessPass();

    PostProcessPass(const PostProcessPass&) = delete;
    PostProcessPass& operator=(const PostProcessPass&) = delete;

    GLuint execute(GLuint hdrTexture, GLuint bloomTexture, int width, int height,
                   float bloomStrength, GLuint positionTexture, GLuint normalTexture);
    GLuint getDisplayTexture() const { return displayTexture.get(); }

    // Lateral chromatic aberration strength as a fraction of the image
    // size (0 = disabled). Applied in the composite shader, so changing it
    // does not invalidate the accumulated samples.
    void setChromaticAberration(float amount);
    float getChromaticAberration() const { return chromaticAberration; }

    void setViewMode(ViewMode mode) { viewMode = mode; }
    ViewMode getViewMode() const { return viewMode; }
    void setDepthFar(float value);
    float getDepthFar() const { return depthFar; }

private:
    void resize(int width, int height);

    ShaderProgram program;
    GpuTexture displayTexture;
    GpuTexture dummyBlackTexture;
    GpuTexture dummyPositionTexture;
    GpuTexture dummyNormalTexture;
    int width = 0;
    int height = 0;
    float chromaticAberration = 0.0f;
    ViewMode viewMode = ViewMode::Final;
    float depthFar = 50.0f;
};
