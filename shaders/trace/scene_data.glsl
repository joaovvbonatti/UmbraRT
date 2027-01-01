struct PrimitiveShape {
    vec4 params0;
    vec4 params1;
    vec4 albedoEmission;
    vec4 materialProperties; // w = PRIM_* kind
};

struct Plane {
    vec4 point;
    vec4 normal;
    vec4 albedoEmission;
    vec4 materialProperties;
    vec4 checkerAlbedoEmission;
    vec4 checkerMaterialProperties;
    vec4 shapeProperties;
};

struct Triangle {
    vec4 v0;
    vec4 v1;
    vec4 v2;
    vec4 n0;
    vec4 n1;
    vec4 n2;
    vec4 albedoEmission;
    vec4 materialProperties;
};

struct BVHNode {
    vec4 boundsMin;
    vec4 boundsMax;
    ivec4 data; // internal: left, right, -1, escape; leaf: escape, index, type, -1
};
struct BVHPrimitiveRef { ivec4 data; };

layout(std430, binding = 0) readonly buffer PrimitiveBuffer { PrimitiveShape primitives[]; };
layout(std430, binding = 1) readonly buffer PlaneBuffer { Plane planes[]; };
layout(std430, binding = 2) readonly buffer TriangleBuffer { Triangle triangles[]; };
layout(std430, binding = 3) readonly buffer BVHBuffer { BVHNode bvhNodes[]; };
struct EmitterRef { ivec4 data; };
layout(std430, binding = 4) readonly buffer EmitterBuffer { EmitterRef emitters[]; };
layout(std430, binding = 5) readonly buffer BVHPrimitiveBuffer { BVHPrimitiveRef bvhPrimitives[]; };

uniform ivec2 uResolution;
uniform ivec2 uTileOffset;
uniform int uPrimitiveCount;
uniform int uPlaneCount;
uniform int uTriangleCount;
uniform int uBVHNodeCount;
uniform int uEmitterCount;
uniform bool uUseBVH;
uniform int uFrame;
uniform int uSampleCount;
uniform float uMaxSampleLuminance;
uniform vec3 uCameraPosition;
uniform vec3 uCameraForward;
uniform vec3 uCameraRight;
uniform vec3 uCameraUp;
uniform float uCameraScale;
uniform float uApertureRadius;
uniform float uFocusDistance;
uniform vec3 uSkyColor;
uniform vec3 uSkyHorizon;
uniform float uSkyIntensity;
uniform int uMaxPathDepth;
uniform bool uFogEnabled;
uniform vec3 uFogColor;
uniform float uFogStart;
uniform float uFogEnd;

const float EPSILON = 0.001;
const vec3 TRIANGLE_ALBEDO = vec3(0.8);
const int MAX_DIFFUSE_BOUNCES = 10;
const int LIGHT_SAMPLES_PER_HIT = 2;
const int RUSSIAN_ROULETTE_START_DEPTH = 3;
const int MATERIAL_DIFFUSE = 0;
const int MATERIAL_METAL = 1;
const int MATERIAL_DIELECTRIC = 2;
const int MATERIAL_GLOSSY = 3;

// Primitive kinds. Must match PrimitiveKind in src/renderer/GpuScene.cpp.
const int PRIM_SPHERE = 0;
const int PRIM_BOX = 1;
const int PRIM_CYLINDER = 2;
const int PRIM_CONE = 3;
const int PRIM_CAPSULE = 4;
const int PRIM_TORUS = 5;
const int PRIM_PARABOLOID = 6;
const int PRIM_ELLIPSOID = 7;
const int PRIM_HYPERBOLIC_PARABOLOID = 8;
const int PRIM_HYPERBOLOID = 9;
const int PRIM_ELLIPTIC_PARABOLOID = 10;
const int PRIM_HYPERBOLOID_TWO_SHEETS = 11;
const int PRIM_PRISM = 12;
const int PRIM_PYRAMID = 13;
const int PRIM_CONE_FRUSTUM = 14;
const int PRIM_TRUNCATED_PRISM = 15;
const int PRIM_ROUNDED_BOX = 16;
// BVH leaf reference types (which buffer the index points into).
const int BVH_PRIMITIVE = 0;
const int BVH_TRIANGLE = 1;
const float PI = 3.14159265359;

