Ray generatePrimaryRay(ivec2 pixel, inout Sampler sampler) {
    vec2 jitter = vec2(random(sampler), random(sampler)) - 0.5;
    vec2 uv = (vec2(pixel) + vec2(0.5) + jitter) / vec2(uResolution);
    uv = uv * 2.0 - 1.0;
    uv.x *= float(uResolution.x) / float(uResolution.y);
    Ray ray;
    ray.origin = uCameraPosition;
    ray.direction = normalize(uCameraForward + uv.x * uCameraScale * uCameraRight + uv.y * uCameraScale * uCameraUp);
    if (uApertureRadius <= 0.0)
        return ray;

    // Thin lens: sample a point on the lens disk and aim the ray at the
    // focal plane (perpendicular to the forward axis at uFocusDistance),
    // so points on that plane stay sharp and others spread into bokeh.
    float lensAngle = 2.0 * PI * random(sampler);
    float lensRadius = uApertureRadius * sqrt(random(sampler));
    vec3 lensOffset = uCameraRight * (lensRadius * cos(lensAngle))
        + uCameraUp * (lensRadius * sin(lensAngle));
    vec3 focalPoint = uCameraPosition + ray.direction
        * (max(uFocusDistance, EPSILON) / max(dot(ray.direction, uCameraForward), EPSILON));
    ray.origin = uCameraPosition + lensOffset;
    ray.direction = normalize(focalPoint - ray.origin);
    return ray;
}

void tracePlanes(Ray ray, inout HitInfo closestHit) {
    HitInfo candidate;
    for (int i = 0; i < uPlaneCount; ++i) {
        if (intersectPlane(ray, planes[i], candidate) && candidate.t < closestHit.t)
            closestHit = candidate;
    }
}

void traceLinearPrimitives(Ray ray, inout HitInfo closestHit) {
    HitInfo candidate;
    for (int i = 0; i < uPrimitiveCount; ++i) {
        if (intersectPrimitive(ray, primitives[i], candidate) && candidate.t < closestHit.t)
            closestHit = candidate;
    }
    for (int i = 0; i < uTriangleCount; ++i) {
        if (intersectTriangle(ray, triangles[i], candidate) && candidate.t < closestHit.t)
            closestHit = candidate;
    }
}

void traceBVH(Ray ray, inout HitInfo closestHit) {
    if (uBVHNodeCount <= 0)
        return;

    int stack[64];
    int stackSize = 0;
    int nodeIndex = 0;
    HitInfo candidate;
    while (nodeIndex >= 0) {
        if (nodeIndex >= uBVHNodeCount) {
            nodeIndex = stackSize > 0 ? stack[--stackSize] : -1;
            continue;
        }

        BVHNode node = bvhNodes[nodeIndex];
        float nodeNear;
        if (!intersectAABB(ray, node.boundsMin.xyz, node.boundsMax.xyz, closestHit.t, nodeNear)) {
            nodeIndex = stackSize > 0 ? stack[--stackSize] : -1;
            continue;
        }

        if (node.data.z == -2) {
            for (int i = 0; i < node.data.w; ++i) {
                ivec4 primitive = bvhPrimitives[node.data.y + i].data;
                int primitiveIndex = primitive.y;
                bool hit = intersectByBVHRef(ray, primitive, candidate);
                if (hit && candidate.t < closestHit.t)
                    closestHit = candidate;
            }
            nodeIndex = stackSize > 0 ? stack[--stackSize] : -1;
            continue;
        }

        int leftIndex = node.data.x;
        int rightIndex = node.data.y;
        float leftNear = 0.0;
        float rightNear = 0.0;
        bool hitLeft = leftIndex >= 0 && leftIndex < uBVHNodeCount &&
            intersectAABB(ray, bvhNodes[leftIndex].boundsMin.xyz,
                         bvhNodes[leftIndex].boundsMax.xyz, closestHit.t, leftNear);
        bool hitRight = rightIndex >= 0 && rightIndex < uBVHNodeCount &&
            intersectAABB(ray, bvhNodes[rightIndex].boundsMin.xyz,
                         bvhNodes[rightIndex].boundsMax.xyz, closestHit.t, rightNear);

        if (hitLeft && hitRight) {
            if (leftNear < rightNear) {
                if (stackSize < 64) stack[stackSize++] = rightIndex;
                nodeIndex = leftIndex;
            } else {
                if (stackSize < 64) stack[stackSize++] = leftIndex;
                nodeIndex = rightIndex;
            }
        } else if (hitLeft) {
            nodeIndex = leftIndex;
        } else if (hitRight) {
            nodeIndex = rightIndex;
        } else {
            nodeIndex = stackSize > 0 ? stack[--stackSize] : -1;
        }
    }
}

bool traceClosestHit(Ray ray, out HitInfo closestHit) {
    closestHit.t = 1e30;
    closestHit.position = vec3(0.0);
    closestHit.normal = vec3(0.0);
    closestHit.albedo = vec3(0.0);
    closestHit.emission = 0.0;
    closestHit.materialType = MATERIAL_DIFFUSE;
    closestHit.roughness = 0.0;
    closestHit.ior = 1.5;
    closestHit.emitterArea = 0.0;
    closestHit.hit = false;
    tracePlanes(ray, closestHit);
    if (uUseBVH)
        traceBVH(ray, closestHit);
    else
        traceLinearPrimitives(ray, closestHit);
    return closestHit.hit;
}

