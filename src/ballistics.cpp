#include "ballistics.h"

bool rayBlock(V origin,V direction,const Block& block,float maxDistance,float& hitDistance,V& hitNormal){
    float nearT=0.f,farT=maxDistance;
    V normal{0,0,0};
    auto axis=[&](float o,float d,float lo,float hi,V nLo,V nHi)->bool{
        if(std::abs(d)<1e-7f)return o>=lo&&o<=hi;
        float t1=(lo-o)/d,t2=(hi-o)/d;
        V a=nLo,b=nHi;
        if(t1>t2){std::swap(t1,t2);std::swap(a,b);}
        if(t1>nearT){nearT=t1;normal=a;}
        farT=std::min(farT,t2);
        return nearT<=farT;
    };
    if(!axis(origin.x,direction.x,block.x,block.x+block.w,{-1,0,0},{1,0,0})||
       !axis(origin.y,direction.y,block.y,block.y+block.h,{0,-1,0},{0,1,0})||
       !axis(origin.z,direction.z,block.z,block.z+block.d,{0,0,-1},{0,0,1}))return false;
    if(farT<0.f||nearT<0.f||nearT>maxDistance)return false;
    float nl=std::sqrt(normal.x*normal.x+normal.y*normal.y+normal.z*normal.z);
    if(nl<.5f)return false;
    hitDistance=nearT;hitNormal=times(normal,1.f/nl);return true;
}

bool raycastWorld(V origin,V direction,const std::vector<Block>& blocks,size_t ignoreA,size_t ignoreB,
                  float maxDistance,V& hitPos,V& hitNormal,size_t* collider){
    size_t struck=SIZE_MAX;float best=maxDistance;bool found=false;
    for(size_t i=0;i<blocks.size();++i){
        if(i==ignoreA||i==ignoreB)continue;
        const Block& b=blocks[i];
        if(!b.solid||b.glass)continue;
        float t=0.f;V n{0,0,0};
        if(rayBlock(origin,direction,b,best,t,n)){
            best=t;hitNormal=n;found=true;struck=i;
        }
    }
    // The animated door is not stored in the static collider list.
    Block door=doorBlock();
    float doorT=0.f;V doorN{0,0,0};
    if(rayBlock(origin,direction,door,best,doorT,doorN)){
        best=doorT;hitNormal=doorN;found=true;struck=SIZE_MAX;
    }
    // Intersect the same terrain triangles rendered by ground().
    // Limit the cells to the horizontal bounds of the remaining ray.
    V end=plus(origin,times(direction,best));
    int x0=int(std::floor(std::min(origin.x,end.x))),x1=int(std::floor(std::max(origin.x,end.x)));
    int z0=int(std::floor(std::min(origin.z,end.z))),z1=int(std::floor(std::max(origin.z,end.z)));
    auto dot=[](V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;};
    auto terrainHit=[&](V a,V b,V c){
        V e1=sub(b,a),e2=sub(c,a),p=cross(direction,e2);
        float det=dot(e1,p);
        if(std::abs(det)<1e-7f)return;
        float inv=1.f/det;
        V s=sub(origin,a);
        float u=dot(s,p)*inv;
        if(u< -1e-5f||u>1.00001f)return;
        V q=cross(s,e1);
        float v=dot(direction,q)*inv;
        if(v< -1e-5f||u+v>1.00001f)return;
        float t=dot(e2,q)*inv;
        if(t<=0.f||t>=best)return;
        best=t;hitNormal=unit(cross(e1,e2));found=true;struck=SIZE_MAX;
    };
    for(int x=x0;x<=x1;++x)for(int z=z0;z<=z1;++z){
        // Cull cells whose horizontal footprint cannot meet the ray.
        if(std::abs((x+.5f-origin.x)*direction.z-(z+.5f-origin.z)*direction.x)>
           .5001f*(std::abs(direction.x)+std::abs(direction.z)))continue;
        V a=terrainVertex(x,z),b=terrainVertex(x,z+1);
        V c=terrainVertex(x+1,z+1),d=terrainVertex(x+1,z);
        terrainHit(a,b,c);terrainHit(a,c,d);
    }
    if(collider)*collider=struck;
    if(found)hitPos=plus(origin,times(direction,best));
    return found;
}

void addDecalTriangle(std::vector<Vertex>& out,V a,V b,V c,V n,V color){
    out.push_back({a,n,color,0});out.push_back({b,n,color,0});out.push_back({c,n,color,0});
}
std::vector<Vertex> buildBulletHoleMesh(const std::vector<BulletHole>& holes){
    std::vector<Vertex> out;out.reserve(holes.size()*192);
    constexpr int segments=18;
    for(const auto& hole:holes){
        V n=unit(hole.normal);
        V reference=std::abs(n.y)<.90f?V{0,1,0}:V{1,0,0};
        V tangent=unit(cross(reference,n));
        V bitangent=unit(cross(n,tangent));
        auto point=[&](float radius,float angle,float lift){
            V radial=plus(times(tangent,std::cos(angle)*radius),times(bitangent,std::sin(angle)*radius));
            return plus(plus(hole.pos,times(n,lift)),radial);
        };
        for(int i=0;i<segments;++i){
            float a=2*pi*float(i)/segments,b=2*pi*float(i+1)/segments;
            float wobbleA=1.f+.09f*std::sin(float(i)*2.7f);
            float wobbleB=1.f+.09f*std::sin(float(i+1)*2.7f);
            V c=point(hole.radius*.43f,0,.0025f);
            V ia=point(hole.radius*.43f,a,.0025f),ib=point(hole.radius*.43f,b,.0025f);
            V oa=point(hole.radius*wobbleA,a,.0020f),ob=point(hole.radius*wobbleB,b,.0020f);
            addDecalTriangle(out,c,ia,ib,n,{.025f,.022f,.019f});
            V ringA=point(hole.radius*.43f,a,.0022f),ringB=point(hole.radius*.43f,b,.0022f);
            addDecalTriangle(out,ringA,oa,ob,n,{.13f,.095f,.065f});
            addDecalTriangle(out,ringA,ob,ringB,n,{.16f,.12f,.085f});
        }
    }
    return out;
}
