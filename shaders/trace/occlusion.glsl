bool intersectAABB(Ray ray, vec3 boundsMin, vec3 boundsMax, float maxT, out float nearT) {
    nearT = 0.0;
    float farT = maxT;
    for (int axis = 0; axis < 3; ++axis) {
        float direction = ray.direction[axis];
        float origin = ray.origin[axis];
        if (abs(direction) < 1e-8) {
            if (origin < boundsMin[axis] || origin > boundsMax[axis])
                return false;
        } else {
            float inverseDirection = 1.0 / direction;
            float t0 = (boundsMin[axis] - origin) * inverseDirection;
            float t1 = (boundsMax[axis] - origin) * inverseDirection;
            nearT = max(nearT, min(t0, t1));
            farT = min(farT, max(t0, t1));
            if (nearT > farT)
                return false;
        }
    }
    return farT > EPSILON;
}

bool occludesSphere(Ray ray, PrimitiveShape sphere, float maxT) {
    vec3 oc = ray.origin - sphere.params0.xyz;
    float halfB = dot(oc, ray.direction);
    float c = dot(oc, oc) - sphere.params0.w * sphere.params0.w;
    float discriminant = halfB * halfB - c;
    if (discriminant < 0.0)
        return false;
    float root = sqrt(discriminant);
    float t = -halfB - root;
    if (t <= EPSILON)
        t = -halfB + root;
    return t > EPSILON && t < maxT;
}

bool occludesBox(Ray ray, PrimitiveShape box, float maxT) {
    vec3 inverseDirection = 1.0 / ray.direction;
    vec3 t0 = (box.params0.xyz - ray.origin) * inverseDirection;
    vec3 t1 = (box.params1.xyz - ray.origin) * inverseDirection;
    vec3 tMin = min(t0, t1);
    vec3 tMax = max(t0, t1);
    float nearT = max(max(tMin.x, tMin.y), tMin.z);
    float farT = min(min(tMax.x, tMax.y), tMax.z);
    return nearT <= farT && farT > EPSILON && (nearT > EPSILON ? nearT : farT) < maxT;
}

bool occludesTriangle(Ray ray, Triangle triangle, float maxT) {
    vec3 v0 = triangle.v0.xyz;
    vec3 edge1 = triangle.v1.xyz - v0;
    vec3 edge2 = triangle.v2.xyz - v0;
    vec3 h = cross(ray.direction, edge2);
    float determinant = dot(edge1, h);
    if (abs(determinant) < EPSILON)
        return false;
    float inverseDeterminant = 1.0 / determinant;
    vec3 s = ray.origin - v0;
    float u = inverseDeterminant * dot(s, h);
    if (u < 0.0 || u > 1.0)
        return false;
    vec3 q = cross(s, edge1);
    float v = inverseDeterminant * dot(ray.direction, q);
    if (v < 0.0 || u + v > 1.0)
        return false;
    float t = inverseDeterminant * dot(edge2, q);
    return t > EPSILON && t < maxT;
}

bool intersectPrimitive(Ray ray, PrimitiveShape shape, out HitInfo result) {
    int kind = int(shape.materialProperties.w);
    if (kind == PRIM_SPHERE) return intersectSphere(ray, shape, result);
    if (kind == PRIM_BOX) return intersectBox(ray, shape, result);
    if (kind == PRIM_CYLINDER) return intersectCylinder(ray, shape, result);
    if (kind == PRIM_CONE) return intersectCone(ray, shape, result);
    if (kind == PRIM_CAPSULE) return intersectCapsule(ray, shape, result);
    if (kind == PRIM_TORUS) return intersectTorus(ray, shape, result);
    if (kind == PRIM_PARABOLOID) return intersectParaboloid(ray, shape, result);
    if (kind == PRIM_ELLIPSOID) return intersectEllipsoid(ray, shape, result);
    if (kind == PRIM_HYPERBOLIC_PARABOLOID) return intersectHyperbolicParaboloid(ray, shape, result);
    if (kind == PRIM_HYPERBOLOID) return intersectHyperboloid(ray, shape, result);
    if (kind == PRIM_ELLIPTIC_PARABOLOID) return intersectEllipticParaboloid(ray, shape, result);
    if (kind == PRIM_HYPERBOLOID_TWO_SHEETS) return intersectHyperboloidTwoSheets(ray, shape, result);
    if (kind == PRIM_PRISM) return intersectRegularPolyhedron(ray, shape, false, result);
    if (kind == PRIM_PYRAMID) return intersectRegularPolyhedron(ray, shape, true, result);
    if (kind == PRIM_CONE_FRUSTUM) return intersectConeFrustum(ray, shape, result);
    if (kind == PRIM_TRUNCATED_PRISM) return intersectRegularPolyhedron(ray, shape, false, result);
    if (kind == PRIM_ROUNDED_BOX) return intersectRoundedBox(ray, shape, result);
    return false;
}

bool occludesPrimitive(Ray ray, PrimitiveShape shape, float maxT) {
    int kind = int(shape.materialProperties.w);
    if (kind == PRIM_SPHERE) return occludesSphere(ray, shape, maxT);
    if (kind == PRIM_BOX) return occludesBox(ray, shape, maxT);
    HitInfo hit;
    return intersectPrimitive(ray, shape, hit) && hit.t < maxT;
}

bool intersectByBVHRef(Ray ray, ivec4 ref, out HitInfo result) {
    if (ref.x == BVH_TRIANGLE)
        return ref.y >= 0 && ref.y < uTriangleCount && intersectTriangle(ray, triangles[ref.y], result);
    return ref.x == BVH_PRIMITIVE && ref.y >= 0 && ref.y < uPrimitiveCount
        && intersectPrimitive(ray, primitives[ref.y], result);
}

bool occludesByBVHRef(Ray ray, ivec4 ref, float maxT) {
    if (ref.x == BVH_TRIANGLE)
        return ref.y >= 0 && ref.y < uTriangleCount && occludesTriangle(ray, triangles[ref.y], maxT);
    return ref.x == BVH_PRIMITIVE && ref.y >= 0 && ref.y < uPrimitiveCount
        && occludesPrimitive(ray, primitives[ref.y], maxT);
}

