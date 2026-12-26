#include "ui/SceneEditorPanel.h"
#include "scene/model/ModelLoader.h"

#include "glm/gtc/type_ptr.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include "imgui.h"

#include <cfloat>
#include <string>
#include <exception>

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
    else if (material == Material::DIELECTRIC) {
        changed |= ImGui::DragFloat("Roughness", &sphere.material.roughness, 0.01f, 0.0f, 1.0f);
        changed |= ImGui::DragFloat("Index of refraction", &sphere.material.ior, 0.01f, 1.0f, FLT_MAX);
    }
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
    else if (material == Material::DIELECTRIC) {
        changed |= ImGui::DragFloat("Roughness", &box.material.roughness, 0.01f, 0.0f, 1.0f);
        changed |= ImGui::DragFloat("Index of refraction", &box.material.ior, 0.01f, 1.0f, FLT_MAX);
    }
    return changed;
}

bool drawMaterialEditor(Material& material);
bool drawPlaneEditor(Plane& plane) {
    bool changed = false;
    changed |= ImGui::DragFloat3("Point", glm::value_ptr(plane.point), 0.1f);
    changed |= ImGui::DragFloat3("Normal", glm::value_ptr(plane.normal), 0.01f);
    changed |= ImGui::ColorEdit3("Albedo", glm::value_ptr(plane.material.albedo));
    changed |= ImGui::DragFloat("Emission", &plane.material.emission, 0.1f, 0.0f, FLT_MAX);

    int material = static_cast<int>(plane.material.type);
    if (ImGui::Combo("Material", &material, Material::names, IM_ARRAYSIZE(Material::names))) {
        plane.material.type = static_cast<Material::MaterialType>(material);
        changed = true;
    }

    if (material == Material::METAL)
        changed |= ImGui::DragFloat("Roughness", &plane.material.roughness, 0.01f, 0.0f, 1.0f);
    else if (material == Material::DIELECTRIC) {
        changed |= ImGui::DragFloat("Roughness", &plane.material.roughness, 0.01f, 0.0f, 1.0f);
        changed |= ImGui::DragFloat("Index of refraction", &plane.material.ior, 0.01f, 1.0f, FLT_MAX);
    }
    changed |= ImGui::Checkbox("Checker pattern", &plane.checkerEnabled);
    if (plane.checkerEnabled) {
        changed |= ImGui::DragFloat("Checker scale", &plane.checkerScale, 0.05f, 0.01f, FLT_MAX);
        ImGui::TextUnformatted("Alternate material");
        changed |= drawMaterialEditor(plane.checkerMaterial);
    }

    return changed;
}

