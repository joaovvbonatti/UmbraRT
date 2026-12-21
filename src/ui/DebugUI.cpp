#include "ui/DebugUI.h"

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "glm/gtc/type_ptr.hpp"
#include <iostream>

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

    ImGui::Image((ImTextureID)(intptr_t)renderer.getRenderTexture(), viewportSize,ImVec2(0.0f, 1.0f),ImVec2(1.0f, 0.0f));

    ImGui::End();

}

void DebugUI::endFrame() {
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}
