float powerHeuristic(float pdfA, float pdfB) {
    float aSquared = pdfA * pdfA;
    float bSquared = pdfB * pdfB;
    return aSquared / max(aSquared + bSquared, 1e-20);
}

// Cook-Torrance GGX BRDF for a conductor, evaluated toward a light sample
// direction. A perfect mirror is a delta lobe: zero a.e. under light
// sampling, so its direct term stays BSDF-sampled only.
vec3 evalMetalGGX(vec3 incomingDirection, vec3 normal, vec3 albedo, float roughness, vec3 lightDirection) {
    if (clamp(roughness, 0.0, 1.0) <= 1e-4)
        return vec3(0.0);

    vec3 view = -incomingDirection;
    float ndv = dot(normal, view);
    float ndl = dot(normal, lightDirection);
    if (ndv <= EPSILON || ndl <= EPSILON)
        return vec3(0.0);

    vec3 halfVector = normalize(view + lightDirection);
    float ndh = dot(normal, halfVector);
    float vdh = dot(view, halfVector);
    if (ndh <= EPSILON || vdh <= EPSILON)
        return vec3(0.0);

    float alpha = ggxAlphaFromRoughness(roughness);
    float distribution = ggxDistribution(alpha, ndh);
    float geometry = smithGGX(ndv, alpha) * smithGGX(ndl, alpha);
    vec3 fresnel = fresnelSchlick(albedo, vdh);
    return fresnel * (distribution * geometry / (4.0 * ndv * ndl));
}

float evalMetalGGXPdf(vec3 incomingDirection, vec3 normal, float roughness, vec3 lightDirection) {
    if (clamp(roughness, 0.0, 1.0) <= 1e-4)
        return 0.0;

    vec3 halfVector = normalize(-incomingDirection + lightDirection);
    vec3 view = -incomingDirection;
    float alpha = ggxAlphaFromRoughness(roughness);
    return ggxReflectionPdf(alpha, dot(normal, halfVector), dot(view, halfVector));
}

// Solid-angle pdf of the glossy mixture sampling strategy (see
// sampleGlossy) evaluated toward a direction: the clamped view-Fresnel
// selection probability mixes the cosine diffuse pdf with the GGX
// reflection pdf. Used for MIS in both light sampling and BSDF sampling.
float evalGlossyPdf(vec3 incomingDirection, vec3 normal, float roughness, float ior, vec3 direction) {
    float ndv = dot(normal, -incomingDirection);
    if (ndv <= EPSILON)
        return 0.0;
    float pSpec = clamp(dielectricReflectance(ndv, max(ior, 1.0)), 0.0, 0.95);
    return pSpec * evalMetalGGXPdf(incomingDirection, normal, roughness, direction)
        + (1.0 - pSpec) * max(dot(normal, direction), 0.0) / PI;
}

