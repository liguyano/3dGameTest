#include "geometry.h"

struct Transform { V t{0,0,0},s{1,1,1}; };

// Shadow-only low-poly humanoid proxy. It is rendered exclusively in the sun
// depth pass, so first-person visuals remain unchanged.
void appendShadowBox(std::vector<Vertex>& out,V center,V half,float part){
    V p[8]={
        {center.x-half.x,center.y-half.y,center.z-half.z},
        {center.x+half.x,center.y-half.y,center.z-half.z},
        {center.x+half.x,center.y+half.y,center.z-half.z},
        {center.x-half.x,center.y+half.y,center.z-half.z},
        {center.x-half.x,center.y-half.y,center.z+half.z},
        {center.x+half.x,center.y-half.y,center.z+half.z},
        {center.x+half.x,center.y+half.y,center.z+half.z},
        {center.x-half.x,center.y+half.y,center.z+half.z}
    };
    const int faces[6][6]={
        {0,3,2,0,2,1},{4,5,6,4,6,7},{0,4,7,0,7,3},
        {1,2,6,1,6,5},{0,1,5,0,5,4},{3,7,6,3,6,2}
    };
    for(const auto& face:faces){
        V a=p[face[0]],b=p[face[1]],d=p[face[2]];
        V n=cross(sub(b,a),sub(d,a));
        float len=std::sqrt(n.x*n.x+n.y*n.y+n.z*n.z);
        if(len<1e-6f)continue;
        n={n.x/len,n.y/len,n.z/len};
        for(int k:face)out.push_back({p[k],n,{.2f,.2f,.2f},part});
    }
}
void appendPlayerShadowProxy(std::vector<Vertex>& out){
    appendShadowBox(out,{0,1.02f,0},{.24f,.37f,.14f},30.f); // torso
    appendShadowBox(out,{0,1.62f,0},{.16f,.16f,.16f},30.f); // head
    appendShadowBox(out,{-.12f,.48f,0},{.095f,.48f,.105f},31.f);
    appendShadowBox(out,{ .12f,.48f,0},{.095f,.48f,.105f},32.f);
    appendShadowBox(out,{-.31f,1.03f,0},{.085f,.34f,.09f},33.f);
    appendShadowBox(out,{ .31f,1.03f,0},{.085f,.34f,.09f},34.f);
}

std::vector<Vertex> sceneVertices;
std::vector<Transform> transformStack;
Transform transform;
V meshTint{1,1,1};
void meshColor(float r,float g,float b){meshTint={r,g,b};}
void meshColorVec(const float* c){meshColor(c[0],c[1],c[2]);}
void meshPush(){transformStack.push_back(transform);}
void meshPop(){transform=transformStack.back();transformStack.pop_back();}
void meshTranslate(float x,float y,float z){
    transform.t.x+=x*transform.s.x;transform.t.y+=y*transform.s.y;transform.t.z+=z*transform.s.z;
}
void meshScale(float x,float y,float z){transform.s.x*=x;transform.s.y*=y;transform.s.z*=z;}
V world(V p){return {p.x*transform.s.x+transform.t.x,p.y*transform.s.y+transform.t.y,p.z*transform.s.z+transform.t.z};}
void tri(V a,V b,V c){
    a=world(a);b=world(b);c=world(c);
    V n=cross(sub(b,a),sub(c,a));
    float l=std::sqrt(n.x*n.x+n.y*n.y+n.z*n.z);
    if(l<1e-7f)return;
    n={n.x/l,n.y/l,n.z/l};
    sceneVertices.push_back({a,n,meshTint});
    sceneVertices.push_back({b,n,meshTint});
    sceneVertices.push_back({c,n,meshTint});
}
void quad(V a,V b,V c,V d){tri(a,b,c);tri(a,c,d);}
void cube(){
    V a{-1,0,-1},b{1,0,-1},c{1,0,1},d{-1,0,1};
    V e{-1,2,-1},f{1,2,-1},g{1,2,1},h{-1,2,1};
    
    quad(a,e,f,b);quad(b,f,g,c);quad(c,g,h,d);quad(d,h,e,a);
    quad(e,h,g,f);quad(a,b,c,d);
}
void pyramid(){
    V a{-1,0,-1},b{1,0,-1},c{1,0,1},d{-1,0,1},t{0,2,0};
    tri(a,t,b);tri(b,t,c);tri(c,t,d);tri(d,t,a);quad(a,b,c,d);
}
V ring(float a,float r,float y){return {r*std::cos(a),y,r*std::sin(a)};}
void cylinder(bool cone){
    
    for(int i=0;i<48;++i){
        float a=2*pi*i/48,b=2*pi*(i+1)/48;
        V p=ring(a,1,0),q=ring(b,1,0);
        if(cone)tri(p,{0,2,0},q);
        else {
            V s=ring(a,1,2),t=ring(b,1,2);
            quad(p,s,t,q);tri({0,2,0},t,s);
        }
        tri({0,0,0},p,q);
    }
}
V spherePoint(float a,float b){return {std::cos(b)*std::cos(a),1+std::sin(b),std::cos(b)*std::sin(a)};}
void sphere(){
    
    for(int j=0;j<24;++j)for(int i=0;i<48;++i){
        float a=2*pi*i/48,b=2*pi*(i+1)/48;
        float c=-pi/2+pi*j/24,d=-pi/2+pi*(j+1)/24;
        quad(spherePoint(a,c),spherePoint(a,d),spherePoint(b,d),spherePoint(b,c));
    }
}
