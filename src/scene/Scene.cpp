#include "scene/Scene.h"
#include "scene/model/ModelLoader.h"
#include <glm/gtc/matrix_transform.hpp>
#include <random>
#include <string>

namespace {
Transform at(const glm::vec3& position) { return Transform(position); }
} // namespace

Scene randomScene(int seed) {
    Scene scene;

    std::mt19937 rng(seed);

    auto randomFloat = [&](float min, float max) {
        return std::uniform_real_distribution<float>(min, max)(rng);
    };

    auto randomVec3 = [&](float min, float max) {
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

            scene.primitives.emplace_back(Sphere{at(position), radius, material});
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

            scene.primitives.emplace_back(Box{at(position), size, material});
        }
    }


    glm::vec3 position = glm::vec3(30.0, 4.0, 0.0);
    float radius = 5.0;
    glm::vec3 albedo = glm::vec3(1.0, 0.0, 0.0);
    Material material = Material(Material::DIFFUSE, albedo, 0.0, 5.0, 0.0);
    scene.primitives.emplace_back(Sphere{at(position), radius, material});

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
                    scene.primitives.emplace_back(Sphere{at(position), size, material});
                } else {
                    const float side = size * 2.0f;
                    scene.primitives.emplace_back(Box{at(position), glm::vec3(side), material});
                }
            }
        }
    }

    scene.primitives.emplace_back(Plane{at(glm::vec3(0.0f)), glm::vec3(0.0f, 1.0f, 0.0f),
        Material(Material::DIFFUSE, glm::vec3(0.45f), 0.0f, 0.0f, 0.0f)});
    return scene;
}

Scene cornell() {
    Scene scene;

    auto addBox = [&](const glm::vec3& position, const glm::vec3& size, const Material& material) {
        scene.primitives.emplace_back(Box{at(position), size, material});
    };
    auto addPlane = [&](const glm::vec3& point, const glm::vec3& normal, const Material& material) {
        scene.primitives.emplace_back(Plane{at(point), normal, material});
    };

    addBox(glm::vec3(0.0, 10.0, 0.0), glm::vec3(1.0, 0.01, 1.0),
           Material(Material::DIFFUSE, glm::vec3(1.0), 0.0, 100.0, 0.0));

    addPlane(glm::vec3(0.0), glm::vec3(0.0, 1.0, 0.0),
             Material(Material::DIFFUSE, glm::vec3(1.0), 0.0, 0.0, 0.0)); // floor
    addPlane(glm::vec3(0.0, 10.0, 0.0), glm::vec3(0.0, -1.0, 0.0),
             Material(Material::DIFFUSE, glm::vec3(1.0), 0.0, 0.0, 0.0)); // ceiling
    addPlane(glm::vec3(10.0, 1.0, 0.0), glm::vec3(-1.0, 0.0, 0.0),
             Material(Material::DIFFUSE, glm::vec3(1.0), 0.0, 0.0, 0.0)); // back
    addPlane(glm::vec3(0.0, 1.0, -5.0), glm::vec3(0.0, 0.0, 1.0),
             Material(Material::DIFFUSE, glm::vec3(1.0, 0.0, 0.0), 0.0, 0.0, 0.0)); // left
    addPlane(glm::vec3(0.0, 1.0, 5.0), glm::vec3(0.0, 0.0, -1.0),
             Material(Material::DIFFUSE, glm::vec3(0.0, 1.0, 0.0), 0.0, 0.0, 0.0)); // right
    addPlane(glm::vec3(-20.0, 0.0, 0.0), glm::vec3(1.0, 0.0, 0.0),
             Material(Material::DIFFUSE, glm::vec3(0.0), 0.0, 0.0, 0.0)); // front

    return scene;
}

