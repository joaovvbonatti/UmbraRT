float torusDistance(vec3 p, float majorRadius, float minorRadius) {
    vec2 q = vec2(length(p.xz) - majorRadius, p.y);
    return length(q) - minorRadius;
}

bool intersectTorus(Ray ray, PrimitiveShape torus, out HitInfo result) {
    float majorRadius = max(torus.params0.w, 0.0);
    float minorRadius = max(torus.params1.x, 0.0);
    if (majorRadius <= 0.0 || minorRadius <= 0.0) return false;
    vec3 o = ray.origin - torus.params0.xyz;
    float t = 0.0;
    bool found = false;
    for (int step = 0; step < 192; ++step) {
        vec3 p = o + ray.direction * t;
        float distanceToSurface = torusDistance(p, majorRadius, minorRadius);
        if (abs(distanceToSurface) < max(0.0005, t * 0.00002)) { found = true; break; }
        if (t > 1000.0) break;
        t += max(abs(distanceToSurface) * 0.8, 0.0005);
    }
    if (!found || t <= EPSILON) return false;
    vec3 p = o + ray.direction * t;
    const float e = 0.001;
    vec3 gradient = vec3(
        torusDistance(p + vec3(e,0,0), majorRadius, minorRadius) - torusDistance(p - vec3(e,0,0), majorRadius, minorRadius),
        torusDistance(p + vec3(0,e,0), majorRadius, minorRadius) - torusDistance(p - vec3(0,e,0), majorRadius, minorRadius),
        torusDistance(p + vec3(0,0,e), majorRadius, minorRadius) - torusDistance(p - vec3(0,0,e), majorRadius, minorRadius));
    result.t=t; result.position=ray.origin+ray.direction*t; result.normal=normalize(gradient);
    result.albedo=torus.albedoEmission.xyz; result.emission=torus.albedoEmission.w;
    result.materialType=int(torus.materialProperties.x); result.roughness=torus.materialProperties.y;
    result.ior=torus.materialProperties.z; result.emitterArea=0.0; result.hit=true;
    return true;
}

void regularPolyFace(PrimitiveShape shape, int face, bool pyramid, out vec3 point, out vec3 normal) {
    int sides=clamp(int(shape.params1.y+0.5),3,16);
    float radius=max(shape.params0.w,0.0), halfHeight=max(shape.params1.x,0.0)*0.5;
    if(face==0) { point=vec3(0,-halfHeight,0); normal=vec3(0,-1,0); return; }
    if(!pyramid && face==1) { point=vec3(0,halfHeight,0); normal=vec3(0,1,0); return; }
    int sideIndex=face-(pyramid?1:2);
    float angle0=2.0*PI*float(sideIndex)/float(sides);
    float angle1=2.0*PI*float(sideIndex+1)/float(sides);
    vec3 bottom0=vec3(radius*cos(angle0),-halfHeight,radius*sin(angle0));
    vec3 bottom1=vec3(radius*cos(angle1),-halfHeight,radius*sin(angle1));
    float topRadius=pyramid?0.0:max(shape.params1.z,0.0);
    vec3 top0=vec3(topRadius*cos(angle0),halfHeight,topRadius*sin(angle0));
    point=bottom0;
    if(pyramid) {
        normal=normalize(cross(top0-bottom0,bottom1-bottom0));
        if(dot(normal,vec3(0,-halfHeight*0.25,0)-point)>0.0) normal=-normal;
    } else {
        normal=normalize(cross(top0-bottom0,bottom1-bottom0));
        if(dot(normal,-point)>0.0) normal=-normal;
    }
}

bool intersectConeFrustum(Ray ray, PrimitiveShape frustum, out HitInfo result) {
    float bottomRadius=max(frustum.params0.w,0.0);
    float topRadius=max(frustum.params1.y,0.0);
    float height=max(frustum.params1.x,0.0);
    if(height<=0.0 || (bottomRadius<=0.0 && topRadius<=0.0)) return false;
    float halfH=height*0.5, slope=(topRadius-bottomRadius)/height;
    vec3 o=ray.origin-frustum.params0.xyz;
    float radiusAtOrigin=bottomRadius+slope*(o.y+halfH);
    float a=dot(ray.direction.xz,ray.direction.xz)-slope*slope*ray.direction.y*ray.direction.y;
    float b=2.0*(dot(o.xz,ray.direction.xz)-radiusAtOrigin*slope*ray.direction.y);
    float c=dot(o.xz,o.xz)-radiusAtOrigin*radiusAtOrigin;
    float roots[2]; int rootCount=0;
    if(abs(a)<1e-8) { if(abs(b)<1e-8) return false; roots[0]=-c/b; rootCount=1; }
    else {
        float disc=b*b-4.0*a*c; if(disc<0.0) return false;
        roots[0]=(-b-sqrt(disc))/(2.0*a); roots[1]=(-b+sqrt(disc))/(2.0*a); rootCount=2;
    }
    float best=1e30; vec3 normal=vec3(0.0);
    for(int i=0;i<rootCount;++i) {
        float t=roots[i]; vec3 p=o+t*ray.direction;
        if(t>EPSILON && t<best && abs(p.y)<=halfH) {
            float r=bottomRadius+slope*(p.y+halfH);
            best=t; normal=normalize(vec3(p.x,-r*slope,p.z));
        }
    }
    if(abs(ray.direction.y)>1e-8) for(int cap=0;cap<2;++cap) {
        float y=cap==0?-halfH:halfH, r=cap==0?bottomRadius:topRadius;
        float t=(y-o.y)/ray.direction.y; vec3 p=o+t*ray.direction;
        if(t>EPSILON && t<best && dot(p.xz,p.xz)<=r*r) { best=t; normal=vec3(0,cap==0?-1:1,0); }
    }
    if(best==1e30) return false;
    result.t=best; result.position=ray.origin+ray.direction*best; result.normal=normal;
    result.albedo=frustum.albedoEmission.xyz; result.emission=frustum.albedoEmission.w;
    result.materialType=int(frustum.materialProperties.x); result.roughness=frustum.materialProperties.y;
    result.ior=frustum.materialProperties.z; result.emitterArea=0.0; result.hit=true;
    return true;
}

