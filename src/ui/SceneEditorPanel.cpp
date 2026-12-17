#include "ui/SceneEditorPanel.h"

#include "glm/gtc/type_ptr.hpp"
#include "imgui.h"

#include <cfloat>
#include <string>

namespace {
bool drawSphereEditor(Sphere& sphere) {
    bool changed = false;
    changed |= ImGui::DragFloat3("Position", glm::value_ptr(sphere.position), 0.1f);
    changed |= ImGui::DragFloat("Radius", &sphere.radius, 0.01f, 0.0f, FLT_MAX);
    changed |= ImGui::ColorEdit3("Albedo", glm::value_ptr(sphere.material.albedo));
    changed |= ImGui::DragFloat("Emission", &sphere.material.emission, 0.1f, 0.0f, FLT_MAX);

    int material = static_cast<int>(sphere.material.type);
    if (ImGui::Combo("Material", &material, Material::names, IM_ARRAYSIZE(Material::names))) {
        sphere.material.type = static_cast<Material::MaterialType>(material);
        changed = true;
    }

    if (material == Material::METAL)
        changed |= ImGui::DragFloat("Roughness", &sphere.material.roughness, 0.01f, 0.0f, FLT_MAX);
    return changed;
}

bool drawBoxEditor(Box& box) {
    bool changed = false;
    changed |= ImGui::DragFloat3("Position", glm::value_ptr(box.position), 0.1f);
    changed |= ImGui::DragFloat3("Size", glm::value_ptr(box.size), 0.1f, 0.0f, FLT_MAX);
    changed |= ImGui::ColorEdit3("Albedo", glm::value_ptr(box.material.albedo));
    changed |= ImGui::DragFloat("Emission", &box.material.emission, 0.1f, 0.0f, FLT_MAX);

    int material = static_cast<int>(box.material.type);
    if (ImGui::Combo("Material", &material, Material::names, IM_ARRAYSIZE(Material::names))) {
        box.material.type = static_cast<Material::MaterialType>(material);
        changed = true;
    }

    if (material == Material::METAL)
        changed |= ImGui::DragFloat("Roughness", &box.material.roughness, 0.01f, 0.0f, 1.0f);
    return changed;
}
}

bool SceneEditorPanel::draw(Scene& scene) {
    bool changed = false;

    ImGui::Begin("Scene Editor");

    if (ImGui::Button("Add"))
        ImGui::OpenPopup("AddObject");

    if (ImGui::BeginPopup("AddObject")) {
        if (ImGui::MenuItem("Sphere")) {
            scene.spheres.emplace_back(glm::vec3(0, 1, 0), 1.0,
                Material(Material::DIFFUSE, glm::vec3(1.0), 0.0, 0.0, 0.0));
            changed = true;
        }

        if (ImGui::MenuItem("Box")) {
            scene.boxes.emplace_back(glm::vec3(0, 1, 0), glm::vec3(1),
                Material(Material::DIFFUSE, glm::vec3(1.0), 0.0, 0.0, 0.0));
            changed = true;
        }

        ImGui::EndPopup();
    }

    if (ImGui::CollapsingHeader("Spheres")) {
        for (int i = 0; i < scene.spheres.size(); i++) {
            ImGui::PushID("Sphere");
            ImGui::PushID(i);
            if (ImGui::Selectable(("Sphere " + std::to_string(i)).c_str()))
                ImGui::OpenPopup("EditObject");

            if (ImGui::BeginPopup("EditObject")) {
                changed |= drawSphereEditor(scene.spheres[i]);
                ImGui::EndPopup();
            }
            ImGui::PopID();
            ImGui::PopID();
        }
    }

    if (ImGui::CollapsingHeader("Boxes")) {
        for (int i = 0; i < scene.boxes.size(); i++) {
            ImGui::PushID("Box");
            ImGui::PushID(i);
            if (ImGui::Selectable(("Box " + std::to_string(i)).c_str()))
                ImGui::OpenPopup("EditObject");

            if (ImGui::BeginPopup("EditObject")) {
                changed |= drawBoxEditor(scene.boxes[i]);
                ImGui::EndPopup();
            }
            ImGui::PopID();
            ImGui::PopID();
        }
    }

    if (ImGui::CollapsingHeader("Sky", ImGuiTreeNodeFlags_DefaultOpen)) {
        changed |= ImGui::ColorEdit3("Sky color", glm::value_ptr(scene.skyColor));
        changed |= ImGui::ColorEdit3("Horizon color", glm::value_ptr(scene.skyHorizon));
        changed |= ImGui::DragFloat("Sky intensity", &scene.skyIntensity, 0.01f);
    }

    ImGui::End();

    if (changed)
        scene.markDirty();

    return changed;
}
