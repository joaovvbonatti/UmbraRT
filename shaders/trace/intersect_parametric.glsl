bool intersectParaboloid(Ray ray, PrimitiveShape paraboloid, out HitInfo result) {
    float radius=max(paraboloid.params0.w,0.0);
    float height=max(paraboloid.params1.x,0.0);
    if(radius<=0.0 || height<=0.0) return false;
    vec3 o=ray.origin-paraboloid.params0.xyz;
    float halfH=height*0.5;
    float k=radius*radius/height;
    float a=dot(ray.direction.xz,ray.direction.xz);
    float b=2.0*dot(o.xz,ray.direction.xz)-k*ray.direction.y;
    float c=dot(o.xz,o.xz)-k*(o.y+halfH);
    float best=1e30; vec3 normal=vec3(0.0);
    if(a>1e-8) {
        float disc=b*b-4.0*a*c;
        if(disc>=0.0) for(int i=0;i<2;++i) {
            float t=(-b+(i==0?-sqrt(disc):sqrt(disc)))/(2.0*a);
            vec3 p=o+t*ray.direction;
            if(t>EPSILON && t<best && p.y>=-halfH && p.y<=halfH) {
                best=t; normal=normalize(vec3(2.0*p.x,-k,2.0*p.z));
            }
        }
    }
    if(abs(ray.direction.y)>1e-8) {
        float t=(-halfH-o.y)/ray.direction.y;
        vec3 p=o+t*ray.direction;
        if(t>EPSILON && t<best && dot(p.xz,p.xz)<=radius*radius) { best=t; normal=vec3(0,-1,0); }
    }
    if(best==1e30) return false;
    result.t=best; result.position=ray.origin+ray.direction*best; result.normal=normal;
    result.albedo=paraboloid.albedoEmission.xyz; result.emission=paraboloid.albedoEmission.w;
    result.materialType=int(paraboloid.materialProperties.x); result.roughness=paraboloid.materialProperties.y;
    result.ior=paraboloid.materialProperties.z; result.emitterArea=0.0; result.hit=true;
    return true;
}

bool intersectHyperbolicParaboloid(Ray ray, PrimitiveShape saddle, out HitInfo result) {
    float rx=max(saddle.params1.x,0.001), rz=max(saddle.params1.y,0.001);
    float height=max(saddle.params1.z,0.001);
    vec3 o=ray.origin-saddle.params0.xyz;
    float a=height*(ray.direction.x*ray.direction.x/(rx*rx)-ray.direction.z*ray.direction.z/(rz*rz));
    float b=2.0*height*(o.x*ray.direction.x/(rx*rx)-o.z*ray.direction.z/(rz*rz))-ray.direction.y;
    float c=height*(o.x*o.x/(rx*rx)-o.z*o.z/(rz*rz))-o.y;
    float roots[2]; int rootCount=0;
    if(abs(a)<1e-8) {
        if(abs(b)<1e-8) return false;
        roots[0]=-c/b; rootCount=1;
    } else {
        float disc=b*b-4.0*a*c;
        if(disc<0.0) return false;
        roots[0]=(-b-sqrt(disc))/(2.0*a); roots[1]=(-b+sqrt(disc))/(2.0*a); rootCount=2;
    }
    float best=1e30; vec3 normal=vec3(0.0);
    for(int i=0;i<rootCount;++i) {
        float t=roots[i]; vec3 p=o+t*ray.direction;
        if(t>EPSILON && t<best && abs(p.x)<=rx && abs(p.z)<=rz) {
            best=t; normal=normalize(vec3(2.0*height*p.x/(rx*rx),-1.0,-2.0*height*p.z/(rz*rz)));
        }
    }
    if(best==1e30) return false;
    result.t=best; result.position=ray.origin+ray.direction*best; result.normal=normal;
    result.albedo=saddle.albedoEmission.xyz; result.emission=saddle.albedoEmission.w;
    result.materialType=int(saddle.materialProperties.x); result.roughness=saddle.materialProperties.y;
    result.ior=saddle.materialProperties.z; result.emitterArea=0.0; result.hit=true;
    return true;
}

