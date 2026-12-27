#include "renderer/ComputePass.h"

#include <glm/vec4.hpp>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <variant>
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

// One GPU record for every bounded primitive (spheres, boxes and the
// parametric shapes). params0/params1 are repurposed per kind; the kind
// itself travels in materialProperties.w. Values MUST match the PRIM_*
// constants in shaders/compute.comp.
enum class PrimitiveKind : int {
    Sphere = 0,
    Box = 1,
    Cylinder = 2,
    Cone = 3,
    Capsule = 4,
    Torus = 5,
    Paraboloid = 6,
    Ellipsoid = 7,
    HyperbolicParaboloid = 8,
    Hyperboloid = 9,
    EllipticParaboloid = 10,
    HyperboloidTwoSheets = 11,
    Prism = 12,
    Pyramid = 13,
    ConeFrustum = 14,
    TruncatedPrism = 15,
    RoundedBox = 16,
};

struct GpuPrimitiveShape {
    glm::vec4 params0;
    glm::vec4 params1;
    glm::vec4 albedoEmission;
    glm::vec4 materialProperties; // w = PrimitiveKind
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
    glm::ivec4 data; // x = index into the primitive buffer, rest unused
};

struct GpuBVHPrimitive {
    glm::ivec4 data; // type, primitive index, unused, unused
};

GpuPrimitiveShape makeShape(const glm::vec4& params0, const glm::vec4& params1,
                            const Material& material, PrimitiveKind kind) {
    return {params0, params1,
            glm::vec4(material.albedo, material.emission),
            glm::vec4(static_cast<float>(material.type), material.roughness, material.ior,
                      static_cast<float>(kind))};
}

GpuPrimitiveShape toGpu(const Sphere& sphere) {
    return makeShape(glm::vec4(sphere.transform.position, sphere.radius), glm::vec4(0.0f),
                     sphere.material, PrimitiveKind::Sphere);
}

GpuPrimitiveShape toGpu(const Box& box) {
    const glm::vec3 halfSize = box.size * 0.5f;
    return makeShape(glm::vec4(box.transform.position - halfSize, 0.0f),
                     glm::vec4(box.transform.position + halfSize, 0.0f),
                     box.material, PrimitiveKind::Box);
}

GpuPrimitiveShape toGpu(const Cylinder& cylinder) {
    return makeShape(glm::vec4(cylinder.transform.position, cylinder.radius),
                     glm::vec4(cylinder.height, 0, 0, 0), cylinder.material, PrimitiveKind::Cylinder);
}

GpuPrimitiveShape toGpu(const Cone& cone) {
    return makeShape(glm::vec4(cone.transform.position, cone.radius),
                     glm::vec4(cone.height, 0, 0, 0), cone.material, PrimitiveKind::Cone);
}

GpuPrimitiveShape toGpu(const Capsule& capsule) {
    return makeShape(glm::vec4(capsule.transform.position, capsule.radius),
                     glm::vec4(capsule.height, 0, 0, 0), capsule.material, PrimitiveKind::Capsule);
}

GpuPrimitiveShape toGpu(const Torus& torus) {
    return makeShape(glm::vec4(torus.transform.position, torus.majorRadius),
                     glm::vec4(torus.minorRadius, 0, 0, 0), torus.material, PrimitiveKind::Torus);
}

GpuPrimitiveShape toGpu(const Paraboloid& paraboloid) {
    return makeShape(glm::vec4(paraboloid.transform.position, paraboloid.baseRadius),
                     glm::vec4(paraboloid.height, 0, 0, 0), paraboloid.material, PrimitiveKind::Paraboloid);
}

GpuPrimitiveShape toGpu(const Ellipsoid& ellipsoid) {
    return makeShape(glm::vec4(ellipsoid.transform.position, 0.0f),
                     glm::vec4(ellipsoid.radii, 0.0f), ellipsoid.material, PrimitiveKind::Ellipsoid);
}

GpuPrimitiveShape toGpu(const HyperbolicParaboloid& saddle) {
    return makeShape(glm::vec4(saddle.transform.position, 0.0f),
                     glm::vec4(saddle.footprint.x, saddle.footprint.y, saddle.height, 0.0f),
                     saddle.material, PrimitiveKind::HyperbolicParaboloid);
}

GpuPrimitiveShape toGpu(const Hyperboloid& hyperboloid) {
    return makeShape(glm::vec4(hyperboloid.transform.position, hyperboloid.radii.x),
                     glm::vec4(hyperboloid.radii.y, hyperboloid.verticalRadius, hyperboloid.halfHeight, 0.0f),
                     hyperboloid.material, PrimitiveKind::Hyperboloid);
}

GpuPrimitiveShape toGpu(const EllipticParaboloid& paraboloid) {
    return makeShape(glm::vec4(paraboloid.transform.position, 0.0f),
                     glm::vec4(paraboloid.radii.x, paraboloid.radii.y, paraboloid.height, 0.0f),
                     paraboloid.material, PrimitiveKind::EllipticParaboloid);
}

