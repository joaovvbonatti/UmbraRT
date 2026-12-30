#include "ui/PostProcessPanel.h"

#include "imgui.h"

void PostProcessPanel::draw(Renderer& renderer) {
    ImGui::Begin("Post-Processing");

    if (ImGui::CollapsingHeader("View", ImGuiTreeNodeFlags_DefaultOpen)) {
        const char* modes[] = {"Final", "Radiance", "Depth", "Normal"};
        int currentMode = static_cast<int>(renderer.getViewMode());
        if (ImGui::Combo("Mode", &currentMode, modes, 4))
            renderer.setViewMode(static_cast<Renderer::ViewMode>(currentMode));
        float depthFar = renderer.getDepthFar();
        if (ImGui::SliderFloat("Depth Far", &depthFar, 1.0f, 200.0f, "%.0f"))
            renderer.setDepthFar(depthFar);
    }

    if (ImGui::CollapsingHeader("Denoiser (Bilateral)", ImGuiTreeNodeFlags_DefaultOpen)) {
        bool enabled = renderer.isDenoiserEnabled();
        if (ImGui::Checkbox("Enable", &enabled))
            renderer.setDenoiserEnabled(enabled);
        float sigmaColor = renderer.getDenoiserSigmaColor();
        if (ImGui::SliderFloat("Sigma Color", &sigmaColor, 0.05f, 3.0f, "%.2f"))
            renderer.setDenoiserSigmaColor(sigmaColor);
        float sigmaNormal = renderer.getDenoiserSigmaNormal();
        if (ImGui::SliderFloat("Sigma Normal", &sigmaNormal, 0.05f, 2.0f, "%.2f"))
            renderer.setDenoiserSigmaNormal(sigmaNormal);
        float sigmaPlane = renderer.getDenoiserSigmaPlane();
        if (ImGui::SliderFloat("Sigma Plane", &sigmaPlane, 0.01f, 1.0f, "%.3f"))
            renderer.setDenoiserSigmaPlane(sigmaPlane);
        float sigmaAlbedo = renderer.getDenoiserSigmaAlbedo();
        if (ImGui::SliderFloat("Sigma Albedo", &sigmaAlbedo, 0.01f, 1.0f, "%.2f"))
            renderer.setDenoiserSigmaAlbedo(sigmaAlbedo);
        float sigmaRoughness = renderer.getDenoiserSigmaRoughness();
        if (ImGui::SliderFloat("Sigma Roughness", &sigmaRoughness, 0.01f, 1.0f, "%.2f"))
            renderer.setDenoiserSigmaRoughness(sigmaRoughness);
        float sigmaEmission = renderer.getDenoiserSigmaEmission();
        if (ImGui::SliderFloat("Sigma Emission", &sigmaEmission, 0.05f, 2.0f, "%.2f"))
            renderer.setDenoiserSigmaEmission(sigmaEmission);
        float varianceScale = renderer.getDenoiserVarianceScale();
        if (ImGui::SliderFloat("Variance Scale", &varianceScale, 0.0f, 3.0f, "%.2f"))
            renderer.setDenoiserVarianceScale(varianceScale);
        int iterations = renderer.getDenoiserIterations();
        if (ImGui::SliderInt("Iterations", &iterations, 1, 6))
            renderer.setDenoiserIterations(iterations);
    }

    if (ImGui::CollapsingHeader("Bloom", ImGuiTreeNodeFlags_DefaultOpen)) {
        bool enabled = renderer.isBloomEnabled();
        if (ImGui::Checkbox("Enable", &enabled))
            renderer.setBloomEnabled(enabled);
        float threshold = renderer.getBloomThreshold();
        if (ImGui::SliderFloat("Threshold", &threshold, 0.0f, 5.0f, "%.2f"))
            renderer.setBloomThreshold(threshold);
        float strength = renderer.getBloomStrength();
        if (ImGui::SliderFloat("Strength", &strength, 0.0f, 2.0f, "%.2f"))
            renderer.setBloomStrength(strength);
        float radius = renderer.getBloomRadius();
        if (ImGui::SliderFloat("Radius", &radius, 0.5f, 2.0f, "%.2f"))
            renderer.setBloomRadius(radius);
    }

    if (ImGui::CollapsingHeader("Chromatic Aberration")) {
        float amount = renderer.getChromaticAberration();
        if (ImGui::SliderFloat("Amount", &amount, 0.0f, 0.05f, "%.3f"))
            renderer.setChromaticAberration(amount);
    }

    ImGui::End();
}