bool intersectHyperboloid(Ray ray, PrimitiveShape hyperboloid, out HitInfo result) {
    float rx=max(hyperboloid.params0.w,0.001);
    float rz=max(hyperboloid.params1.x,0.001);
    float vertical=max(hyperboloid.params1.y,0.001);
    float halfHeight=max(hyperboloid.params1.z,0.0);
    vec3 o=ray.origin-hyperboloid.params0.xyz;
    float ix=1.0/(rx*rx), iz=1.0/(rz*rz), iy=1.0/(vertical*vertical);
    float a=ray.direction.x*ray.direction.x*ix+ray.direction.z*ray.direction.z*iz-ray.direction.y*ray.direction.y*iy;
    float b=2.0*(o.x*ray.direction.x*ix+o.z*ray.direction.z*iz-o.y*ray.direction.y*iy);
    float c=o.x*o.x*ix+o.z*o.z*iz-o.y*o.y*iy-1.0;
    float roots[2]; int rootCount=0;
    if(abs(a)<1e-8) {
        if(abs(b)<1e-8) return false;
        roots[0]=-c/b; rootCount=1;
    } else {
        float disc=b*b-4.0*a*c;
        if(disc<0.0) return false;
        roots[0]=(-b-sqrt(disc))/(2.0*a); roots[1]=(-b+sqrt(disc))/(2.0*a); rootCount=2;
    }
    float best=1e30; vec3 normal=vec3(0.0);
    for(int i=0;i<rootCount;++i) {
        float t=roots[i]; vec3 p=o+t*ray.direction;
        if(t>EPSILON && t<best && abs(p.y)<=halfHeight) {
            best=t; normal=normalize(vec3(2.0*p.x*ix,-2.0*p.y*iy,2.0*p.z*iz));
        }
    }
    if(abs(ray.direction.y)>1e-8) for(int cap=0;cap<2;++cap) {
        float y=cap==0?-halfHeight:halfHeight;
        float t=(y-o.y)/ray.direction.y; vec3 p=o+t*ray.direction;
        float capRhs=1.0+y*y*iy;
        if(t>EPSILON && t<best && p.x*p.x*ix+p.z*p.z*iz<=capRhs) {
            best=t; normal=vec3(0.0,cap==0?-1.0:1.0,0.0);
        }
    }
    if(best==1e30) return false;
    result.t=best; result.position=ray.origin+ray.direction*best; result.normal=normal;
    result.albedo=hyperboloid.albedoEmission.xyz; result.emission=hyperboloid.albedoEmission.w;
    result.materialType=int(hyperboloid.materialProperties.x); result.roughness=hyperboloid.materialProperties.y;
    result.ior=hyperboloid.materialProperties.z; result.emitterArea=0.0; result.hit=true;
    return true;
}