float roundedBoxDistance(vec3 p, vec3 halfSize, float radius) {
    vec3 q=abs(p)-(halfSize-vec3(radius));
    return length(max(q,vec3(0.0)))+min(max(q.x,max(q.y,q.z)),0.0)-radius;
}

bool intersectRoundedBox(Ray ray, PrimitiveShape box, out HitInfo result) {
    vec3 halfSize=max(box.params1.xyz*0.5,vec3(0.001));
    float radius=clamp(box.params0.w,0.0,min(halfSize.x,min(halfSize.y,halfSize.z)));
    vec3 o=ray.origin-box.params0.xyz;
    float t=0.0; bool found=false;
    for(int step=0;step<192;++step) {
        float d=roundedBoxDistance(o+ray.direction*t,halfSize,radius);
        if(abs(d)<max(0.0005,t*0.00002)) { found=true; break; }
        if(t>1000.0) break;
        t+=max(abs(d)*0.8,0.0005);
    }
    if(!found || t<=EPSILON) return false;
    vec3 p=o+ray.direction*t; const float e=0.001;
    vec3 gradient=vec3(
        roundedBoxDistance(p+vec3(e,0,0),halfSize,radius)-roundedBoxDistance(p-vec3(e,0,0),halfSize,radius),
        roundedBoxDistance(p+vec3(0,e,0),halfSize,radius)-roundedBoxDistance(p-vec3(0,e,0),halfSize,radius),
        roundedBoxDistance(p+vec3(0,0,e),halfSize,radius)-roundedBoxDistance(p-vec3(0,0,e),halfSize,radius));
    result.t=t; result.position=ray.origin+ray.direction*t; result.normal=normalize(gradient);
    result.albedo=box.albedoEmission.xyz; result.emission=box.albedoEmission.w;
    result.materialType=int(box.materialProperties.x); result.roughness=box.materialProperties.y;
    result.ior=box.materialProperties.z; result.emitterArea=0.0; result.hit=true;
    return true;
}

bool intersectRegularPolyhedron(Ray ray, PrimitiveShape shape, bool pyramid, out HitInfo result) {
    int sides=clamp(int(shape.params1.y+0.5),3,16);
    int faceCount=sides+(pyramid?1:2);
    vec3 localOrigin=ray.origin-shape.params0.xyz;
    float best=1e30; vec3 bestNormal=vec3(0.0);
    for(int face=0;face<18;++face) {
        if(face>=faceCount) break;
        vec3 facePoint, faceNormal;
        regularPolyFace(shape,face,pyramid,facePoint,faceNormal);
        float denominator=dot(ray.direction,faceNormal);
        if(abs(denominator)<1e-8) continue;
        float t=dot(facePoint-localOrigin,faceNormal)/denominator;
        if(t<=EPSILON || t>=best) continue;
        vec3 hitPoint=localOrigin+ray.direction*t;
        bool inside=true;
        for(int other=0;other<18;++other) {
            if(other>=faceCount) break;
            vec3 otherPoint, otherNormal;
            regularPolyFace(shape,other,pyramid,otherPoint,otherNormal);
            if(dot(hitPoint-otherPoint,otherNormal)>0.0001) { inside=false; break; }
        }
        if(inside) { best=t; bestNormal=faceNormal; }
    }
    if(best==1e30) return false;
    result.t=best; result.position=ray.origin+ray.direction*best; result.normal=bestNormal;
    result.albedo=shape.albedoEmission.xyz; result.emission=shape.albedoEmission.w;
    result.materialType=int(shape.materialProperties.x); result.roughness=shape.materialProperties.y;
    result.ior=shape.materialProperties.z; result.emitterArea=0.0; result.hit=true;
    return true;
}