GpuPrimitiveShape toGpu(const HyperboloidTwoSheets& hyperboloid) {
    return makeShape(glm::vec4(hyperboloid.transform.position, hyperboloid.radii.x),
                     glm::vec4(hyperboloid.radii.y, hyperboloid.verticalRadius, hyperboloid.halfHeight, 0.0f),
                     hyperboloid.material, PrimitiveKind::HyperboloidTwoSheets);
}

GpuPrimitiveShape toGpu(const Prism& prism) {
    return makeShape(glm::vec4(prism.transform.position, prism.radius),
                     glm::vec4(prism.height, static_cast<float>(prism.sides), prism.radius, 0),
                     prism.material, PrimitiveKind::Prism);
}

GpuPrimitiveShape toGpu(const Pyramid& pyramid) {
    return makeShape(glm::vec4(pyramid.transform.position, pyramid.radius),
                     glm::vec4(pyramid.height, static_cast<float>(pyramid.sides), 0, 0),
                     pyramid.material, PrimitiveKind::Pyramid);
}

GpuPrimitiveShape toGpu(const ConeFrustum& frustum) {
    return makeShape(glm::vec4(frustum.transform.position, frustum.bottomRadius),
                     glm::vec4(frustum.height, frustum.topRadius, 0, 0),
                     frustum.material, PrimitiveKind::ConeFrustum);
}

GpuPrimitiveShape toGpu(const TruncatedPrism& prism) {
    return makeShape(glm::vec4(prism.transform.position, prism.bottomRadius),
                     glm::vec4(prism.height, static_cast<float>(prism.sides), prism.topRadius, 0),
                     prism.material, PrimitiveKind::TruncatedPrism);
}

GpuPrimitiveShape toGpu(const RoundedBox& box) {
    return makeShape(glm::vec4(box.transform.position, box.cornerRadius),
                     glm::vec4(box.size, 0.0f), box.material, PrimitiveKind::RoundedBox);
}

GpuPlane toGpuPlane(const Plane& plane) {
    return {glm::vec4(plane.transform.position, 0.0f), glm::vec4(plane.normal, 0.0f),
            glm::vec4(plane.material.albedo, plane.material.emission),
            glm::vec4(plane.material.type, plane.material.roughness, plane.material.ior, 0.0f),
            glm::vec4(plane.checkerMaterial.albedo, plane.checkerMaterial.emission),
            glm::vec4(plane.checkerMaterial.type, plane.checkerMaterial.roughness, plane.checkerMaterial.ior,
                      plane.checkerEnabled ? plane.checkerScale : 0.0f),
            glm::vec4(0.0f)};
}

GpuPlane toGpuPlane(const Disk& disk) {
    return {glm::vec4(disk.transform.position, 0.0f), glm::vec4(disk.normal, 0.0f),
            glm::vec4(disk.material.albedo, disk.material.emission),
            glm::vec4(disk.material.type, disk.material.roughness, disk.material.ior, 0.0f),
            glm::vec4(1.0f), glm::vec4(0.0f), glm::vec4(1.0f, disk.radius, 0.0f, 0.0f)};
}

GpuPlane toGpuPlane(const Rectangle& rectangle) {
    return {glm::vec4(rectangle.transform.position, 0.0f), glm::vec4(rectangle.normal, 0.0f),
            glm::vec4(rectangle.material.albedo, rectangle.material.emission),
            glm::vec4(rectangle.material.type, rectangle.material.roughness, rectangle.material.ior, 0.0f),
            glm::vec4(1.0f), glm::vec4(0.0f), glm::vec4(2.0f, rectangle.halfSize, 0.0f)};
}

struct UploadState {
    std::vector<GpuPrimitiveShape> shapes;
    std::vector<BVHPrimitiveInput> bvhInputs;
    std::vector<GpuEmitterRef> emitters;
};

