#include "scene/Scene.h"
#include "scene/model/ModelLoader.h"
#include <glm/gtc/matrix_transform.hpp>
#include <random>


Scene randomScene(int seed) {
    Scene scene;

    std::mt19937 rng(seed);

    auto randomFloat = [&](float min, float max)
    {
        std::uniform_real_distribution<float> dist(min, max);
        return dist(rng);
    };

    auto randomVec3 = [&](float min, float max)
    {
        return glm::vec3(
            randomFloat(min, max),
            randomFloat(min, max),
            randomFloat(min, max)
        );
    };


    for (int i = -6; i < 6; i++) {
        for (int j = -6; j < 6; j++) {

            glm::vec3 position = randomVec3(-50.0, 50.0);
            position.y = randomFloat(0.0, 50.0);

            float radius = randomFloat(1.0, 3.0);

            float materialChance = randomFloat(0.0, 1.0);
            int materialType;
            if (materialChance > 0.5)
                materialType = Material::METAL;
            else
                materialType = Material::DIFFUSE;

            glm::vec3 albedo = randomVec3(0.5, 1.0);

            float emission = randomFloat(0.0, 1.0);
            if (emission < 2)
                emission = 0.0;
            Material material = Material(materialType, albedo, 0.1, emission, 0.0);

            Sphere randomSphere = Sphere(position, radius, material);

            scene.spheres.emplace_back(randomSphere);
        }
    }

    for (int i = -3; i < 3; i++) {
        for (int j = -3; j < 3; j++) {

            glm::vec3 position = randomVec3(-50.0, 50.0);
            position.y = randomFloat(0.0, 50.0);

            float materialChance = randomFloat(0.0, 1.0);
            int materialType;
            if (materialChance > 0.5)
                materialType = Material::METAL;
            else
                materialType = Material::DIFFUSE;

            glm::vec3 albedo = randomVec3(0.5, 1.0);
            glm::vec3 size = glm::vec3(randomFloat(1.0, 3.0));

            float emission = randomFloat(0.0, 1.0);
            if (emission < 2)
                emission = 0.0;
            Material material = Material(materialType, albedo, 0.1, emission, 0.0);

            Box randomBox = Box(position, size, material);

            scene.boxes.emplace_back(randomBox);
        }
    }


    glm::vec3 position = glm::vec3(30.0, 4.0, 0.0);
    float radius = 5.0;
    glm::vec3 albedo = glm::vec3(1.0, 0.0, 0.0);
    Material material = Material(Material::DIFFUSE, albedo, 0.0, 5.0, 0.0);
    scene.spheres.emplace_back(position, radius, material);

    return scene;
}

Scene floatingGridScene(int seed) {
    Scene scene;
    std::mt19937 rng(seed);

    auto randomFloat = [&](float min, float max) {
        return std::uniform_real_distribution<float>(min, max)(rng);
    };
    auto randomColor = [&]() {
        return glm::vec3(randomFloat(0.25f, 1.0f), randomFloat(0.25f, 1.0f), randomFloat(0.25f, 1.0f));
    };

    constexpr int columns = 10;
    constexpr int rows = 10;
    constexpr int layers = 10;
    constexpr float spacing = 2.0f;
    for (int layer = 0; layer < layers; ++layer) {
        for (int row = 0; row < rows; ++row) {
            for (int column = 0; column < columns; ++column) {
                const glm::vec3 position(
                    (column - (columns - 1) * 0.5f) * spacing,
                    0.6f + layer * spacing,
                    (row - (rows - 1) * 0.5f) * spacing
                );
                constexpr float size = 0.6f;
                const float materialRoll = randomFloat(0.0f, 1.0f);
                const bool emissive = materialRoll < 0.05f;
                const bool dielectric = materialRoll >= 0.05f && materialRoll < 0.20f;
                const int materialType = emissive ? Material::DIFFUSE
                    : dielectric ? Material::DIELECTRIC : Material::METAL;
                const Material material(
                    materialType,
                    randomColor(),
                    materialType == Material::METAL ? 0.2f : 0.0f,
                    emissive ? 5.0f : 0.0f,
                    1.5f
                );

                if (randomFloat(0.0f, 1.0f) < 0.5f) {
                    scene.spheres.emplace_back(position, size, material);
                } else {
                    const float side = size * 2.0f;
                    scene.boxes.emplace_back(position, glm::vec3(side), material);
                }
            }
        }
    }

    scene.planes.emplace_back();
    scene.planes.back().point = glm::vec3(0.0f);
    scene.planes.back().normal = glm::vec3(0.0f, 1.0f, 0.0f);
    scene.planes.back().material = Material(Material::DIFFUSE, glm::vec3(0.45f), 0.0f, 0.0f, 0.0f);
    return scene;
}