Scene dragonScene() {
    Scene scene;

    // Checker floor alternating two metals: polished light silver against
    // matte dark metal, so the roughness contrast reads in the reflections
    // (same floor as primitiveShowcase()).
    scene.primitives.emplace_back(Plane{
        at(glm::vec3(0.0f, 0.0f, 0.0f)), glm::vec3(0.0f, 1.0f, 0.0f),
        Material(Material::METAL, glm::vec3(0.82f, 0.83f, 0.86f), 0.08f, 0.0f, 1.5f),
        true, 1.5f,
        Material(Material::METAL, glm::vec3(0.32f, 0.33f, 0.36f), 0.85f, 0.0f, 1.5f)});

    Model dragon = ModelLoader::load("assets/dragon.obj");
    dragon.material = Material(Material::METAL, glm::vec3(0.914f, 0.639f, 0.533f), 0.15f, 0.0f, 1.5f);
    dragon.overrideMeshMaterials = true;
    // y = 3.02 puts the lowest source vertex (y = -60.43 at scale 0.05)
    // exactly on the floor instead of sunk into it.
    dragon.transform = glm::translate(glm::mat4(1.0f), glm::vec3(5.0f, 3.02f, 0.0f))
        * glm::scale(glm::mat4(1.0f), glm::vec3(0.05f));
    scene.models.push_back(std::move(dragon));

    // Rectangular area light floating above the dragon (world x/z bounds
    // roughly [0, 10] x [-2, 2], top at y ~6.6): a thin emissive box so it
    // is sampled as an area light, like the skylight in primitiveShowcase().
    scene.primitives.emplace_back(Box{at(glm::vec3(5.0f, 9.5f, 0.0f)), glm::vec3(7.0f, 0.08f, 4.0f),
        Material(Material::DIFFUSE, glm::vec3(1.0f, 0.88f, 0.68f), 0.0f, 20.0f, 1.5f)});

    scene.camera.position = glm::vec3(-10.0f, 5.0f, 0.0f);
    scene.camera.yaw = 0.0f;
    scene.camera.updateVectors();

    scene.buildTriangles();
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
    scene.primitives.emplace_back(Box{at(glm::vec3(-3.5f, 7.0f, 0.0f)), glm::vec3(3.0f, 0.08f, 2.0f), warmLight});
    scene.primitives.emplace_back(Box{at(glm::vec3(3.5f, 7.0f, 0.0f)), glm::vec3(3.0f, 0.08f, 2.0f), warmLight});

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

Scene sponzaDragonScene() {
    Scene scene;

    // Crytek Sponza, centered as in sponzaScene() but at 3x its scale
    // (the whole scene is scaled 3x from its original proportions, which
    // also lifts triangle determinants above the shader's EPSILON):
    // bounding-box center at the origin, so the open courtyard lands at
    // world x ~ 0, z ~ 0.06. The courtyard is an open well: the gallery
    // floor at source y ~ 509 (world y ~ -2.14) only spans the edges, and
    // the patio ground under the well is the large flat triangle at
    // world y ~ -9.81.
    Model sponza = ModelLoader::load("assets/sponza.obj");
    sponza.material = Material(Material::DIFFUSE, glm::vec3(1.0f), 0.0f, 0.0f, 1.5f);
    sponza.overrideMeshMaterials = true;
    constexpr float sponzaScale = 0.015f;
    const glm::vec3 sourceCenter(-60.5189f, 651.4953f, -38.6903f);
    sponza.transform = glm::scale(glm::mat4(1.0f), glm::vec3(sponzaScale))
        * glm::translate(glm::mat4(1.0f), -sourceCenter);
    scene.models.push_back(std::move(sponza));

    // Stanford dragon in the middle of the courtyard, standing on its
    // floor, turned 90 degrees to the right (+90 about Y: its head,
    // originally toward -x, now points to +z, the camera's right). At
    // scale 0.026 the rotated dragon measures ~2.2 (x) by 3.4 (y) by
    // 5.0 (z): its length now lies along the courtyard width, fitting
    // between the galleries with ~1 m to spare, and it stays clear of
    // the transverse plates at x ~ +/-2.8 and +/-8.4 (y ~2.7..3.5)
    // since it is narrow in x. The translation centers the rotated
    // bounds at (0, patio ground, 0.06): lowest source vertex
    // y = -60.43 lands on the well floor (y ~ -9.81).
    Model dragon = ModelLoader::load("assets/dragon.obj");
    dragon.material = Material(Material::METAL, glm::vec3(0.914f, 0.639f, 0.533f), 0.30f, 0.0f, 1.5f);
    dragon.overrideMeshMaterials = true;
    dragon.transform = glm::translate(glm::mat4(1.0f), glm::vec3(-0.10f, -8.24f, 0.09f))
        * glm::rotate(glm::mat4(1.0f), glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f))
        * glm::scale(glm::mat4(1.0f), glm::vec3(0.026f));
    scene.models.push_back(std::move(dragon));

    // Single warm area light shining down from above the courtyard: a
    // thin emissive box above the roofline (top of the scaled Sponza is
    // y ~ 11.7), sized to the courtyard opening so its light falls
    // straight onto the dragon instead of onto the galleries.
    scene.primitives.emplace_back(Box{at(glm::vec3(0.0f, 18.0f, 0.06f)), glm::vec3(15.0f, 0.24f, 5.4f),
        Material(Material::DIFFUSE, glm::vec3(1.0f, 0.82f, 0.62f), 0.0f, 30.0f, 1.5f)});

    scene.skyColor = glm::vec3(0.02f, 0.03f, 0.06f);
    scene.skyHorizon = glm::vec3(0.05f, 0.07f, 0.11f);
    scene.skyIntensity = 1.0f;

    scene.camera.position = glm::vec3(-6.0f, -7.5f, 0.06f);
    scene.camera.yaw = 0.0f;
    scene.camera.pitch = 10.0f;
    scene.camera.speed = 15.0f;
    scene.camera.updateVectors();

    scene.buildTriangles();
    return scene;
}