// Appends every primitive of type T (in scene order) to the unified buffer,
// recording its GPU index for the BVH (and, for spheres/boxes, for emitters).
template<typename T>
void appendPrimitives(const Scene& scene, UploadState& state) {
    for (const Primitive& primitive : scene.primitives) {
        const T* item = std::get_if<T>(&primitive);
        if (!item)
            continue;
        const uint32_t index = static_cast<uint32_t>(state.shapes.size());
        state.shapes.push_back(toGpu(*item));
        state.bvhInputs.push_back({item->getAABB(), GpuPrimitiveKind::Primitive, index});
        if constexpr (std::is_same_v<T, Sphere> || std::is_same_v<T, Box>) {
            if (item->material.emission > 0.0f)
                state.emitters.push_back({glm::ivec4(static_cast<int>(index), 0, 0, 0)});
        }
    }
}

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
    glGenBuffers(BufferCount, sceneBuffers);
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
        "uResolution", "uPrimitiveCount", "uPlaneCount", "uTriangleCount",
        "uBVHNodeCount", "uEmitterCount", "uUseBVH", "uFrame", "uSampleCount",
        "uMaxSampleLuminance", "uCameraPosition", "uCameraForward", "uCameraRight",
        "uCameraUp", "uCameraScale", "uSkyColor", "uSkyHorizon", "uSkyIntensity",
        "uMaxPathDepth", "uFogEnabled", "uFogColor", "uFogStart", "uFogEnd"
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
    glDeleteBuffers(BufferCount, sceneBuffers);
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
    UploadState state;
    // Emitted grouped by kind (enum order), scene order preserved within a kind.
    appendPrimitives<Sphere>(scene, state);
    appendPrimitives<Box>(scene, state);
    appendPrimitives<Cylinder>(scene, state);
    appendPrimitives<Cone>(scene, state);
    appendPrimitives<Capsule>(scene, state);
    appendPrimitives<Torus>(scene, state);
    appendPrimitives<Paraboloid>(scene, state);
    appendPrimitives<Ellipsoid>(scene, state);
    appendPrimitives<HyperbolicParaboloid>(scene, state);
    appendPrimitives<Hyperboloid>(scene, state);
    appendPrimitives<EllipticParaboloid>(scene, state);
    appendPrimitives<HyperboloidTwoSheets>(scene, state);
    appendPrimitives<Prism>(scene, state);
    appendPrimitives<Pyramid>(scene, state);
    appendPrimitives<ConeFrustum>(scene, state);
    appendPrimitives<TruncatedPrism>(scene, state);
    appendPrimitives<RoundedBox>(scene, state);

    std::vector<GpuPlane> planes;
    for (const Primitive& primitive : scene.primitives) {
        std::visit([&](const auto& item) {
            using T = std::decay_t<decltype(item)>;
            if constexpr (std::is_same_v<T, Plane> || std::is_same_v<T, Disk> || std::is_same_v<T, Rectangle>)
                planes.push_back(toGpuPlane(item));
        }, primitive);
    }

    std::vector<GpuTriangle> triangles;
    triangles.reserve(scene.triangles.size());
    for (uint32_t i = 0; i < scene.triangles.size(); ++i) {
        const Triangle& triangle = scene.triangles[i];
        triangles.push_back({glm::vec4(triangle.v0, 1.0f), glm::vec4(triangle.v1, 1.0f),
            glm::vec4(triangle.v2, 1.0f), glm::vec4(triangle.n0, 0.0f),
            glm::vec4(triangle.n1, 0.0f), glm::vec4(triangle.n2, 0.0f),
            glm::vec4(triangle.material.albedo, triangle.material.emission),
            glm::vec4(triangle.material.type, triangle.material.roughness, triangle.material.ior, 0.0f)});
        state.bvhInputs.push_back({triangle.getAABB(), GpuPrimitiveKind::Triangle, i});
    }

    bvh.build(state.bvhInputs);
    primitiveCount = static_cast<int>(state.shapes.size());
    planeCount = static_cast<int>(planes.size());
    triangleCount = static_cast<int>(triangles.size());
    emitterCount = static_cast<int>(state.emitters.size());

    uploadBuffer(sceneBuffers[BufferPrimitives], BufferPrimitives, state.shapes);
    uploadBuffer(sceneBuffers[BufferPlanes], BufferPlanes, planes);
    uploadBuffer(sceneBuffers[BufferTriangles], BufferTriangles, triangles);

    std::vector<LinearBVHPrimitive> bvhPrimitives;
    const std::vector<LinearBVHNode> linearBVH = bvh.linearize(bvhPrimitives);
    std::vector<GpuBVHPrimitive> gpuBVHPrimitives;
    gpuBVHPrimitives.reserve(bvhPrimitives.size());
    for (const LinearBVHPrimitive& primitive : bvhPrimitives)
        gpuBVHPrimitives.push_back({glm::ivec4(primitive.type, primitive.index, 0, 0)});
    bvhNodeCount = static_cast<int>(linearBVH.size());
    uploadBuffer(sceneBuffers[BufferBVHNodes], BufferBVHNodes, linearBVH);
    uploadBuffer(sceneBuffers[BufferEmitters], BufferEmitters, state.emitters);
    uploadBuffer(sceneBuffers[BufferBVHPrimitives], BufferBVHPrimitives, gpuBVHPrimitives);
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
    glUniform1i(uniformLocations[UPrimitiveCount], primitiveCount);
    glUniform1i(uniformLocations[UPlaneCount], planeCount);
    glUniform1i(uniformLocations[UTriangleCount], triangleCount);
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
    glUniform1i(uniformLocations[UFogEnabled], scene.fogEnabled ? 1 : 0);
    glUniform3f(uniformLocations[UFogColor], scene.fogColor.x, scene.fogColor.y, scene.fogColor.z);
    glUniform1f(uniformLocations[UFogStart], scene.fogStart);
    glUniform1f(uniformLocations[UFogEnd], scene.fogEnd);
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
