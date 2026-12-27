#pragma once
#include <variant>

#include "scene/primitives/Box.h"
#include "scene/primitives/Capsule.h"
#include "scene/primitives/Cone.h"
#include "scene/primitives/ConeFrustum.h"
#include "scene/primitives/Cylinder.h"
#include "scene/primitives/Disk.h"
#include "scene/primitives/Ellipsoid.h"
#include "scene/primitives/EllipticParaboloid.h"
#include "scene/primitives/HyperbolicParaboloid.h"
#include "scene/primitives/Hyperboloid.h"
#include "scene/primitives/HyperboloidTwoSheets.h"
#include "scene/primitives/Paraboloid.h"
#include "scene/primitives/Plane.h"
#include "scene/primitives/Prism.h"
#include "scene/primitives/Pyramid.h"
#include "scene/primitives/Rectangle.h"
#include "scene/primitives/RoundedBox.h"
#include "scene/primitives/Sphere.h"
#include "scene/primitives/Torus.h"
#include "scene/primitives/Transform.h"
#include "scene/primitives/TruncatedPrism.h"

// Every editable primitive. Triangle is deliberately excluded: it is a
// generated cache of Model meshes (Scene::triangles), not scene content.
using Primitive = std::variant<Sphere, Box, Cylinder, Cone, Capsule, Torus, Paraboloid, Ellipsoid,
                               HyperbolicParaboloid, Hyperboloid, EllipticParaboloid, HyperboloidTwoSheets,
                               Prism, Pyramid, ConeFrustum, TruncatedPrism, RoundedBox,
                               Plane, Disk, Rectangle>;

// Bounded alternatives provide getAABB(); Plane/Disk/Rectangle are unbounded
// and intentionally do not (they stay out of the BVH).
