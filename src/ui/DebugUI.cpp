#include "ui/DebugUI.h"

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "glm/gtc/type_ptr.hpp"
#include <iostream>
#include <algorithm>
#include <cmath>

namespace {
int getBVHMaxDepth(const BVHNode* node, int depth = 0) {
    if (node == nullptr || node->isLeaf())
        return depth;
    return std::max(getBVHMaxDepth(node->left.get(), depth + 1),
                    getBVHMaxDepth(node->right.get(), depth + 1));
}

void drawBVHNode(ImDrawList* drawList, const BVHNode* node, int depth,
                 int minimumLevel, int maximumLevel, const Camera& camera,
                 ImVec2 imageMin, ImVec2 imageSize) {
    if (node == nullptr)
        return;

    const glm::vec3 corners[8] = {
        {node->bounds.min.x, node->bounds.min.y, node->bounds.min.z},
        {node->bounds.max.x, node->bounds.min.y, node->bounds.min.z},
        {node->bounds.min.x, node->bounds.max.y, node->bounds.min.z},
        {node->bounds.max.x, node->bounds.max.y, node->bounds.min.z},
        {node->bounds.min.x, node->bounds.min.y, node->bounds.max.z},
        {node->bounds.max.x, node->bounds.min.y, node->bounds.max.z},
        {node->bounds.min.x, node->bounds.max.y, node->bounds.max.z},
        {node->bounds.max.x, node->bounds.max.y, node->bounds.max.z}
    };
    constexpr int edges[12][2] = {
        {0, 1}, {0, 2}, {1, 3}, {2, 3},
        {4, 5}, {4, 6}, {5, 7}, {6, 7},
        {0, 4}, {1, 5}, {2, 6}, {3, 7}
    };

    ImVec2 projected[8];
    bool inFront[8];
    const float tangent = std::tan(glm::radians(camera.fov * 0.5f));
    const float aspect = imageSize.x / std::max(imageSize.y, 1.0f);
    for (int i = 0; i < 8; ++i) {
        const glm::vec3 relative = corners[i] - camera.position;
        const float depthZ = glm::dot(relative, camera.forward);
        inFront[i] = depthZ > 0.01f;
        if (!inFront[i])
            continue;
        const float x = glm::dot(relative, camera.right) / (depthZ * tangent * aspect);
        const float y = glm::dot(relative, camera.up) / (depthZ * tangent);
        projected[i] = ImVec2(imageMin.x + (x + 1.0f) * 0.5f * imageSize.x,
                              imageMin.y + (1.0f - y) * 0.5f * imageSize.y);
    }

    if (depth >= minimumLevel && depth <= maximumLevel) {
        const ImU32 color = node->isLeaf()
            ? IM_COL32(80, 255, 120, 220)
            : static_cast<ImU32>(ImColor::HSV(std::fmod(depth * 0.13f, 1.0f), 0.75f, 1.0f, 0.8f));
        for (const auto& edge : edges) {
            if (inFront[edge[0]] && inFront[edge[1]])
                drawList->AddLine(projected[edge[0]], projected[edge[1]], color,
                                  node->isLeaf() ? 1.0f : 1.5f);
        }
    }

    if (depth < maximumLevel) {
        drawBVHNode(drawList, node->left.get(), depth + 1, minimumLevel, maximumLevel,
                    camera, imageMin, imageSize);
        drawBVHNode(drawList, node->right.get(), depth + 1, minimumLevel, maximumLevel,
                    camera, imageMin, imageSize);
    }
}
}

DebugUI::DebugUI(GLFWwindow* window) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

}

DebugUI::~DebugUI() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

void DebugUI::beginFrame() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();

    ImGui::NewFrame();
    ImGui::DockSpaceOverViewport();
}


bool DebugUI::drawSceneEditorPanel(Scene& scene) {
    return sceneEditorPanel.draw(scene);
}

bool DebugUI::drawCameraPanel(Camera &camera) {
    bool changed = false;

    ImGui::Begin("Camera");

    changed |= ImGui::DragFloat("FoV", &camera.fov, 0.1);
    changed |= ImGui::DragFloat3("Position", glm::value_ptr(camera.position), 0.1);
    changed |= ImGui::DragFloat("Pitch", &camera.pitch, 0.1);
    changed |= ImGui::DragFloat("Yaw", &camera.yaw, 0.1);

    camera.updateVectors();

    ImGui::End();

    return changed;
}

