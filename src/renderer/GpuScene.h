#pragma once

#include "renderer/GpuBuffer.h"
#include "scene/Scene.h"
#include "scene/acceleration/BVH.h"

#include <array>
#include <vector>

// Resident GPU representation of a Scene: the SSBOs the trace shader reads
// (primitives, planes, triangles, BVH nodes/references, emitters), the CPU
// BVH it was built from, and the element counts. Owned by Renderer, which
// decides when a re-upload is needed; ComputePass only binds and traces.
class GpuScene {
public:
    GpuScene() = default;

    GpuScene(const GpuScene&) = delete;
    GpuScene& operator=(const GpuScene&) = delete;

    // Converts the scene to GPU records, rebuilds the BVH, and uploads
    // every buffer. Afterwards isUploaded() is true.
    void upload(const Scene& scene);
    // Material-only refresh: re-uploads the buffers that carry material
    // data (shapes, planes, triangles, emitters) in the exact order the
    // existing BVH references, without rebuilding the BVH. Falls back
    // to a full upload if the scene topology no longer matches what is
    // resident on the GPU.
    void updateMaterials(const Scene& scene);
    // (Re)binds the SSBOs at their shader binding points. Cheap; the
    // trace pass calls it before every dispatch.
    void bind() const;

    bool isUploaded() const { return uploaded; }
    int getPrimitiveCount() const { return primitiveCount; }
    int getPlaneCount() const { return planeCount; }
    int getTriangleCount() const { return triangleCount; }
    int getBVHNodeCount() const { return bvhNodeCount; }
    int getEmitterCount() const { return emitterCount; }
    const BVHNode* getBVHRoot() const { return bvh.getRoot(); }
    int getBVHMaxDepth() const { return bvh.getMaxDepth(); }

private:
    // SSBO bindings in the shader, in upload order.
    enum SceneBuffer {
        BufferPrimitives = 0,
        BufferPlanes = 1,
        BufferTriangles = 2,
        BufferBVHNodes = 3,
        BufferEmitters = 4,
        BufferBVHPrimitives = 5,
        BufferCount
    };

    std::array<GpuBuffer, BufferCount> buffers;
    BVH bvh;
    // Scene triangle index -> slot in the BVH-reordered GPU triangle
    // buffer, recorded by upload() so updateMaterials() can rewrite
    // triangle records in place without disturbing BVH references.
    std::vector<int> triangleRemap;
    int primitiveCount = 0;
    int planeCount = 0;
    int triangleCount = 0;
    int bvhNodeCount = 0;
    int emitterCount = 0;
    bool uploaded = false;
};
