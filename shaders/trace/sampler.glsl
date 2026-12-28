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

vec3 sampleCosineHemisphere(vec3 normal, inout Sampler sampler) {
    float u1 = random(sampler);
    float u2 = random(sampler);
    float radius = sqrt(u1);
    float angle = 2.0 * PI * u2;
    vec3 localDirection = vec3(radius * cos(angle), radius * sin(angle), sqrt(1.0 - u1));

    vec3 helper = abs(normal.z) < 0.999 ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0);
    vec3 tangent = normalize(cross(helper, normal));
    vec3 bitangent = cross(normal, tangent);
    return normalize(tangent * localDirection.x + bitangent * localDirection.y + normal * localDirection.z);
}

vec3 sampleMetal(vec3 incomingDirection, vec3 normal, float roughness, inout Sampler sampler) {
    vec3 reflected = normalize(reflect(incomingDirection, normal));
    float metalRoughness = clamp(roughness, 0.0, 1.0);
    if (metalRoughness <= 0.0)
        return reflected;

    vec3 roughDirection = sampleCosineHemisphere(reflected, sampler);
    vec3 direction = normalize(mix(reflected, roughDirection, metalRoughness));
    return dot(direction, normal) > 0.0 ? direction : reflected;
}

float dielectricReflectance(float cosine, float ior) {
    float r0 = (1.0 - ior) / (1.0 + ior);
    r0 *= r0;
    return r0 + (1.0 - r0) * pow(1.0 - cosine, 5.0);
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

