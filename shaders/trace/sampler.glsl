struct Ray {
    vec3 origin;
    vec3 direction;
};

struct HitInfo {
    float t;
    vec3 position;
    vec3 normal;
    vec3 albedo;
    float emission;
    int materialType;
    float roughness;
    float ior;
    float emitterArea;
    bool hit;
};

// First-hit surface data of the primary ray, exported as G-buffer AOVs
// for the denoiser. distance = -1 (everything else zero) on a miss.
struct PrimaryHit {
    vec3 position;
    vec3 normal;
    vec3 albedo;
    float distance;
    float roughness;
    float emission;
};

struct LightSample {
    vec3 position;
    vec3 normal;
    vec3 albedo;
    float emission;
    float area;
    bool valid;
};

struct Sampler {
    uint pixelSeed;
    uint sobolValue0;
    uint sobolValue1;
    uint dimension;
};

uint pcgHash(uint value) {
    uint state = value * 747796405u + 2891336453u;
    uint word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}

uint sobolBits(uint index, uint dimension) {
    uint value = 0u;
    uint direction = 0x80000000u;
    while (index != 0u) {
        if ((index & 1u) != 0u)
            value ^= direction;
        index >>= 1u;
        if (dimension == 0u)
            direction >>= 1u;
        else
            direction ^= direction >> 1u;
    }
    return value;
}

float random(inout Sampler sampler) {
    uint dimension = sampler.dimension++;
    uint scramble = pcgHash(sampler.pixelSeed ^ (dimension * 0x9e3779b9u));
    uint sobolValue = (dimension & 1u) == 0u ? sampler.sobolValue0 : sampler.sobolValue1;
    uint value = sobolValue ^ scramble;
    return float(value >> 8u) * (1.0 / 16777216.0);
}

void buildTangentFrame(vec3 normal, out vec3 tangent, out vec3 bitangent) {
    vec3 helper = abs(normal.z) < 0.999 ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0);
    tangent = normalize(cross(helper, normal));
    bitangent = cross(normal, tangent);
}

vec3 sampleCosineHemisphere(vec3 normal, inout Sampler sampler) {
    float u1 = random(sampler);
    float u2 = random(sampler);
    float radius = sqrt(u1);
    float angle = 2.0 * PI * u2;
    vec3 localDirection = vec3(radius * cos(angle), radius * sin(angle), sqrt(1.0 - u1));

    vec3 tangent;
    vec3 bitangent;
    buildTangentFrame(normal, tangent, bitangent);
    return normalize(tangent * localDirection.x + bitangent * localDirection.y + normal * localDirection.z);
}

struct MetalSample {
    vec3 direction;
    vec3 weight;
    // Solid-angle pdf of the sampled direction. -1 = perfect-mirror delta
    // lobe (no finite pdf; MIS must be skipped), 0 = invalid sample.
    float pdf;
    bool valid;
};

vec3 fresnelSchlick(vec3 f0, float cosine) {
    float m = clamp(1.0 - cosine, 0.0, 1.0);
    return f0 + (1.0 - f0) * pow(m, 5.0);
}

float ggxAlphaFromRoughness(float roughness) {
    float clamped = clamp(roughness, 0.0, 1.0);
    return max(clamped * clamped, 1e-4);
}

float ggxDistribution(float alpha, float ndh) {
    float alphaSquared = alpha * alpha;
    float denominator = ndh * ndh * (alphaSquared - 1.0) + 1.0;
    return alphaSquared / (PI * denominator * denominator);
}

// Pdf (solid angle) of the reflection direction produced by sampling the
// half-vector from GGX: p(L) = D * (N.H) / (4 * (V.H)).
float ggxReflectionPdf(float alpha, float ndh, float vdh) {
    if (ndh <= 0.0 || vdh <= 0.0)
        return 0.0;
    return ggxDistribution(alpha, ndh) * ndh / (4.0 * vdh);
}

// Smith masking-shadowing G1 for GGX (separable: G = G1(V) * G1(L)).
float smithGGX(float ndotX, float alpha) {
    if (ndotX <= 0.0)
        return 0.0;
    float alphaSquared = alpha * alpha;
    float denominator = ndotX + sqrt(alphaSquared + (1.0 - alphaSquared) * ndotX * ndotX);
    return 2.0 * ndotX / denominator;
}

// Samples a half-vector from the GGX distribution (Walter et al. 2007)
// around the (arbitrary) tangent frame of the shading normal. Isotropic
// GGX needs no real surface tangents, unlike an anisotropic lobe.
vec3 sampleGGXHalfVector(vec3 normal, float alpha, inout Sampler sampler) {
    float u1 = random(sampler);
    float u2 = random(sampler);
    float phi = 2.0 * PI * u2;
    float cosTheta = sqrt((1.0 - u1) / (1.0 + (alpha * alpha - 1.0) * u1));
    float sinTheta = sqrt(max(0.0, 1.0 - cosTheta * cosTheta));

    vec3 tangent;
    vec3 bitangent;
    buildTangentFrame(normal, tangent, bitangent);
    vec3 localDirection = vec3(sinTheta * cos(phi), sinTheta * sin(phi), cosTheta);
    return normalize(tangent * localDirection.x + bitangent * localDirection.y + normal * localDirection.z);
}

