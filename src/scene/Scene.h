#pragma once
#include <functional>
#include <vector>
#include "scene/Camera.h"
#include "scene/model/Model.h"
#include "scene/model/Triangle.h"
#include "scene/primitives/Primitive.h"

class Scene {
public:
    Camera camera;
    std::vector<Primitive> primitives;
    std::vector<Model> models;
    // Generated from models by buildTriangles(); kept apart from
    // `primitives` because it is rebuilt wholesale when a model changes.
    std::vector<Triangle> triangles;

    glm::vec3 skyColor = glm::vec3(0.5, 0.7, 1.0);
    float skyIntensity = 1.0;
    glm::vec3 skyHorizon = glm::vec3(0.75, 0.85, 1.0);

    // Simple (non-volumetric) distance fog, measured from the camera along
    // the primary ray: geometry between fogStart and fogEnd blends into
    // fogColor. Disabled by default so existing scenes are unchanged.
    bool fogEnabled = false;
    glm::vec3 fogColor = glm::vec3(0.75, 0.85, 1.0);
    float fogStart = 10.0f;
    float fogEnd = 60.0f;

    void markDirty() { dirty = true; geometryDirty = true; materialsDirty = false; }
    // Material-only edits (albedo/emission/type/roughness/ior, checker
    // shading): bounds and topology are unchanged, so the BVH stands and
    // only the material-carrying GPU buffers are re-uploaded.
    void markMaterialsDirty() { dirty = true; materialsDirty = true; }
    void markRenderDirty() { dirty = true; }
    bool isDirty() const { return dirty; }
    bool isGeometryDirty() const { return geometryDirty; }
    bool isMaterialsDirty() const { return materialsDirty; }
    void markClean() { dirty = false; geometryDirty = false; materialsDirty = false; }

    // geometricChange=false when only triangle materials were edited:
    // regenerates the same triangles with fresh materials and marks
    // materials-dirty instead of geometry-dirty.
    void buildTriangles(bool geometricChange = true);

private:
    bool dirty = true;
    bool geometryDirty = true;
    bool materialsDirty = false;
};

Scene randomScene(int seed);
Scene floatingGridScene(int seed);
Scene cornell();
Scene dragonScene();
Scene sponzaScene();
Scene sponzaDragonScene();
Scene primitiveShowcase();
Scene metalSpheresScene();
Scene materialShowcaseScene();
Scene emptyScene();

// Registry of the built-in scenes above, for the scene selector UI.
// `load` receives the user seed and ignores it unless `usesSeed` is set;
// it may throw (e.g. a missing OBJ), in which case callers should keep
// the current scene.
struct SceneDefinition {
    const char* name;
    const char* description;
    bool usesSeed = false;
    std::function<Scene(int)> load;
};

const std::vector<SceneDefinition>& sceneCatalog();
// Index of the scene loaded at startup (Empty).
int defaultSceneIndex();