Scene primitiveShowcase() {
    Scene scene;
    const Material ivory(Material::DIFFUSE, glm::vec3(0.82f, 0.78f, 0.68f), 0.0f, 0.0f, 1.5f);
    const Material red(Material::DIFFUSE, glm::vec3(0.78f, 0.12f, 0.08f), 0.0f, 0.0f, 1.5f);
    const Material blueGlass(Material::DIELECTRIC, glm::vec3(0.15f, 0.35f, 0.85f), 0.05f, 0.0f, 1.5f);
    const Material gold(Material::METAL, glm::vec3(0.92f, 0.55f, 0.12f), 0.25f, 0.0f, 1.5f);

    // Checker floor alternating two metals: polished light silver against
    // matte dark metal, so the roughness contrast reads in the reflections.
    scene.primitives.emplace_back(Plane{
        at(glm::vec3(0.0f, 0.0f, 0.0f)), glm::vec3(0.0f, 1.0f, 0.0f),
        Material(Material::METAL, glm::vec3(0.82f, 0.83f, 0.86f), 0.08f, 0.0f, 1.5f),
        true, 1.5f,
        Material(Material::METAL, glm::vec3(0.32f, 0.33f, 0.36f), 0.85f, 0.0f, 1.5f)});

    // Aligned 5x5 grid on the floor, 3 units between cells. Each primitive
    // rests on the floor, so cellPosition takes its center height.
    constexpr int columns = 5;
    constexpr float spacing = 3.0f;
    int cell = 0;
    auto cellPosition = [&](float centerY) {
        const int column = cell % columns;
        const int row = cell / columns;
        ++cell;
        return glm::vec3((column - (columns - 1) * 0.5f) * spacing, centerY, 2.0f - row * spacing);
    };

    scene.primitives.emplace_back(Sphere{at(cellPosition(1.1f)), 1.1f, red});
    scene.primitives.emplace_back(Sphere{at(cellPosition(1.05f)), 1.05f, blueGlass});
    scene.primitives.emplace_back(Box{at(cellPosition(0.95f)), glm::vec3(1.8f, 1.9f, 1.8f), ivory});
    scene.primitives.emplace_back(Cylinder{at(cellPosition(1.2f)), 0.75f, 2.4f, gold});
    scene.primitives.emplace_back(Cone{at(cellPosition(1.4f)), 0.9f, 2.8f,
        Material(Material::DIFFUSE, glm::vec3(0.72f, 0.20f, 0.72f), 0.0f, 0.0f, 1.5f)});
    scene.primitives.emplace_back(Capsule{at(cellPosition(1.4f)), 0.65f, 2.8f,
        Material(Material::DIELECTRIC, glm::vec3(0.10f, 0.65f, 0.70f), 0.08f, 0.0f, 1.5f)});
    scene.primitives.emplace_back(Torus{at(cellPosition(0.32f)), 1.0f, 0.32f,
        Material(Material::METAL, glm::vec3(0.85f, 0.45f, 0.20f), 0.08f, 0.0f, 1.5f)});
    scene.primitives.emplace_back(Paraboloid{at(cellPosition(1.0f)), 0.85f, 2.0f,
        Material(Material::DIFFUSE, glm::vec3(0.86f, 0.52f, 0.16f), 0.0f, 0.0f, 1.5f)});
    scene.primitives.emplace_back(Ellipsoid{at(cellPosition(0.7f)), glm::vec3(1.0f, 0.7f, 0.55f),
        Material(Material::METAL, glm::vec3(0.24f, 0.58f, 0.82f), 0.30f, 0.0f, 1.5f)});
    scene.primitives.emplace_back(HyperbolicParaboloid{at(cellPosition(0.9f)), glm::vec2(0.9f, 0.9f), 0.9f,
        Material(Material::DIFFUSE, glm::vec3(0.78f, 0.32f, 0.16f), 0.0f, 0.0f, 1.5f)});
    scene.primitives.emplace_back(Hyperboloid{at(cellPosition(1.1f)), glm::vec2(0.65f, 0.65f), 0.8f, 1.1f,
        Material(Material::METAL, glm::vec3(0.22f, 0.68f, 0.48f), 0.06f, 0.0f, 1.5f)});
    scene.primitives.emplace_back(EllipticParaboloid{at(cellPosition(0.75f)), glm::vec2(0.85f, 0.55f), 1.5f,
        Material(Material::DIFFUSE, glm::vec3(0.88f, 0.60f, 0.15f), 0.0f, 0.0f, 1.5f)});
    scene.primitives.emplace_back(HyperboloidTwoSheets{at(cellPosition(1.45f)), glm::vec2(0.55f, 0.75f), 0.7f, 1.45f,
        Material(Material::DIELECTRIC, glm::vec3(0.55f, 0.30f, 0.75f), 0.12f, 0.0f, 1.5f)});
    scene.primitives.emplace_back(Disk{at(cellPosition(0.8f)), glm::vec3(0.0f, 0.0f, 1.0f), 0.8f,
        Material(Material::METAL, glm::vec3(0.78f, 0.20f, 0.14f), 0.38f, 0.0f, 1.5f)});
    scene.primitives.emplace_back(Rectangle{at(cellPosition(0.65f)), glm::vec3(0.0f, 0.0f, 1.0f), glm::vec2(0.95f, 0.65f),
        Material(Material::DIFFUSE, glm::vec3(0.25f, 0.42f, 0.62f), 0.0f, 0.0f, 1.5f)});
    scene.primitives.emplace_back(Prism{at(cellPosition(1.0f)), 0.8f, 2.0f, 6,
        Material(Material::METAL, glm::vec3(0.18f, 0.66f, 0.72f), 0.16f, 0.0f, 1.5f)});
    scene.primitives.emplace_back(Pyramid{at(cellPosition(1.0f)), 0.9f, 2.0f, 4,
        Material(Material::DIFFUSE, glm::vec3(0.78f, 0.52f, 0.16f), 0.0f, 0.0f, 1.5f)});
    scene.primitives.emplace_back(ConeFrustum{at(cellPosition(1.0f)), 0.9f, 0.45f, 2.0f,
        Material(Material::METAL, glm::vec3(0.74f, 0.28f, 0.16f), 0.42f, 0.0f, 1.5f)});
    scene.primitives.emplace_back(TruncatedPrism{at(cellPosition(1.0f)), 0.9f, 0.55f, 2.0f, 5,
        Material(Material::DIFFUSE, glm::vec3(0.30f, 0.58f, 0.76f), 0.0f, 0.0f, 1.5f)});
    scene.primitives.emplace_back(RoundedBox{at(cellPosition(0.8f)), glm::vec3(1.6f, 1.6f, 1.6f), 0.28f,
        Material(Material::DIELECTRIC, glm::vec3(0.85f, 0.45f, 0.55f), 0.15f, 0.0f, 1.5f)});

    // Last row: glossy repeats of smooth curved primitives, in polished
    // metal and glossy dielectric (low roughness) so their sharp
    // reflections and highlights contrast with the diffuse row above.
    scene.primitives.emplace_back(Sphere{at(cellPosition(1.0f)), 1.0f,
        Material(Material::METAL, glm::vec3(0.95f, 0.96f, 0.98f), 0.05f, 0.0f, 1.5f)});
    scene.primitives.emplace_back(Torus{at(cellPosition(0.35f)), 1.0f, 0.35f,
        Material(Material::METAL, glm::vec3(0.98f, 0.62f, 0.25f), 0.08f, 0.0f, 1.5f)});
    scene.primitives.emplace_back(Capsule{at(cellPosition(1.4f)), 0.65f, 2.8f,
        Material(Material::DIELECTRIC, glm::vec3(0.85f, 0.25f, 0.20f), 0.05f, 0.0f, 1.5f)});
    scene.primitives.emplace_back(RoundedBox{at(cellPosition(0.8f)), glm::vec3(1.6f, 1.6f, 1.6f), 0.28f,
        Material(Material::DIELECTRIC, glm::vec3(0.20f, 0.75f, 0.35f), 0.05f, 0.0f, 1.5f)});
    scene.primitives.emplace_back(Ellipsoid{at(cellPosition(0.7f)), glm::vec3(1.0f, 0.7f, 0.55f),
        Material(Material::METAL, glm::vec3(0.45f, 0.35f, 0.95f), 0.06f, 0.0f, 1.5f)});

    // Luminous rectangle floating horizontally above the middle of the
    // grid, like a skylight. A thin emissive box (rather than a Rectangle
    // primitive) so that it is sampled as an area light; it clears the
    // tallest primitive by about 4 units.
    scene.primitives.emplace_back(Box{at(glm::vec3(0.0f, 7.0f, -4.0f)), glm::vec3(7.0f, 0.08f, 4.0f),
        Material(Material::DIFFUSE, glm::vec3(1.0f, 0.88f, 0.68f), 0.0f, 20.0f, 1.5f)});
    scene.camera.position = glm::vec3(0.0f, 3.2f, 11.5f);
    scene.camera.yaw = -90.0f;
    scene.camera.pitch = -11.0f;
    scene.camera.speed = 5.0f;
    scene.camera.updateVectors();
    return scene;
}