bool drawCylinderEditor(Cylinder& cylinder) {
    bool changed = false;
    changed |= ImGui::DragFloat3("Position", glm::value_ptr(cylinder.position), 0.1f);
    changed |= ImGui::DragFloat("Radius", &cylinder.radius, 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Height", &cylinder.height, 0.01f, 0.001f, FLT_MAX);
    changed |= drawMaterialEditor(cylinder.material);
    return changed;
}

bool drawConeEditor(Cone& cone) {
    bool changed = ImGui::DragFloat3("Position", glm::value_ptr(cone.position), 0.1f);
    changed |= ImGui::DragFloat("Radius", &cone.radius, 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Height", &cone.height, 0.01f, 0.001f, FLT_MAX);
    changed |= drawMaterialEditor(cone.material);
    return changed;
}

bool drawCapsuleEditor(Capsule& capsule) {
    bool changed = ImGui::DragFloat3("Position", glm::value_ptr(capsule.position), 0.1f);
    changed |= ImGui::DragFloat("Radius", &capsule.radius, 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Total height", &capsule.height, 0.01f, 0.001f, FLT_MAX);
    changed |= drawMaterialEditor(capsule.material);
    return changed;
}

bool drawTorusEditor(Torus& torus) {
    bool changed = ImGui::DragFloat3("Position", glm::value_ptr(torus.position), 0.1f);
    changed |= ImGui::DragFloat("Major radius", &torus.majorRadius, 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Tube radius", &torus.minorRadius, 0.01f, 0.001f, FLT_MAX);
    changed |= drawMaterialEditor(torus.material);
    return changed;
}

bool drawParaboloidEditor(Paraboloid& paraboloid) {
    bool changed = ImGui::DragFloat3("Position", glm::value_ptr(paraboloid.position), 0.1f);
    changed |= ImGui::DragFloat("Base radius", &paraboloid.baseRadius, 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Height", &paraboloid.height, 0.01f, 0.001f, FLT_MAX);
    changed |= drawMaterialEditor(paraboloid.material);
    return changed;
}

bool drawEllipsoidEditor(Ellipsoid& ellipsoid) {
    bool changed = ImGui::DragFloat3("Position", glm::value_ptr(ellipsoid.position), 0.1f);
    changed |= ImGui::DragFloat3("Radii", glm::value_ptr(ellipsoid.radii), 0.01f, 0.001f, FLT_MAX);
    changed |= drawMaterialEditor(ellipsoid.material);
    return changed;
}

bool drawHyperbolicParaboloidEditor(HyperbolicParaboloid& surface) {
    bool changed = ImGui::DragFloat3("Position", glm::value_ptr(surface.position), 0.1f);
    changed |= ImGui::DragFloat2("Footprint X/Z", glm::value_ptr(surface.footprint), 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Saddle height", &surface.height, 0.01f, 0.001f, FLT_MAX);
    changed |= drawMaterialEditor(surface.material);
    return changed;
}

bool drawHyperboloidEditor(Hyperboloid& surface) {
    bool changed = ImGui::DragFloat3("Position", glm::value_ptr(surface.position), 0.1f);
    changed |= ImGui::DragFloat2("Waist radii X/Z", glm::value_ptr(surface.radii), 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Vertical radius", &surface.verticalRadius, 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Half height", &surface.halfHeight, 0.01f, 0.001f, FLT_MAX);
    changed |= drawMaterialEditor(surface.material);
    return changed;
}

bool drawEllipticParaboloidEditor(EllipticParaboloid& surface) {
    bool changed = ImGui::DragFloat3("Position", glm::value_ptr(surface.position), 0.1f);
    changed |= ImGui::DragFloat2("Radii X/Z", glm::value_ptr(surface.radii), 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Height", &surface.height, 0.01f, 0.001f, FLT_MAX);
    changed |= drawMaterialEditor(surface.material);
    return changed;
}

bool drawTwoSheetHyperboloidEditor(HyperboloidTwoSheets& surface) {
    bool changed = ImGui::DragFloat3("Position", glm::value_ptr(surface.position), 0.1f);
    changed |= ImGui::DragFloat2("Waist radii X/Z", glm::value_ptr(surface.radii), 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Vertical radius", &surface.verticalRadius, 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Half height", &surface.halfHeight, 0.01f, 0.001f, FLT_MAX);
    changed |= drawMaterialEditor(surface.material);
    return changed;
}

bool drawDiskEditor(Disk& disk) {
    bool changed = ImGui::DragFloat3("Position", glm::value_ptr(disk.position), 0.1f);
    changed |= ImGui::DragFloat3("Normal", glm::value_ptr(disk.normal), 0.01f);
    changed |= ImGui::DragFloat("Radius", &disk.radius, 0.01f, 0.001f, FLT_MAX);
    changed |= drawMaterialEditor(disk.material);
    return changed;
}

bool drawRectangleEditor(Rectangle& rectangle) {
    bool changed = ImGui::DragFloat3("Position", glm::value_ptr(rectangle.position), 0.1f);
    changed |= ImGui::DragFloat3("Normal", glm::value_ptr(rectangle.normal), 0.01f);
    changed |= ImGui::DragFloat2("Half size", glm::value_ptr(rectangle.halfSize), 0.01f, 0.001f, FLT_MAX);
    changed |= drawMaterialEditor(rectangle.material);
    return changed;
}

bool drawPrismEditor(Prism& prism) {
    bool changed = ImGui::DragFloat3("Position", glm::value_ptr(prism.position), 0.1f);
    changed |= ImGui::DragFloat("Circumradius", &prism.radius, 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Height", &prism.height, 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::SliderInt("Sides", &prism.sides, 3, 16);
    changed |= drawMaterialEditor(prism.material);
    return changed;
}

bool drawPyramidEditor(Pyramid& pyramid) {
    bool changed = ImGui::DragFloat3("Position", glm::value_ptr(pyramid.position), 0.1f);
    changed |= ImGui::DragFloat("Base circumradius", &pyramid.radius, 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Height", &pyramid.height, 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::SliderInt("Sides", &pyramid.sides, 3, 16);
    changed |= drawMaterialEditor(pyramid.material);
    return changed;
}

bool drawConeFrustumEditor(ConeFrustum& frustum) {
    bool changed = ImGui::DragFloat3("Position", glm::value_ptr(frustum.position), 0.1f);
    changed |= ImGui::DragFloat("Bottom radius", &frustum.bottomRadius, 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Top radius", &frustum.topRadius, 0.01f, 0.0f, FLT_MAX);
    changed |= ImGui::DragFloat("Height", &frustum.height, 0.01f, 0.001f, FLT_MAX);
    changed |= drawMaterialEditor(frustum.material);
    return changed;
}

bool drawTruncatedPrismEditor(TruncatedPrism& prism) {
    bool changed = ImGui::DragFloat3("Position", glm::value_ptr(prism.position), 0.1f);
    changed |= ImGui::DragFloat("Bottom radius", &prism.bottomRadius, 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Top radius", &prism.topRadius, 0.01f, 0.0f, FLT_MAX);
    changed |= ImGui::DragFloat("Height", &prism.height, 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::SliderInt("Sides", &prism.sides, 3, 16);
    changed |= drawMaterialEditor(prism.material);
    return changed;
}

bool drawRoundedBoxEditor(RoundedBox& box) {
    bool changed = ImGui::DragFloat3("Position", glm::value_ptr(box.position), 0.1f);
    changed |= ImGui::DragFloat3("Size", glm::value_ptr(box.size), 0.01f, 0.001f, FLT_MAX);
    changed |= ImGui::DragFloat("Corner radius", &box.cornerRadius, 0.01f, 0.0f, FLT_MAX);
    changed |= drawMaterialEditor(box.material);
    return changed;
}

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
}

bool SceneEditorPanel::draw(Scene& scene) {
    bool changed = false;
    static char modelPath[512] = "assets/cube.obj";
    static std::string modelLoadError;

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

        if (ImGui::MenuItem("Cylinder")) {
            Cylinder cylinder;
            cylinder.position = glm::vec3(0, 1, 0);
            cylinder.material = Material(Material::DIFFUSE, glm::vec3(1.0), 0.0, 0.0, 0.0);
            scene.cylinders.push_back(cylinder);
            changed = true;
        }
        if (ImGui::MenuItem("Cone")) {
            Cone cone;
            cone.position = glm::vec3(0, 1, 0);
            cone.material = Material(Material::DIFFUSE, glm::vec3(1.0), 0.0, 0.0, 1.5);
            scene.cones.push_back(cone);
            changed = true;
        }
        if (ImGui::MenuItem("Capsule")) {
            Capsule capsule;
            capsule.position = glm::vec3(0, 1, 0);
            capsule.material = Material(Material::DIFFUSE, glm::vec3(1.0), 0.0, 0.0, 1.5);
            scene.capsules.push_back(capsule);
            changed = true;
        }
        if (ImGui::MenuItem("Torus")) {
            Torus torus;
            torus.position = glm::vec3(0, 1, 0);
            torus.material = Material(Material::METAL, glm::vec3(0.8f, 0.6f, 0.2f), 0.15f, 0.0f, 1.5f);
            scene.tori.push_back(torus);
            changed = true;
        }
        if (ImGui::MenuItem("Paraboloid")) {
            Paraboloid paraboloid;
            paraboloid.position = glm::vec3(0, 1, 0);
            paraboloid.material = Material(Material::DIFFUSE, glm::vec3(0.85f, 0.55f, 0.16f), 0.0f, 0.0f, 1.5f);
            scene.paraboloids.push_back(paraboloid);
            changed = true;
        }
        if (ImGui::MenuItem("Ellipsoid")) {
            Ellipsoid ellipsoid;
            ellipsoid.position = glm::vec3(0, 1, 0);
            ellipsoid.material = Material(Material::DIFFUSE, glm::vec3(0.25f, 0.62f, 0.85f), 0.0f, 0.0f, 1.5f);
            scene.ellipsoids.push_back(ellipsoid);
            changed = true;
        }
        if (ImGui::MenuItem("Hyperbolic paraboloid")) {
            HyperbolicParaboloid surface;
            surface.position = glm::vec3(0, 1, 0);
            surface.material = Material(Material::METAL, glm::vec3(0.75f, 0.32f, 0.15f), 0.18f, 0.0f, 1.5f);
            scene.hyperbolicParaboloids.push_back(surface);
            changed = true;
        }
        if (ImGui::MenuItem("Hyperboloid")) {
            Hyperboloid surface;
            surface.position = glm::vec3(0, 1, 0);
            surface.material = Material(Material::METAL, glm::vec3(0.25f, 0.72f, 0.48f), 0.18f, 0.0f, 1.5f);
            scene.hyperboloids.push_back(surface);
            changed = true;
        }
        if (ImGui::MenuItem("Elliptic paraboloid")) {
            EllipticParaboloid surface;
            surface.position = glm::vec3(0, 1, 0);
            surface.material = Material(Material::DIFFUSE, glm::vec3(0.84f, 0.62f, 0.18f), 0.0f, 0.0f, 1.5f);
            scene.ellipticParaboloids.push_back(surface);
            changed = true;
        }
        if (ImGui::MenuItem("Hyperboloid (two sheets)")) {
            HyperboloidTwoSheets surface;
            surface.position = glm::vec3(0, 1, 0);
            surface.material = Material(Material::METAL, glm::vec3(0.66f, 0.28f, 0.72f), 0.16f, 0.0f, 1.5f);
            scene.hyperboloidsTwoSheets.push_back(surface);
            changed = true;
        }
        if (ImGui::MenuItem("Disk")) {
            Disk disk;
            disk.position = glm::vec3(0, 1, 0);
            disk.material = Material(Material::DIFFUSE, glm::vec3(0.72f), 0.0f, 0.0f, 1.5f);
            scene.disks.push_back(disk);
            changed = true;
        }
        if (ImGui::MenuItem("Rectangle")) {
            Rectangle rectangle;
            rectangle.position = glm::vec3(0, 1, 0);
            rectangle.material = Material(Material::DIFFUSE, glm::vec3(0.72f), 0.0f, 0.0f, 1.5f);
            scene.rectangles.push_back(rectangle);
            changed = true;
        }
        if (ImGui::MenuItem("Prism")) {
            Prism prism;
            prism.position = glm::vec3(0, 1, 0);
            prism.material = Material(Material::DIFFUSE, glm::vec3(0.68f, 0.42f, 0.2f), 0.0f, 0.0f, 1.5f);
            scene.prisms.push_back(prism);
            changed = true;
        }
        if (ImGui::MenuItem("Pyramid")) {
            Pyramid pyramid;
            pyramid.position = glm::vec3(0, 1, 0);
            pyramid.material = Material(Material::DIFFUSE, glm::vec3(0.72f, 0.32f, 0.18f), 0.0f, 0.0f, 1.5f);
            scene.pyramids.push_back(pyramid);
            changed = true;
        }
        if (ImGui::MenuItem("Cone frustum")) {
            ConeFrustum frustum;
            frustum.position = glm::vec3(0, 1, 0);
            frustum.material = Material(Material::DIFFUSE, glm::vec3(0.78f, 0.46f, 0.18f), 0.0f, 0.0f, 1.5f);
            scene.coneFrustums.push_back(frustum);
            changed = true;
        }
        if (ImGui::MenuItem("Truncated prism")) {
            TruncatedPrism prism;
            prism.position = glm::vec3(0, 1, 0);
            prism.material = Material(Material::DIFFUSE, glm::vec3(0.20f, 0.64f, 0.72f), 0.0f, 0.0f, 1.5f);
            scene.truncatedPrisms.push_back(prism);
            changed = true;
        }
        if (ImGui::MenuItem("Rounded box")) {
            RoundedBox box;
            box.position = glm::vec3(0, 1, 0);
            box.material = Material(Material::DIFFUSE, glm::vec3(0.3f, 0.65f, 0.8f), 0.0f, 0.0f, 1.5f);
            scene.roundedBoxes.push_back(box);
            changed = true;
        }

        if (ImGui::MenuItem("Plane")) {
            Plane plane;
            plane.point = glm::vec3(0.0f);
            plane.normal = glm::vec3(0.0f, 1.0f, 0.0f);
            plane.material = Material(Material::DIFFUSE, glm::vec3(0.8f), 0.0f, 0.0f, 0.0f);
            scene.planes.push_back(plane);
            changed = true;
        }

        ImGui::EndPopup();
    }

    if (ImGui::CollapsingHeader("Spheres")) {
        for (size_t i = 0; i < scene.spheres.size();) {
            ImGui::PushID("Sphere");
            ImGui::PushID(i);
            if (ImGui::Selectable(("Sphere " + std::to_string(i)).c_str()))
                ImGui::OpenPopup("EditObject");

            bool remove = false;
            if (ImGui::BeginPopup("EditObject")) {
                changed |= drawSphereEditor(scene.spheres[i]);
                remove = ImGui::Button("Remove");
                ImGui::EndPopup();
            }
            ImGui::PopID();
            ImGui::PopID();
            if (remove) {
                scene.spheres.erase(scene.spheres.begin() + i);
                changed = true;
            } else {
                ++i;
            }
        }
    }

    if (ImGui::CollapsingHeader("Boxes")) {
        for (size_t i = 0; i < scene.boxes.size();) {
            ImGui::PushID("Box");
            ImGui::PushID(i);
            if (ImGui::Selectable(("Box " + std::to_string(i)).c_str()))
                ImGui::OpenPopup("EditObject");

            bool remove = false;
            if (ImGui::BeginPopup("EditObject")) {
                changed |= drawBoxEditor(scene.boxes[i]);
                remove = ImGui::Button("Remove");
                ImGui::EndPopup();
            }
            ImGui::PopID();
            ImGui::PopID();
            if (remove) {
                scene.boxes.erase(scene.boxes.begin() + i);
                changed = true;
            } else {
                ++i;
            }
        }
    }

    if (ImGui::CollapsingHeader("Planes")) {
        for (size_t i = 0; i < scene.planes.size(); ++i) {
            ImGui::PushID("Plane");
            ImGui::PushID(static_cast<int>(i));
            if (ImGui::Selectable(("Plane " + std::to_string(i)).c_str()))
                ImGui::OpenPopup("EditObject");
            if (ImGui::BeginPopup("EditObject")) {
                changed |= drawPlaneEditor(scene.planes[i]);
                const bool remove = ImGui::Button("Remove");
                ImGui::EndPopup();
                if (remove) {
                scene.planes.erase(scene.planes.begin() + i);
                changed = true;
                ImGui::PopID();
                ImGui::PopID();
                break;
                }
            }
            ImGui::PopID();
            ImGui::PopID();
        }
    }

    if (ImGui::CollapsingHeader("Cylinders")) {
        for (size_t i = 0; i < scene.cylinders.size();) {
            ImGui::PushID("Cylinder");
            ImGui::PushID(static_cast<int>(i));
            if (ImGui::Selectable(("Cylinder " + std::to_string(i)).c_str()))
                ImGui::OpenPopup("EditObject");
            bool remove = false;
            if (ImGui::BeginPopup("EditObject")) {
                changed |= drawCylinderEditor(scene.cylinders[i]);
                remove = ImGui::Button("Remove");
                ImGui::EndPopup();
            }
            ImGui::PopID();
            ImGui::PopID();
            if (remove) {
                scene.cylinders.erase(scene.cylinders.begin() + i);
                changed = true;
            } else ++i;
        }
    }

    if (ImGui::CollapsingHeader("Cones")) {
        for (size_t i = 0; i < scene.cones.size();) {
            ImGui::PushID("Cone"); ImGui::PushID(static_cast<int>(i));
            if (ImGui::Selectable(("Cone " + std::to_string(i)).c_str())) ImGui::OpenPopup("EditObject");
            bool remove = false;
            if (ImGui::BeginPopup("EditObject")) {
                changed |= drawConeEditor(scene.cones[i]); remove = ImGui::Button("Remove"); ImGui::EndPopup();
            }
            ImGui::PopID(); ImGui::PopID();
            if (remove) { scene.cones.erase(scene.cones.begin() + i); changed = true; } else ++i;
        }
    }
    if (ImGui::CollapsingHeader("Capsules")) {
        for (size_t i = 0; i < scene.capsules.size();) {
            ImGui::PushID("Capsule"); ImGui::PushID(static_cast<int>(i));
            if (ImGui::Selectable(("Capsule " + std::to_string(i)).c_str())) ImGui::OpenPopup("EditObject");
            bool remove = false;
            if (ImGui::BeginPopup("EditObject")) {
                changed |= drawCapsuleEditor(scene.capsules[i]); remove = ImGui::Button("Remove"); ImGui::EndPopup();
            }
            ImGui::PopID(); ImGui::PopID();
            if (remove) { scene.capsules.erase(scene.capsules.begin() + i); changed = true; } else ++i;
        }
    }
    if (ImGui::CollapsingHeader("Tori")) {
        for (size_t i = 0; i < scene.tori.size();) {
            ImGui::PushID("Torus"); ImGui::PushID(static_cast<int>(i));
            if (ImGui::Selectable(("Torus " + std::to_string(i)).c_str())) ImGui::OpenPopup("EditObject");
            bool remove = false;
            if (ImGui::BeginPopup("EditObject")) {
                changed |= drawTorusEditor(scene.tori[i]); remove = ImGui::Button("Remove"); ImGui::EndPopup();
            }
            ImGui::PopID(); ImGui::PopID();
            if (remove) { scene.tori.erase(scene.tori.begin() + i); changed = true; } else ++i;
        }
    }
    if (ImGui::CollapsingHeader("Paraboloids")) {
        for (size_t i = 0; i < scene.paraboloids.size();) {
            ImGui::PushID("Paraboloid"); ImGui::PushID(static_cast<int>(i));
            if (ImGui::Selectable(("Paraboloid " + std::to_string(i)).c_str())) ImGui::OpenPopup("EditObject");
            bool remove = false;
            if (ImGui::BeginPopup("EditObject")) {
                changed |= drawParaboloidEditor(scene.paraboloids[i]); remove = ImGui::Button("Remove"); ImGui::EndPopup();
            }
            ImGui::PopID(); ImGui::PopID();
            if (remove) { scene.paraboloids.erase(scene.paraboloids.begin() + i); changed = true; } else ++i;
        }
    }
    if (ImGui::CollapsingHeader("Ellipsoids")) {
        for (size_t i = 0; i < scene.ellipsoids.size();) {
            ImGui::PushID("Ellipsoid"); ImGui::PushID(static_cast<int>(i));
            if (ImGui::Selectable(("Ellipsoid " + std::to_string(i)).c_str())) ImGui::OpenPopup("EditObject");
            bool remove = false;
            if (ImGui::BeginPopup("EditObject")) {
                changed |= drawEllipsoidEditor(scene.ellipsoids[i]); remove = ImGui::Button("Remove"); ImGui::EndPopup();
            }
            ImGui::PopID(); ImGui::PopID();
            if (remove) { scene.ellipsoids.erase(scene.ellipsoids.begin() + i); changed = true; } else ++i;
        }
    }
    if (ImGui::CollapsingHeader("Hyperbolic paraboloids")) {
        for (size_t i = 0; i < scene.hyperbolicParaboloids.size();) {
            ImGui::PushID("HyperbolicParaboloid"); ImGui::PushID(static_cast<int>(i));
            if (ImGui::Selectable(("Hyperbolic paraboloid " + std::to_string(i)).c_str())) ImGui::OpenPopup("EditObject");
            bool remove = false;
            if (ImGui::BeginPopup("EditObject")) {
                changed |= drawHyperbolicParaboloidEditor(scene.hyperbolicParaboloids[i]); remove = ImGui::Button("Remove"); ImGui::EndPopup();
            }
            ImGui::PopID(); ImGui::PopID();
            if (remove) { scene.hyperbolicParaboloids.erase(scene.hyperbolicParaboloids.begin() + i); changed = true; } else ++i;
        }
    }
    if (ImGui::CollapsingHeader("Hyperboloids")) {
        for (size_t i = 0; i < scene.hyperboloids.size();) {
            ImGui::PushID("Hyperboloid"); ImGui::PushID(static_cast<int>(i));
            if (ImGui::Selectable(("Hyperboloid " + std::to_string(i)).c_str())) ImGui::OpenPopup("EditObject");
            bool remove = false;
            if (ImGui::BeginPopup("EditObject")) {
                changed |= drawHyperboloidEditor(scene.hyperboloids[i]); remove = ImGui::Button("Remove"); ImGui::EndPopup();
            }
            ImGui::PopID(); ImGui::PopID();
            if (remove) { scene.hyperboloids.erase(scene.hyperboloids.begin() + i); changed = true; } else ++i;
        }
    }
    if (ImGui::CollapsingHeader("Elliptic paraboloids")) {
        for (size_t i = 0; i < scene.ellipticParaboloids.size();) {
            ImGui::PushID("EllipticParaboloid"); ImGui::PushID(static_cast<int>(i));
            if (ImGui::Selectable(("Elliptic paraboloid " + std::to_string(i)).c_str())) ImGui::OpenPopup("EditObject");
            bool remove = false;
            if (ImGui::BeginPopup("EditObject")) {
                changed |= drawEllipticParaboloidEditor(scene.ellipticParaboloids[i]); remove = ImGui::Button("Remove"); ImGui::EndPopup();
            }
            ImGui::PopID(); ImGui::PopID();
            if (remove) { scene.ellipticParaboloids.erase(scene.ellipticParaboloids.begin() + i); changed = true; } else ++i;
        }
    }
    if (ImGui::CollapsingHeader("Hyperboloids (two sheets)")) {
        for (size_t i = 0; i < scene.hyperboloidsTwoSheets.size();) {
            ImGui::PushID("HyperboloidTwoSheets"); ImGui::PushID(static_cast<int>(i));
            if (ImGui::Selectable(("Hyperboloid (two sheets) " + std::to_string(i)).c_str())) ImGui::OpenPopup("EditObject");
            bool remove = false;
            if (ImGui::BeginPopup("EditObject")) {
                changed |= drawTwoSheetHyperboloidEditor(scene.hyperboloidsTwoSheets[i]); remove = ImGui::Button("Remove"); ImGui::EndPopup();
            }
            ImGui::PopID(); ImGui::PopID();
            if (remove) { scene.hyperboloidsTwoSheets.erase(scene.hyperboloidsTwoSheets.begin() + i); changed = true; } else ++i;
        }
    }
    if (ImGui::CollapsingHeader("Disks")) {
        for (size_t i = 0; i < scene.disks.size();) {
            ImGui::PushID("Disk"); ImGui::PushID(static_cast<int>(i));
            if (ImGui::Selectable(("Disk " + std::to_string(i)).c_str())) ImGui::OpenPopup("EditObject");
            bool remove = false;
            if (ImGui::BeginPopup("EditObject")) {
                changed |= drawDiskEditor(scene.disks[i]); remove = ImGui::Button("Remove"); ImGui::EndPopup();
            }
            ImGui::PopID(); ImGui::PopID();
            if (remove) { scene.disks.erase(scene.disks.begin() + i); changed = true; } else ++i;
        }
    }
    if (ImGui::CollapsingHeader("Rectangles")) {
        for (size_t i = 0; i < scene.rectangles.size();) {
            ImGui::PushID("Rectangle"); ImGui::PushID(static_cast<int>(i));
            if (ImGui::Selectable(("Rectangle " + std::to_string(i)).c_str())) ImGui::OpenPopup("EditObject");
            bool remove = false;
            if (ImGui::BeginPopup("EditObject")) {
                changed |= drawRectangleEditor(scene.rectangles[i]); remove = ImGui::Button("Remove"); ImGui::EndPopup();
            }
            ImGui::PopID(); ImGui::PopID();
            if (remove) { scene.rectangles.erase(scene.rectangles.begin() + i); changed = true; } else ++i;
        }
    }
    if (ImGui::CollapsingHeader("Prisms")) {
        for (size_t i = 0; i < scene.prisms.size();) {
            ImGui::PushID("Prism"); ImGui::PushID(static_cast<int>(i));
            if (ImGui::Selectable(("Prism " + std::to_string(i)).c_str())) ImGui::OpenPopup("EditObject");
            bool remove = false;
            if (ImGui::BeginPopup("EditObject")) { changed |= drawPrismEditor(scene.prisms[i]); remove = ImGui::Button("Remove"); ImGui::EndPopup(); }
            ImGui::PopID(); ImGui::PopID();
            if (remove) { scene.prisms.erase(scene.prisms.begin() + i); changed = true; } else ++i;
        }
    }
    if (ImGui::CollapsingHeader("Pyramids")) {
        for (size_t i = 0; i < scene.pyramids.size();) {
            ImGui::PushID("Pyramid"); ImGui::PushID(static_cast<int>(i));
            if (ImGui::Selectable(("Pyramid " + std::to_string(i)).c_str())) ImGui::OpenPopup("EditObject");
            bool remove = false;
            if (ImGui::BeginPopup("EditObject")) { changed |= drawPyramidEditor(scene.pyramids[i]); remove = ImGui::Button("Remove"); ImGui::EndPopup(); }
            ImGui::PopID(); ImGui::PopID();
            if (remove) { scene.pyramids.erase(scene.pyramids.begin() + i); changed = true; } else ++i;
        }
    }
    if (ImGui::CollapsingHeader("Cone frustums")) {
        for (size_t i = 0; i < scene.coneFrustums.size();) {
            ImGui::PushID("ConeFrustum"); ImGui::PushID(static_cast<int>(i));
            if (ImGui::Selectable(("Cone frustum " + std::to_string(i)).c_str())) ImGui::OpenPopup("EditObject");
            bool remove = false;
            if (ImGui::BeginPopup("EditObject")) { changed |= drawConeFrustumEditor(scene.coneFrustums[i]); remove = ImGui::Button("Remove"); ImGui::EndPopup(); }
            ImGui::PopID(); ImGui::PopID();
            if (remove) { scene.coneFrustums.erase(scene.coneFrustums.begin() + i); changed = true; } else ++i;
        }
    }
    if (ImGui::CollapsingHeader("Truncated prisms")) {
        for (size_t i = 0; i < scene.truncatedPrisms.size();) {
            ImGui::PushID("TruncatedPrism"); ImGui::PushID(static_cast<int>(i));
            if (ImGui::Selectable(("Truncated prism " + std::to_string(i)).c_str())) ImGui::OpenPopup("EditObject");
            bool remove = false;
            if (ImGui::BeginPopup("EditObject")) { changed |= drawTruncatedPrismEditor(scene.truncatedPrisms[i]); remove = ImGui::Button("Remove"); ImGui::EndPopup(); }
            ImGui::PopID(); ImGui::PopID();
            if (remove) { scene.truncatedPrisms.erase(scene.truncatedPrisms.begin() + i); changed = true; } else ++i;
        }
    }
    if (ImGui::CollapsingHeader("Rounded boxes")) {
        for (size_t i = 0; i < scene.roundedBoxes.size();) {
            ImGui::PushID("RoundedBox"); ImGui::PushID(static_cast<int>(i));
            if (ImGui::Selectable(("Rounded box " + std::to_string(i)).c_str())) ImGui::OpenPopup("EditObject");
            bool remove = false;
            if (ImGui::BeginPopup("EditObject")) { changed |= drawRoundedBoxEditor(scene.roundedBoxes[i]); remove = ImGui::Button("Remove"); ImGui::EndPopup(); }
            ImGui::PopID(); ImGui::PopID();
            if (remove) { scene.roundedBoxes.erase(scene.roundedBoxes.begin() + i); changed = true; } else ++i;
        }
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
        for (size_t i = 0; i < scene.models.size(); ++i) {
            ImGui::PushID("Model");
            ImGui::PushID(static_cast<int>(i));
            if (ImGui::Selectable(("Model " + std::to_string(i)).c_str()))
                ImGui::OpenPopup("EditObject");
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
                const bool remove = ImGui::Button("Remove");
                ImGui::EndPopup();
                if (remove) {
                    scene.models.erase(scene.models.begin() + i);
                    scene.buildTriangles();
                    changed = true;
                    ImGui::PopID();
                    ImGui::PopID();
                    break;
                }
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
