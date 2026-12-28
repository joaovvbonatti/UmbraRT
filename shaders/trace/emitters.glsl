LightSample sampleSphereEmitter(PrimitiveShape sphere, int sampleIndex, inout Sampler sampler) {
    vec2 cell = vec2(sampleIndex % 2, sampleIndex / 2);
    vec2 surfaceSample = (cell + vec2(random(sampler), random(sampler))) * 0.5;
    float z = 1.0 - 2.0 * surfaceSample.x;
    float angle = 2.0 * PI * surfaceSample.y;
    float radius = sqrt(max(0.0, 1.0 - z * z));
    vec3 normal = vec3(radius * cos(angle), z, radius * sin(angle));
    float sphereRadius = sphere.params0.w;

    LightSample lightSample;
    lightSample.position = sphere.params0.xyz + normal * sphereRadius;
    lightSample.normal = normal;
    lightSample.albedo = sphere.albedoEmission.xyz;
    lightSample.emission = sphere.albedoEmission.w;
    lightSample.area = 4.0 * PI * sphereRadius * sphereRadius;
    lightSample.valid = lightSample.area > 0.0;
    return lightSample;
}

LightSample sampleBoxEmitter(PrimitiveShape box, int sampleIndex, inout Sampler sampler) {
    vec3 size = box.params1.xyz - box.params0.xyz;
    float areaYZ = size.y * size.z;
    float areaXZ = size.x * size.z;
    float areaXY = size.x * size.y;
    float totalArea = 2.0 * (areaYZ + areaXZ + areaXY);
    float faceSample = (float(sampleIndex) + random(sampler)) /
        float(LIGHT_SAMPLES_PER_DIFFUSE_HIT);
    float choice = faceSample * totalArea;
    vec2 cell = vec2(sampleIndex % 2, sampleIndex / 2);
    vec2 uv = (cell + vec2(random(sampler), random(sampler))) * 0.5;

    LightSample lightSample;
    lightSample.area = totalArea;
    lightSample.albedo = box.albedoEmission.xyz;
    lightSample.emission = box.albedoEmission.w;
    lightSample.valid = totalArea > 0.0;

    if (choice < 2.0 * areaYZ) {
        bool positive = choice >= areaYZ;
        lightSample.position = vec3(positive ? box.params1.x : box.params0.x,
            mix(box.params0.y, box.params1.y, uv.x), mix(box.params0.z, box.params1.z, uv.y));
        lightSample.normal = vec3(positive ? 1.0 : -1.0, 0.0, 0.0);
    } else {
        choice -= 2.0 * areaYZ;
        if (choice < 2.0 * areaXZ) {
            bool positive = choice >= areaXZ;
            lightSample.position = vec3(mix(box.params0.x, box.params1.x, uv.x),
                positive ? box.params1.y : box.params0.y, mix(box.params0.z, box.params1.z, uv.y));
            lightSample.normal = vec3(0.0, positive ? 1.0 : -1.0, 0.0);
        } else {
            choice -= 2.0 * areaXZ;
            bool positive = choice >= areaXY;
            lightSample.position = vec3(mix(box.params0.x, box.params1.x, uv.x),
                mix(box.params0.y, box.params1.y, uv.y), positive ? box.params1.z : box.params0.z);
            lightSample.normal = vec3(0.0, 0.0, positive ? 1.0 : -1.0);
        }
    }
    return lightSample;
}

LightSample sampleEmissiveObject(int sampleIndex, inout Sampler sampler) {
    LightSample lightSample;
    lightSample.position = vec3(0.0);
    lightSample.normal = vec3(0.0);
    lightSample.albedo = vec3(0.0);
    lightSample.emission = 0.0;
    lightSample.area = 0.0;
    lightSample.valid = false;

    int lightCount = uEmitterCount;
    if (lightCount == 0)
        return lightSample;

    int selected = min(int(random(sampler) * float(lightCount)), lightCount - 1);
    EmitterRef emitter = emitters[selected];
    PrimitiveShape shape = primitives[emitter.data.x];
    if (int(shape.materialProperties.w) == PRIM_SPHERE)
        return sampleSphereEmitter(shape, sampleIndex, sampler);
    return sampleBoxEmitter(shape, sampleIndex, sampler);
}

bool traceOccluded(Ray ray, float maxDistance) {
    HitInfo planeHit;
    for (int i = 0; i < uPlaneCount; ++i) {
        if (intersectPlane(ray, planes[i], planeHit) && planeHit.t < maxDistance)
            return true;
    }

    if (!uUseBVH) {
        for (int i = 0; i < uPrimitiveCount; ++i)
            if (occludesPrimitive(ray, primitives[i], maxDistance))
                return true;
        for (int i = 0; i < uTriangleCount; ++i)
            if (occludesTriangle(ray, triangles[i], maxDistance))
                return true;
        return false;
    }

    int stack[64];
    int stackSize = 0;
    int nodeIndex = 0;
    while (nodeIndex >= 0) {
        if (nodeIndex >= uBVHNodeCount) {
            nodeIndex = stackSize > 0 ? stack[--stackSize] : -1;
            continue;
        }
        BVHNode node = bvhNodes[nodeIndex];
        float nodeNear;
        if (!intersectAABB(ray, node.boundsMin.xyz, node.boundsMax.xyz, maxDistance, nodeNear)) {
            nodeIndex = stackSize > 0 ? stack[--stackSize] : -1;
            continue;
        }
        if (node.data.z == -2) {
            for (int i = 0; i < node.data.w; ++i) {
                ivec4 primitive = bvhPrimitives[node.data.y + i].data;
                int index = primitive.y;
                bool hit = occludesByBVHRef(ray, primitive, maxDistance);
                if (hit)
                    return true;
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
                          bvhNodes[leftIndex].boundsMax.xyz, maxDistance, leftNear);
        bool hitRight = rightIndex >= 0 && rightIndex < uBVHNodeCount &&
            intersectAABB(ray, bvhNodes[rightIndex].boundsMin.xyz,
                          bvhNodes[rightIndex].boundsMax.xyz, maxDistance, rightNear);
        if (hitLeft && hitRight) {
            if (leftNear < rightNear) {
                if (stackSize < 64) stack[stackSize++] = rightIndex;
                nodeIndex = leftIndex;
            } else {
                if (stackSize < 64) stack[stackSize++] = leftIndex;
                nodeIndex = rightIndex;
            }
        } else if (hitLeft) nodeIndex = leftIndex;
        else if (hitRight) nodeIndex = rightIndex;
        else nodeIndex = stackSize > 0 ? stack[--stackSize] : -1;
    }
    return false;
}

