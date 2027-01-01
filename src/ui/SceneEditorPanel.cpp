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
    if (material.type == Material::METAL || material.type == Material::DIELECTRIC ||
        material.type == Material::GLOSSY)
        changed |= ImGui::DragFloat("Roughness", &material.roughness, 0.01f, 0.0f, 1.0f);
    if (material.type == Material::DIELECTRIC || material.type == Material::GLOSSY)
        changed |= ImGui::DragFloat("Index of refraction", &material.ior, 0.01f, 1.0f, FLT_MAX);
    return changed;
}

// Editors report geometry and material edits separately: geometry
// edits rebuild the BVH, material-only edits just re-upload the
// material-carrying buffers (see Scene::markMaterialsDirty).
struct EditResult {
    bool geometryChanged = false;
    bool materialChanged = false;
};

EditResult& operator|=(EditResult& dst, const EditResult& src) {
    dst.geometryChanged |= src.geometryChanged;
    dst.materialChanged |= src.materialChanged;
    return dst;
}

bool drawTransformEditor(Transform& transform) {
    return ImGui::DragFloat3("Position", glm::value_ptr(transform.position), 0.1f);
}

EditResult drawSphereEditor(Sphere& sphere) {
    EditResult result;
    result.geometryChanged = drawTransformEditor(sphere.transform);
    result.geometryChanged |= ImGui::DragFloat("Radius", &sphere.radius, 0.01f, 0.0f, FLT_MAX);
    result.materialChanged = drawMaterialEditor(sphere.material);
    return result;
}

EditResult drawBoxEditor(Box& box) {
    EditResult result;
    result.geometryChanged = drawTransformEditor(box.transform);
    result.geometryChanged |= ImGui::DragFloat3("Size", glm::value_ptr(box.size), 0.1f, 0.0f, FLT_MAX);
    result.materialChanged = drawMaterialEditor(box.material);
    return result;
}

EditResult drawPlaneEditor(Plane& plane) {
    EditResult result;
    result.geometryChanged = ImGui::DragFloat3("Point", glm::value_ptr(plane.transform.position), 0.1f);
    result.geometryChanged |= ImGui::DragFloat3("Normal", glm::value_ptr(plane.normal), 0.01f);
    result.materialChanged = drawMaterialEditor(plane.material);
    result.materialChanged |= ImGui::Checkbox("Checker pattern", &plane.checkerEnabled);
    if (plane.checkerEnabled) {
        result.materialChanged |= ImGui::DragFloat("Checker scale", &plane.checkerScale, 0.05f, 0.01f, FLT_MAX);
        ImGui::TextUnformatted("Alternate material");
        ImGui::PushID("CheckerMaterial");
        result.materialChanged |= drawMaterialEditor(plane.checkerMaterial);
        ImGui::PopID();
    }
    return result;
}

EditResult drawCylinderEditor(Cylinder& cylinder) {
    EditResult result;
    result.geometryChanged = drawTransformEditor(cylinder.transform);
    result.geometryChanged |= ImGui::DragFloat("Radius", &cylinder.radius, 0.01f, 0.001f, FLT_MAX);
    result.geometryChanged |= ImGui::DragFloat("Height", &cylinder.height, 0.01f, 0.001f, FLT_MAX);
    result.materialChanged = drawMaterialEditor(cylinder.material);
    return result;
}

EditResult drawConeEditor(Cone& cone) {
    EditResult result;
    result.geometryChanged = drawTransformEditor(cone.transform);
    result.geometryChanged |= ImGui::DragFloat("Radius", &cone.radius, 0.01f, 0.001f, FLT_MAX);
    result.geometryChanged |= ImGui::DragFloat("Height", &cone.height, 0.01f, 0.001f, FLT_MAX);
    result.materialChanged = drawMaterialEditor(cone.material);
    return result;
}

EditResult drawCapsuleEditor(Capsule& capsule) {
    EditResult result;
    result.geometryChanged = drawTransformEditor(capsule.transform);
    result.geometryChanged |= ImGui::DragFloat("Radius", &capsule.radius, 0.01f, 0.001f, FLT_MAX);
    result.geometryChanged |= ImGui::DragFloat("Total height", &capsule.height, 0.01f, 0.001f, FLT_MAX);
    result.materialChanged = drawMaterialEditor(capsule.material);
    return result;
}

