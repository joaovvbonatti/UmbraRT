#include "renderer/GpuScene.h"

#include <glm/vec4.hpp>
#include <type_traits>
#include <variant>
#include <vector>

namespace {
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
void uploadBuffer(GpuBuffer& buffer, GLuint binding, const std::vector<T>& values) {
    const T empty{};
    const void* data = values.empty() ? static_cast<const void*>(&empty)
                                      : static_cast<const void*>(values.data());
    const size_t count = values.empty() ? 1 : values.size();
    buffer.allocate(count * sizeof(T), data, binding);
}

// Everything upload() needs from the scene except the BVH itself. With
// collectBvhInputs=false (material-only refresh) the triangle loop
// skips recording BVH inputs; shape inputs are still collected by
// appendPrimitives but ignored by the caller.
struct SceneRecords {
    UploadState state;
    std::vector<GpuPlane> planes;
    std::vector<GpuTriangle> triangles;
};

SceneRecords buildRecords(const Scene& scene, bool collectBvhInputs) {
    SceneRecords records;
    UploadState& state = records.state;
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

    for (const Primitive& primitive : scene.primitives) {
        std::visit([&](const auto& item) {
            using T = std::decay_t<decltype(item)>;
            if constexpr (std::is_same_v<T, Plane> || std::is_same_v<T, Disk> || std::is_same_v<T, Rectangle>)
                records.planes.push_back(toGpuPlane(item));
        }, primitive);
    }

    records.triangles.reserve(scene.triangles.size());
    for (uint32_t i = 0; i < scene.triangles.size(); ++i) {
        const Triangle& triangle = scene.triangles[i];
        records.triangles.push_back({glm::vec4(triangle.v0, 1.0f), glm::vec4(triangle.v1, 1.0f),
            glm::vec4(triangle.v2, 1.0f), glm::vec4(triangle.n0, 0.0f),
            glm::vec4(triangle.n1, 0.0f), glm::vec4(triangle.n2, 0.0f),
            glm::vec4(triangle.material.albedo, triangle.material.emission),
            glm::vec4(triangle.material.type, triangle.material.roughness, triangle.material.ior, 0.0f)});
        if (collectBvhInputs)
            state.bvhInputs.push_back({triangle.getAABB(), GpuPrimitiveKind::Triangle, i});
    }
    return records;
}
}

void GpuScene::upload(const Scene& scene) {
    // Records are emitted grouped by kind (enum order), scene order
    // preserved within a kind.
    SceneRecords records = buildRecords(scene, true);
    UploadState& state = records.state;
    std::vector<GpuPlane>& planes = records.planes;
    std::vector<GpuTriangle>& triangles = records.triangles;

    bvh.build(state.bvhInputs);
    primitiveCount = static_cast<int>(state.shapes.size());
    planeCount = static_cast<int>(planes.size());
    triangleCount = static_cast<int>(triangles.size());
    emitterCount = static_cast<int>(state.emitters.size());

    std::vector<LinearBVHPrimitive> bvhPrimitives;
    const std::vector<LinearBVHNode> linearBVH = bvh.linearize(bvhPrimitives);

    // Reorder the triangle buffer into BVH leaf-traversal order so
    // triangles fetched together during a traversal sit in adjacent
    // cache lines. Spatial splits may reference a triangle from
    // several leaves; remap assigns it one slot at first encounter and
    // every reference is rewritten to that slot. Triangles the BVH
    // somehow never referenced keep their place at the end, keeping
    // indices valid either way.
    std::vector<int> triangleRemap(triangles.size(), -1);
    std::vector<GpuTriangle> orderedTriangles;
    orderedTriangles.reserve(triangles.size());
    auto remapTriangle = [&](uint32_t oldIndex) {
        int& mapped = triangleRemap[oldIndex];
        if (mapped < 0) {
            mapped = static_cast<int>(orderedTriangles.size());
            orderedTriangles.push_back(triangles[oldIndex]);
        }
        return mapped;
    };
    for (const LinearBVHPrimitive& primitive : bvhPrimitives) {
        if (primitive.type == static_cast<int>(GpuPrimitiveKind::Triangle))
            remapTriangle(static_cast<uint32_t>(primitive.index));
    }
    for (uint32_t i = 0; i < triangles.size(); ++i)
        remapTriangle(i);
    triangles = std::move(orderedTriangles);
    this->triangleRemap = triangleRemap;

    uploadBuffer(buffers[BufferPrimitives], BufferPrimitives, state.shapes);
    uploadBuffer(buffers[BufferPlanes], BufferPlanes, planes);
    uploadBuffer(buffers[BufferTriangles], BufferTriangles, triangles);

    std::vector<GpuBVHPrimitive> gpuBVHPrimitives;
    gpuBVHPrimitives.reserve(bvhPrimitives.size());
    for (const LinearBVHPrimitive& primitive : bvhPrimitives) {
        const int index = primitive.type == static_cast<int>(GpuPrimitiveKind::Triangle)
            ? triangleRemap[static_cast<uint32_t>(primitive.index)]
            : primitive.index;
        gpuBVHPrimitives.push_back({glm::ivec4(primitive.type, index, 0, 0)});
    }
    bvhNodeCount = static_cast<int>(linearBVH.size());
    uploadBuffer(buffers[BufferBVHNodes], BufferBVHNodes, linearBVH);
    uploadBuffer(buffers[BufferEmitters], BufferEmitters, state.emitters);
    uploadBuffer(buffers[BufferBVHPrimitives], BufferBVHPrimitives, gpuBVHPrimitives);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
    uploaded = true;
}

void GpuScene::updateMaterials(const Scene& scene) {
    SceneRecords records = buildRecords(scene, false);

    // The BVH and its triangle ordering are only valid while the scene
    // topology (counts) matches what upload() last saw. Anything else
    // means geometry changed under us: fall back to a full upload.
    if (records.state.shapes.size() != static_cast<size_t>(primitiveCount) ||
        records.planes.size() != static_cast<size_t>(planeCount) ||
        records.triangles.size() != static_cast<size_t>(triangleCount) ||
        triangleRemap.size() != records.triangles.size()) {
        upload(scene);
        return;
    }

    std::vector<GpuTriangle> orderedTriangles(records.triangles.size());
    for (uint32_t i = 0; i < records.triangles.size(); ++i) {
        const int slot = triangleRemap[i];
        if (slot < 0 || static_cast<size_t>(slot) >= orderedTriangles.size()) {
            upload(scene);
            return;
        }
        orderedTriangles[static_cast<size_t>(slot)] = records.triangles[i];
    }

    // Shapes/planes keep the deterministic order upload() used, so
    // existing BVH references into them stay correct. Emitters are
    // refreshed too: toggling a material's emission adds/removes lights.
    emitterCount = static_cast<int>(records.state.emitters.size());
    uploadBuffer(buffers[BufferPrimitives], BufferPrimitives, records.state.shapes);
    uploadBuffer(buffers[BufferPlanes], BufferPlanes, records.planes);
    uploadBuffer(buffers[BufferTriangles], BufferTriangles, orderedTriangles);
    uploadBuffer(buffers[BufferEmitters], BufferEmitters, records.state.emitters);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
}

void GpuScene::bind() const {
    for (int i = 0; i < BufferCount; ++i)
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, static_cast<GLuint>(i), buffers[i].get());
}
