#include "renderer/ComputePass.h"

#include <glm/vec4.hpp>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
std::string readFile(const char* path) {
    std::ifstream file(path);
    if (!file)
        throw std::runtime_error(std::string("Failed to open compute shader: ") + path);
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

std::string shaderLog(GLuint shader) {
    GLint length = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
    if (length <= 1)
        return {};
    std::vector<char> log(static_cast<size_t>(length));
    GLsizei written = 0;
    glGetShaderInfoLog(shader, length, &written, log.data());
    return {log.data(), static_cast<size_t>(written)};
}

std::string programLog(GLuint program) {
    GLint length = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
    if (length <= 1)
        return {};
    std::vector<char> log(static_cast<size_t>(length));
    GLsizei written = 0;
    glGetProgramInfoLog(program, length, &written, log.data());
    return {log.data(), static_cast<size_t>(written)};
}

struct GpuSphere {
    glm::vec4 positionRadius;
    glm::vec4 albedoEmission;
    glm::vec4 materialProperties;
};

struct GpuBox {
    glm::vec4 min;
    glm::vec4 max;
    glm::vec4 albedoEmission;
    glm::vec4 materialProperties;
};

struct GpuCylinder {
    glm::vec4 positionRadius;
    glm::vec4 dimensions; // height in x
    glm::vec4 albedoEmission;
    glm::vec4 materialProperties;
};

struct GpuPlane {
    glm::vec4 point;
    glm::vec4 normal;
    glm::vec4 albedoEmission;
    glm::vec4 materialProperties;
    glm::vec4 checkerAlbedoEmission;
    glm::vec4 checkerMaterialProperties;
    glm::vec4 shapeProperties; // 0 plane, 1 disk, 2 rectangle; dimensions in y/z
};

struct GpuTriangle {
    glm::vec4 v0;
    glm::vec4 v1;
    glm::vec4 v2;
    glm::vec4 n0;
    glm::vec4 n1;
    glm::vec4 n2;
    glm::vec4 albedoEmission;
    glm::vec4 materialProperties;
};

struct GpuEmitterRef {
    glm::ivec4 data; // type, primitive index, unused, unused
};

struct GpuBVHPrimitive {
    glm::ivec4 data; // type, primitive index, unused, unused
};

template<typename T>
void uploadBuffer(GLuint buffer, GLuint binding, const std::vector<T>& values) {
    const T empty{};
    const void* data = values.empty() ? static_cast<const void*>(&empty)
                                      : static_cast<const void*>(values.data());
    const size_t count = values.empty() ? 1 : values.size();
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, buffer);
    glBufferData(GL_SHADER_STORAGE_BUFFER, static_cast<GLsizeiptr>(count * sizeof(T)), data, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, binding, buffer);
}
}

ComputePass::ComputePass() {
    glGenBuffers(8, sceneBuffers);
    const std::string source = readFile("shaders/compute.comp");
    const GLuint shader = glCreateShader(GL_COMPUTE_SHADER);
    const char* sourceText = source.c_str();
    glShaderSource(shader, 1, &sourceText, nullptr);
    glCompileShader(shader);

    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled != GL_TRUE) {
        const std::string log = shaderLog(shader);
        glDeleteShader(shader);
        throw std::runtime_error("Failed to compile 'shaders/compute.comp':\n" + log);
    }

    program = glCreateProgram();
    glAttachShader(program, shader);
    glLinkProgram(program);
    glDeleteShader(shader);

    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (linked != GL_TRUE) {
        const std::string log = programLog(program);
        glDeleteProgram(program);
        program = 0;
        throw std::runtime_error("Failed to link compute program:\n" + log);
    }

    static constexpr const char* uniformNames[UniformCount] = {
        "uResolution", "uSphereCount", "uBoxCount", "uCylinderCount", "uConeCount", "uCapsuleCount", "uTorusCount",
        "uParaboloidCount", "uEllipsoidCount", "uPlaneCount", "uTriangleCount",
        "uHyperbolicParaboloidCount", "uHyperboloidCount", "uEllipticParaboloidCount", "uHyperboloidTwoSheetsCount",
        "uPrismCount", "uPyramidCount",
        "uConeFrustumCount", "uTruncatedPrismCount",
        "uRoundedBoxCount",
        "uBVHNodeCount", "uEmitterCount", "uUseBVH", "uFrame", "uSampleCount",
        "uMaxSampleLuminance", "uCameraPosition", "uCameraForward", "uCameraRight",
        "uCameraUp", "uCameraScale", "uSkyColor", "uSkyHorizon", "uSkyIntensity",
        "uMaxPathDepth"
    };
    for (int i = 0; i < UniformCount; ++i)
        uniformLocations[i] = glGetUniformLocation(program, uniformNames[i]);
}

