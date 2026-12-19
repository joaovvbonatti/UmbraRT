#pragma once
#include <vector>
#include "scene/Camera.h"

#include "scene/primitives/Box.h"
#include "scene/primitives/Plane.h"
#include "scene/primitives/Sphere.h"
#include "scene/model/Model.h"
#include "scene/model/Triangle.h"


class Scene {
public:
    Camera camera;
    std::vector<Sphere> spheres;
    std::vector<Box> boxes;
    std::vector<Plane> planes;
    std::vector<Model> models;
    std::vector<Triangle> triangles;

    glm::vec3 skyColor = glm::vec3(0.5, 0.7, 1.0);
    float skyIntensity = 1.0;
    glm::vec3 skyHorizon = glm::vec3(0.75, 0.85, 1.0);

    void markDirty() { dirty = true; }
    bool isDirty() const { return dirty; }
    void markClean() { dirty = false; }

    void buildTriangles();

private:
    bool dirty = true;
};

Scene randomScene(int seed);
Scene floatingGridScene(int seed);
Scene cornell();
