#pragma once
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

    void markDirty() { dirty = true; geometryDirty = true; }
    void markRenderDirty() { dirty = true; }
    bool isDirty() const { return dirty; }
    bool isGeometryDirty() const { return geometryDirty; }
    void markClean() { dirty = false; geometryDirty = false; }

    void buildTriangles();

private:
    bool dirty = true;
    bool geometryDirty = true;
};

Scene randomScene(int seed);
Scene floatingGridScene(int seed);
Scene cornell();
Scene dragonScene();
Scene sponzaScene();
Scene primitiveShowcase();