EditResult drawTorusEditor(Torus& torus) {
    EditResult result;
    result.geometryChanged = drawTransformEditor(torus.transform);
    result.geometryChanged |= ImGui::DragFloat("Major radius", &torus.majorRadius, 0.01f, 0.001f, FLT_MAX);
    result.geometryChanged |= ImGui::DragFloat("Tube radius", &torus.minorRadius, 0.01f, 0.001f, FLT_MAX);
    result.materialChanged = drawMaterialEditor(torus.material);
    return result;
}

EditResult drawParaboloidEditor(Paraboloid& paraboloid) {
    EditResult result;
    result.geometryChanged = drawTransformEditor(paraboloid.transform);
    result.geometryChanged |= ImGui::DragFloat("Base radius", &paraboloid.baseRadius, 0.01f, 0.001f, FLT_MAX);
    result.geometryChanged |= ImGui::DragFloat("Height", &paraboloid.height, 0.01f, 0.001f, FLT_MAX);
    result.materialChanged = drawMaterialEditor(paraboloid.material);
    return result;
}

EditResult drawEllipsoidEditor(Ellipsoid& ellipsoid) {
    EditResult result;
    result.geometryChanged = drawTransformEditor(ellipsoid.transform);
    result.geometryChanged |= ImGui::DragFloat3("Radii", glm::value_ptr(ellipsoid.radii), 0.01f, 0.001f, FLT_MAX);
    result.materialChanged = drawMaterialEditor(ellipsoid.material);
    return result;
}

EditResult drawHyperbolicParaboloidEditor(HyperbolicParaboloid& surface) {
    EditResult result;
    result.geometryChanged = drawTransformEditor(surface.transform);
    result.geometryChanged |= ImGui::DragFloat2("Footprint X/Z", glm::value_ptr(surface.footprint), 0.01f, 0.001f, FLT_MAX);
    result.geometryChanged |= ImGui::DragFloat("Saddle height", &surface.height, 0.01f, 0.001f, FLT_MAX);
    result.materialChanged = drawMaterialEditor(surface.material);
    return result;
}

EditResult drawHyperboloidEditor(Hyperboloid& surface) {
    EditResult result;
    result.geometryChanged = drawTransformEditor(surface.transform);
    result.geometryChanged |= ImGui::DragFloat2("Waist radii X/Z", glm::value_ptr(surface.radii), 0.01f, 0.001f, FLT_MAX);
    result.geometryChanged |= ImGui::DragFloat("Vertical radius", &surface.verticalRadius, 0.01f, 0.001f, FLT_MAX);
    result.geometryChanged |= ImGui::DragFloat("Half height", &surface.halfHeight, 0.01f, 0.001f, FLT_MAX);
    result.materialChanged = drawMaterialEditor(surface.material);
    return result;
}

EditResult drawEllipticParaboloidEditor(EllipticParaboloid& surface) {
    EditResult result;
    result.geometryChanged = drawTransformEditor(surface.transform);
    result.geometryChanged |= ImGui::DragFloat2("Radii X/Z", glm::value_ptr(surface.radii), 0.01f, 0.001f, FLT_MAX);
    result.geometryChanged |= ImGui::DragFloat("Height", &surface.height, 0.01f, 0.001f, FLT_MAX);
    result.materialChanged = drawMaterialEditor(surface.material);
    return result;
}

EditResult drawTwoSheetHyperboloidEditor(HyperboloidTwoSheets& surface) {
    EditResult result;
    result.geometryChanged = drawTransformEditor(surface.transform);
    result.geometryChanged |= ImGui::DragFloat2("Waist radii X/Z", glm::value_ptr(surface.radii), 0.01f, 0.001f, FLT_MAX);
    result.geometryChanged |= ImGui::DragFloat("Vertical radius", &surface.verticalRadius, 0.01f, 0.001f, FLT_MAX);
    result.geometryChanged |= ImGui::DragFloat("Half height", &surface.halfHeight, 0.01f, 0.001f, FLT_MAX);
    result.materialChanged = drawMaterialEditor(surface.material);
    return result;
}