bool DebugUI::drawRenderPanel(Renderer &renderer) {
    bool changed;

    ImGui::Begin("Renderer");

    ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);
    ImGui::Text("Frame Time: %.3f ms", 1000.0f / ImGui::GetIO().Framerate);
    ImGui::Text("Viewport width: %i", renderer.viewportWidth);
    ImGui::Text("Viewport height: %i", renderer.viewportHeight);
    bool computeMode = renderer.isComputeMode();
    if (ImGui::Checkbox("Compute ray tracer", &computeMode))
        renderer.setComputeMode(computeMode);
    if (computeMode) {
        bool showBVH = renderer.isBVHShown();
        if (ImGui::Checkbox("Show BVH bounds", &showBVH))
            renderer.setShowBVH(showBVH);
        if (renderer.getBVHRoot() != nullptr) {
            const int maxDepth = getBVHMaxDepth(renderer.getBVHRoot());
            int levelRange[2] = {std::min(renderer.getBVHMinimumLevel(), maxDepth),
                                 std::min(renderer.getBVHMaximumLevel(), maxDepth)};
            if (levelRange[0] > levelRange[1])
                levelRange[0] = levelRange[1];
            if (ImGui::SliderInt2("BVH level range", levelRange, 0, maxDepth) ||
                levelRange[0] != renderer.getBVHMinimumLevel() ||
                levelRange[1] != renderer.getBVHMaximumLevel())
                renderer.setBVHLevelRange(levelRange[0], levelRange[1]);
        } else {
            ImGui::TextUnformatted("BVH levels: waiting for compute scene");
        }
        bool useBVH = renderer.isComputeBVHEnabled();
        if (ImGui::Checkbox("Use BVH", &useBVH))
            renderer.setComputeBVHEnabled(useBVH);
        const uint64_t bvhSamples = renderer.getComputeGpuSampleCount(true);
        const uint64_t linearSamples = renderer.getComputeGpuSampleCount(false);
        if (bvhSamples > 0)
            ImGui::Text("Compute GPU with BVH: %.3f ms (%llu samples)",
                        renderer.getComputeGpuTimeMs(true), static_cast<unsigned long long>(bvhSamples));
        else
            ImGui::TextUnformatted("Compute GPU with BVH: measuring...");
        if (linearSamples > 0)
            ImGui::Text("Compute GPU without BVH: %.3f ms (%llu samples)",
                        renderer.getComputeGpuTimeMs(false), static_cast<unsigned long long>(linearSamples));
        else
            ImGui::TextUnformatted("Compute GPU without BVH: measuring...");
        float fireflyClamp = renderer.getMaxSampleLuminance();
        if (ImGui::SliderFloat("Firefly clamp", &fireflyClamp, 1.0f, 50.0f, "%.1f"))
            renderer.setMaxSampleLuminance(fireflyClamp);
    }
    ImGui::End();

    return false;
}

void DebugUI::drawViewport(Renderer& renderer) {
    ImGui::Begin("Viewport");

    ImVec2 viewportSize = ImGui::GetContentRegionAvail();
    renderer.setViewportSize(static_cast<int>(viewportSize.x), static_cast<int>(viewportSize.y));

    const ImVec2 imageMin = ImGui::GetCursorScreenPos();
    ImGui::Image((ImTextureID)(intptr_t)renderer.getRenderTexture(), viewportSize,ImVec2(0.0f, 1.0f),ImVec2(1.0f, 0.0f));
    if (renderer.isBVHShown() && renderer.getBVHRoot() != nullptr) {
        ImDrawList* drawList = ImGui::GetWindowDrawList();
        drawList->PushClipRect(imageMin,
                               ImVec2(imageMin.x + viewportSize.x, imageMin.y + viewportSize.y), true);
        drawBVHNode(drawList, renderer.getBVHRoot(), 0, renderer.getBVHMinimumLevel(),
                    renderer.getBVHMaximumLevel(), renderer.getCamera(), imageMin, viewportSize);
        drawList->PopClipRect();
    }

    ImGui::End();

}

void DebugUI::endFrame() {
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}
