#include "ui/SceneSelectorPanel.h"

#include "imgui.h"

#include <exception>
#include <utility>
#include <vector>

SceneSelectorPanel::SceneSelectorPanel()
    : selectedIndex(defaultSceneIndex()), loadedIndex(defaultSceneIndex()) {
}

void SceneSelectorPanel::draw(Scene& scene) {
    const auto& catalog = sceneCatalog();

    ImGui::Begin("Scene");

    const char* currentName = (loadedIndex >= 0 && loadedIndex < static_cast<int>(catalog.size()))
        ? catalog[loadedIndex].name
        : "?";
    ImGui::Text("Current: %s", currentName);

    std::vector<const char*> names;
    names.reserve(catalog.size());
    for (const auto& definition : catalog)
        names.push_back(definition.name);
    ImGui::Combo("Scene", &selectedIndex, names.data(), static_cast<int>(names.size()));

    const SceneDefinition& selected = catalog[selectedIndex];
    if (selected.description != nullptr && selected.description[0] != '\0')
        ImGui::TextWrapped("%s", selected.description);
    if (selected.usesSeed)
        ImGui::InputInt("Seed", &seed);

    if (ImGui::Button("Load Scene")) {
        try {
            // Build first, assign only on success: loading may throw
            // (missing OBJ) and must not leave a half-built scene.
            Scene loadedScene = selected.load(seed);
            scene = std::move(loadedScene);
            scene.markDirty();
            loadedIndex = selectedIndex;
            error.clear();
        } catch (const std::exception& loadError) {
            error = loadError.what();
        }
    }
    ImGui::SameLine();
    ImGui::TextDisabled("(replaces scene/camera, discards edits)");

    if (!error.empty())
        ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "Load failed: %s", error.c_str());

    ImGui::End();
}