// GGX test scene: a grid of metallic spheres whose rows sweep roughness
// and whose columns sweep the metal tint (F0). Emissive strips overhead
// and to the side give sharp highlights whose spread shows how each
// roughness value looks under the GGX lobe.
Scene metalSpheresScene() {
    Scene scene;

    // Diffuse checker floor: metals bounce light off it, and it grounds
    // the spheres without competing with their reflections.
    scene.primitives.emplace_back(Plane{
        at(glm::vec3(0.0f, 0.0f, 0.0f)), glm::vec3(0.0f, 1.0f, 0.0f),
        Material(Material::DIFFUSE, glm::vec3(0.55f), 0.0f, 0.0f, 1.5f),
        true, 2.0f,
        Material(Material::DIFFUSE, glm::vec3(0.18f), 0.0f, 0.0f, 1.5f)});

    // Metal tints (linear F0 values, left to right).
    const glm::vec3 metals[] = {
        glm::vec3(0.972f, 0.960f, 0.915f), // silver
        glm::vec3(1.000f, 0.766f, 0.336f), // gold
        glm::vec3(0.972f, 0.559f, 0.368f), // copper
        glm::vec3(0.914f, 0.639f, 0.533f), // rose gold-ish
        glm::vec3(0.538f, 0.544f, 0.558f), // iron
    };
    constexpr int columns = 5;
    constexpr float roughnessRows[] = {0.0f, 0.08f, 0.2f, 0.4f, 0.65f, 0.9f};
    constexpr int rows = sizeof(roughnessRows) / sizeof(roughnessRows[0]);
    constexpr float spacing = 2.8f;
    constexpr float radius = 1.0f;

    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            const glm::vec3 position(
                (column - (columns - 1) * 0.5f) * spacing,
                radius,
                2.0f - row * spacing);
            scene.primitives.emplace_back(Sphere{
                at(position), radius,
                Material(Material::METAL, metals[column], roughnessRows[row], 0.0f, 1.5f)});
        }
    }

    // Warm overhead strip: its reflection stretches across the spheres,
    // widening and dimming as roughness grows.
    scene.primitives.emplace_back(Box{at(glm::vec3(0.0f, 8.0f, -5.0f)), glm::vec3(11.0f, 0.08f, 2.0f),
        Material(Material::DIFFUSE, glm::vec3(1.0f, 0.9f, 0.75f), 0.0f, 30.0f, 1.5f)});
    // Cool side strip for a second, differently oriented highlight.
    scene.primitives.emplace_back(Box{at(glm::vec3(-9.0f, 3.0f, -5.0f)), glm::vec3(0.08f, 4.0f, 6.0f),
        Material(Material::DIFFUSE, glm::vec3(0.75f, 0.85f, 1.0f), 0.0f, 15.0f, 1.5f)});

    scene.skyColor = glm::vec3(0.35f, 0.45f, 0.6f);
    scene.skyHorizon = glm::vec3(0.75f, 0.8f, 0.85f);
    scene.skyIntensity = 0.8f;

    scene.camera.position = glm::vec3(0.0f, 7.0f, 13.0f);
    scene.camera.yaw = -90.0f;
    scene.camera.pitch = -28.0f;
    scene.camera.speed = 5.0f;
    scene.camera.updateVectors();
    return scene;
}

