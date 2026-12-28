bool intersectSphere(Ray ray, PrimitiveShape sphere, out HitInfo result) {
    vec3 origin = ray.origin;
    vec3 direction = ray.direction;
    vec3 oc = origin - sphere.params0.xyz;
    float a = dot(direction, direction);
    float halfB = dot(oc, direction);
    float c = dot(oc, oc) - sphere.params0.w * sphere.params0.w;
    float discriminant = halfB * halfB - a * c;
    if (discriminant < 0.0)
        return false;

    float root = sqrt(discriminant);
    float t = (-halfB - root) / a;
    if (t <= EPSILON)
        t = (-halfB + root) / a;
    if (t <= EPSILON)
        return false;

    result.t = t;
    result.position = origin + direction * t;
    result.normal = normalize(result.position - sphere.params0.xyz);
    result.albedo = sphere.albedoEmission.xyz;
    result.emission = sphere.albedoEmission.w;
    result.materialType = int(sphere.materialProperties.x);
    result.roughness = sphere.materialProperties.y;
    result.ior = sphere.materialProperties.z;
    result.emitterArea = 4.0 * PI * sphere.params0.w * sphere.params0.w;
    result.hit = true;
    return true;
}

bool intersectPlane(Ray ray, Plane plane, out HitInfo result) {
    vec3 origin = ray.origin;
    vec3 direction = ray.direction;
    float denominator = dot(direction, plane.normal.xyz);
    if (abs(denominator) < 0.0001)
        return false;
    float t = dot(plane.point.xyz - origin, plane.normal.xyz) / denominator;
    if (t <= EPSILON)
        return false;

    result.t = t;
    result.position = origin + direction * t;
    result.normal = normalize(plane.normal.xyz);
    int shapeType = int(plane.shapeProperties.x);
    vec3 n = result.normal;
    vec3 tangent = normalize(cross(n, abs(n.y) < 0.9 ? vec3(0, 1, 0) : vec3(1, 0, 0)));
    vec3 bitangent = cross(n, tangent);
    vec3 relative = result.position - plane.point.xyz;
    float localX = dot(relative, tangent);
    float localY = dot(relative, bitangent);
    if (shapeType == 1 && localX*localX + localY*localY > plane.shapeProperties.y*plane.shapeProperties.y)
        return false;
    if (shapeType == 2 && (abs(localX) > plane.shapeProperties.y || abs(localY) > plane.shapeProperties.z))
        return false;
    bool useChecker = false;
    float checkerScale = plane.checkerMaterialProperties.w;
    if (checkerScale > 0.0 && shapeType == 0) {
        ivec2 cell = ivec2(floor(dot(relative, tangent) / checkerScale),
                           floor(dot(relative, bitangent) / checkerScale));
        useChecker = ((cell.x + cell.y) & 1) != 0;
    }
    result.albedo = useChecker ? plane.checkerAlbedoEmission.xyz : plane.albedoEmission.xyz;
    result.emission = useChecker ? plane.checkerAlbedoEmission.w : plane.albedoEmission.w;
    vec4 properties = useChecker ? plane.checkerMaterialProperties : plane.materialProperties;
    result.materialType = int(properties.x);
    result.roughness = properties.y;
    result.ior = properties.z;
    result.emitterArea = 0.0;
    result.hit = true;
    return true;
}

bool intersectCylinder(Ray ray, PrimitiveShape cylinder, out HitInfo result) {
    float radius = max(cylinder.params0.w, 0.0);
    float halfHeight = max(cylinder.params1.x, 0.0) * 0.5;
    vec3 localOrigin = ray.origin - cylinder.params0.xyz;
    float a = ray.direction.x * ray.direction.x + ray.direction.z * ray.direction.z;
    float bestT = 1e30;
    vec3 bestNormal = vec3(0.0);
    if (a > 1e-8) {
        float b = localOrigin.x * ray.direction.x + localOrigin.z * ray.direction.z;
        float c = localOrigin.x * localOrigin.x + localOrigin.z * localOrigin.z - radius * radius;
        float discriminant = b * b - a * c;
        if (discriminant >= 0.0) {
            float root = sqrt(discriminant);
            for (int side = 0; side < 2; ++side) {
                float t = (-b + (side == 0 ? -root : root)) / a;
                float y = localOrigin.y + t * ray.direction.y;
                if (t > EPSILON && t < bestT && abs(y) <= halfHeight) {
                    bestT = t;
                    vec3 p = localOrigin + t * ray.direction;
                    bestNormal = normalize(vec3(p.x, 0.0, p.z));
                }
            }
        }
    }
    if (abs(ray.direction.y) > 1e-8) {
        for (int cap = 0; cap < 2; ++cap) {
            float y = cap == 0 ? -halfHeight : halfHeight;
            float t = (y - localOrigin.y) / ray.direction.y;
            vec3 p = localOrigin + t * ray.direction;
            if (t > EPSILON && t < bestT && dot(p.xz, p.xz) <= radius * radius) {
                bestT = t;
                bestNormal = vec3(0.0, cap == 0 ? -1.0 : 1.0, 0.0);
            }
        }
    }
    if (bestT == 1e30) return false;
    result.t = bestT;
    result.position = ray.origin + ray.direction * bestT;
    result.normal = bestNormal;
    result.albedo = cylinder.albedoEmission.xyz;
    result.emission = cylinder.albedoEmission.w;
    result.materialType = int(cylinder.materialProperties.x);
    result.roughness = cylinder.materialProperties.y;
    result.ior = cylinder.materialProperties.z;
    result.emitterArea = 0.0;
    result.hit = true;
    return true;
}

