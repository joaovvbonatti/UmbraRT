#include "ui/PostProcessPanel.h"

#include "imgui.h"

void PostProcessPanel::draw(Renderer& renderer) {
    ImGui::Begin("Post-Processing");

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