// Material showcase: a 12x12 grid (144 objects) of spheres, boxes and
// rounded boxes over a basic checker floor. Rows sweep the material
// type (one row per type inside each shape band, front to back:
// spheres, boxes, rounded boxes), while columns sweep color together
// with roughness (0 to 0.9) and IOR (1.1 to ~2.0), so the same column
// is directly comparable across materials and shapes.
Scene materialShowcaseScene() {
    Scene scene;

    // Basic checker floor: matte light/dark diffuse tiles.
    scene.primitives.emplace_back(Plane{
        at(glm::vec3(0.0f, 0.0f, 0.0f)), glm::vec3(0.0f, 1.0f, 0.0f),
        Material(Material::DIFFUSE, glm::vec3(0.55f), 0.0f, 0.0f, 1.5f),
        true, 2.0f,
        Material(Material::DIFFUSE, glm::vec3(0.18f), 0.0f, 0.0f, 1.5f)});

    constexpr int columns = 12;
    constexpr float spacing = 2.5f;

    const glm::vec3 palette[columns] = {
        glm::vec3(0.80f, 0.10f, 0.08f), // red
        glm::vec3(0.90f, 0.45f, 0.08f), // orange
        glm::vec3(0.90f, 0.75f, 0.10f), // yellow
        glm::vec3(0.15f, 0.65f, 0.20f), // green
        glm::vec3(0.05f, 0.55f, 0.50f), // teal
        glm::vec3(0.10f, 0.55f, 0.85f), // cyan
        glm::vec3(0.12f, 0.25f, 0.85f), // blue
        glm::vec3(0.45f, 0.20f, 0.80f), // violet
        glm::vec3(0.85f, 0.20f, 0.55f), // magenta
        glm::vec3(0.90f, 0.55f, 0.65f), // pink
        glm::vec3(0.90f, 0.90f, 0.88f), // white
        glm::vec3(0.35f, 0.35f, 0.37f), // dark gray
    };
    const int materialTypes[] = {
        Material::DIFFUSE, Material::METAL, Material::GLOSSY, Material::DIELECTRIC,
    };
    constexpr int rowsPerShape = 4;

    for (int shape = 0; shape < 3; ++shape) {
        for (int materialRow = 0; materialRow < rowsPerShape; ++materialRow) {
            const int globalRow = shape * rowsPerShape + materialRow;
            const float z = (5.5f - static_cast<float>(globalRow)) * spacing;
            for (int column = 0; column < columns; ++column) {
                const float x = (static_cast<float>(column) - 5.5f) * spacing;
                const float roughness =
                    static_cast<float>(column) / static_cast<float>(columns - 1) * 0.9f;
                const float ior = 1.1f + static_cast<float>(column) * 0.08f;
                const Material material(materialTypes[materialRow], palette[column],
                                        roughness, 0.0f, ior);
                if (shape == 0) {
                    constexpr float radius = 1.0f;
                    scene.primitives.emplace_back(Sphere{at(glm::vec3(x, radius, z)), radius, material});
                } else if (shape == 1) {
                    constexpr float size = 1.85f;
                    scene.primitives.emplace_back(Box{at(glm::vec3(x, size * 0.5f, z)), glm::vec3(size), material});
                } else {
                    constexpr float size = 1.85f;
                    const float cornerRadius = 0.08f + static_cast<float>(column) * 0.06f;
                    scene.primitives.emplace_back(
                        RoundedBox{at(glm::vec3(x, size * 0.5f, z)), glm::vec3(size), cornerRadius, material});
                }
            }
        }
    }

    // Strip of four warm lights above the boxes band, a bit farther up
    // than a single overhead panel would sit, stretched along z so
    // they cover the full depth of the object grid (emission lowered
    // to compensate for the much larger area), plus a cool side
    // strip. Thin emissive boxes so they are sampled as area lights:
    // sharp highlights whose spread shows each material's roughness.
    const Material warmLight(Material::DIFFUSE, glm::vec3(1.0f, 0.9f, 0.75f), 0.0f, 8.0f, 1.5f);
    for (const float lightX : {-10.5f, -3.5f, 3.5f, 10.5f}) {
        scene.primitives.emplace_back(Box{at(glm::vec3(lightX, 13.0f, 0.0f)),
                                          glm::vec3(4.5f, 0.08f, 29.5f), warmLight});
    }
    scene.primitives.emplace_back(Box{at(glm::vec3(-22.0f, 4.0f, 0.0f)), glm::vec3(0.08f, 5.0f, 26.0f),
        Material(Material::DIFFUSE, glm::vec3(0.75f, 0.85f, 1.0f), 0.0f, 12.0f, 1.5f)});

    // Completely black sky so the scene lighting reads on its own.
    scene.skyColor = glm::vec3(0.0f);
    scene.skyHorizon = glm::vec3(0.0f);
    scene.skyIntensity = 0.0f;

    scene.camera.position = glm::vec3(0.0f, 25.0f, 34.0f);
    scene.camera.yaw = -90.0f;
    scene.camera.pitch = -36.0f;
    scene.camera.speed = 10.0f;
    scene.camera.updateVectors();
    return scene;
}