// GGX conductor: samples the half-vector from GGX and reflects to get the
// outgoing direction. The weight is the Monte Carlo estimator
// BRDF * cos(L) / pdf(L); with the Cook-Torrance BRDF and the reflection
// Jacobian pdf(L) = D * (N.H) / (4 * (V.H)) the D and cos(L) terms cancel,
// leaving F * G * (V.H) / ((N.V) * (N.H)). Bounces that reflect below the
// surface (or behind a visible microfacet) are invalid: weight 0, the
// caller terminates the path (unbiased, no resampling).
MetalSample sampleMetal(vec3 incomingDirection, vec3 normal, vec3 albedo, float roughness, inout Sampler sampler) {
    MetalSample result;
    result.direction = normalize(reflect(incomingDirection, normal));
    result.weight = vec3(0.0);
    result.pdf = 0.0;
    result.valid = false;

    vec3 view = -incomingDirection;
    float ndv = dot(normal, view);
    if (ndv <= EPSILON)
        return result;

    float metalRoughness = clamp(roughness, 0.0, 1.0);
    if (metalRoughness <= 1e-4) {
        result.weight = fresnelSchlick(albedo, ndv);
        result.pdf = -1.0; // delta lobe: no finite pdf
        result.valid = true;
        return result;
    }

    float alpha = ggxAlphaFromRoughness(metalRoughness);
    vec3 halfVector = sampleGGXHalfVector(normal, alpha, sampler);
    float ndh = dot(normal, halfVector);
    float vdh = dot(view, halfVector);
    vec3 direction = normalize(reflect(incomingDirection, halfVector));
    float ndl = dot(normal, direction);
    if (ndh <= EPSILON || vdh <= EPSILON || ndl <= EPSILON)
        return result;

    float geometry = smithGGX(ndv, alpha) * smithGGX(ndl, alpha);
    result.direction = direction;
    result.weight = fresnelSchlick(albedo, vdh) * (geometry * vdh / (ndv * ndh));
    result.pdf = ggxReflectionPdf(alpha, ndh, vdh);
    result.valid = true;
    return result;
}

float dielectricReflectance(float cosine, float ior) {
    float r0 = (1.0 - ior) / (1.0 + ior);
    r0 *= r0;
    return r0 + (1.0 - r0) * pow(1.0 - cosine, 5.0);
}

float dielectricF0(float ior) {
    float r0 = (max(ior, 1.0) - 1.0) / (max(ior, 1.0) + 1.0);
    return r0 * r0;
}

// Glossy (opaque rough dielectric): a Lambert diffuse lobe scaled by
// (1 - F) layered with a GGX specular lobe whose F0 comes from the IOR.
// The lobe is chosen by sampling with probability pSpec (the clamped
// view Fresnel); weight/pdf are divided/multiplied by that probability
// so the estimator stays unbiased for the combined BSDF. The returned
// pdf is the chosen lobe's pdf times its selection probability (the
// exact mixture pdf is recomputed where MIS needs it).
MetalSample sampleGlossy(vec3 incomingDirection, vec3 normal, vec3 albedo, float roughness, float ior, inout Sampler sampler) {
    MetalSample result;
    result.direction = normalize(reflect(incomingDirection, normal));
    result.weight = vec3(0.0);
    result.pdf = 0.0;
    result.valid = false;

    vec3 view = -incomingDirection;
    float ndv = dot(normal, view);
    if (ndv <= EPSILON)
        return result;

    float safeIor = max(ior, 1.0);
    float fresnelView = dielectricReflectance(ndv, safeIor);
    float pSpec = clamp(fresnelView, 0.0, 0.95);

    if (random(sampler) < pSpec) {
        result = sampleMetal(incomingDirection, normal, vec3(dielectricF0(safeIor)), roughness, sampler);
        result.weight /= max(pSpec, 1e-4);
        result.pdf *= pSpec; // negative delta sentinel (mirror) is preserved
    } else {
        result.direction = sampleCosineHemisphere(normal, sampler);
        result.weight = albedo * ((1.0 - fresnelView) / max(1.0 - pSpec, 1e-4));
        result.pdf = max(dot(normal, result.direction), 0.0) / PI * (1.0 - pSpec);
        result.valid = true;
    }
    return result;
}

vec3 sampleDielectric(vec3 incomingDirection, vec3 geometricNormal, float ior, float roughness, inout Sampler sampler) {
    float safeIor = max(ior, 1.0);
    bool entering = dot(incomingDirection, geometricNormal) < 0.0;
    vec3 normal = entering ? geometricNormal : -geometricNormal;
    float eta = entering ? 1.0 / safeIor : safeIor;
    float cosine = min(dot(-incomingDirection, normal), 1.0);
    float sine = sqrt(max(0.0, 1.0 - cosine * cosine));
    bool totalInternalReflection = eta * sine > 1.0;

    bool reflected = totalInternalReflection || random(sampler) < dielectricReflectance(cosine, safeIor);
    vec3 idealDirection = reflected
        ? normalize(reflect(incomingDirection, normal))
        : normalize(refract(incomingDirection, normal, eta));
    float dielectricRoughness = clamp(roughness, 0.0, 1.0);
    if (dielectricRoughness <= 0.0)
        return idealDirection;

    vec3 perturbation = sampleCosineHemisphere(idealDirection, sampler);
    vec3 roughDirection = normalize(mix(idealDirection, perturbation, dielectricRoughness));
    bool staysOnCorrectSide = reflected
        ? dot(roughDirection, normal) > 0.0
        : dot(roughDirection, normal) < 0.0;
    return staysOnCorrectSide ? roughDirection : idealDirection;
}