bool intersectCone(Ray ray, PrimitiveShape cone, out HitInfo result) {
    float radius = max(cone.params0.w, 0.0);
    float height = max(cone.params1.x, 0.0);
    if (radius <= 0.0 || height <= 0.0) return false;
    vec3 o = ray.origin - cone.params0.xyz;
    float halfH = height * 0.5;
    float k = radius / height;
    float q = halfH - o.y;
    float dy = -ray.direction.y;
    float a = dot(ray.direction.xz, ray.direction.xz) - k*k*dy*dy;
    float b = 2.0 * (dot(o.xz, ray.direction.xz) - k*k*q*dy);
    float c = dot(o.xz, o.xz) - k*k*q*q;
    float best = 1e30;
    vec3 normal = vec3(0.0);
    if (abs(a) > 1e-8) {
        float disc = b*b - 4.0*a*c;
        if (disc >= 0.0) {
            float roots[2] = float[2]((-b-sqrt(disc))/(2.0*a), (-b+sqrt(disc))/(2.0*a));
            for (int i=0; i<2; ++i) {
                float t = roots[i];
                vec3 p = o + ray.direction*t;
                if (t > EPSILON && t < best && p.y >= -halfH && p.y <= halfH) {
                    best = t;
                    normal = normalize(vec3(p.x, k*k*(halfH-p.y), p.z));
                }
            }
        }
    }
    if (abs(ray.direction.y) > 1e-8) {
        float t = (-halfH-o.y)/ray.direction.y;
        vec3 p = o + ray.direction*t;
        if (t > EPSILON && t < best && dot(p.xz,p.xz) <= radius*radius) {
            best=t; normal=vec3(0,-1,0);
        }
    }
    if (best == 1e30) return false;
    result.t=best; result.position=ray.origin+ray.direction*best; result.normal=normal;
    result.albedo=cone.albedoEmission.xyz; result.emission=cone.albedoEmission.w;
    result.materialType=int(cone.materialProperties.x); result.roughness=cone.materialProperties.y;
    result.ior=cone.materialProperties.z; result.emitterArea=0.0; result.hit=true;
    return true;
}

bool intersectCapsule(Ray ray, PrimitiveShape capsule, out HitInfo result) {
    float radius=max(capsule.params0.w,0.0);
    if (radius <= 0.0) return false;
    float halfSegment=max(max(capsule.params1.x,2.0*radius)*0.5-radius,0.0);
    vec3 o=ray.origin-capsule.params0.xyz;
    float best=1e30; vec3 normal=vec3(0.0);
    float a=dot(ray.direction.xz,ray.direction.xz);
    if (a>1e-8) {
        float b=dot(o.xz,ray.direction.xz);
        float c=dot(o.xz,o.xz)-radius*radius;
        float disc=b*b-a*c;
        if (disc>=0.0) for(int i=0;i<2;++i) {
            float t=(-b+(i==0?-sqrt(disc):sqrt(disc)))/a;
            float y=o.y+t*ray.direction.y;
            if(t>EPSILON && t<best && abs(y)<=halfSegment) {
                best=t; vec3 p=o+t*ray.direction; normal=normalize(vec3(p.x,0,p.z));
            }
        }
    }
    for(int cap=0;cap<2;++cap) {
        float centerY=cap==0?-halfSegment:halfSegment;
        vec3 oc=o-vec3(0,centerY,0);
        float b=dot(oc,ray.direction); float c=dot(oc,oc)-radius*radius;
        float disc=b*b-dot(ray.direction,ray.direction)*c;
        if(disc<0.0) continue;
        for(int side=0;side<2;++side) {
            float t=(-b+(side==0?-sqrt(disc):sqrt(disc)))/dot(ray.direction,ray.direction);
            vec3 p=o+t*ray.direction;
            bool correctHemisphere=cap==0?p.y<=-halfSegment:p.y>=halfSegment;
            if(t>EPSILON && t<best && correctHemisphere) { best=t; normal=normalize(p-vec3(0,centerY,0)); }
        }
    }
    if(best==1e30) return false;
    result.t=best; result.position=ray.origin+ray.direction*best;
    result.normal=normal; result.albedo=capsule.albedoEmission.xyz; result.emission=capsule.albedoEmission.w;
    result.materialType=int(capsule.materialProperties.x); result.roughness=capsule.materialProperties.y;
    result.ior=capsule.materialProperties.z; result.emitterArea=0.0; result.hit=true;
    return true;
}