Scene cornell() {
    Scene scene;

    Box light = Box(glm::vec3(0.0, 10.0, 0.0), glm::vec3(1.0, 0.01, 1.0), Material(Material::DIFFUSE, glm::vec3(1.0), 0.0, 100.0, 0.0));
    scene.boxes.push_back(light);

    Plane floor = Plane(glm::vec3(0.0), glm::vec3(0.0, 1.0, 0.0), Material(Material::DIFFUSE, glm::vec3(1.0), 0.0, 0.0, 0.0));
    scene.planes.push_back(floor);
    Plane ceiling = Plane(glm::vec3(0.0, 10.0, 0.0), glm::vec3(0.0, -1.0, 0.0), Material(Material::DIFFUSE, glm::vec3(1.0), 0.0, 0.0, 0.0));
    scene.planes.push_back(ceiling);
    Plane back = Plane(glm::vec3(10.0, 1.0, 0.0), glm::vec3(-1.0, 0.0, 0.0), Material(Material::DIFFUSE, glm::vec3(1.0), 0.0, 0.0, 0.0));
    scene.planes.push_back(back);
    Plane left = Plane(glm::vec3(0.0, 1.0, -5.0), glm::vec3(0.0, 0.0, 1.0), Material(Material::DIFFUSE, glm::vec3(1.0, 0.0, 0.0), 0.0, 0.0, 0.0));
    scene.planes.push_back(left);
    Plane right = Plane(glm::vec3(0.0, 1.0, 5.0), glm::vec3(0.0, 0.0, -1.0), Material(Material::DIFFUSE, glm::vec3(0.0, 1.0, 0.0), 0.0, 0.0, 0.0));
    scene.planes.push_back(right);
    Plane front = Plane(glm::vec3(-20.0, 0.0, 0.0), glm::vec3(1.0, 0.0, 0.0), Material(Material::DIFFUSE, glm::vec3(0.0), 0.0, 0.0, 0.0));
    scene.planes.push_back(front);

    /*
    Sphere metal = Sphere(glm::vec3(3.0, 2.0, 2.0), 2.0, Material(Material::METAL, glm::vec3(1.0), 0.1, 0.0, 0.0));
    scene.spheres.push_back(metal);
    Sphere diffuse = Sphere(glm::vec3(2.0, 1.0, -2.0), 1.0, Material(Material::DIFFUSE, glm::vec3(1.0, 1.0, 0.0), 0.0, 0.0, 0.0));
    scene.spheres.push_back(diffuse);
    Box box = Box(glm::vec3(6.0, 3.0, -2.0), glm::vec3(3.0, 7.0, 3.0), Material(Material::DIELECTRIC, glm::vec3(0.0, 0.0, 1.0), 0.0, 0.0, 1.5));
    scene.boxes.push_back(box);
    */

    return scene;
}

Scene dragonScene() {
    Scene scene;
    scene.planes.emplace_back(glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f),
        Material(Material::DIFFUSE, glm::vec3(0.65f), 0.0f, 0.0f, 0.0f));
    return scene;
}

Scene sponzaScene() {
    Scene scene;

    Model sponza = ModelLoader::load("assets/sponza.obj");
    sponza.material = Material(Material::DIFFUSE, glm::vec3(0.78f, 0.72f, 0.62f), 0.0f, 0.0f, 1.5f);
    sponza.overrideMeshMaterials = true;

    // The source mesh is roughly 3,700 units long. Center it and scale it to
    // a human-sized atrium so camera movement and light values stay practical.
    constexpr float scale = 0.005f;
    const glm::vec3 sourceCenter(-60.5189f, 651.4953f, -38.6903f);
    sponza.transform = glm::scale(glm::mat4(1.0f), glm::vec3(scale))
        * glm::translate(glm::mat4(1.0f), -sourceCenter);
    scene.models.push_back(std::move(sponza));

    // Broad overhead emitters keep the long interior readable in the path tracer.
    const Material warmLight(Material::DIFFUSE, glm::vec3(1.0f, 0.82f, 0.62f), 0.0f, 18.0f, 1.5f);
    scene.boxes.push_back(Box{glm::vec3(-3.5f, 7.0f, 0.0f), glm::vec3(3.0f, 0.08f, 2.0f), warmLight});
    scene.boxes.push_back(Box{glm::vec3(3.5f, 7.0f, 0.0f), glm::vec3(3.0f, 0.08f, 2.0f), warmLight});

    scene.skyColor = glm::vec3(0.22f, 0.34f, 0.52f);
    scene.skyHorizon = glm::vec3(0.72f, 0.78f, 0.84f);
    scene.skyIntensity = 0.35f;

    scene.camera.position = glm::vec3(-7.0f, 2.2f, 0.0f);
    scene.camera.yaw = 0.0f;
    scene.camera.pitch = -2.0f;
    scene.camera.updateVectors();
    scene.camera.speed = 5.0f;

    scene.buildTriangles();
    return scene;
}

