#pragma once
#include <vector>
#include "scene/Camera.h"

#include "scene/primitives/Box.h"
#include "scene/primitives/Cylinder.h"
#include "scene/primitives/Cone.h"
#include "scene/primitives/Capsule.h"
#include "scene/primitives/Torus.h"
#include "scene/primitives/Paraboloid.h"
#include "scene/primitives/Ellipsoid.h"
#include "scene/primitives/HyperbolicParaboloid.h"
#include "scene/primitives/Hyperboloid.h"
#include "scene/primitives/EllipticParaboloid.h"
#include "scene/primitives/HyperboloidTwoSheets.h"
#include "scene/primitives/Disk.h"
#include "scene/primitives/Rectangle.h"
#include "scene/primitives/Prism.h"
#include "scene/primitives/Pyramid.h"
#include "scene/primitives/ConeFrustum.h"
#include "scene/primitives/TruncatedPrism.h"
#include "scene/primitives/RoundedBox.h"
#include "scene/primitives/Plane.h"
#include "scene/primitives/Sphere.h"
#include "scene/model/Model.h"
#include "scene/model/Triangle.h"


class Scene {
public:
    Camera camera;
    std::vector<Sphere> spheres;
    std::vector<Box> boxes;
    std::vector<Cylinder> cylinders;
    std::vector<Cone> cones;
    std::vector<Capsule> capsules;
    std::vector<Torus> tori;
    std::vector<Paraboloid> paraboloids;
    std::vector<Ellipsoid> ellipsoids;
    std::vector<HyperbolicParaboloid> hyperbolicParaboloids;
    std::vector<Hyperboloid> hyperboloids;
    std::vector<EllipticParaboloid> ellipticParaboloids;
    std::vector<HyperboloidTwoSheets> hyperboloidsTwoSheets;
    std::vector<Disk> disks;
    std::vector<Rectangle> rectangles;
    std::vector<Prism> prisms;
    std::vector<Pyramid> pyramids;
    std::vector<ConeFrustum> coneFrustums;
    std::vector<TruncatedPrism> truncatedPrisms;
    std::vector<RoundedBox> roundedBoxes;
    std::vector<Plane> planes;
    std::vector<Model> models;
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