bool intersectEllipsoid(Ray ray, PrimitiveShape ellipsoid, out HitInfo result) {
    vec3 radii=max(ellipsoid.params1.xyz,vec3(0.001));
    vec3 o=(ray.origin-ellipsoid.params0.xyz)/radii;
    vec3 d=ray.direction/radii;
    float a=dot(d,d), b=dot(o,d), c=dot(o,o)-1.0;
    float disc=b*b-a*c;
    if(disc<0.0) return false;
    float root=sqrt(disc);
    float t=(-b-root)/a;
    if(t<=EPSILON) t=(-b+root)/a;
    if(t<=EPSILON) return false;
    vec3 localPoint=(ray.origin+ray.direction*t-ellipsoid.params0.xyz)/radii;
    result.t=t; result.position=ray.origin+ray.direction*t;
    result.normal=normalize(localPoint/radii);
    result.albedo=ellipsoid.albedoEmission.xyz; result.emission=ellipsoid.albedoEmission.w;
    result.materialType=int(ellipsoid.materialProperties.x); result.roughness=ellipsoid.materialProperties.y;
    result.ior=ellipsoid.materialProperties.z; result.emitterArea=0.0; result.hit=true;
    return true;
}

bool intersectBox(Ray ray, PrimitiveShape box, out HitInfo result) {
    vec3 origin = ray.origin;
    vec3 direction = ray.direction;
    vec3 inverseDirection = 1.0 / direction;
    vec3 t0 = (box.params0.xyz - origin) * inverseDirection;
    vec3 t1 = (box.params1.xyz - origin) * inverseDirection;
    vec3 tMin = min(t0, t1);
    vec3 tMax = max(t0, t1);
    float nearT = max(max(tMin.x, tMin.y), tMin.z);
    float farT = min(min(tMax.x, tMax.y), tMax.z);
    if (nearT > farT || farT <= EPSILON)
        return false;
    float t = nearT > EPSILON ? nearT : farT;
    vec3 position = origin + direction * t;
    vec3 normal;
    const float normalEpsilon = 0.0001;
    if (abs(position.x - box.params0.x) < normalEpsilon)
        normal = vec3(-1.0, 0.0, 0.0);
    else if (abs(position.x - box.params1.x) < normalEpsilon)
        normal = vec3(1.0, 0.0, 0.0);
    else if (abs(position.y - box.params0.y) < normalEpsilon)
        normal = vec3(0.0, -1.0, 0.0);
    else if (abs(position.y - box.params1.y) < normalEpsilon)
        normal = vec3(0.0, 1.0, 0.0);
    else if (abs(position.z - box.params0.z) < normalEpsilon)
        normal = vec3(0.0, 0.0, -1.0);
    else
        normal = vec3(0.0, 0.0, 1.0);

    result.t = t;
    result.position = position;
    result.normal = normal;
    result.albedo = box.albedoEmission.xyz;
    result.emission = box.albedoEmission.w;
    result.materialType = int(box.materialProperties.x);
    result.roughness = box.materialProperties.y;
    result.ior = box.materialProperties.z;
    vec3 boxSize = box.params1.xyz - box.params0.xyz;
    result.emitterArea = 2.0 * (boxSize.x * boxSize.y + boxSize.x * boxSize.z + boxSize.y * boxSize.z);
    result.hit = true;
    return true;
}

bool intersectTriangle(Ray ray, Triangle triangle, out HitInfo result) {
    vec3 origin = ray.origin;
    vec3 direction = ray.direction;
    vec3 v0 = triangle.v0.xyz;
    vec3 edge1 = triangle.v1.xyz - v0;
    vec3 edge2 = triangle.v2.xyz - v0;
    vec3 h = cross(direction, edge2);
    float determinant = dot(edge1, h);
    if (abs(determinant) < EPSILON)
        return false;
    float inverseDeterminant = 1.0 / determinant;
    vec3 s = origin - v0;
    float u = inverseDeterminant * dot(s, h);
    if (u < 0.0 || u > 1.0)
        return false;
    vec3 q = cross(s, edge1);
    float v = inverseDeterminant * dot(direction, q);
    if (v < 0.0 || u + v > 1.0)
        return false;
    float t = inverseDeterminant * dot(edge2, q);
    if (t <= EPSILON)
        return false;

    float w = 1.0 - u - v;
    vec3 interpolatedNormal = triangle.n0.xyz * w + triangle.n1.xyz * u + triangle.n2.xyz * v;
    if (dot(interpolatedNormal, interpolatedNormal) < EPSILON * EPSILON)
        interpolatedNormal = cross(edge1, edge2);

    result.t = t;
    result.position = origin + direction * t;
    result.normal = normalize(interpolatedNormal);
    result.albedo = triangle.albedoEmission.xyz;
    result.emission = triangle.albedoEmission.w;
    result.materialType = int(triangle.materialProperties.x);
    result.roughness = triangle.materialProperties.y;
    result.ior = triangle.materialProperties.z;
    result.emitterArea = 0.0;
    result.hit = true;
    return true;
}