Scene primitiveShowcase() {
    Scene scene;
    const Material ivory(Material::DIFFUSE, glm::vec3(0.82f, 0.78f, 0.68f), 0.0f, 0.0f, 1.5f);
    const Material red(Material::DIFFUSE, glm::vec3(0.78f, 0.12f, 0.08f), 0.0f, 0.0f, 1.5f);
    const Material blueMetal(Material::METAL, glm::vec3(0.12f, 0.36f, 0.82f), 0.12f, 0.0f, 1.5f);
    const Material gold(Material::METAL, glm::vec3(0.92f, 0.55f, 0.12f), 0.22f, 0.0f, 1.5f);

    Plane floor;
    floor.point = glm::vec3(0.0f, 0.0f, 0.0f);
    floor.normal = glm::vec3(0.0f, 1.0f, 0.0f);
    floor.material = Material(Material::DIFFUSE, glm::vec3(0.88f), 0.0f, 0.0f, 1.5f);
    floor.checkerEnabled = true;
    floor.checkerScale = 1.25f;
    floor.checkerMaterial = Material(Material::DIFFUSE, glm::vec3(0.16f, 0.19f, 0.24f), 0.0f, 0.0f, 1.5f);
    scene.planes.push_back(floor);

    scene.spheres.emplace_back(glm::vec3(-3.0f, 1.1f, 0.0f), 1.1f, red);
    scene.spheres.emplace_back(glm::vec3(0.0f, 1.05f, -0.25f), 1.05f, blueMetal);
    scene.boxes.emplace_back(glm::vec3(3.0f, 0.95f, 0.0f), glm::vec3(1.8f, 1.9f, 1.8f), ivory);
    scene.cylinders.emplace_back();
    scene.cylinders.back().position = glm::vec3(0.0f, 1.2f, -3.3f);
    scene.cylinders.back().radius = 0.75f;
    scene.cylinders.back().height = 2.4f;
    scene.cylinders.back().material = gold;

    scene.cones.emplace_back();
    scene.cones.back().position = glm::vec3(4.9f, 1.4f, -3.1f);
    scene.cones.back().radius = 0.9f;
    scene.cones.back().height = 2.8f;
    scene.cones.back().material = Material(Material::DIFFUSE, glm::vec3(0.72f, 0.20f, 0.72f), 0.0f, 0.0f, 1.5f);

    scene.capsules.emplace_back();
    scene.capsules.back().position = glm::vec3(-5.2f, 1.4f, -3.1f);
    scene.capsules.back().radius = 0.65f;
    scene.capsules.back().height = 2.8f;
    scene.capsules.back().material = Material(Material::METAL, glm::vec3(0.12f, 0.68f, 0.72f), 0.18f, 0.0f, 1.5f);

    scene.tori.emplace_back();
    scene.tori.back().position = glm::vec3(0.0f, 1.1f, -5.7f);
    scene.tori.back().majorRadius = 1.0f;
    scene.tori.back().minorRadius = 0.32f;
    scene.tori.back().material = Material(Material::METAL, glm::vec3(0.82f, 0.48f, 0.12f), 0.12f, 0.0f, 1.5f);

    scene.paraboloids.emplace_back();
    scene.paraboloids.back().position = glm::vec3(4.2f, 1.0f, -5.7f);
    scene.paraboloids.back().baseRadius = 0.85f;
    scene.paraboloids.back().height = 2.0f;
    scene.paraboloids.back().material = Material(Material::DIFFUSE, glm::vec3(0.86f, 0.52f, 0.16f), 0.0f, 0.0f, 1.5f);

    scene.ellipsoids.emplace_back();
    scene.ellipsoids.back().position = glm::vec3(-4.2f, 1.0f, -5.7f);
    scene.ellipsoids.back().radii = glm::vec3(1.0f, 0.7f, 0.55f);
    scene.ellipsoids.back().material = Material(Material::METAL, glm::vec3(0.24f, 0.58f, 0.82f), 0.16f, 0.0f, 1.5f);

    scene.hyperbolicParaboloids.emplace_back();
    scene.hyperbolicParaboloids.back().position = glm::vec3(-2.0f, 3.0f, -8.0f);
    scene.hyperbolicParaboloids.back().footprint = glm::vec2(0.9f, 0.9f);
    scene.hyperbolicParaboloids.back().height = 0.9f;
    scene.hyperbolicParaboloids.back().material = Material(Material::METAL, glm::vec3(0.78f, 0.32f, 0.16f), 0.14f, 0.0f, 1.5f);

    scene.hyperboloids.emplace_back();
    scene.hyperboloids.back().position = glm::vec3(2.0f, 2.0f, -8.0f);
    scene.hyperboloids.back().radii = glm::vec2(0.65f, 0.65f);
    scene.hyperboloids.back().verticalRadius = 0.8f;
    scene.hyperboloids.back().halfHeight = 1.1f;
    scene.hyperboloids.back().material = Material(Material::METAL, glm::vec3(0.22f, 0.68f, 0.48f), 0.13f, 0.0f, 1.5f);

    scene.ellipticParaboloids.emplace_back();
    scene.ellipticParaboloids.back().position = glm::vec3(-4.2f, 1.2f, -11.0f);
    scene.ellipticParaboloids.back().radii = glm::vec2(0.85f, 0.55f);
    scene.ellipticParaboloids.back().height = 1.5f;
    scene.ellipticParaboloids.back().material = Material(Material::DIFFUSE, glm::vec3(0.88f, 0.60f, 0.15f), 0.0f, 0.0f, 1.5f);

    scene.hyperboloidsTwoSheets.emplace_back();
    scene.hyperboloidsTwoSheets.back().position = glm::vec3(4.2f, 2.2f, -11.0f);
    scene.hyperboloidsTwoSheets.back().radii = glm::vec2(0.55f, 0.75f);
    scene.hyperboloidsTwoSheets.back().verticalRadius = 0.7f;
    scene.hyperboloidsTwoSheets.back().halfHeight = 1.45f;
    scene.hyperboloidsTwoSheets.back().material = Material(Material::METAL, glm::vec3(0.66f, 0.28f, 0.72f), 0.15f, 0.0f, 1.5f);

    scene.disks.emplace_back();
    scene.disks.back().position = glm::vec3(-5.0f, 3.7f, -6.2f);
    scene.disks.back().normal = glm::vec3(0.0f, 0.0f, 1.0f);
    scene.disks.back().radius = 0.8f;
    scene.disks.back().material = Material(Material::METAL, glm::vec3(0.78f, 0.20f, 0.14f), 0.15f, 0.0f, 1.5f);

    scene.rectangles.emplace_back();
    scene.rectangles.back().position = glm::vec3(5.0f, 3.7f, -6.2f);
    scene.rectangles.back().normal = glm::vec3(0.0f, 0.0f, 1.0f);
    scene.rectangles.back().halfSize = glm::vec2(0.95f, 0.65f);
    scene.rectangles.back().material = Material(Material::METAL, glm::vec3(0.16f, 0.42f, 0.82f), 0.12f, 0.0f, 1.5f);

    scene.prisms.emplace_back();
    scene.prisms.back().position = glm::vec3(-2.2f, 1.0f, -13.0f);
    scene.prisms.back().radius = 0.8f;
    scene.prisms.back().height = 2.0f;
    scene.prisms.back().sides = 6;
    scene.prisms.back().material = Material(Material::METAL, glm::vec3(0.18f, 0.66f, 0.72f), 0.16f, 0.0f, 1.5f);

    scene.pyramids.emplace_back();
    scene.pyramids.back().position = glm::vec3(2.2f, 1.0f, -13.0f);
    scene.pyramids.back().radius = 0.9f;
    scene.pyramids.back().height = 2.0f;
    scene.pyramids.back().sides = 4;
    scene.pyramids.back().material = Material(Material::DIFFUSE, glm::vec3(0.78f, 0.52f, 0.16f), 0.0f, 0.0f, 1.5f);

    scene.coneFrustums.emplace_back();
    scene.coneFrustums.back().position = glm::vec3(-5.0f, 1.0f, -14.5f);
    scene.coneFrustums.back().bottomRadius = 0.9f;
    scene.coneFrustums.back().topRadius = 0.45f;
    scene.coneFrustums.back().height = 2.0f;
    scene.coneFrustums.back().material = Material(Material::METAL, glm::vec3(0.74f, 0.28f, 0.16f), 0.16f, 0.0f, 1.5f);

    scene.truncatedPrisms.emplace_back();
    scene.truncatedPrisms.back().position = glm::vec3(5.0f, 1.0f, -14.5f);
    scene.truncatedPrisms.back().bottomRadius = 0.9f;
    scene.truncatedPrisms.back().topRadius = 0.55f;
    scene.truncatedPrisms.back().height = 2.0f;
    scene.truncatedPrisms.back().sides = 5;
    scene.truncatedPrisms.back().material = Material(Material::METAL, glm::vec3(0.18f, 0.58f, 0.76f), 0.14f, 0.0f, 1.5f);

    scene.roundedBoxes.emplace_back();
    scene.roundedBoxes.back().position = glm::vec3(0.0f, 0.9f, -16.5f);
    scene.roundedBoxes.back().size = glm::vec3(1.6f, 1.6f, 1.6f);
    scene.roundedBoxes.back().cornerRadius = 0.28f;
    scene.roundedBoxes.back().material = Material(Material::DIFFUSE, glm::vec3(0.78f, 0.24f, 0.38f), 0.0f, 0.0f, 1.5f);

    Triangle triangle;
    triangle.v0 = glm::vec3(-4.0f, 0.03f, -3.4f);
    triangle.v1 = glm::vec3(-2.2f, 0.03f, -3.4f);
    triangle.v2 = glm::vec3(-3.1f, 1.8f, -3.4f);
    const glm::vec3 faceNormal = glm::normalize(glm::cross(triangle.v1 - triangle.v0, triangle.v2 - triangle.v0));
    triangle.n0 = triangle.n1 = triangle.n2 = faceNormal;
    triangle.material = Material(Material::DIFFUSE, glm::vec3(0.18f, 0.72f, 0.32f), 0.0f, 0.0f, 1.5f);
    scene.triangles.push_back(triangle);

    scene.boxes.emplace_back(glm::vec3(0.0f, 5.5f, -1.0f), glm::vec3(2.0f, 0.08f, 1.0f),
        Material(Material::DIFFUSE, glm::vec3(1.0f, 0.88f, 0.68f), 0.0f, 20.0f, 1.5f));
    scene.camera.position = glm::vec3(0.0f, 3.2f, 11.5f);
    scene.camera.yaw = -90.0f;
    scene.camera.pitch = -11.0f;
    scene.camera.speed = 5.0f;
    scene.camera.updateVectors();
    return scene;
}