ComputePass::~ComputePass() {
    if (program != 0)
        glDeleteProgram(program);
    glDeleteTextures(2, accumulationTextures);
    if (displayTexture != 0)
        glDeleteTextures(1, &displayTexture);
    glDeleteBuffers(8, sceneBuffers);
}

void ComputePass::setUseBVH(bool enabled) {
    if (useBVH == enabled)
        return;
    useBVH = enabled;
    sampleCount = 0;
    currentAccumulationIndex = 0;
}

void ComputePass::setRenderScale(float scale) {
    scale = glm::clamp(scale, 0.25f, 1.0f);
    if (renderScale == scale)
        return;
    renderScale = scale;
    width = 0;
    height = 0;
    sampleCount = 0;
    currentAccumulationIndex = 0;
}

void ComputePass::setMaxPathDepth(int depth) {
    depth = std::clamp(depth, 2, 10);
    if (maxPathDepth == depth)
        return;
    maxPathDepth = depth;
    sampleCount = 0;
    currentAccumulationIndex = 0;
}

void ComputePass::uploadScene(const Scene& scene) {
    bvh.build(scene);
    std::vector<GpuSphere> spheres;
    spheres.reserve(scene.spheres.size());
    for (const Sphere& sphere : scene.spheres) {
        spheres.push_back({glm::vec4(sphere.position, sphere.radius),
            glm::vec4(sphere.material.albedo, sphere.material.emission),
            glm::vec4(sphere.material.type, sphere.material.roughness, sphere.material.ior, 0.0f)});
    }

    std::vector<GpuBox> boxes;
    boxes.reserve(scene.boxes.size());
    for (const Box& box : scene.boxes) {
        const glm::vec3 halfSize = box.size * 0.5f;
        boxes.push_back({glm::vec4(box.position - halfSize, 0.0f),
            glm::vec4(box.position + halfSize, 0.0f),
            glm::vec4(box.material.albedo, box.material.emission),
            glm::vec4(box.material.type, box.material.roughness, box.material.ior, 0.0f)});
    }

    std::vector<GpuCylinder> parametricShapes;
    parametricShapes.reserve(scene.cylinders.size() + scene.cones.size() + scene.capsules.size() + scene.tori.size());
    for (const Cylinder& cylinder : scene.cylinders) {
        parametricShapes.push_back({glm::vec4(cylinder.position, cylinder.radius), glm::vec4(cylinder.height, 0, 0, 0),
            glm::vec4(cylinder.material.albedo, cylinder.material.emission),
            glm::vec4(cylinder.material.type, cylinder.material.roughness, cylinder.material.ior, 0.0f)});
    }
    for (const Cone& cone : scene.cones) {
        parametricShapes.push_back({glm::vec4(cone.position, cone.radius), glm::vec4(cone.height, 0, 0, 0),
            glm::vec4(cone.material.albedo, cone.material.emission),
            glm::vec4(cone.material.type, cone.material.roughness, cone.material.ior, 0.0f)});
    }
    for (const Capsule& capsule : scene.capsules) {
        parametricShapes.push_back({glm::vec4(capsule.position, capsule.radius), glm::vec4(capsule.height, 0, 0, 0),
            glm::vec4(capsule.material.albedo, capsule.material.emission),
            glm::vec4(capsule.material.type, capsule.material.roughness, capsule.material.ior, 0.0f)});
    }
    for (const Torus& torus : scene.tori) {
        parametricShapes.push_back({glm::vec4(torus.position, torus.majorRadius), glm::vec4(torus.minorRadius, 0, 0, 0),
            glm::vec4(torus.material.albedo, torus.material.emission),
            glm::vec4(torus.material.type, torus.material.roughness, torus.material.ior, 0.0f)});
    }
    for (const Paraboloid& paraboloid : scene.paraboloids) {
        parametricShapes.push_back({glm::vec4(paraboloid.position, paraboloid.baseRadius), glm::vec4(paraboloid.height, 0, 0, 0),
            glm::vec4(paraboloid.material.albedo, paraboloid.material.emission),
            glm::vec4(paraboloid.material.type, paraboloid.material.roughness, paraboloid.material.ior, 0.0f)});
    }
    for (const Ellipsoid& ellipsoid : scene.ellipsoids) {
        parametricShapes.push_back({glm::vec4(ellipsoid.position, 0.0f), glm::vec4(ellipsoid.radii, 0.0f),
            glm::vec4(ellipsoid.material.albedo, ellipsoid.material.emission),
            glm::vec4(ellipsoid.material.type, ellipsoid.material.roughness, ellipsoid.material.ior, 0.0f)});
    }
    for (const HyperbolicParaboloid& saddle : scene.hyperbolicParaboloids) {
        parametricShapes.push_back({glm::vec4(saddle.position, 0.0f),
            glm::vec4(saddle.footprint.x, saddle.footprint.y, saddle.height, 0.0f),
            glm::vec4(saddle.material.albedo, saddle.material.emission),
            glm::vec4(saddle.material.type, saddle.material.roughness, saddle.material.ior, 0.0f)});
    }
    for (const Hyperboloid& hyperboloid : scene.hyperboloids) {
        parametricShapes.push_back({glm::vec4(hyperboloid.position, hyperboloid.radii.x),
            glm::vec4(hyperboloid.radii.y, hyperboloid.verticalRadius, hyperboloid.halfHeight, 0.0f),
            glm::vec4(hyperboloid.material.albedo, hyperboloid.material.emission),
            glm::vec4(hyperboloid.material.type, hyperboloid.material.roughness, hyperboloid.material.ior, 0.0f)});
    }
    for (const EllipticParaboloid& paraboloid : scene.ellipticParaboloids) {
        parametricShapes.push_back({glm::vec4(paraboloid.position, 0.0f),
            glm::vec4(paraboloid.radii.x, paraboloid.radii.y, paraboloid.height, 0.0f),
            glm::vec4(paraboloid.material.albedo, paraboloid.material.emission),
            glm::vec4(paraboloid.material.type, paraboloid.material.roughness, paraboloid.material.ior, 0.0f)});
    }
    for (const HyperboloidTwoSheets& hyperboloid : scene.hyperboloidsTwoSheets) {
        parametricShapes.push_back({glm::vec4(hyperboloid.position, hyperboloid.radii.x),
            glm::vec4(hyperboloid.radii.y, hyperboloid.verticalRadius, hyperboloid.halfHeight, 0.0f),
            glm::vec4(hyperboloid.material.albedo, hyperboloid.material.emission),
            glm::vec4(hyperboloid.material.type, hyperboloid.material.roughness, hyperboloid.material.ior, 0.0f)});
    }
    for (const Prism& prism : scene.prisms) {
        parametricShapes.push_back({glm::vec4(prism.position, prism.radius), glm::vec4(prism.height, static_cast<float>(prism.sides), prism.radius, 0),
            glm::vec4(prism.material.albedo, prism.material.emission),
            glm::vec4(prism.material.type, prism.material.roughness, prism.material.ior, 0.0f)});
    }
    for (const Pyramid& pyramid : scene.pyramids) {
        parametricShapes.push_back({glm::vec4(pyramid.position, pyramid.radius), glm::vec4(pyramid.height, static_cast<float>(pyramid.sides), 0, 0),
            glm::vec4(pyramid.material.albedo, pyramid.material.emission),
            glm::vec4(pyramid.material.type, pyramid.material.roughness, pyramid.material.ior, 0.0f)});
    }
    for (const ConeFrustum& frustum : scene.coneFrustums) {
        parametricShapes.push_back({glm::vec4(frustum.position, frustum.bottomRadius), glm::vec4(frustum.height, frustum.topRadius, 0, 0),
            glm::vec4(frustum.material.albedo, frustum.material.emission),
            glm::vec4(frustum.material.type, frustum.material.roughness, frustum.material.ior, 0.0f)});
    }
    for (const TruncatedPrism& prism : scene.truncatedPrisms) {
        parametricShapes.push_back({glm::vec4(prism.position, prism.bottomRadius),
            glm::vec4(prism.height, static_cast<float>(prism.sides), prism.topRadius, 0),
            glm::vec4(prism.material.albedo, prism.material.emission),
            glm::vec4(prism.material.type, prism.material.roughness, prism.material.ior, 0.0f)});
    }
    for (const RoundedBox& box : scene.roundedBoxes) {
        parametricShapes.push_back({glm::vec4(box.position, box.cornerRadius), glm::vec4(box.size, 0.0f),
            glm::vec4(box.material.albedo, box.material.emission),
            glm::vec4(box.material.type, box.material.roughness, box.material.ior, 0.0f)});
    }

    std::vector<GpuPlane> planes;
    planes.reserve(scene.planes.size() + scene.disks.size() + scene.rectangles.size());
    for (const Plane& plane : scene.planes) {
        planes.push_back({glm::vec4(plane.point, 0.0f), glm::vec4(plane.normal, 0.0f),
            glm::vec4(plane.material.albedo, plane.material.emission),
            glm::vec4(plane.material.type, plane.material.roughness, plane.material.ior, 0.0f),
            glm::vec4(plane.checkerMaterial.albedo, plane.checkerMaterial.emission),
            glm::vec4(plane.checkerMaterial.type, plane.checkerMaterial.roughness, plane.checkerMaterial.ior,
                      plane.checkerEnabled ? plane.checkerScale : 0.0f), glm::vec4(0.0f)});
    }
    for (const Disk& disk : scene.disks) {
        planes.push_back({glm::vec4(disk.position, 0.0f), glm::vec4(disk.normal, 0.0f),
            glm::vec4(disk.material.albedo, disk.material.emission),
            glm::vec4(disk.material.type, disk.material.roughness, disk.material.ior, 0.0f),
            glm::vec4(1.0f), glm::vec4(0.0f), glm::vec4(1.0f, disk.radius, 0.0f, 0.0f)});
    }
    for (const Rectangle& rectangle : scene.rectangles) {
        planes.push_back({glm::vec4(rectangle.position, 0.0f), glm::vec4(rectangle.normal, 0.0f),
            glm::vec4(rectangle.material.albedo, rectangle.material.emission),
            glm::vec4(rectangle.material.type, rectangle.material.roughness, rectangle.material.ior, 0.0f),
            glm::vec4(1.0f), glm::vec4(0.0f), glm::vec4(2.0f, rectangle.halfSize, 0.0f)});
    }

    std::vector<GpuTriangle> triangles;
    triangles.reserve(scene.triangles.size());
    for (const Triangle& triangle : scene.triangles) {
        triangles.push_back({glm::vec4(triangle.v0, 1.0f), glm::vec4(triangle.v1, 1.0f),
            glm::vec4(triangle.v2, 1.0f), glm::vec4(triangle.n0, 0.0f),
            glm::vec4(triangle.n1, 0.0f), glm::vec4(triangle.n2, 0.0f),
            glm::vec4(triangle.material.albedo, triangle.material.emission),
            glm::vec4(triangle.material.type, triangle.material.roughness, triangle.material.ior, 0.0f)});
    }

    std::vector<GpuEmitterRef> emitters;
    emitters.reserve(scene.spheres.size() + scene.boxes.size());
    for (size_t i = 0; i < scene.spheres.size(); ++i) {
        if (scene.spheres[i].material.emission > 0.0f)
            emitters.push_back({glm::ivec4(0, static_cast<int>(i), 0, 0)});
    }
    for (size_t i = 0; i < scene.boxes.size(); ++i) {
        if (scene.boxes[i].material.emission > 0.0f)
            emitters.push_back({glm::ivec4(1, static_cast<int>(i), 0, 0)});
    }

    uploadBuffer(sceneBuffers[0], 0, spheres);
    uploadBuffer(sceneBuffers[1], 1, boxes);
    uploadBuffer(sceneBuffers[2], 2, planes);
    uploadBuffer(sceneBuffers[3], 3, triangles);
    uploadBuffer(sceneBuffers[7], 7, parametricShapes);
    std::vector<LinearBVHPrimitive> bvhPrimitives;
    const std::vector<LinearBVHNode> linearBVH = bvh.linearize(bvhPrimitives);
    std::vector<GpuBVHPrimitive> gpuBVHPrimitives;
    gpuBVHPrimitives.reserve(bvhPrimitives.size());
    for (const LinearBVHPrimitive& primitive : bvhPrimitives)
        gpuBVHPrimitives.push_back({glm::ivec4(primitive.type, primitive.index, 0, 0)});
    bvhNodeCount = static_cast<int>(linearBVH.size());
    uploadBuffer(sceneBuffers[4], 4, linearBVH);
    uploadBuffer(sceneBuffers[5], 5, emitters);
    uploadBuffer(sceneBuffers[6], 6, gpuBVHPrimitives);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 6, sceneBuffers[6]);
    emitterCount = static_cast<int>(emitters.size());
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
}

