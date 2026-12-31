#include "ui/SceneEditorPanel.h"
#include "scene/model/ModelLoader.h"

#include "glm/gtc/type_ptr.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include "imgui.h"

#include <algorithm>
#include <cfloat>
#include <cstddef>
#include <string>
#include <exception>
#include <variant>

namespace {
bool drawMaterialEditor(Material& material) {
    bool changed = ImGui::ColorEdit3("Albedo", glm::value_ptr(material.albedo));
    changed |= ImGui::DragFloat("Emission", &material.emission, 0.1f, 0.0f, FLT_MAX);

    int type = material.type;
    if (ImGui::Combo("Material", &type, Material::names, IM_ARRAYSIZE(Material::names))) {
        material.type = static_cast<Material::MaterialType>(type);
        changed = true;
    }
    if (material.type == Material::METAL || material.type == Material::DIELECTRIC)
        changed |= ImGui::DragFloat("Roughness", &material.roughness, 0.01f, 0.0f, 1.0f);
    if (material.type == Material::DIELECTRIC)
        changed |= ImGui::DragFloat("Index of refraction", &material.ior, 0.01f, 1.0f, FLT_MAX);
    return changed;
}

bool drawTransformEditor(Transform& transform) {
    return ImGui::DragFloat3("Position", glm::value_ptr(transform.position), 0.1f);
}

bool drawSphereEditor(Sphere& sphere) {
    bool changed = drawTransformEditor(sphere.transform);
    changed |= ImGui::DragFloat("Radius", &sphere.radius, 0.01f, 0.0f, FLT_MAX);
    changed |= drawMaterialEditor(sphere.material);
    return changed;
}

bool drawBoxEditor(Box& box) {
    bool changed = drawTransformEditor(box.transform);
    changed |= ImGui::DragFloat3("Size", glm::value_ptr(box.size), 0.1f, 0.0f, FLT_MAX);
    changed |= drawMaterialEditor(box.material);
    return changed;
}

bool drawPlaneEditor(Plane& plane) {
    bool changed = ImGui::DragFloat3("Point", glm::value_ptr(plane.transform.position), 0.1f);
    changed |= ImGui::DragFloat3("Normal", glm::value_ptr(plane.normal), 0.01f);
    changed |= drawMaterialEditor(plane.material);
    changed |= ImGui::Checkbox("Checker pattern", &plane.checkerEnabled);
    if (plane.checkerEnabled) {
        changed |= ImGui::DragFloat("Checker scale", &plane.checkerScale, 0.05f, 0.01f, FLT_MAX);
        ImGui::TextUnformatted("Alternate material");
        ImGui::PushID("CheckerMaterial");
        changed |= drawMaterialEditor(plane.checkerMaterial);
        ImGui::PopID();
    }
    return changed;
}

bool drawCylinderEditor(Cylinder& cylinder) {
    bool changed = drawTransformEditor(cylinder.transform);
    changed |= ImGui::DragFloat("Radius", &cylinder.radius, 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Height", &cylinder.height, 0.01f, 0.001f, FLT_MAX);
    changed |= drawMaterialEditor(cylinder.material);
    return changed;
}

bool drawConeEditor(Cone& cone) {
    bool changed = drawTransformEditor(cone.transform);
    changed |= ImGui::DragFloat("Radius", &cone.radius, 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Height", &cone.height, 0.01f, 0.001f, FLT_MAX);
    changed |= drawMaterialEditor(cone.material);
    return changed;
}

bool drawCapsuleEditor(Capsule& capsule) {
    bool changed = drawTransformEditor(capsule.transform);
    changed |= ImGui::DragFloat("Radius", &capsule.radius, 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Total height", &capsule.height, 0.01f, 0.001f, FLT_MAX);
    changed |= drawMaterialEditor(capsule.material);
    return changed;
}

bool drawTorusEditor(Torus& torus) {
    bool changed = drawTransformEditor(torus.transform);
    changed |= ImGui::DragFloat("Major radius", &torus.majorRadius, 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Tube radius", &torus.minorRadius, 0.01f, 0.001f, FLT_MAX);
    changed |= drawMaterialEditor(torus.material);
    return changed;
}

bool drawParaboloidEditor(Paraboloid& paraboloid) {
    bool changed = drawTransformEditor(paraboloid.transform);
    changed |= ImGui::DragFloat("Base radius", &paraboloid.baseRadius, 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Height", &paraboloid.height, 0.01f, 0.001f, FLT_MAX);
    changed |= drawMaterialEditor(paraboloid.material);
    return changed;
}

bool drawEllipsoidEditor(Ellipsoid& ellipsoid) {
    bool changed = drawTransformEditor(ellipsoid.transform);
    changed |= ImGui::DragFloat3("Radii", glm::value_ptr(ellipsoid.radii), 0.01f, 0.001f, FLT_MAX);
    changed |= drawMaterialEditor(ellipsoid.material);
    return changed;
}

bool drawHyperbolicParaboloidEditor(HyperbolicParaboloid& surface) {
    bool changed = drawTransformEditor(surface.transform);
    changed |= ImGui::DragFloat2("Footprint X/Z", glm::value_ptr(surface.footprint), 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Saddle height", &surface.height, 0.01f, 0.001f, FLT_MAX);
    changed |= drawMaterialEditor(surface.material);
    return changed;
}

bool drawHyperboloidEditor(Hyperboloid& surface) {
    bool changed = drawTransformEditor(surface.transform);
    changed |= ImGui::DragFloat2("Waist radii X/Z", glm::value_ptr(surface.radii), 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Vertical radius", &surface.verticalRadius, 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Half height", &surface.halfHeight, 0.01f, 0.001f, FLT_MAX);
    changed |= drawMaterialEditor(surface.material);
    return changed;
}

bool drawEllipticParaboloidEditor(EllipticParaboloid& surface) {
    bool changed = drawTransformEditor(surface.transform);
    changed |= ImGui::DragFloat2("Radii X/Z", glm::value_ptr(surface.radii), 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Height", &surface.height, 0.01f, 0.001f, FLT_MAX);
    changed |= drawMaterialEditor(surface.material);
    return changed;
}

bool drawTwoSheetHyperboloidEditor(HyperboloidTwoSheets& surface) {
    bool changed = drawTransformEditor(surface.transform);
    changed |= ImGui::DragFloat2("Waist radii X/Z", glm::value_ptr(surface.radii), 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Vertical radius", &surface.verticalRadius, 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Half height", &surface.halfHeight, 0.01f, 0.001f, FLT_MAX);
    changed |= drawMaterialEditor(surface.material);
    return changed;
}

bool drawDiskEditor(Disk& disk) {
    bool changed = drawTransformEditor(disk.transform);
    changed |= ImGui::DragFloat3("Normal", glm::value_ptr(disk.normal), 0.01f);
    changed |= ImGui::DragFloat("Radius", &disk.radius, 0.01f, 0.001f, FLT_MAX);
    changed |= drawMaterialEditor(disk.material);
    return changed;
}

bool drawRectangleEditor(Rectangle& rectangle) {
    bool changed = drawTransformEditor(rectangle.transform);
    changed |= ImGui::DragFloat3("Normal", glm::value_ptr(rectangle.normal), 0.01f);
    changed |= ImGui::DragFloat2("Half size", glm::value_ptr(rectangle.halfSize), 0.01f, 0.001f, FLT_MAX);
    changed |= drawMaterialEditor(rectangle.material);
    return changed;
}

bool drawPrismEditor(Prism& prism) {
    bool changed = drawTransformEditor(prism.transform);
    changed |= ImGui::DragFloat("Circumradius", &prism.radius, 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Height", &prism.height, 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::SliderInt("Sides", &prism.sides, 3, 16);
    changed |= drawMaterialEditor(prism.material);
    return changed;
}

bool drawPyramidEditor(Pyramid& pyramid) {
    bool changed = drawTransformEditor(pyramid.transform);
    changed |= ImGui::DragFloat("Base circumradius", &pyramid.radius, 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Height", &pyramid.height, 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::SliderInt("Sides", &pyramid.sides, 3, 16);
    changed |= drawMaterialEditor(pyramid.material);
    return changed;
}

bool drawConeFrustumEditor(ConeFrustum& frustum) {
    bool changed = drawTransformEditor(frustum.transform);
    changed |= ImGui::DragFloat("Bottom radius", &frustum.bottomRadius, 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Top radius", &frustum.topRadius, 0.01f, 0.0f, FLT_MAX);
    changed |= ImGui::DragFloat("Height", &frustum.height, 0.01f, 0.001f, FLT_MAX);
    changed |= drawMaterialEditor(frustum.material);
    return changed;
}

bool drawTruncatedPrismEditor(TruncatedPrism& prism) {
    bool changed = drawTransformEditor(prism.transform);
    changed |= ImGui::DragFloat("Bottom radius", &prism.bottomRadius, 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Top radius", &prism.topRadius, 0.01f, 0.0f, FLT_MAX);
    changed |= ImGui::DragFloat("Height", &prism.height, 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::SliderInt("Sides", &prism.sides, 3, 16);
    changed |= drawMaterialEditor(prism.material);
    return changed;
}

bool drawRoundedBoxEditor(RoundedBox& box) {
    bool changed = drawTransformEditor(box.transform);
    changed |= ImGui::DragFloat3("Size", glm::value_ptr(box.size), 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Corner radius", &box.cornerRadius, 0.01f, 0.0f, FLT_MAX);
    changed |= drawMaterialEditor(box.material);
    return changed;
}

// One collapsible section listing every primitive of type T in the scene,
// with the same Selectable -> popup editor -> Remove flow for each.
template<typename T, typename Editor>
bool drawPrimitiveSection(Scene& scene, const char* header, const char* label, Editor&& editor) {
    bool changed = false;
    if (ImGui::CollapsingHeader(header)) {
        int typeIndex = 0;
        for (size_t i = 0; i < scene.primitives.size();) {
            T* item = std::get_if<T>(&scene.primitives[i]);
            if (!item) {
                ++i;
                continue;
            }

            ImGui::PushID(label);
            ImGui::PushID(typeIndex);
            if (ImGui::Selectable((std::string(label) + " " + std::to_string(typeIndex)).c_str()))
                ImGui::OpenPopup("EditObject");

            bool remove = false;
            if (ImGui::BeginPopup("EditObject")) {
                changed |= editor(*item);
                remove = ImGui::Button("Remove");
                ImGui::EndPopup();
            }
            ImGui::PopID();
            ImGui::PopID();

            if (remove) {
                scene.primitives.erase(scene.primitives.begin() + static_cast<std::ptrdiff_t>(i));
                changed = true;
            } else {
                ++i;
                ++typeIndex;
            }
        }
    }
    return changed;
}

template<typename T>
void addPrimitive(Scene& scene, const Material& material) {
    T item;
    item.transform.position = glm::vec3(0, 1, 0);
    item.material = material;
    scene.primitives.emplace_back(item);
}
} // namespace

bool SceneEditorPanel::draw(Scene& scene) {
    bool changed = false;
    static char modelPath[512] = "assets/cube.obj";
    static std::string modelLoadError;

    ImGui::Begin("Scene Editor");

    if (ImGui::Button("Add"))
        ImGui::OpenPopup("AddObject");

    if (ImGui::BeginPopup("AddObject")) {
        if (ImGui::MenuItem("Sphere")) {
            addPrimitive<Sphere>(scene, Material(Material::DIFFUSE, glm::vec3(1.0), 0.0, 0.0, 0.0));
            changed = true;
        }
        if (ImGui::MenuItem("Box")) {
            addPrimitive<Box>(scene, Material(Material::DIFFUSE, glm::vec3(1.0), 0.0, 0.0, 0.0));
            changed = true;
        }
        if (ImGui::MenuItem("Cylinder")) {
            addPrimitive<Cylinder>(scene, Material(Material::DIFFUSE, glm::vec3(1.0), 0.0, 0.0, 0.0));
            changed = true;
        }
        if (ImGui::MenuItem("Cone")) {
            addPrimitive<Cone>(scene, Material(Material::DIFFUSE, glm::vec3(1.0), 0.0, 0.0, 1.5));
            changed = true;
        }
        if (ImGui::MenuItem("Capsule")) {
            addPrimitive<Capsule>(scene, Material(Material::DIFFUSE, glm::vec3(1.0), 0.0, 0.0, 1.5));
            changed = true;
        }
        if (ImGui::MenuItem("Torus")) {
            addPrimitive<Torus>(scene, Material(Material::METAL, glm::vec3(0.8f, 0.6f, 0.2f), 0.15f, 0.0f, 1.5f));
            changed = true;
        }
        if (ImGui::MenuItem("Paraboloid")) {
            addPrimitive<Paraboloid>(scene, Material(Material::DIFFUSE, glm::vec3(0.85f, 0.55f, 0.16f), 0.0f, 0.0f, 1.5f));
            changed = true;
        }
        if (ImGui::MenuItem("Ellipsoid")) {
            addPrimitive<Ellipsoid>(scene, Material(Material::DIFFUSE, glm::vec3(0.25f, 0.62f, 0.85f), 0.0f, 0.0f, 1.5f));
            changed = true;
        }
        if (ImGui::MenuItem("Hyperbolic paraboloid")) {
            addPrimitive<HyperbolicParaboloid>(scene, Material(Material::METAL, glm::vec3(0.75f, 0.32f, 0.15f), 0.18f, 0.0f, 1.5f));
            changed = true;
        }
        if (ImGui::MenuItem("Hyperboloid")) {
            addPrimitive<Hyperboloid>(scene, Material(Material::METAL, glm::vec3(0.25f, 0.72f, 0.48f), 0.18f, 0.0f, 1.5f));
            changed = true;
        }
        if (ImGui::MenuItem("Elliptic paraboloid")) {
            addPrimitive<EllipticParaboloid>(scene, Material(Material::DIFFUSE, glm::vec3(0.84f, 0.62f, 0.18f), 0.0f, 0.0f, 1.5f));
            changed = true;
        }
        if (ImGui::MenuItem("Hyperboloid (two sheets)")) {
            addPrimitive<HyperboloidTwoSheets>(scene, Material(Material::METAL, glm::vec3(0.66f, 0.28f, 0.72f), 0.16f, 0.0f, 1.5f));
            changed = true;
        }
        if (ImGui::MenuItem("Disk")) {
            addPrimitive<Disk>(scene, Material(Material::DIFFUSE, glm::vec3(0.72f), 0.0f, 0.0f, 1.5f));
            changed = true;
        }
        if (ImGui::MenuItem("Rectangle")) {
            addPrimitive<Rectangle>(scene, Material(Material::DIFFUSE, glm::vec3(0.72f), 0.0f, 0.0f, 1.5f));
            changed = true;
        }
        if (ImGui::MenuItem("Prism")) {
            addPrimitive<Prism>(scene, Material(Material::DIFFUSE, glm::vec3(0.68f, 0.42f, 0.2f), 0.0f, 0.0f, 1.5f));
            changed = true;
        }
        if (ImGui::MenuItem("Pyramid")) {
            addPrimitive<Pyramid>(scene, Material(Material::DIFFUSE, glm::vec3(0.72f, 0.32f, 0.18f), 0.0f, 0.0f, 1.5f));
            changed = true;
        }
        if (ImGui::MenuItem("Cone frustum")) {
            addPrimitive<ConeFrustum>(scene, Material(Material::DIFFUSE, glm::vec3(0.78f, 0.46f, 0.18f), 0.0f, 0.0f, 1.5f));
            changed = true;
        }
        if (ImGui::MenuItem("Truncated prism")) {
            addPrimitive<TruncatedPrism>(scene, Material(Material::DIFFUSE, glm::vec3(0.20f, 0.64f, 0.72f), 0.0f, 0.0f, 1.5f));
            changed = true;
        }
        if (ImGui::MenuItem("Rounded box")) {
            addPrimitive<RoundedBox>(scene, Material(Material::DIFFUSE, glm::vec3(0.3f, 0.65f, 0.8f), 0.0f, 0.0f, 1.5f));
            changed = true;
        }
        if (ImGui::MenuItem("Plane")) {
            Plane plane;
            plane.transform.position = glm::vec3(0.0f);
            plane.normal = glm::vec3(0.0f, 1.0f, 0.0f);
            plane.material = Material(Material::DIFFUSE, glm::vec3(0.8f), 0.0f, 0.0f, 0.0f);
            scene.primitives.emplace_back(plane);
            changed = true;
        }

        ImGui::EndPopup();
    }

    // All primitives live under one collapsible group; the per-type
    // sections inside it keep listing/editing each primitive as before.
    const std::string primitivesHeader =
        "Primitives (" + std::to_string(scene.primitives.size()) + ")";
    if (ImGui::CollapsingHeader(primitivesHeader.c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Indent();
        changed |= drawPrimitiveSection<Sphere>(scene, "Spheres", "Sphere", drawSphereEditor);
    changed |= drawPrimitiveSection<Box>(scene, "Boxes", "Box", drawBoxEditor);
    changed |= drawPrimitiveSection<Plane>(scene, "Planes", "Plane", drawPlaneEditor);
    changed |= drawPrimitiveSection<Cylinder>(scene, "Cylinders", "Cylinder", drawCylinderEditor);
    changed |= drawPrimitiveSection<Cone>(scene, "Cones", "Cone", drawConeEditor);
    changed |= drawPrimitiveSection<Capsule>(scene, "Capsules", "Capsule", drawCapsuleEditor);
    changed |= drawPrimitiveSection<Torus>(scene, "Tori", "Torus", drawTorusEditor);
    changed |= drawPrimitiveSection<Paraboloid>(scene, "Paraboloids", "Paraboloid", drawParaboloidEditor);
    changed |= drawPrimitiveSection<Ellipsoid>(scene, "Ellipsoids", "Ellipsoid", drawEllipsoidEditor);
    changed |= drawPrimitiveSection<HyperbolicParaboloid>(scene, "Hyperbolic paraboloids", "HyperbolicParaboloid", drawHyperbolicParaboloidEditor);
    changed |= drawPrimitiveSection<Hyperboloid>(scene, "Hyperboloids", "Hyperboloid", drawHyperboloidEditor);
    changed |= drawPrimitiveSection<EllipticParaboloid>(scene, "Elliptic paraboloids", "EllipticParaboloid", drawEllipticParaboloidEditor);
    changed |= drawPrimitiveSection<HyperboloidTwoSheets>(scene, "Hyperboloids (two sheets)", "HyperboloidTwoSheets", drawTwoSheetHyperboloidEditor);
    changed |= drawPrimitiveSection<Disk>(scene, "Disks", "Disk", drawDiskEditor);
    changed |= drawPrimitiveSection<Rectangle>(scene, "Rectangles", "Rectangle", drawRectangleEditor);
    changed |= drawPrimitiveSection<Prism>(scene, "Prisms", "Prism", drawPrismEditor);
    changed |= drawPrimitiveSection<Pyramid>(scene, "Pyramids", "Pyramid", drawPyramidEditor);
    changed |= drawPrimitiveSection<ConeFrustum>(scene, "Cone frustums", "ConeFrustum", drawConeFrustumEditor);
    changed |= drawPrimitiveSection<TruncatedPrism>(scene, "Truncated prisms", "TruncatedPrism", drawTruncatedPrismEditor);
    changed |= drawPrimitiveSection<RoundedBox>(scene, "Rounded boxes", "RoundedBox", drawRoundedBoxEditor);
        ImGui::Unindent();
    }

    if (ImGui::CollapsingHeader("Models")) {
        ImGui::InputText("OBJ path", modelPath, sizeof(modelPath));
        if (ImGui::Button("Load OBJ")) {
            try {
                scene.models.push_back(ModelLoader::load(modelPath));
                scene.buildTriangles();
                modelLoadError.clear();
                changed = true;
            } catch (const std::exception& error) {
                modelLoadError = error.what();
            }
        }
        if (!modelLoadError.empty())
            ImGui::TextWrapped("%s", modelLoadError.c_str());
        for (size_t i = 0; i < scene.models.size();) {
            ImGui::PushID("Model");
            ImGui::PushID(static_cast<int>(i));
            if (ImGui::Selectable(("Model " + std::to_string(i)).c_str()))
                ImGui::OpenPopup("EditObject");
            bool remove = false;
            if (ImGui::BeginPopup("EditObject")) {
                Model& model = scene.models[i];
                ImGui::TextWrapped("%s", model.sourcePath.c_str());
                bool materialChanged = ImGui::Checkbox("Override mesh materials", &model.overrideMeshMaterials);
                if (model.overrideMeshMaterials)
                    materialChanged |= drawMaterialEditor(model.material);
                if (materialChanged) {
                    scene.buildTriangles();
                    changed = true;
                }
                bool transformChanged = false;
                glm::vec3 position(model.transform[3]);
                transformChanged |= ImGui::DragFloat3("Position", glm::value_ptr(position), 0.1f);
                glm::vec3 scale(glm::length(glm::vec3(model.transform[0])),
                                glm::length(glm::vec3(model.transform[1])),
                                glm::length(glm::vec3(model.transform[2])));
                transformChanged |= ImGui::DragFloat3("Scale", glm::value_ptr(scale), 0.01f, 0.001f, FLT_MAX);
                transformChanged |= ImGui::DragFloat3("Rotation (degrees)", glm::value_ptr(model.rotationDegrees), 0.5f);
                if (transformChanged) {
                    const glm::vec3 radians = glm::radians(model.rotationDegrees);
                    glm::mat4 rotation(1.0f);
                    rotation = glm::rotate(rotation, radians.x, glm::vec3(1.0f, 0.0f, 0.0f));
                    rotation = glm::rotate(rotation, radians.y, glm::vec3(0.0f, 1.0f, 0.0f));
                    rotation = glm::rotate(rotation, radians.z, glm::vec3(0.0f, 0.0f, 1.0f));
                    model.transform = glm::translate(glm::mat4(1.0f), position)
                        * rotation
                        * glm::scale(glm::mat4(1.0f), scale);
                    changed = true;
                    scene.buildTriangles();
                }
                remove = ImGui::Button("Remove");
                ImGui::EndPopup();
            }
            ImGui::PopID();
            ImGui::PopID();
            if (remove) {
                scene.models.erase(scene.models.begin() + static_cast<std::ptrdiff_t>(i));
                scene.buildTriangles();
                changed = true;
            } else {
                ++i;
            }
        }
    }

    // Sky only affects the rendered image (geometry is untouched), so
    // it resets accumulation via markRenderDirty() instead of a full
    // re-upload + BVH rebuild.
    bool skyChanged = false;
    if (ImGui::CollapsingHeader("Sky", ImGuiTreeNodeFlags_DefaultOpen)) {
        skyChanged |= ImGui::ColorEdit3("Sky color", glm::value_ptr(scene.skyColor));
        skyChanged |= ImGui::ColorEdit3("Horizon color", glm::value_ptr(scene.skyHorizon));
        skyChanged |= ImGui::DragFloat("Sky intensity", &scene.skyIntensity, 0.01f);
    }

    // Fog only affects the rendered image (geometry is untouched), so it
    // resets accumulation via markRenderDirty() instead of a full re-upload.
    bool fogChanged = false;
    if (ImGui::CollapsingHeader("Fog", ImGuiTreeNodeFlags_DefaultOpen)) {
        fogChanged |= ImGui::Checkbox("Enabled", &scene.fogEnabled);
        if (scene.fogEnabled) {
            fogChanged |= ImGui::ColorEdit3("Fog color", glm::value_ptr(scene.fogColor));
            fogChanged |= ImGui::DragFloat("Start distance", &scene.fogStart, 0.1f, 0.0f, FLT_MAX);
            fogChanged |= ImGui::DragFloat("End distance", &scene.fogEnd, 0.1f, 0.0f, FLT_MAX);
        }
    }
    scene.fogEnd = std::max(scene.fogEnd, scene.fogStart + 0.01f);

    ImGui::End();

    if (changed)
        scene.markDirty();
    else if (skyChanged || fogChanged)
        scene.markRenderDirty();

    return changed;
}