void Scene::buildTriangles() {
    triangles.clear();

    for (const Model& model : models) {
        const glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(model.transform)));
        for (const Mesh& mesh : model.meshes) {
            for (size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {

                uint32_t i0 = mesh.indices[i + 0];
                uint32_t i1 = mesh.indices[i + 1];
                uint32_t i2 = mesh.indices[i + 2];

                Triangle triangle;

                glm::vec3 p0 = mesh.vertices[i0].position;
                glm::vec3 p1 = mesh.vertices[i1].position;
                glm::vec3 p2 = mesh.vertices[i2].position;

                glm::vec3 n0 = mesh.vertices[i0].normal;
                glm::vec3 n1 = mesh.vertices[i1].normal;
                glm::vec3 n2 = mesh.vertices[i2].normal;

                triangle.v0 = glm::vec3(model.transform * glm::vec4(p0, 1.0f));
                triangle.v1 = glm::vec3(model.transform * glm::vec4(p1, 1.0f));
                triangle.v2 = glm::vec3(model.transform * glm::vec4(p2, 1.0f));

                const glm::vec3 faceNormal = glm::cross(triangle.v1 - triangle.v0, triangle.v2 - triangle.v0);
                if (glm::dot(faceNormal, faceNormal) < 1e-12f)
                    continue;
                triangle.material = model.overrideMeshMaterials ? model.material : mesh.material;

                triangle.n0 = glm::dot(n0, n0) > 1e-12f ? glm::normalize(normalMatrix * n0) : glm::normalize(faceNormal);
                triangle.n1 = glm::dot(n1, n1) > 1e-12f ? glm::normalize(normalMatrix * n1) : glm::normalize(faceNormal);
                triangle.n2 = glm::dot(n2, n2) > 1e-12f ? glm::normalize(normalMatrix * n2) : glm::normalize(faceNormal);

                triangles.push_back(triangle);
            }
        }
    }

    markDirty();
}
