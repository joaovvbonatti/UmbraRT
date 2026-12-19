#include "renderer/RayTracingPass.h"

#include <vector>

RayTracingPass::RayTracingPass()
    : shader("shaders/vertex.vert", "shaders/fragment.frag") {
    glGenBuffers(1, &sphereUBO);
    glGenBuffers(1, &boxUBO);
    glGenBuffers(1, &planeUBO);
}

RayTracingPass::~RayTracingPass() {
    glDeleteProgram(shader.id);
    glDeleteBuffers(1, &sphereUBO);
    glDeleteBuffers(1, &boxUBO);
    glDeleteBuffers(1, &planeUBO);
}

struct gpuSphere {
    glm::vec4 positionRadius;
    glm::vec4 albedoEmission;
    glm::vec4 materialProperties;
};

struct gpuBox {
    glm::vec4 min;
    glm::vec4 max;
    glm::vec4 albedoEmission;
    glm::vec4 materialProperties;
};

struct gpuPlane {
    glm::vec4 point;
    glm::vec4 normal;
    glm::vec4 albedoEmission;
    glm::vec4 materialProperties;
};

void RayTracingPass::sendToGPU(Scene& scene) {
    std::vector<gpuSphere> gpuSpheres;
    for (Sphere& sphere : scene.spheres) {
        gpuSpheres.push_back({glm::vec4(sphere.position, sphere.radius),
            glm::vec4(sphere.material.albedo, sphere.material.emission),
            glm::vec4(sphere.material.type, sphere.material.roughness, sphere.material.ior, 0.0f)});
    }

    glBindBuffer(GL_UNIFORM_BUFFER, sphereUBO);
    glBufferData(GL_UNIFORM_BUFFER, gpuSpheres.size() * sizeof(gpuSphere), gpuSpheres.data(), GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, 0, sphereUBO);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);

    std::vector<gpuBox> gpuBoxes;
    for (Box& box : scene.boxes) {
        const glm::vec3 halfSize = box.size * 0.5f;
        gpuBoxes.push_back({glm::vec4(box.position - halfSize, 0.0f),
            glm::vec4(box.position + halfSize, 0.0f),
            glm::vec4(box.material.albedo, box.material.emission),
            glm::vec4(box.material.type, box.material.roughness, box.material.ior, 0.0f)});
    }

    glBindBuffer(GL_UNIFORM_BUFFER, boxUBO);
    glBufferData(GL_UNIFORM_BUFFER, gpuBoxes.size() * sizeof(gpuBox), gpuBoxes.data(), GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, 1, boxUBO);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);

    std::vector<gpuPlane> gpuPlanes;
    for (Plane& plane : scene.planes) {
        gpuPlanes.push_back({glm::vec4(plane.point, 0.0f), glm::vec4(plane.normal, 0.0f),
            glm::vec4(plane.material.albedo, plane.material.emission),
            glm::vec4(plane.material.type, plane.material.roughness, plane.material.ior, 0.0f)});
    }

    glBindBuffer(GL_UNIFORM_BUFFER, planeUBO);
    glBufferData(GL_UNIFORM_BUFFER, gpuPlanes.size() * sizeof(gpuPlane), gpuPlanes.data(), GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, 2, planeUBO);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);

    triangleBuffer.upload(scene.triangles);
    triangleBuffer.bind(3);
}

GLuint RayTracingPass::execute(RenderContext& context, GLuint) {
    const bool sceneDirty = context.scene.isDirty();
    if (sceneDirty)
        sendToGPU(context.scene);

    glBindFramebuffer(GL_FRAMEBUFFER, context.accumulation.framebuffer());
    glViewport(0, 0, context.width, context.height);

    shader.use();
    if (sceneDirty) {
        shader.setInt("uSphereCount", context.scene.spheres.size());
        shader.setInt("uBoxCount", context.scene.boxes.size());
        shader.setVec3("uSkyColor", context.scene.skyColor);
        shader.setVec3("uSkyHorizon", context.scene.skyHorizon);
        shader.setFloat("uSkyIntensity", context.scene.skyIntensity);
        shader.setInt("uPlaneCount", context.scene.planes.size());
        shader.setInt("uTriangleCount", context.scene.triangles.size());
        context.scene.markClean();
    }

    shader.setVec2("uResolution", glm::vec2(context.width, context.height));
    shader.setVec3("uCameraPosition", context.scene.camera.position);
    shader.setVec3("uCameraForward", context.scene.camera.forward);
    shader.setVec3("uCameraRight", context.scene.camera.right);
    shader.setVec3("uCameraUp", context.scene.camera.up);
    shader.setFloat("uCameraFov", context.scene.camera.fov);
    shader.setInt("uFrame", context.frameIndex);

    glEnable(GL_BLEND);
    glBlendEquation(GL_FUNC_ADD);
    glBlendFunc(GL_ONE, GL_ONE);
    glBindVertexArray(context.fullscreenVAO);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glDisable(GL_BLEND);
    context.accumulation.nextSample();
    return context.accumulation.texture();
}