EditResult drawDiskEditor(Disk& disk) {
    EditResult result;
    result.geometryChanged = drawTransformEditor(disk.transform);
    result.geometryChanged |= ImGui::DragFloat3("Normal", glm::value_ptr(disk.normal), 0.01f);
    result.geometryChanged |= ImGui::DragFloat("Radius", &disk.radius, 0.01f, 0.001f, FLT_MAX);
    result.materialChanged = drawMaterialEditor(disk.material);
    return result;
}

EditResult drawRectangleEditor(Rectangle& rectangle) {
    EditResult result;
    result.geometryChanged = drawTransformEditor(rectangle.transform);
    result.geometryChanged |= ImGui::DragFloat3("Normal", glm::value_ptr(rectangle.normal), 0.01f);
    result.geometryChanged |= ImGui::DragFloat2("Half size", glm::value_ptr(rectangle.halfSize), 0.01f, 0.001f, FLT_MAX);
    result.materialChanged = drawMaterialEditor(rectangle.material);
    return result;
}

EditResult drawPrismEditor(Prism& prism) {
    EditResult result;
    result.geometryChanged = drawTransformEditor(prism.transform);
    result.geometryChanged |= ImGui::DragFloat("Circumradius", &prism.radius, 0.01f, 0.001f, FLT_MAX);
    result.geometryChanged |= ImGui::DragFloat("Height", &prism.height, 0.01f, 0.001f, FLT_MAX);
    result.geometryChanged |= ImGui::SliderInt("Sides", &prism.sides, 3, 16);
    result.materialChanged = drawMaterialEditor(prism.material);
    return result;
}

EditResult drawPyramidEditor(Pyramid& pyramid) {
    EditResult result;
    result.geometryChanged = drawTransformEditor(pyramid.transform);
    result.geometryChanged |= ImGui::DragFloat("Base circumradius", &pyramid.radius, 0.01f, 0.001f, FLT_MAX);
    result.geometryChanged |= ImGui::DragFloat("Height", &pyramid.height, 0.01f, 0.001f, FLT_MAX);
    result.geometryChanged |= ImGui::SliderInt("Sides", &pyramid.sides, 3, 16);
    result.materialChanged = drawMaterialEditor(pyramid.material);
    return result;
}

EditResult drawConeFrustumEditor(ConeFrustum& frustum) {
    EditResult result;
    result.geometryChanged = drawTransformEditor(frustum.transform);
    result.geometryChanged |= ImGui::DragFloat("Bottom radius", &frustum.bottomRadius, 0.01f, 0.001f, FLT_MAX);
    result.geometryChanged |= ImGui::DragFloat("Top radius", &frustum.topRadius, 0.01f, 0.0f, FLT_MAX);
    result.geometryChanged |= ImGui::DragFloat("Height", &frustum.height, 0.01f, 0.001f, FLT_MAX);
    result.materialChanged = drawMaterialEditor(frustum.material);
    return result;
}

EditResult drawTruncatedPrismEditor(TruncatedPrism& prism) {
    EditResult result;
    result.geometryChanged = drawTransformEditor(prism.transform);
    result.geometryChanged |= ImGui::DragFloat("Bottom radius", &prism.bottomRadius, 0.01f, 0.001f, FLT_MAX);
    result.geometryChanged |= ImGui::DragFloat("Top radius", &prism.topRadius, 0.01f, 0.0f, FLT_MAX);
    result.geometryChanged |= ImGui::DragFloat("Height", &prism.height, 0.01f, 0.001f, FLT_MAX);
    result.geometryChanged |= ImGui::SliderInt("Sides", &prism.sides, 3, 16);
    result.materialChanged = drawMaterialEditor(prism.material);
    return result;
}

EditResult drawRoundedBoxEditor(RoundedBox& box) {
    EditResult result;
    result.geometryChanged = drawTransformEditor(box.transform);
    result.geometryChanged |= ImGui::DragFloat3("Size", glm::value_ptr(box.size), 0.01f, 0.001f, FLT_MAX);
    result.geometryChanged |= ImGui::DragFloat("Corner radius", &box.cornerRadius, 0.01f, 0.0f, FLT_MAX);
    result.materialChanged = drawMaterialEditor(box.material);
    return result;
}