void ComputePass::setMaxSampleLuminance(float luminance) {
    if (maxSampleLuminance == luminance)
        return;
    maxSampleLuminance = luminance;
    sampleCount = 0;
    currentAccumulationIndex = 0;
}

void ComputePass::resize(int newWidth, int newHeight) {
    if (width == newWidth && height == newHeight)
        return;

    if (accumulationTextures[0] != 0 || accumulationTextures[1] != 0)
        glDeleteTextures(2, accumulationTextures);
    if (displayTexture != 0) {
        glDeleteTextures(1, &displayTexture);
        displayTexture = 0;
    }

    width = newWidth;
    height = newHeight;
    glGenTextures(2, accumulationTextures);
    for (GLuint texture : accumulationTextures) {
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, width, height, 0, GL_RGBA, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    glGenTextures(1, &displayTexture);
    glBindTexture(GL_TEXTURE_2D, displayTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
    currentAccumulationIndex = 0;
    sampleCount = 0;
}

GLuint ComputePass::execute(Scene& scene, int newWidth, int newHeight) {
    if (newWidth <= 0 || newHeight <= 0)
        return accumulationTextures[currentAccumulationIndex];

    newWidth = std::max(1, static_cast<int>(std::lround(newWidth * renderScale)));
    newHeight = std::max(1, static_cast<int>(std::lround(newHeight * renderScale)));
    resize(newWidth, newHeight);
    if (!sceneUploaded || scene.isGeometryDirty()) {
        uploadScene(scene);
        sceneUploaded = true;
        sampleCount = 0;
        currentAccumulationIndex = 0;
    } else if (scene.isDirty()) {
        sampleCount = 0;
        currentAccumulationIndex = 0;
    }

    glUseProgram(program);
    const int outputIndex = 1 - currentAccumulationIndex;
    glBindImageTexture(0, accumulationTextures[outputIndex], 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
    glBindImageTexture(1, accumulationTextures[currentAccumulationIndex], 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);
    glBindImageTexture(2, displayTexture, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA8);
    glUniform2i(uniformLocations[UResolution], width, height);
    glUniform1i(uniformLocations[USphereCount], static_cast<GLint>(scene.spheres.size()));
    glUniform1i(uniformLocations[UBoxCount], static_cast<GLint>(scene.boxes.size()));
    glUniform1i(uniformLocations[UCylinderCount], static_cast<GLint>(scene.cylinders.size()));
    glUniform1i(uniformLocations[UConeCount], static_cast<GLint>(scene.cones.size()));
    glUniform1i(uniformLocations[UCapsuleCount], static_cast<GLint>(scene.capsules.size()));
    glUniform1i(uniformLocations[UTorusCount], static_cast<GLint>(scene.tori.size()));
    glUniform1i(uniformLocations[UParaboloidCount], static_cast<GLint>(scene.paraboloids.size()));
    glUniform1i(uniformLocations[UEllipsoidCount], static_cast<GLint>(scene.ellipsoids.size()));
    glUniform1i(uniformLocations[UHyperbolicParaboloidCount], static_cast<GLint>(scene.hyperbolicParaboloids.size()));
    glUniform1i(uniformLocations[UHyperboloidCount], static_cast<GLint>(scene.hyperboloids.size()));
    glUniform1i(uniformLocations[UEllipticParaboloidCount], static_cast<GLint>(scene.ellipticParaboloids.size()));
    glUniform1i(uniformLocations[UHyperboloidTwoSheetsCount], static_cast<GLint>(scene.hyperboloidsTwoSheets.size()));
    glUniform1i(uniformLocations[UPrismCount], static_cast<GLint>(scene.prisms.size()));
    glUniform1i(uniformLocations[UPyramidCount], static_cast<GLint>(scene.pyramids.size()));
    glUniform1i(uniformLocations[UConeFrustumCount], static_cast<GLint>(scene.coneFrustums.size()));
    glUniform1i(uniformLocations[UTruncatedPrismCount], static_cast<GLint>(scene.truncatedPrisms.size()));
    glUniform1i(uniformLocations[URoundedBoxCount], static_cast<GLint>(scene.roundedBoxes.size()));
    glUniform1i(uniformLocations[UPlaneCount], static_cast<GLint>(scene.planes.size() + scene.disks.size() + scene.rectangles.size()));
    glUniform1i(uniformLocations[UTriangleCount], static_cast<GLint>(scene.triangles.size()));
    glUniform1i(uniformLocations[UBVHNodeCount], bvhNodeCount);
    glUniform1i(uniformLocations[UEmitterCount], emitterCount);
    glUniform1i(uniformLocations[UUseBVH], useBVH ? 1 : 0);
    glUniform1i(uniformLocations[UFrame], sampleCount);
    glUniform1i(uniformLocations[USampleCount], sampleCount + 1);
    glUniform1f(uniformLocations[UMaxSampleLuminance], maxSampleLuminance);
    glUniform3f(uniformLocations[UCameraPosition], scene.camera.position.x, scene.camera.position.y, scene.camera.position.z);
    glUniform3f(uniformLocations[UCameraForward], scene.camera.forward.x, scene.camera.forward.y, scene.camera.forward.z);
    glUniform3f(uniformLocations[UCameraRight], scene.camera.right.x, scene.camera.right.y, scene.camera.right.z);
    glUniform3f(uniformLocations[UCameraUp], scene.camera.up.x, scene.camera.up.y, scene.camera.up.z);
    glUniform1f(uniformLocations[UCameraScale], std::tan(scene.camera.fov * 0.00872664625997f));
    glUniform3f(uniformLocations[USkyColor], scene.skyColor.x, scene.skyColor.y, scene.skyColor.z);
    glUniform3f(uniformLocations[USkyHorizon], scene.skyHorizon.x, scene.skyHorizon.y, scene.skyHorizon.z);
    glUniform1f(uniformLocations[USkyIntensity], scene.skyIntensity);
    glUniform1i(uniformLocations[UMaxPathDepth], maxPathDepth);
    glDispatchCompute((static_cast<GLuint>(width) + 15) / 16,
                      (static_cast<GLuint>(height) + 15) / 16, 1);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);
    glBindImageTexture(0, 0, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
    glBindImageTexture(1, 0, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);
    glBindImageTexture(2, 0, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA8);
    currentAccumulationIndex = outputIndex;
    ++sampleCount;
    return displayTexture;
}