// Empty scene: a single diffuse checker ground plane and nothing else
// (no lights or models), as a blank starting point. The checker tiles
// give a spatial reference so moving around the plane does not get
// disorienting.
Scene emptyScene() {
    Scene scene;

    scene.primitives.emplace_back(Plane{
        at(glm::vec3(0.0f)), glm::vec3(0.0f, 1.0f, 0.0f),
        Material(Material::DIFFUSE, glm::vec3(0.55f), 0.0f, 0.0f, 1.5f),
        true, 2.0f,
        Material(Material::DIFFUSE, glm::vec3(0.18f), 0.0f, 0.0f, 1.5f)});

    scene.camera.position = glm::vec3(0.0f, 2.5f, 7.0f);
    scene.camera.yaw = -90.0f;
    scene.camera.pitch = -15.0f;
    scene.camera.updateVectors();
    return scene;
}

const std::vector<SceneDefinition>& sceneCatalog() {
    static const std::vector<SceneDefinition> catalog = {
        {"Material Showcase", "Grid sweeping material type, color, roughness and IOR.", false,
         [](int) { return materialShowcaseScene(); }},
        {"Primitive Showcase", "5x5 grid with one of each primitive type.", false,
         [](int) { return primitiveShowcase(); }},
        {"Metal Spheres", "Metal tint x roughness grid for GGX highlights.", false,
         [](int) { return metalSpheresScene(); }},
        {"Cornell Box", "Classic Cornell box test scene.", false,
         [](int) { return cornell(); }},
        {"Dragon", "Stanford dragon model on a checker floor.", false,
         [](int) { return dragonScene(); }},
        {"Sponza", "Crytek Sponza atrium, scaled to human size.", false,
         [](int) { return sponzaScene(); }},
        {"Sponza + Dragon", "Dragon in the Sponza courtyard under a warm skylight.", false,
         [](int) { return sponzaDragonScene(); }},
        {"Random", "Randomly placed spheres and boxes.", true,
         [](int seed) { return randomScene(seed); }},
        {"Floating Grid", "10x10x10 grid of spheres and boxes floating over a plane.", true,
         [](int seed) { return floatingGridScene(seed); }},
        {"Empty", "Empty scene with a single checker ground plane.", false,
         [](int) { return emptyScene(); }},
    };
    return catalog;
}

int defaultSceneIndex() {
    const auto& catalog = sceneCatalog();
    for (size_t i = 0; i < catalog.size(); ++i) {
        if (std::string(catalog[i].name) == "Empty")
            return static_cast<int>(i);
    }
    return 0;
}

void Scene::buildTriangles(bool geometricChange) {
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

    if (geometricChange)
        markDirty();
    else
        markMaterialsDirty();
}
