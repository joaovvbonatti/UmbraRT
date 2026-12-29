float powerHeuristic(float pdfA, float pdfB) {
    float aSquared = pdfA * pdfA;
    float bSquared = pdfB * pdfB;
    return aSquared / max(aSquared + bSquared, 1e-20);
}

vec3 estimateDirectEmitterLighting(HitInfo hit, vec3 normal, float bsdfSurvivalProbability, inout Sampler sampler) {
    int lightCount = uEmitterCount;
    if (lightCount == 0)
        return vec3(0.0);

    vec3 directRadiance = vec3(0.0);
    for (int i = 0; i < LIGHT_SAMPLES_PER_DIFFUSE_HIT; ++i) {
        LightSample lightSample = sampleEmissiveObject(i, sampler);
        if (!lightSample.valid)
            continue;

        vec3 toLight = lightSample.position - hit.position;
        float distanceSquared = dot(toLight, toLight);
        if (distanceSquared <= EPSILON * EPSILON)
            continue;

        float distance = sqrt(distanceSquared);
        vec3 direction = toLight / distance;
        float surfaceCosine = max(dot(normal, direction), 0.0);
        float emitterCosine = abs(dot(lightSample.normal, -direction));
        if (surfaceCosine <= 0.0 || emitterCosine <= 0.0)
            continue;

        float lightPdf = distanceSquared /
            (float(lightCount) * lightSample.area * emitterCosine);
        float bsdfPdf = surfaceCosine / PI * bsdfSurvivalProbability;
        float misWeight = powerHeuristic(
            float(LIGHT_SAMPLES_PER_DIFFUSE_HIT) * lightPdf, bsdfPdf);

        Ray shadowRay;
        shadowRay.origin = hit.position + normal * (EPSILON * 2.0);
        shadowRay.direction = direction;
        if (traceOccluded(shadowRay, distance - EPSILON * 4.0))
            continue;

        float contribution = surfaceCosine / PI / lightPdf * misWeight;
        directRadiance += hit.albedo * lightSample.albedo * lightSample.emission * contribution;
    }
    return directRadiance / float(LIGHT_SAMPLES_PER_DIFFUSE_HIT);
}

vec3 skyRadiance(vec3 direction) {
    float height = max(direction.y, 0.0);
    float blend = sqrt(height);
    return mix(uSkyHorizon, uSkyColor, blend) * uSkyIntensity;
}

// Simple distance fog (not volumetric): blends the finished radiance of the
// primary ray toward uFogColor based on the distance from the camera to the
// first surface hit, so it inherently follows the camera. Misses (sky) are
// left untouched; set uFogColor to the sky horizon color for a seamless blend.
vec3 applyFog(vec3 radiance, float distance) {
    if (!uFogEnabled)
        return radiance;
    float range = max(uFogEnd - uFogStart, 1e-4);
    float factor = clamp((distance - uFogStart) / range, 0.0, 1.0);
    factor = factor * factor * (3.0 - 2.0 * factor); // smoothstep the linear ramp
    return mix(radiance, uFogColor, factor);
}

vec3 traceDiffusePath(Ray ray, inout Sampler sampler) {
    vec3 throughput = vec3(1.0);
    vec3 radiance = vec3(0.0);
    float primaryDistance = -1.0; // -1 = primary ray missed (sky, unfogged)

    int diffuseBounceCount = 0;
    bool previousWasDiffuse = false;
    vec3 previousPosition = vec3(0.0);
    float previousBsdfPdf = 0.0;
    for (int depth = 0; depth < uMaxPathDepth; ++depth) {
        HitInfo hit;
        if (!traceClosestHit(ray, hit)) {
            radiance += throughput * skyRadiance(ray.direction);
            break;
        }
        if (depth == 0)
            primaryDistance = hit.t;

        if (hit.emission > 0.0) {
            float misWeight = 1.0;
            int lightCount = uEmitterCount;
            if (depth > 0 && previousWasDiffuse && hit.emitterArea > 0.0 && lightCount > 0) {
                vec3 toPrevious = hit.position - previousPosition;
                float distanceSquared = dot(toPrevious, toPrevious);
                float emitterCosine = abs(dot(hit.normal, -ray.direction));
                if (emitterCosine > 0.0) {
                    float lightPdf = distanceSquared /
                        (float(lightCount) * hit.emitterArea * emitterCosine);
                    misWeight = powerHeuristic(previousBsdfPdf,
                        float(LIGHT_SAMPLES_PER_DIFFUSE_HIT) * lightPdf);
                }
            }
            radiance += throughput * hit.albedo * hit.emission * misWeight;
            break;
        }

        bool dielectric = hit.materialType == MATERIAL_DIELECTRIC;
        if (!dielectric && diffuseBounceCount >= MAX_DIFFUSE_BOUNCES)
            break;

        vec3 geometricNormal = normalize(hit.normal);
        vec3 orientedNormal = dot(ray.direction, geometricNormal) < 0.0
            ? geometricNormal : -geometricNormal;

        // Metals sample upfront because their continuation weight is the
        // GGX estimator weight (albedo is already its F0), which the
        // Russian roulette below needs. Diffuse/dielectric keep albedo.
        bool isMetal = hit.materialType == MATERIAL_METAL;
        MetalSample metalSample;
        metalSample.direction = ray.direction;
        metalSample.weight = vec3(0.0);
        metalSample.valid = false;
        vec3 continuationWeight = hit.albedo;
        if (isMetal) {
            metalSample = sampleMetal(ray.direction, orientedNormal, hit.albedo, hit.roughness, sampler);
            continuationWeight = metalSample.weight;
        }

        float survivalProbability = 1.0;
        if (depth >= RUSSIAN_ROULETTE_START_DEPTH && depth + 1 < uMaxPathDepth) {
            vec3 continuationThroughput = throughput * continuationWeight;
            float maxThroughput = max(continuationThroughput.r,
                max(continuationThroughput.g, continuationThroughput.b));
            survivalProbability = clamp(maxThroughput, 0.05, 0.95);
        }

        if (hit.materialType == MATERIAL_DIFFUSE)
            radiance += throughput * estimateDirectEmitterLighting(
                hit, orientedNormal, survivalProbability, sampler);

        throughput *= continuationWeight;

        if (isMetal) {
            if (!metalSample.valid)
                break;
            ray.direction = metalSample.direction;
        } else if (hit.materialType == MATERIAL_DIELECTRIC)
            ray.direction = sampleDielectric(ray.direction, geometricNormal, hit.ior, hit.roughness, sampler);
        else
            ray.direction = sampleCosineHemisphere(orientedNormal, sampler);
        previousWasDiffuse = hit.materialType == MATERIAL_DIFFUSE;
        previousPosition = hit.position;
        previousBsdfPdf = previousWasDiffuse
            ? max(dot(orientedNormal, ray.direction), 0.0) / PI * survivalProbability
            : 0.0;
        ray.origin = hit.position + ray.direction * (EPSILON * 2.0);
        if (!dielectric)
            ++diffuseBounceCount;

        if (survivalProbability < 1.0) {
            if (random(sampler) >= survivalProbability)
                break;
            throughput /= survivalProbability;
        }
    }

    return primaryDistance >= 0.0 ? applyFog(radiance, primaryDistance) : radiance;
}

vec3 clampSampleLuminance(vec3 radiance) {
    float luminance = dot(radiance, vec3(0.2126, 0.7152, 0.0722));
    if (luminance > uMaxSampleLuminance)
        radiance *= uMaxSampleLuminance / luminance;
    return radiance;
}