vec3 estimateDirectEmitterLighting(HitInfo hit, vec3 incomingDirection, vec3 normal, float bsdfSurvivalProbability, inout Sampler sampler) {
    int lightCount = uEmitterCount;
    if (lightCount == 0)
        return vec3(0.0);

    vec3 directRadiance = vec3(0.0);
    for (int i = 0; i < LIGHT_SAMPLES_PER_HIT; ++i) {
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

        // BSDF value and pdf toward the light sample: Lambertian for
        // diffuse, Cook-Torrance GGX for metals, the layered diffuse +
        // GGX mixture for glossy. MIS weighs this light sampling
        // against sampling the same direction via the BSDF lobe.
        vec3 bsdfValue;
        float bsdfPdf;
        if (hit.materialType == MATERIAL_METAL) {
            bsdfValue = evalMetalGGX(incomingDirection, normal, hit.albedo, hit.roughness, direction);
            if (max(bsdfValue.r, max(bsdfValue.g, bsdfValue.b)) <= 0.0)
                continue;
            bsdfPdf = evalMetalGGXPdf(incomingDirection, normal, hit.roughness, direction)
                * bsdfSurvivalProbability;
        } else if (hit.materialType == MATERIAL_GLOSSY) {
            float fresnelView = dielectricReflectance(
                max(dot(normal, -incomingDirection), 0.0), max(hit.ior, 1.0));
            bsdfValue = hit.albedo / PI * (1.0 - fresnelView)
                + evalMetalGGX(incomingDirection, normal, vec3(dielectricF0(hit.ior)), hit.roughness, direction);
            if (max(bsdfValue.r, max(bsdfValue.g, bsdfValue.b)) <= 0.0)
                continue;
            bsdfPdf = evalGlossyPdf(incomingDirection, normal, hit.roughness, hit.ior, direction)
                * bsdfSurvivalProbability;
        } else {
            bsdfValue = hit.albedo / PI;
            bsdfPdf = surfaceCosine / PI * bsdfSurvivalProbability;
        }
        float misWeight = powerHeuristic(
            float(LIGHT_SAMPLES_PER_HIT) * lightPdf, bsdfPdf);

        Ray shadowRay;
        shadowRay.origin = hit.position + normal * (EPSILON * 2.0);
        shadowRay.direction = direction;
        if (traceOccluded(shadowRay, distance - EPSILON * 4.0))
            continue;

        float contribution = surfaceCosine / lightPdf * misWeight;
        directRadiance += bsdfValue * lightSample.albedo * lightSample.emission * contribution;
    }
    return directRadiance / float(LIGHT_SAMPLES_PER_HIT);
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

vec3 traceDiffusePath(Ray ray, inout Sampler sampler, out PrimaryHit primaryHit) {
    vec3 throughput = vec3(1.0);
    vec3 radiance = vec3(0.0);
    // -1 = primary ray missed (sky, unfogged); also the G-buffer sentinel.
    primaryHit.position = vec3(0.0);
    primaryHit.normal = vec3(0.0);
    primaryHit.albedo = vec3(0.0);
    primaryHit.distance = -1.0;
    primaryHit.roughness = 0.0;
    primaryHit.emission = 0.0;

    int diffuseBounceCount = 0;
    vec3 previousPosition = vec3(0.0);
    float previousBsdfPdf = 0.0;
    for (int depth = 0; depth < uMaxPathDepth; ++depth) {
        HitInfo hit;
        if (!traceClosestHit(ray, hit)) {
            radiance += throughput * skyRadiance(ray.direction);
            break;
        }
        if (depth == 0) {
            primaryHit.position = hit.position;
            primaryHit.normal = normalize(hit.normal);
            primaryHit.albedo = hit.albedo;
            primaryHit.distance = hit.t;
            primaryHit.roughness = hit.roughness;
            primaryHit.emission = hit.emission;
        }

        if (hit.emission > 0.0) {
            float misWeight = 1.0;
            int lightCount = uEmitterCount;
            // MIS against the previous bounce's BSDF sampling. Skipped for
            // delta lobes (pdf <= 0 sentinel: mirror metal, dielectric):
            // their emitter hits keep full weight.
            if (depth > 0 && previousBsdfPdf > 0.0 && hit.emitterArea > 0.0 && lightCount > 0) {
                vec3 toPrevious = hit.position - previousPosition;
                float distanceSquared = dot(toPrevious, toPrevious);
                float emitterCosine = abs(dot(hit.normal, -ray.direction));
                if (emitterCosine > 0.0) {
                    float lightPdf = distanceSquared /
                        (float(lightCount) * hit.emitterArea * emitterCosine);
                    misWeight = powerHeuristic(previousBsdfPdf,
                        float(LIGHT_SAMPLES_PER_HIT) * lightPdf);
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

        // Metals and glossy sample upfront because their continuation
        // weight is the GGX estimator weight (for metals albedo is
        // already its F0), which the Russian roulette below needs.
        // Diffuse/dielectric keep albedo.
        bool isMetal = hit.materialType == MATERIAL_METAL;
        bool isGlossy = hit.materialType == MATERIAL_GLOSSY;
        MetalSample metalSample;
        metalSample.direction = ray.direction;
        metalSample.weight = vec3(0.0);
        metalSample.pdf = 0.0;
        metalSample.valid = false;
        vec3 continuationWeight = hit.albedo;
        if (isMetal) {
            metalSample = sampleMetal(ray.direction, orientedNormal, hit.albedo, hit.roughness, sampler);
            continuationWeight = metalSample.weight;
        } else if (isGlossy) {
            metalSample = sampleGlossy(ray.direction, orientedNormal, hit.albedo, hit.roughness, hit.ior, sampler);
            continuationWeight = metalSample.weight;
        }

        float survivalProbability = 1.0;
        if (depth >= RUSSIAN_ROULETTE_START_DEPTH && depth + 1 < uMaxPathDepth) {
            vec3 continuationThroughput = throughput * continuationWeight;
            float maxThroughput = max(continuationThroughput.r,
                max(continuationThroughput.g, continuationThroughput.b));
            survivalProbability = clamp(maxThroughput, 0.05, 0.95);
        }

        if (hit.materialType == MATERIAL_DIFFUSE || isMetal || isGlossy)
            radiance += throughput * estimateDirectEmitterLighting(
                hit, ray.direction, orientedNormal, survivalProbability, sampler);

        throughput *= continuationWeight;

        vec3 incomingDirection = ray.direction;
        if (isMetal || isGlossy) {
            if (!metalSample.valid)
                break;
            ray.direction = metalSample.direction;
        } else if (hit.materialType == MATERIAL_DIELECTRIC)
            ray.direction = sampleDielectric(ray.direction, geometricNormal, hit.ior, hit.roughness, sampler);
        else
            ray.direction = sampleCosineHemisphere(orientedNormal, sampler);
        previousPosition = hit.position;
        if (hit.materialType == MATERIAL_DIFFUSE)
            previousBsdfPdf = max(dot(orientedNormal, ray.direction), 0.0) / PI * survivalProbability;
        else if (isMetal)
            previousBsdfPdf = metalSample.pdf * survivalProbability; // -1 = mirror delta
        else if (isGlossy)
            // Exact mixture pdf at the sampled direction, except for a
            // mirror-delta specular pick (negative pdf sentinel), which
            // keeps the delta treatment above.
            previousBsdfPdf = metalSample.pdf < 0.0
                ? metalSample.pdf * survivalProbability
                : evalGlossyPdf(incomingDirection, orientedNormal, hit.roughness, hit.ior, ray.direction)
                    * survivalProbability;
        else
            previousBsdfPdf = 0.0; // dielectric: delta reflection/refraction
        ray.origin = hit.position + ray.direction * (EPSILON * 2.0);
        if (!dielectric)
            ++diffuseBounceCount;

        if (survivalProbability < 1.0) {
            if (random(sampler) >= survivalProbability)
                break;
            throughput /= survivalProbability;
        }
    }

    return primaryHit.distance >= 0.0 ? applyFog(radiance, primaryHit.distance) : radiance;
}

vec3 clampSampleLuminance(vec3 radiance) {
    float luminance = dot(radiance, vec3(0.2126, 0.7152, 0.0722));
    if (luminance > uMaxSampleLuminance)
        radiance *= uMaxSampleLuminance / luminance;
    return radiance;
}