// One collapsible section listing every primitive of type T in the scene,
// with the same Selectable -> popup editor -> Remove flow for each.
template<typename T, typename Editor>
EditResult drawPrimitiveSection(Scene& scene, const char* header, const char* label, Editor&& editor) {
    EditResult result;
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
                result |= editor(*item);
                remove = ImGui::Button("Remove");
                ImGui::EndPopup();
            }
            ImGui::PopID();
            ImGui::PopID();

            if (remove) {
                scene.primitives.erase(scene.primitives.begin() + static_cast<std::ptrdiff_t>(i));
                result.geometryChanged = true;
            } else {
                ++i;
                ++typeIndex;
            }
        }
    }
    return result;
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
    bool anyMaterialChanged = false;
    EditResult primitiveChanges;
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
        primitiveChanges |= drawPrimitiveSection<Sphere>(scene, "Spheres", "Sphere", drawSphereEditor);
    primitiveChanges |= drawPrimitiveSection<Box>(scene, "Boxes", "Box", drawBoxEditor);
    primitiveChanges |= drawPrimitiveSection<Plane>(scene, "Planes", "Plane", drawPlaneEditor);
    primitiveChanges |= drawPrimitiveSection<Cylinder>(scene, "Cylinders", "Cylinder", drawCylinderEditor);
    primitiveChanges |= drawPrimitiveSection<Cone>(scene, "Cones", "Cone", drawConeEditor);
    primitiveChanges |= drawPrimitiveSection<Capsule>(scene, "Capsules", "Capsule", drawCapsuleEditor);
    primitiveChanges |= drawPrimitiveSection<Torus>(scene, "Tori", "Torus", drawTorusEditor);
    primitiveChanges |= drawPrimitiveSection<Paraboloid>(scene, "Paraboloids", "Paraboloid", drawParaboloidEditor);
    primitiveChanges |= drawPrimitiveSection<Ellipsoid>(scene, "Ellipsoids", "Ellipsoid", drawEllipsoidEditor);
    primitiveChanges |= drawPrimitiveSection<HyperbolicParaboloid>(scene, "Hyperbolic paraboloids", "HyperbolicParaboloid", drawHyperbolicParaboloidEditor);
    primitiveChanges |= drawPrimitiveSection<Hyperboloid>(scene, "Hyperboloids", "Hyperboloid", drawHyperboloidEditor);
    primitiveChanges |= drawPrimitiveSection<EllipticParaboloid>(scene, "Elliptic paraboloids", "EllipticParaboloid", drawEllipticParaboloidEditor);
    primitiveChanges |= drawPrimitiveSection<HyperboloidTwoSheets>(scene, "Hyperboloids (two sheets)", "HyperboloidTwoSheets", drawTwoSheetHyperboloidEditor);
    primitiveChanges |= drawPrimitiveSection<Disk>(scene, "Disks", "Disk", drawDiskEditor);
    primitiveChanges |= drawPrimitiveSection<Rectangle>(scene, "Rectangles", "Rectangle", drawRectangleEditor);
    primitiveChanges |= drawPrimitiveSection<Prism>(scene, "Prisms", "Prism", drawPrismEditor);
    primitiveChanges |= drawPrimitiveSection<Pyramid>(scene, "Pyramids", "Pyramid", drawPyramidEditor);
    primitiveChanges |= drawPrimitiveSection<ConeFrustum>(scene, "Cone frustums", "ConeFrustum", drawConeFrustumEditor);
    primitiveChanges |= drawPrimitiveSection<TruncatedPrism>(scene, "Truncated prisms", "TruncatedPrism", drawTruncatedPrismEditor);
    primitiveChanges |= drawPrimitiveSection<RoundedBox>(scene, "Rounded boxes", "RoundedBox", drawRoundedBoxEditor);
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
                    // Only triangle materials changed: regenerate them
                    // without flagging geometry, so the BVH is kept and
                    // just the material buffers are re-uploaded.
                    scene.buildTriangles(false);
                    anyMaterialChanged = true;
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

    changed |= primitiveChanges.geometryChanged;
    anyMaterialChanged |= primitiveChanges.materialChanged;

    if (changed)
        scene.markDirty();
    else if (anyMaterialChanged)
        scene.markMaterialsDirty();
    else if (skyChanged || fogChanged)
        scene.markRenderDirty();

    return changed;
}