bool intersectEllipticParaboloid(Ray ray, PrimitiveShape paraboloid, out HitInfo result) {
    float rx=max(paraboloid.params1.x,0.001), rz=max(paraboloid.params1.y,0.001);
    float height=max(paraboloid.params1.z,0.001), halfH=height*0.5;
    vec3 o=ray.origin-paraboloid.params0.xyz;
    float a=height*(ray.direction.x*ray.direction.x/(rx*rx)+ray.direction.z*ray.direction.z/(rz*rz));
    float b=2.0*height*(o.x*ray.direction.x/(rx*rx)+o.z*ray.direction.z/(rz*rz))-ray.direction.y;
    float c=height*(o.x*o.x/(rx*rx)+o.z*o.z/(rz*rz))-(o.y+halfH);
    float best=1e30; vec3 normal=vec3(0.0);
    if(a>1e-8) {
        float disc=b*b-4.0*a*c;
        if(disc>=0.0) for(int i=0;i<2;++i) {
            float t=(-b+(i==0?-sqrt(disc):sqrt(disc)))/(2.0*a);
            vec3 p=o+t*ray.direction;
            if(t>EPSILON && t<best && p.y>=-halfH && p.y<=halfH) {
                best=t; normal=normalize(vec3(2.0*height*p.x/(rx*rx),-1.0,2.0*height*p.z/(rz*rz)));
            }
        }
    }
    if(abs(ray.direction.y)>1e-8) {
        float t=(halfH-o.y)/ray.direction.y; vec3 p=o+t*ray.direction;
        if(t>EPSILON && t<best && p.x*p.x/(rx*rx)+p.z*p.z/(rz*rz)<=1.0) { best=t; normal=vec3(0,1,0); }
    }
    if(best==1e30) return false;
    result.t=best; result.position=ray.origin+ray.direction*best; result.normal=normal;
    result.albedo=paraboloid.albedoEmission.xyz; result.emission=paraboloid.albedoEmission.w;
    result.materialType=int(paraboloid.materialProperties.x); result.roughness=paraboloid.materialProperties.y;
    result.ior=paraboloid.materialProperties.z; result.emitterArea=0.0; result.hit=true;
    return true;
}

bool intersectHyperboloidTwoSheets(Ray ray, PrimitiveShape hyperboloid, out HitInfo result) {
    float rx=max(hyperboloid.params0.w,0.001), rz=max(hyperboloid.params1.x,0.001);
    float vertical=max(hyperboloid.params1.y,0.001), halfHeight=max(hyperboloid.params1.z,vertical);
    vec3 o=ray.origin-hyperboloid.params0.xyz;
    float ix=1.0/(rx*rx), iz=1.0/(rz*rz), iy=1.0/(vertical*vertical);
    float a=ray.direction.y*ray.direction.y*iy-ray.direction.x*ray.direction.x*ix-ray.direction.z*ray.direction.z*iz;
    float b=2.0*(o.y*ray.direction.y*iy-o.x*ray.direction.x*ix-o.z*ray.direction.z*iz);
    float c=o.y*o.y*iy-o.x*o.x*ix-o.z*o.z*iz-1.0;
    float roots[2]; int rootCount=0;
    if(abs(a)<1e-8) { if(abs(b)<1e-8) return false; roots[0]=-c/b; rootCount=1; }
    else {
        float disc=b*b-4.0*a*c; if(disc<0.0) return false;
        roots[0]=(-b-sqrt(disc))/(2.0*a); roots[1]=(-b+sqrt(disc))/(2.0*a); rootCount=2;
    }
    float best=1e30; vec3 normal=vec3(0.0);
    for(int i=0;i<rootCount;++i) {
        float t=roots[i]; vec3 p=o+t*ray.direction;
        if(t>EPSILON && t<best && abs(p.y)>=vertical && abs(p.y)<=halfHeight) {
            best=t; normal=normalize(vec3(-2.0*p.x*ix,2.0*p.y*iy,-2.0*p.z*iz));
        }
    }
    if(abs(ray.direction.y)>1e-8) for(int cap=0;cap<2;++cap) {
        float y=cap==0?-halfHeight:halfHeight;
        float t=(y-o.y)/ray.direction.y; vec3 p=o+t*ray.direction;
        float capRhs=y*y*iy-1.0;
        if(t>EPSILON && t<best && capRhs>=0.0 && p.x*p.x*ix+p.z*p.z*iz<=capRhs) {
            best=t; normal=vec3(0.0,cap==0?-1.0:1.0,0.0);
        }
    }
    if(best==1e30) return false;
    result.t=best; result.position=ray.origin+ray.direction*best; result.normal=normal;
    result.albedo=hyperboloid.albedoEmission.xyz; result.emission=hyperboloid.albedoEmission.w;
    result.materialType=int(hyperboloid.materialProperties.x); result.roughness=hyperboloid.materialProperties.y;
    result.ior=hyperboloid.materialProperties.z; result.emitterArea=0.0; result.hit=true;
    return true;
}

