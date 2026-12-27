#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <vector>
#include <algorithm>
#include <cmath>

constexpr float pi=3.14159265359f;
struct V { float x,y,z; };
V sub(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
// Mesh builder: generates world-space triangle vertices once at startup.
struct Vertex { V pos,normal,color; float part=0; };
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
#include "farm.h"
constexpr int groundHalfExtent=50,groundEast=108;

// Compact, rounded grassy hills. Their slopes taper to zero before reaching
// the house, shrine, stone road or central animal meadow.
struct TerrainHill {float x,z,rx,rz,height;};
constexpr TerrainHill terrainHills[]={
    {-27.f,-20.f,17.f,14.f,5.2f},
    {99.f,-23.f,8.f,21.f,5.8f},
    {-30.f,24.f,17.f,19.f,4.2f},
    {100.f,27.f,9.f,21.f,6.8f},
    {68.f,-47.f,33.f,6.f,4.6f},
    {49.f,48.f,30.f,6.f,3.8f},
    {0.f,-36.f,15.f,11.f,4.5f},
    {-21.f,0.f,10.f,8.f,2.7f}
};
// The stream meanders north-south through the western valley.
constexpr float creekWaterY=-.13f;
float creekCenter(float z){
    return -16.5f+2.1f*std::sin(z*.12f)+std::sin(z*.23f+.5f);
}
float creekBankWidth(float z){return 3.8f+.25f*std::sin(z*.18f);}
float terrainProfile(float x,float z){
    if(Farm::contains(x,z))return Farm::height(x,z);
    float y=0.f;
    for(const auto& hill:terrainHills){
        float u=(x-hill.x)/hill.rx,v=(z-hill.z)/hill.rz;
        float r2=u*u+v*v;
        if(r2<1.f){
            float t=1.f-r2;
            y+=hill.height*t*t;
        }
    }
    if(x>9 && x<101)y=std::max(y,Farm::apron(x,z));
    // Carve a shallow, smoothly sloping bed into the original hills.
    float d=std::abs(x-creekCenter(z));
    float t=std::clamp((d-1.0f)/(creekBankWidth(z)-1.0f),0.f,1.f);
    float blend=t*t*(3.f-2.f*t);
    float bed=-.63f+.06f*std::sin(z*.30f);
    return bed*(1.f-blend)+y*blend;
}
V terrainVertex(int x,int z){
    return {float(x),terrainProfile(float(x),float(z)),float(z)};
}
// Interpolate the exact two triangles used by ground(), rather than the
// analytic hill, so the walking surface always matches the visible mesh.
float terrainHeight(float x,float z){
    if(x< -groundHalfExtent||x>groundEast||
       z< -groundHalfExtent||z>groundHalfExtent)return 0.f;
    int ix=std::min(int(std::floor(x)),groundEast-1);
    int iz=std::min(int(std::floor(z)),groundHalfExtent-1);
    float u=x-ix,v=z-iz;
    float a=terrainProfile(float(ix),float(iz));
    float c=terrainProfile(float(ix+1),float(iz+1));
    if(u<=v){
        float b=terrainProfile(float(ix),float(iz+1));
        return a*(1-v)+b*(v-u)+c*u;
    }
    float d=terrainProfile(float(ix+1),float(iz));
    return a*(1-u)+c*v+d*(u-v);
}
V terrainNormal(int x,int z){
    float dx=terrainProfile(float(x+1),float(z))-terrainProfile(float(x-1),float(z));
    float dz=terrainProfile(float(x),float(z+1))-terrainProfile(float(x),float(z-1));
    float len=std::sqrt(dx*dx+4.f+dz*dz);
    return {-dx/len,2.f/len,-dz/len};
}
void ground(){
    // Stable base colours: all fine and broad surface variation is evaluated
    // per pixel with filtered world-space noise, not on the terrain grid.
    auto vertex=[&](int x,int z,float cellX,float cellZ){
        if(Farm::path(cellX,cellZ)||Farm::contains(cellX,cellZ)){
            V tint{.39f,.46f,.17f};
            float part=.125f;
            if(Farm::path(cellX,cellZ)){
                tint={.61f,.535f,.415f};part=.20f;
            }else if(cellZ>1 && cellZ<3){
                tint=Farm::crossing(cellX)?V{.58f,.49f,.34f}:V{.30f,.30f,.18f};
            }else if(Farm::bankDistance(x,z)>0){
                tint=Farm::plotAt(cellX,cellZ).soil;
            }
            if(part==.125f && cellZ!=1.5f && cellZ!=2.5f &&
               Farm::bankDistance(cellX,cellZ)>1){
                part=.1875f;
            }
            sceneVertices.push_back({terrainVertex(x,z),terrainNormal(x,z),tint,part});
            return;
        }
        float cx=float(x),cz=float(z);
        float hillShade=1.f+.035f*terrainProfile(cx,cz);
        V tint{.235f*hillShade,.49f*hillShade,.16f*hillShade};
        float dist=std::abs(cx-creekCenter(cz));
        float bank=1.f-std::clamp((dist-1.25f)/(creekBankWidth(cz)-1.25f),0.f,1.f);
        bank=bank*bank*(3.f-2.f*bank);
        V gravel{.41f,.365f,.275f};
        tint={tint.x*(1-bank)+gravel.x*bank,tint.y*(1-bank)+gravel.y*bank,tint.z*(1-bank)+gravel.z*bank};
        sceneVertices.push_back({terrainVertex(x,z),terrainNormal(x,z),tint,.125f});
    };
    for(int x=-groundHalfExtent;x<groundEast;++x)for(int z=-groundHalfExtent;z<groundHalfExtent;++z){
        auto corner=[&](int a,int b){vertex(a,b,x+.5f,z+.5f);};
        corner(x,z);corner(x,z+1);corner(x+1,z+1);
        corner(x,z);corner(x+1,z+1);corner(x+1,z);
    }
}
#include "house.inc"

// Low-profile beveled flagstones, laid in staggered rows.
void flagstone(float x,float z,float w,float d,unsigned seed){
    float h=.035f+float(seed%19)*.001f, bevel=.045f;
    float shade=.43f+float(seed%29)*.005f;
    V a{x, .006f,z},b{x+w,.006f,z},c{x+w,.006f,z+d},e{x,.006f,z+d};
    V A{x+bevel,h,z+bevel},B{x+w-bevel,h,z+bevel};
    V C{x+w-bevel,h,z+d-bevel},D{x+bevel,h,z+d-bevel};
    
    meshColor(shade*.77f,shade*.78f,shade*.76f);
    quad(a,A,B,b);quad(b,B,C,c);quad(c,C,D,e);quad(e,D,A,a);
    meshColor(shade,shade*1.015f,shade*.98f);
    quad(A,D,C,B);
    
}
void roadSection(float x,float z,float width,float length,bool alongZ){
    // Dark grout bed beneath all individual stones.
    meshColor(.24f,.25f,.23f);
    
    quad({x,.004f,z},{x,.004f,z+length},{x+width,.004f,z+length},{x+width,.004f,z});
    
    const float span=alongZ?width:length, run=alongZ?length:width;
    constexpr float gap=.035f;
    int row=0;
    for(float t=0;t<run-.01f;t+=.58f,++row){
        float depth=std::min(.58f,run-t);
        if(depth<.15f)break;
        int col=0;
        for(float s=(row%2?-.45f:0.f);s<span-.01f;s+=.9f,++col){
            float lo=std::max(0.f,s),hi=std::min(span,s+.9f);
            if(hi-lo<.15f)continue;
            unsigned seed=unsigned(row+1)*73856093u ^ unsigned(col+1)*19349663u;
            if(alongZ)flagstone(x+lo+gap/2,z+t+gap/2,hi-lo-gap,depth-gap,seed);
            else flagstone(x+t+gap/2,z+lo+gap/2,depth-gap,hi-lo-gap,seed);
        }
    }
}
void drawStoneRoad(){
    // L-shaped route: initial spawn area to the house's front entrance.
    roadSection(-1.35f,7.0f,12.7f,2.7f,false);
    roadSection(HX-1.35f,HZ+5.0f,2.7f,7.0f-(HZ+5.0f),true);
    // Branch from the existing torii approach to the new shrine courtyard.
    roadSection(HX-1.35f,9.7f,2.7f,7.3f,true);
    roadSection(HX-3.7f,17.0f,7.4f,3.2f,true);
}

// A small walk-in shrine on the far side of the existing torii.
// All decorative meshes are baked; only structural blocks join the collision list.
constexpr float shrineX=HX, shrineZ=24.f;
void drawShrine(){
    const V stoneGray{.48f,.49f,.47f}, cedar{.28f,.14f,.07f};
    const V vermilion{.64f,.17f,.09f}, plasterWhite{.91f,.86f,.72f};
    const V charcoal{.15f,.18f,.19f}, gold{.78f,.57f,.22f};
    auto block=[&](float x,float y,float z,float w,float h,float d,V color,bool solid=false){
        Block b{shrineX+x,y,shrineZ+z,w,h,d,color.x,color.y,color.z,solid};
        boxDraw(b);
        if(solid)house.push_back(b);
    };
    // Stone plinth and a shallow entry step: both are walkable.
    block(-3.25f,0,-3.80f,6.5f,.09f,.60f,stoneGray,true);
    block(-3.25f,0,-3.20f,6.5f,.18f,6.40f,stoneGray,true);
    block(-3.05f,.18f,-3.00f,6.1f,.04f,6.0f,cedar,true);
    for(int i=0;i<16;++i){
        float x=-3.02f+.38f*i;
        block(x,.22f,-2.97f,.365f,.012f,5.94f,
              i%2?V{.47f,.30f,.16f}:V{.43f,.27f,.14f});
    }
    // Open-front worship hall; plaster side/rear walls and timber framing.
    block(-2.65f,.22f,-1.45f,.18f,2.82f,3.90f,plasterWhite,true);
    block(2.47f,.22f,-1.45f,.18f,2.82f,3.90f,plasterWhite,true);
    block(-2.47f,.22f,2.27f,4.94f,2.82f,.18f,plasterWhite,true);
    for(float x:{-2.78f,2.52f}){
        for(float z:{-2.78f,-1.50f,.40f,2.25f}){
            block(x,.22f,z,.26f,2.96f,.26f,vermilion,true);
            block(x-.025f,.22f,z-.025f,.31f,.18f,.31f,charcoal);
        }
        block(x,.22f,-1.45f,.26f,.18f,3.90f,cedar);
        block(x,2.84f,-2.85f,.26f,.24f,5.55f,cedar,true);
        // Side lattice decoration, attached to the solid walls.
        float out=x<0?x-.035f:x+.26f;
        for(float z:{-.8f,-.48f,-.16f,.16f,.48f,.80f})
            block(out,1.0f,z,.035f,1.05f,.055f,cedar);
        for(float y:{1.0f,1.48f,1.98f})
            block(out,y,-.86f,.035f,.07f,1.78f,cedar);
    }
    for(float z:{-2.83f,-1.60f,2.20f}){
        block(-2.83f,2.86f,z,5.66f,.25f,.32f,vermilion,true);
        block(-2.93f,3.06f,z-.05f,5.86f,.16f,.42f,cedar);
    }
    // Two front pillars frame the freely accessible central entrance.
    for(float x:{-1.85f,1.59f})
        block(x,.22f,-1.50f,.26f,2.80f,.26f,vermilion,true);
    block(-2.50f,2.58f,-1.51f,5.0f,.14f,.20f,cedar);
    block(-.62f,2.28f,-1.65f,1.24f,.34f,.10f,cedar);
    block(-.50f,2.34f,-1.67f,1.00f,.22f,.02f,gold);

    // Interior altar and wooden offering box with visible slats.
    block(-1.55f,.22f,1.35f,3.10f,.74f,.86f,cedar,true);
    block(-1.65f,.94f,1.28f,3.30f,.12f,1.00f,vermilion);
    block(-.62f,1.06f,1.76f,1.24f,.58f,.41f,cedar);
    block(-.38f,1.16f,1.73f,.76f,.32f,.035f,gold);
    for(float x:{-1.18f,1.18f}){
        block(x-.09f,1.06f,1.67f,.18f,.25f,.18f,plasterWhite);
        block(x-.035f,1.31f,1.72f,.07f,.22f,.07f,gold);
    }
    block(-.80f,.22f,-.38f,1.60f,.58f,.62f,cedar,true);
    block(-.84f,.80f,-.42f,1.68f,.09f,.10f,vermilion);
    block(-.84f,.80f,.20f,1.68f,.09f,.10f,vermilion);
    for(int i=0;i<9;++i)
        block(-.80f+i*.18f,.80f,-.32f,.10f,.09f,.52f,cedar);
    // Hanging bell rope and folded white paper streamers under the front beam.
    block(-.028f,1.62f,-1.77f,.056f,1.24f,.056f,V{.67f,.52f,.30f});
    block(-.15f,2.68f,-1.90f,.30f,.18f,.30f,gold);
    meshPush();meshTranslate(shrineX,0,shrineZ);
    for(float x:{-1.30f,-.78f,.78f,1.30f}){
        meshColor(.94f,.92f,.84f);
        quad({x,2.57f,-1.66f},{x+.13f,2.57f,-1.66f},
             {x+.03f,2.32f,-1.69f},{x-.10f,2.32f,-1.69f});
        quad({x-.10f,2.32f,-1.69f},{x+.03f,2.32f,-1.69f},
             {x+.11f,2.10f,-1.66f},{x-.02f,2.10f,-1.66f});
    }

    // Curved tiled gable roof, ridge running along X. Front eaves cover the porch.
    auto roof=[](float x,float side,float u){
        const float span=side<0?3.65f:3.10f;
        float corner=.16f*std::pow(std::abs(x)/3.48f,6.f);
        return V{x,3.12f+1.52f*(.36f*u+.64f*u*u)+corner*(1-u),
                 side*span*(1-u)};
    };
    auto roofQuad=[&](float side,float x0,float x1,float u0,float u1,float lift){
        V a=roof(x0,side,u0),b=roof(x0,side,u1),c=roof(x1,side,u1),d=roof(x1,side,u0);
        a.y+=lift;b.y+=lift;c.y+=lift;d.y+=lift;
        if(side<0)quad(a,b,c,d);else quad(d,c,b,a);
    };
    for(float side:{-1.f,1.f}){
        for(int row=0;row<12;++row){
            float lo=float(row)/12,hi=float(row+1)/12;
            for(int col=0;col<20;++col){
                float a=-3.48f+6.96f*col/20,b=-3.48f+6.96f*(col+1)/20;
                float shade=.90f+.10f*((row*13+col*7)%5)/4.f;
                meshColor(charcoal.x*shade,charcoal.y*shade,charcoal.z*shade);
                roofQuad(side,a,b,lo,hi,0);
                meshColor(.23f,.25f,.26f);
                roofQuad(side,a,b,lo,lo+.015f,.022f);
                meshColor(.105f,.12f,.13f);
                roofQuad(side,a,a+.018f,lo,hi,.029f);
            }
        }
        // Dark fascia following the lifted eaves.
        for(int i=0;i<20;++i){
            float a=-3.48f+6.96f*i/20,b=-3.48f+6.96f*(i+1)/20;
            V p=roof(a,side,0),q=roof(b,side,0),r=q,s=p;
            r.y-=.13f;s.y-=.13f;
            meshColor(.20f,.11f,.065f);
            if(side<0)quad(p,q,r,s);else quad(q,p,s,r);
        }
        // Close the gables over the side walls.
        for(float x:{-2.65f,2.65f})for(int i=0;i<12;++i){
            V a=roof(x,side,float(i)/12),b=roof(x,side,float(i+1)/12);
            // Only fill above the walls, trimming the porch overhang.
            if(a.z< -2.65f || a.z>2.65f)continue;
            V c=b,d=a;c.y=3.04f;d.y=3.04f;
            meshColor(plasterWhite.x,plasterWhite.y,plasterWhite.z);
            if((x<0)==(side<0))quad(a,b,c,d);else quad(d,c,b,a);
        }
    }
    meshPop();
    block(-3.55f,4.58f,-.15f,7.10f,.20f,.30f,charcoal);
    block(-3.58f,4.78f,-.085f,7.16f,.10f,.17f,V{.23f,.25f,.25f});
    // Raised ridge ends, small gold accents, and stone lanterns beside the steps.
    for(float x:{-3.48f,3.28f}){
        block(x,4.74f,-.18f,.20f,.30f,.36f,charcoal);
        block(x,4.98f,-.12f,.20f,.08f,.24f,gold);
    }
    for(float x:{-2.85f,2.85f}){
        block(x-.40f,0,-5.80f,.80f,.18f,.80f,stoneGray,true);
        block(x-.19f,.18f,-5.59f,.38f,.70f,.38f,stoneGray,true);
        block(x-.33f,.88f,-5.73f,.66f,.10f,.66f,stoneGray);
        block(x-.24f,.98f,-5.64f,.48f,.38f,.48f,V{.74f,.58f,.30f});
        for(float dx:{-.29f,.20f})for(float dz:{-5.69f,-5.20f})
            block(x+dx,.98f,dz,.09f,.40f,.09f,stoneGray);
        block(x-.43f,1.38f,-5.83f,.86f,.13f,.86f,stoneGray);
        meshPush();meshTranslate(shrineX+x,1.51f,shrineZ-5.40f);
        meshScale(.39f,.18f,.39f);meshColor(.42f,.44f,.42f);pyramid();meshPop();
    }
}


// Water is submitted with the transparent world meshes after the opaque bed,
// so submerged stones remain visible and the terrain naturally masks the banks.
void bakeCreekWater(){
    for(int start=-groundHalfExtent;start<groundHalfExtent;start+=4){
        Uint32 first=Uint32(sceneVertices.size());
        float end=std::min(float(start+4),float(groundHalfExtent));
        for(float z=float(start);z<end;z+=.5f){
            float next=std::min(end,z+.5f);
            // Cover the whole carved channel; opaque banks depth-clip the excess.
            for(int lane=0;lane<14;++lane){
                float u=-1.f+2.f*lane/14.f,v=-1.f+2.f*(lane+1)/14.f;
                auto p=[](float z,float u){
                    return V{creekCenter(z)+u*(creekBankWidth(z)+.8f),creekWaterY,z};
                };
                float edge=std::abs((u+v)*.5f);
                meshColor(.10f+.07f*edge,.44f+.12f*edge,.53f+.13f*edge);
                quad(p(z,u),p(next,u),p(next,v),p(z,v));
            }
        }
        for(Uint32 i=first;i<sceneVertices.size();++i) sceneVertices[i].part=7.f;
        float mid=(start+end)*.5f;
        glassRanges.push_back({first,Uint32(sceneVertices.size())-first,{creekCenter(mid),creekWaterY,mid}});
    }
}
void drawCreekScenery(){
    // Small irregular stones and tufts of reeds follow the banks.
    for(int i=0;i<64;++i){
        float z=-47.f+i*1.48f;
        if(z>5.5f&&z<12.5f)continue; // Keep the bridge approaches clear.
        float side=i%2?1.f:-1.f;
        float x=creekCenter(z)+side*(1.6f+.25f*float((i*7)%5)+.13f*float((i*11)%9));
        float y=terrainHeight(x,z);
        float size=.15f+.045f*float((i*13)%6);
        float shade=.36f+.045f*float((i*17)%5);
        V top{x+.04f,y+size*.90f,z-.03f};
        V bottom{x,y-size*.15f,z};
        V ring[6];
        for(int j=0;j<6;++j){
            float a=2*pi*j/6.f;
            ring[j]={x+size*std::cos(a),y+size*.25f,z+size*.78f*std::sin(a)};
        }
        for(int j=0;j<6;++j){
            meshColor(shade,shade*.99f,shade*.91f);
            tri(ring[j],top,ring[(j+1)%6]);
            tri(ring[j],ring[(j+1)%6],bottom);
        }
        float gx=creekCenter(z)+side*(creekBankWidth(z)-.45f);
        float gy=terrainHeight(gx,z);
        if(gy<creekWaterY-.03f)continue;
        for(int blade=0;blade<5;++blade){
            float bx=gx+.11f*std::sin(blade*2.1f),bz=z+.12f*std::cos(blade*1.3f);
            float by=terrainHeight(bx,bz),height=.34f+.095f*float((i+blade)%4);
            meshColor(.23f,.46f+.035f*(blade%3),.13f);
            tri({bx-.045f,by,bz},{bx+.045f,by,bz},{bx+.12f*std::sin(float(blade)),by+height,bz+.13f});
            tri({bx,by,bz-.04f},{bx,by,bz+.04f},{bx-.13f,by+height*.9f,bz});
        }
    }
    // A little wooden footbridge, low enough for the existing walking step logic.
    float cx=creekCenter(9.f),z=8.1f;
    auto bridgeBlock=[&](float x,float y,float zz,float w,float h,float d,V col,bool solid){
        Block b{x,y,zz,w,h,d,col.x,col.y,col.z,solid};
        boxDraw(b);
        if(solid)house.push_back(b);
    };
    const V woodColor{.42f,.25f,.12f},rail{.26f,.15f,.075f};
    bridgeBlock(cx-4.45f,-.04f,z,.75f,.14f,1.8f,woodColor,true);
    bridgeBlock(cx+3.70f,-.04f,z,.75f,.14f,1.8f,woodColor,true);
    bridgeBlock(cx-3.70f,.10f,z,7.4f,.14f,1.8f,woodColor,true);
    for(int i=0;i<25;++i){
        float x=cx-3.69f+i*7.38f/25.f;
        bridgeBlock(x,.24f,z+.025f,7.38f/25.f-.012f,.009f,1.75f,
                    i%2?V{.51f,.33f,.17f}:V{.46f,.29f,.15f},false);
    }
    for(float zz:{z-.04f,z+1.73f}){
        for(float offset:{-3.45f,-1.72f,0.f,1.72f,3.45f}){
            float x=cx+offset;
            float bottom=std::min(terrainHeight(x+.08f,zz+.08f),.10f);
            bridgeBlock(x,bottom,zz,.16f,.85f-bottom,.16f,rail,true);
        }
        bridgeBlock(cx-3.62f,.77f,zz,7.24f,.11f,.16f,rail,true);
    }
}

// Decorative meadow grass: small bent blade meshes, spread in patches with
// deterministic jitter. Roots stay attached to the exact terrain triangles.
unsigned grassHash(unsigned n){
    n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;n^=n>>16;
    return n;
}
// Same signed lattice/gradient scheme as the ground shader, evaluated only
// during mesh generation for irregular grass-cluster density.
float grassDensityNoise(float x,float z){
    int ix=int(std::floor(x)),iz=int(std::floor(z));
    float fx=x-float(ix),fz=z-float(iz);
    auto fade=[](float t){return t*t*t*(t*(t*6.f-15.f)+10.f);};
    auto gradient=[&](int dx,int dz){
        unsigned h=grassHash(unsigned(ix+dx)*0x9e3779b9u^unsigned(iz+dz)*0x85ebca6bu);
        float gx=float(h&65535u)*(2.f/65535.f)-1.f;
        float gz=float(h>>16)*(2.f/65535.f)-1.f;
        return (gx*(fx-dx)+gz*(fz-dz))/std::sqrt(std::max(gx*gx+gz*gz,1e-8f));
    };
    float a=gradient(0,0),b=gradient(1,0),c=gradient(0,1),d=gradient(1,1);
    float u=fade(fx),v=fade(fz);
    return (a+(b-a)*u)*(1.f-v)+(c+(d-c)*u)*v;
}
float grassRandom(unsigned& seed){
    seed=grassHash(seed+0x9e3779b9u);
    return float(seed&0xffffffu)/16777216.f;
}
#include "farm.inc"
bool grassPlaceable(float x,float z){
    if(Farm::contains(x,z)||Farm::path(x,z))return false;
    constexpr float margin=.40f;
    auto rect=[&](float x0,float z0,float x1,float z1){
        return x>=x0-margin&&x<=x1+margin&&z>=z0-margin&&z<=z1+margin;
    };
    // Keep all paving, building footprints, and the bridge approaches clear.
    if(rect(HX-5.9f,HZ-5.9f,HX+6.9f,HZ+6.7f)||
       rect(shrineX-3.8f,shrineZ-4.1f,shrineX+3.8f,shrineZ+3.8f)||
       rect(-1.35f,7.f,11.35f,9.7f)||
       rect(HX-1.35f,HZ+5.f,HX+1.35f,17.f)||
       rect(HX-3.7f,17.f,HX+3.7f,20.2f)||
       rect(creekCenter(9.f)-4.8f,8.1f,creekCenter(9.f)+4.8f,9.9f)||
       rect(-7.f,-1.2f,7.f,1.2f))return false;
    if(std::abs(x-creekCenter(z))<creekBankWidth(z)+.65f)return false;
    float y=terrainHeight(x,z);
    if(y<-.001f)return false;
    // Avoid the bases of trees, imported objects, and other low geometry.
    for(const Block& b:house){
        if(b.y>y+.6f||b.y+b.h<y-.15f)continue;
        if(rect(b.x,b.z,b.x+b.w,b.z+b.d))return false;
    }
    return true;
}
void drawGrass(){
    constexpr float spacing=.85f;
    constexpr int grid=int((2*groundHalfExtent-1.f)/spacing);
    for(int iz=0;iz<grid;++iz)for(int ix=0;ix<grid+int((groundEast-groundHalfExtent)/spacing);++ix){
        unsigned seed=grassHash(unsigned(ix+1)*73856093u^unsigned(iz+1)*19349663u);
        float x=-groundHalfExtent+.5f+(ix+.12f+.76f*grassRandom(seed))*spacing;
        float z=-groundHalfExtent+.5f+(iz+.12f+.76f*grassRandom(seed))*spacing;
        // Irregular, non-periodic density patches; retain the existing jitter,
        // grass geometry and bend animation.
        float patch=std::clamp(.5f+.75f*grassDensityNoise(x*.24f+13.7f,z*.24f-27.4f)
                               +.28f*grassDensityNoise((.8f*x-.6f*z)*.51f+37.1f,
                                                       (.6f*x+.8f*z)*.51f+11.7f),0.f,1.f);
        float slope=std::abs(terrainHeight(x+.45f,z)-terrainHeight(x-.45f,z))+
                    std::abs(terrainHeight(x,z+.45f)-terrainHeight(x,z-.45f));
        float density=(.25f+.46f*patch)*(1.f-.55f*std::clamp(slope,0.f,1.f));
        float local=1.f-std::clamp((std::sqrt((x/24.f)*(x/24.f)+(z/25.f)*(z/25.f))-.7f)/.55f,0.f,1.f);
        density+=.13f*local*local*(3.f-2.f*local);
        if(grassRandom(seed)>density||!grassPlaceable(x,z))continue;
        float clusterScale=.78f+.50f*grassRandom(seed);
        int blades=4+int(grassRandom(seed)*3.f);
        float phase=2*pi*grassRandom(seed);
        for(int blade=0;blade<blades;++blade){
            float a=phase+2*pi*blade/blades+.40f*grassRandom(seed);
            float dx=std::cos(a),dz=std::sin(a);
            float sx=-dz,sz=dx;
            float offset=.035f+.08f*grassRandom(seed);
            float bx=x+offset*dx,bz=z+offset*dz;
            float y=terrainHeight(bx,bz)-.012f;
            float height=(.18f+.23f*grassRandom(seed))*clusterScale;
            float halfWidth=(.024f+.024f*grassRandom(seed))*clusterScale;
            float lean=(.07f+.11f*grassRandom(seed))*clusterScale;
            float tone=.87f+.25f*grassRandom(seed);
            V root{.105f*tone,.265f*tone,.055f*tone};
            V mid{.22f*tone,.46f*tone,.085f*tone};
            V tipColor{.31f*tone,.59f*tone,.13f*tone};
            V left{bx+sx*halfWidth,y,bz+sz*halfWidth};
            V right{bx-sx*halfWidth,y,bz-sz*halfWidth};
            // Bury both lower corners so blades remain planted on sloping terrain.
            left.y=terrainHeight(left.x,left.z)-.014f;
            right.y=terrainHeight(right.x,right.z)-.014f;
            V ml{bx+dx*lean*.35f+sx*halfWidth*.65f,y+height*.63f,
                 bz+dz*lean*.35f+sz*halfWidth*.65f};
            V mr{bx+dx*lean*.35f-sx*halfWidth*.65f,y+height*.63f,
                 bz+dz*lean*.35f-sz*halfWidth*.65f};
            V tip{bx+dx*lean,y+height,bz+dz*lean};
            // A slightly upward normal keeps the two-sided blade softly lit.
            V n{-.30f*dx,.95f,-.30f*dz};
            auto emit=[&](V p,V color,float bend){sceneVertices.push_back({p,n,color,8.f+bend});};
            emit(left,root,0);emit(right,root,0);emit(mr,mid,.45f);
            emit(left,root,0);emit(mr,mid,.45f);emit(ml,mid,.45f);
            emit(ml,mid,.45f);emit(mr,mid,.45f);emit(tip,tipColor,1.f);
        }
    }
}

// Low-poly trees: tapered branching trunks and irregular faceted leaf clusters.
V plus(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
V times(V a,float s){return {a.x*s,a.y*s,a.z*s};}
V unit(V a){float l=std::sqrt(a.x*a.x+a.y*a.y+a.z*a.z);return times(a,1.f/l);}

struct BulletHole { V pos,normal; float radius=.085f; };
std::vector<BulletHole> bulletHoles;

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
                  float maxDistance,V& hitPos,V& hitNormal){
    float best=maxDistance;bool found=false;
    for(size_t i=0;i<blocks.size();++i){
        if(i==ignoreA||i==ignoreB)continue;
        const Block& b=blocks[i];
        if(!b.solid||b.glass)continue;
        float t=0.f;V n{0,0,0};
        if(rayBlock(origin,direction,b,best,t,n)){
            best=t;hitNormal=n;found=true;
        }
    }
    // The animated door is not stored in the static collider list.
    Block door=doorBlock();
    float doorT=0.f;V doorN{0,0,0};
    if(rayBlock(origin,direction,door,best,doorT,doorN)){
        best=doorT;hitNormal=doorN;found=true;
    }
    // Intersect the same terrain triangles rendered by ground().
    // Limit the cells to the horizontal bounds of the remaining ray.
    V end=plus(origin,times(direction,best));
    int x0=std::max(-groundHalfExtent,int(std::floor(std::min(origin.x,end.x))));
    int x1=std::min(groundEast-1,int(std::floor(std::max(origin.x,end.x))));
    int z0=std::max(-groundHalfExtent,int(std::floor(std::min(origin.z,end.z))));
    int z1=std::min(groundHalfExtent-1,int(std::floor(std::max(origin.z,end.z))));
    // A ray exactly on the positive edge still intersects its last grid cell.
    if(x0==groundEast)x0=groundEast-1;
    if(z0==groundHalfExtent)z0=groundHalfExtent-1;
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
        best=t;hitNormal=unit(cross(e1,e2));found=true;
    };
    for(int x=x0;x<=x1;++x)for(int z=z0;z<=z1;++z){
        V a=terrainVertex(x,z),b=terrainVertex(x,z+1);
        V c=terrainVertex(x+1,z+1),d=terrainVertex(x+1,z);
        terrainHit(a,b,c);terrainHit(a,c,d);
    }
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
void branchMesh(V a,V b,float r0,float r1){
    V axis=unit(sub(b,a));
    V u=unit(cross(axis,std::abs(axis.y)>.9f?V{1,0,0}:V{0,1,0}));
    V v=cross(axis,u);
    for(int i=0;i<10;++i){
        float t=2*pi*i/10,s=2*pi*(i+1)/10;
        V p=plus(times(u,std::cos(t)),times(v,std::sin(t)));
        V q=plus(times(u,std::cos(s)),times(v,std::sin(s)));
        float shade=.82f+.18f*float(i%3)/2;
        meshColor(.43f*shade,.26f*shade,.13f*shade);
        quad(plus(a,times(p,r0)),plus(a,times(q,r0)),plus(b,times(q,r1)),plus(b,times(p,r1)));
        tri(b,plus(b,times(p,r1)),plus(b,times(q,r1)));
    }
}
V leafPoint(V c,V size,int i,int j,unsigned seed){
    float a=2*pi*(i%12)/12,b=-pi/2+pi*j/6;
    unsigned h=seed^((unsigned(i%12)+1)*73856093u)^((unsigned(j)+1)*19349663u);
    float k=(j==0||j==6)?1.f:.86f+.28f*float(h%101)/100;
    return {c.x+size.x*std::cos(b)*std::cos(a)*k,c.y+size.y*std::sin(b)*k,c.z+size.z*std::cos(b)*std::sin(a)*k};
}
void leafCluster(V c,V size,unsigned seed){
    for(int j=0;j<6;++j)for(int i=0;i<12;++i){
        unsigned h=seed+unsigned(i*97+j*173);
        float k=.85f+.28f*float(h%23)/22;
        meshColor(.19f*k,.48f*k,.12f*k);
        quad(leafPoint(c,size,i,j,seed),leafPoint(c,size,i,j+1,seed),
             leafPoint(c,size,i+1,j+1,seed),leafPoint(c,size,i+1,j,seed));
    }
}
void makeTree(float x,float z,float s,unsigned seed){
    // Sink the trunk base into the uphill edge so trees never float on slopes.
    float base=terrainHeight(x,z);
    for(float dx:{-.30f*s,.30f*s})for(float dz:{-.30f*s,.30f*s})
        base=std::min(base,terrainHeight(x+dx,z+dz));
    meshPush();meshTranslate(x,base,z);meshScale(s,s,s);
    branchMesh({0,0,0},{.08f,2.7f,0},.30f,.19f);
    branchMesh({.08f,2.7f,0},{.22f,4.6f,.10f},.19f,.07f);
    for(int i=0;i<5;++i){
        float a=2*pi*i/5+float(seed%13)*.13f;
        V end{1.25f*std::cos(a),3.6f+.3f*(i%2),1.25f*std::sin(a)};
        branchMesh({.08f,2.1f+.14f*i,0},end,.11f,.035f);
        leafCluster(plus(end,{0,.45f,0}),{1.12f,1.18f,1.12f},seed+unsigned(i)*61u);
    }
    leafCluster({.2f,4.8f,.1f},{1.35f,1.5f,1.35f},seed+77u);
    meshPop();
    // Reuse existing collision blocks; add only after house mesh is baked.
    house.push_back({x-.30f*s,base,z-.30f*s,.60f*s,2.7f*s,.60f*s,.43f,.26f,.13f,true});
}
#include "farm_utilities.inc"
void drawTrees(){
    makeTree(-5,6,1.0f,17);
    makeTree(4,12,.85f,29);
    makeTree(14,5,1.15f,43);
    makeTree(18,-5,1.0f,61);
    makeTree(3,-13,1.1f,73);
    makeTree(-10,-5,.95f,97);
    makeTree(-9.5f,13,1.2f,113); // Keep this tree on the dry east bank.
    // Frame the expanded meadow and shrine without blocking the approach.
    makeTree(3,25,1.15f,131);
    makeTree(17,26,1.18f,151);
    makeTree(5,34,1.30f,173);
    makeTree(94,19,1.08f,191);
    makeTree(-22,18,1.18f,211);
    makeTree(-31,-17,1.30f,239);
    makeTree(96,-23,1.25f,251);
    makeTree(93,31,1.1f,271);
    makeTree(-27,34,1.15f,293);
}

// Small faceted sheep, facing +Z. All geometry is baked once into the GPU mesh.
void sheepPart(V center,V size,V color,unsigned seed,bool wool=false){
    for(int j=0;j<6;++j)for(int i=0;i<12;++i){
        float k=wool? .92f+.08f*float((seed+unsigned(i*31+j*17))%19)/18.f:1.f;
        meshColor(color.x*k,color.y*k,color.z*k);
        quad(leafPoint(center,size,i,j,seed),leafPoint(center,size,i,j+1,seed),
             leafPoint(center,size,i+1,j+1,seed),leafPoint(center,size,i+1,j,seed));
    }
}
Uint32 sheepStart=0,sheepCount=0;
Uint32 legStart[4]{},legCount[4]{};
size_t sheepCollider=0;
void makeSheep(float x,float z){
    sheepStart=Uint32(sceneVertices.size());
    int leg=0;
    meshPush();meshTranslate(x,0,z);
    const V wool{.97f,.95f,.88f}, dark{.21f,.19f,.17f}, hoof{.09f,.08f,.07f};
    // Four legs and darker hooves.
    for(float lx:{-.34f,.34f})for(float lz:{-.53f,.53f}){
        legStart[leg]=Uint32(sceneVertices.size());
        sheepPart({lx,.38f,lz},{.12f,.39f,.12f},dark,12);
        sheepPart({lx,.10f,lz},{.14f,.10f,.16f},hoof,15);
        legCount[leg]=Uint32(sceneVertices.size())-legStart[leg];++leg;
    }
    sheepPart({0,.95f,0},{.59f,.60f,.88f},wool,23,true);
    // Overlapping wool tufts soften the body silhouette.
    for(int side:{-1,1})for(int i=0;i<3;++i){
        sheepPart({side*.40f,1.08f,-.49f+i*.48f},{.27f,.32f,.33f},wool,31+i*7+side,true);
    }
    sheepPart({0,1.40f,.05f},{.39f,.23f,.64f},wool,42,true);
    sheepPart({0,1.04f,-.87f},{.19f,.18f,.21f},wool,44,true);
    // Neck, head, muzzle, ears and fleece cap.
    sheepPart({0,1.19f,.64f},{.29f,.39f,.30f},wool,52,true);
    sheepPart({0,1.32f,.91f},{.30f,.34f,.36f},dark,61);
    sheepPart({0,1.19f,1.17f},{.23f,.19f,.19f},{.31f,.27f,.23f},65);
    sheepPart({0,1.56f,.88f},{.29f,.15f,.28f},wool,69,true);
    for(float side:{-1.f,1.f}){
        sheepPart({side*.34f,1.43f,.92f},{.22f,.095f,.13f},dark,71);
        sheepPart({side*.24f,1.42f,1.13f},{.065f,.065f,.045f},{.91f,.88f,.78f},74);
        sheepPart({side*.255f,1.42f,1.166f},{.030f,.041f,.025f},{.025f,.025f,.022f},75);
    }
    meshPop();
    sheepCount=Uint32(sceneVertices.size())-sheepStart;
    for(Uint32 i=sheepStart;i<sheepStart+sheepCount;++i)sceneVertices[i].part=5;
    for(int j=0;j<4;++j)for(Uint32 i=legStart[j];i<legStart[j]+legCount[j];++i)sceneVertices[i].part=float(j+1);
    sheepCollider=house.size();
    house.push_back({x-.58f,0,z-.88f,1.16f,1.55f,2.1f,0,0,0,true});
}

// Holstein cow, facing +Z. Black patches are part of the body mesh.
void cowCoat(V center,V size,unsigned seed){
    for(int j=0;j<6;++j)for(int i=0;i<12;++i){
        bool black=((i>=1&&i<=3&&j>=2&&j<=4)||(i>=7&&i<=9&&j>=1&&j<=3)||(i>=10&&j>=4));
        float k=.93f+.07f*float((i*17+j*13)%11)/10.f;
        if(black)meshColor(.075f*k,.072f*k,.065f*k);
        else meshColor(.96f*k,.94f*k,.88f*k);
        quad(leafPoint(center,size,i,j,seed),leafPoint(center,size,i,j+1,seed),
             leafPoint(center,size,i+1,j+1,seed),leafPoint(center,size,i+1,j,seed));
    }
}
void makeCow(float x,float z){
    const size_t cowMeshStart=sceneVertices.size();
    meshPush();
    const V white{.96f,.94f,.89f}, black{.075f,.072f,.065f}, pink{.79f,.48f,.45f};
    for(float lx:{-.48f,.48f})for(float lz:{-.85f,.78f}){
        sheepPart({lx,.83f,lz},{.21f,.75f,.23f},white,11);
        sheepPart({lx,.36f,lz},{.14f,.34f,.15f},black,12);
        sheepPart({lx,.13f,lz},{.19f,.13f,.23f},black,15);
    }
    cowCoat({0,1.55f,0},{.76f,.78f,1.35f},23);
    sheepPart({0,1.70f,.98f},{.48f,.62f,.58f},black,28);
    sheepPart({0,1.91f,1.43f},{.43f,.53f,.49f},white,31);
    sheepPart({0,1.61f,1.81f},{.43f,.26f,.26f},pink,36);
    for(float side:{-1.f,1.f}){
        sheepPart({side*.48f,2.08f,1.40f},{.29f,.14f,.20f},black,41);
        sheepPart({side*.48f,2.09f,1.55f},{.20f,.08f,.06f},pink,42);
        sheepPart({side*.27f,2.02f,1.78f},{.095f,.095f,.07f},black,43);
        sheepPart({side*.18f,1.64f,2.035f},{.09f,.055f,.035f},black,44);
        sheepPart({side*.28f,2.39f,1.35f},{.09f,.25f,.09f},{.78f,.72f,.59f},45);
        sheepPart({side*.36f,2.57f,1.35f},{.07f,.12f,.07f},{.65f,.60f,.49f},46);
    }
    sheepPart({0,1.05f,-.63f},{.34f,.24f,.42f},pink,51);
    sheepPart({0,1.22f,-1.32f},{.085f,.55f,.10f},black,52);
    sheepPart({0,.72f,-1.36f},{.15f,.18f,.15f},black,53);
    meshPop();
    for(size_t i=cowMeshStart;i<sceneVertices.size();++i)sceneVertices[i].part=15.f;
}


// The current foot contact and a short trail of previous contacts are sent to
// the vertex shader. No grass vertices or collision blocks need CPU updates.
constexpr int grassContactCount=8;
struct GrassContact {float x=0,z=0,y=0,strength=0;};
struct GrassInteraction {
    GrassContact contacts[grassContactCount]{};
    GrassContact anchor{};
    int next=1;
    bool active=false;
    void stamp(GrassContact contact){
        contact.strength=1.f;
        contacts[next]=contact;
        next=next==grassContactCount-1?1:next+1;
    }
    void update(V pos,float dt,bool touching){
        // The impression springs back in roughly half a second.
        for(int i=1;i<grassContactCount;++i)
            contacts[i].strength=std::max(0.f,contacts[i].strength-dt/.60f);
        if(!touching){
            if(active)stamp(contacts[0]);
            contacts[0].strength=0;
            active=false;
            return;
        }
        GrassContact current{pos.x,pos.z,terrainHeight(pos.x,pos.z),1.f};
        if(!active){
            anchor=current;
        }else{
            float dx=current.x-anchor.x,dz=current.z-anchor.z;
            float d2=dx*dx+dz*dz;
            if(d2>9.f){
                // Teleporting is not a walk across the intervening meadow.
                for(int i=1;i<grassContactCount;++i)contacts[i].strength=0;
                anchor=current;
            }else if(d2>=.50f*.50f){
                stamp(anchor);
                anchor=current;
            }
        }
        contacts[0]=current;
        active=true;
    }
};

#include "resource_pack.inc"
#include "model_loader.inc"
#include "nameplate.inc"
#include "picture_image.inc"
#include "magazine.h"
#include "gpu_renderer.h"
#include "game_clock.h"
#include "inventory.inc"
#include "farm_signs.inc"
int main(int,char**){
    if(!SDL_Init(SDL_INIT_VIDEO)){SDL_Log("%s",SDL_GetError());return 1;}
    const char* executableBase=SDL_GetBasePath();
    const std::string packPath=std::string(executableBase?executableBase:"")+"game.pak";
    gameResources.open(packPath);
    buildHouse();
    ground();drawStoneRoad();
    Uint32 terrainCount=Uint32(sceneVertices.size());
    void (*shapes[])()={cube,pyramid,sphere};
    float colors[][3]={{.9f,.32f,.2f},{.95f,.75f,.2f},{.25f,.65f,.95f},{.65f,.35f,.85f},{.95f,.55f,.2f}};
    for(int i=0;i<5;++i){
        meshPush();meshTranslate((i-2)*2.8f,0,0);
        meshColorVec(colors[i]);
        if(i<3)shapes[i]();else cylinder(i==4);
        meshPop();
    }
    // Replace the three original upstairs bed blocks only when the model loads.
    auto loadFurniture=[&](const char* file,float x,float y,float z,float yaw,bool collision=true,float modelScale=1.f){
        std::string relative=std::string("assets/models/")+file;
        std::string full=std::string(SDL_GetBasePath()?SDL_GetBasePath():"")+relative;
        size_t first=sceneVertices.size();
        if(!loadGLB(full.c_str(),0,0,0,1,false)&&!loadGLB(relative.c_str(),0,0,0,1,false))return false;
        V lo=sceneVertices[first].pos,hi=lo;
        for(size_t i=first;i<sceneVertices.size();++i){
            V p=sceneVertices[i].pos;
            lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
            hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
        }
        float c=std::cos(yaw),s=std::sin(yaw);
        V mn{1e9f,1e9f,1e9f},mx{-1e9f,-1e9f,-1e9f};
        for(size_t i=first;i<sceneVertices.size();++i){
            auto& v=sceneVertices[i];
            float u=v.pos.x-(lo.x+hi.x)*.5f,w=v.pos.z-(lo.z+hi.z)*.5f;
            v.pos={x+modelScale*(c*u+s*w),y+modelScale*(v.pos.y-lo.y),z+modelScale*(-s*u+c*w)};
            V n=v.normal;v.normal={c*n.x+s*n.z,n.y,-s*n.x+c*n.z};
            V p=v.pos;
            mn={std::min(mn.x,p.x),std::min(mn.y,p.y),std::min(mn.z,p.z)};
            mx={std::max(mx.x,p.x),std::max(mx.y,p.y),std::max(mx.z,p.z)};
        }
        if(collision)house.push_back({mn.x,mn.y,mn.z,mx.x-mn.x,mx.y-mn.y,mx.z-mn.z,0,0,0,true});
        return true;
    };
    // Import furniture first; omit old procedural furniture when its GLB is available.
    // Furniture import adds only one collision block per model; do not draw those as boxes.
    size_t originalHouseSize=house.size();
    // Positions are house-local, measured at the bottom centre of each GLB.
    struct Furnishing { const char* model; float x,y,z,yaw; bool solid=true; };
    const Furnishing furnishings[]={
        {"kitchen_unit.glb",-3.07f,.128f,-4.29f,0},
        {"cedar_sofa.glb",1.80f,.15f,.14f,pi},
        {"tea_table.glb",1.90f,.15f,-1.55f,0},
        {"shoe_cabinet.glb",1.97f,.128f,4.40f,pi},
        {"writing_desk.glb",-4.22f,.128f,3.22f,pi*.5f},
        {"desk_chair.glb",-3.30f,.128f,3.22f,-pi*.5f},
        {"bookcase.glb",-3.64f,.128f,1.33f,0},
        {"potted_bamboo.glb",-1.94f,.128f,4.13f,0},
        {"wardrobe.glb",-1.39f,3.12f,-3.48f,-pi*.5f},
        {"bookcase.glb",.82f,3.12f,-4.43f,0},
        {"potted_bamboo.glb",-4.09f,3.16f,3.99f,0},
    };
    for(const auto& lamp:houseLamps){
        size_t first=sceneVertices.size();
        if(!loadFurniture("paper_lantern.glb",HX+lamp.x,lamp.y,HZ+lamp.z,0,false)){
            SDL_Log("Missing paper lantern");
            continue;
        }
        // The amber paper spans y=0.07 to 0.51 m. Keep the cedar ribs shaded.
        for(size_t j=first;j<sceneVertices.size();++j){
            auto& v=sceneVertices[j];
            if(v.color.x>.95f && v.color.y>.7f) v.part=.25f;
        }
    }
    for(const auto& f:furnishings)
        if(!loadFurniture(f.model,HX+f.x,f.y,HZ+f.z,f.yaw,f.solid))
            SDL_Log("Missing house model: %s",f.model);
    bool bedLoaded=loadFurniture("medieval_bed.glb",HX-3.3f,3.12f,HZ-3.15f,pi);
    // Bedside table beside the head of the bed; drawer fronts face into the room (+Z).
    bool nightstandLoaded=loadFurniture("medieval_nightstand.glb",HX-2.05f,3.12f,HZ-4.02f,0.0f);
    if(!nightstandLoaded)SDL_Log("Optional medieval_nightstand.glb not found in assets/models");
    // Place the Doraemon plush directly on the nightstand top (0.635 m above the floor).
    bool dollLoaded=nightstandLoaded&&loadFurniture("doraemon_doll.glb",HX-2.05f,3.755f,HZ-4.02f,0.0f,false);
    if(!dollLoaded)SDL_Log("Optional doraemon_doll.glb or nightstand model not found in assets/models");
    // Wall-mounted picture frame on the solid section of the upstairs rear wall.
    const float pictureX=HX-3.9f,pictureY=4.10f,pictureZ=HZ-4.78f,pictureYaw=0.0f;
    bool pictureFrameLoaded=loadFurniture("medieval_picture_frame.glb",pictureX,pictureY,pictureZ,pictureYaw,false);
    if(!pictureFrameLoaded)SDL_Log("Optional medieval_picture_frame.glb not found in assets/models");
    // Align the television's horizontal centre with the living-room tea table.
    constexpr float tvScale=1.36f;
    constexpr V tvBase{HX+1.90f,.82f,HZ-3.48f};
    bool tvLoaded=loadFurniture("television.glb",tvBase.x,tvBase.y,tvBase.z,0,true,tvScale);
    // Dining set: long axis along X, two stools on either long side.
    bool tableLoaded=loadFurniture("medieval_table.glb",HX-2.85f,.12f,HZ-.65f,0);
    // Food rests on the actual table top (floor .12 + model height .823).
    // The procedural fallback table is .75 m high.
    if(!loadFurniture("roasted_chicken.glb",HX-2.85f,tableLoaded?.943f:.87f,HZ-.65f,.25f))
        SDL_Log("Optional roasted chicken model not found");
    size_t stoolMeshStart=sceneVertices.size(),stoolColliderStart=house.size();
    bool stoolsLoaded=true;
    for(float x:{-3.35f,-2.35f})for(float z:{-1.48f,.18f}){
        if(!loadFurniture("medieval_stool.glb",HX+x,.12f,HZ+z,0))stoolsLoaded=false;
    }
    // Keep the old pair of stools if any new stool fails to load.
    if(!stoolsLoaded){sceneVertices.resize(stoolMeshStart);house.resize(stoolColliderStart);}
    // Japanese shrine entrance torii at the end of the approach.
    const float toriiX=HX,toriiZ=7.0f;
    bool toriiLoaded=loadFurniture("torii.glb",toriiX,0.0f,toriiZ,0.0f,false);
    if(toriiLoaded){
        // Collide with the two pillars only; keep the central passage and lintel clear.
        house.push_back({toriiX-2.15f-.36f,0.0f,toriiZ-.36f,.72f,5.05f,.72f,0,0,0,true});
        house.push_back({toriiX+2.15f-.36f,0.0f,toriiZ-.36f,.72f,5.05f,.72f,0,0,0,true});
    }else{
        SDL_Log("Torii model missing: expected assets/models/torii.glb (also packed into game.pak)");
    }
    std::vector<Block> furnitureColliders(house.begin()+originalHouseSize,house.end());
    house.resize(originalHouseSize);
    if(bedLoaded){
        house.erase(std::remove_if(house.begin(),house.end(),[](const Block& b){
            return (std::abs(b.x-(HX-4.2f))<.001f&&std::abs(b.y-3.12f)<.001f)||
                   (std::abs(b.x-(HX-4.1f))<.001f&&std::abs(b.y-3.42f)<.001f)||
                   (std::abs(b.x-(HX-4.05f))<.001f&&std::abs(b.y-3.65f)<.001f);
        }),house.end());
    }
    if(tableLoaded||stoolsLoaded){
        house.erase(std::remove_if(house.begin(),house.end(),[&](const Block& b){
            auto at=[&](float x,float z,float w,float d){
                return std::abs(b.x-(HX+x))<.001f&&std::abs(b.y-.12f)<.001f&&
                       std::abs(b.z-(HZ+z))<.001f&&std::abs(b.w-w)<.001f&&std::abs(b.d-d)<.001f;
            };
            return (tableLoaded&&at(-3.7f,-1.3f,1.7f,1.25f))||
                   (stoolsLoaded&&(at(-4.1f,-1.05f,.35f,.55f)||at(-1.65f,-1.05f,.35f,.55f)));
        }),house.end());
    }
    if(tvLoaded){
        // Inset just inside the GLB bezel, in front of the glass reflection.
        for(V uv: {V{0,0,0},V{1,0,0},V{1,1,0},V{0,0,0},V{1,1,0},V{0,1,0}}){
            V screen=plus(tvBase,times({(uv.x-.5f)*1.178f,.191f+uv.y*.648f,.042f},tvScale));
            sceneVertices.push_back({screen,{0,0,1},uv,.45f});
        }
        wood(1.05f,.12f,-3.87f,1.7f,.70f,.78f);
        add(1.02f,.76f,-3.90f,1.76f,.06f,.84f,.52f,.31f,.15f);
    }
    drawHouse();
    buildNameplate();
    house.insert(house.end(),furnitureColliders.begin(),furnitureColliders.end());
    drawTrees();
    Farm::utilities();
    Farm::roadSigns();
    drawShrine();
    drawCreekScenery();
    float cowX=-3.5f,cowZ=-5.5f,cowYaw=0,cowPhase=0,cowGait=0;
    makeCow(cowX,cowZ);
    size_t cowCollider=house.size();
    house.push_back({cowX-.78f,0,cowZ-1.45f,1.56f,2.45f,3.50f,0,0,0,true});
    // Resolve assets relative to the executable, then the current directory.
    std::string modelPath=std::string(SDL_GetBasePath()?SDL_GetBasePath():"")+"assets/models/medieval_cart.glb";
    if(!loadGLB(modelPath.c_str(),0,0,5.0f,1.0f))
        loadGLB("assets/models/medieval_cart.glb",0,0,5.0f,1.0f);
    drawGrass();
    Farm::grow();
    // Animated zombie uses local-space named rigid body parts.
    float zombieX=2.8f,zombieZ=5.8f,zombieYaw=0,zombiePhase=0,zombieGait=0;
    size_t zombieCollider=house.size();
    size_t zombieStart=sceneVertices.size();
    std::string zombiePath=std::string(SDL_GetBasePath()?SDL_GetBasePath():"")+"assets/models/zombie.glb";
    if(!loadGLB(zombiePath.c_str(),0,0,0,1,false,true))
        if(!loadGLB("assets/models/zombie.glb",0,0,0,1,false,true))
            SDL_Log("Zombie model missing: copy assets/models/zombie.glb");
    bool zombieLoaded=sceneVertices.size()>zombieStart;
    if(zombieLoaded)house.push_back({zombieX-.35f,0,zombieZ-.35f,.7f,2.02f,.7f,0,0,0,true});
    makeSheep(6.5f,3.5f);
    Uint32 staticCount=Uint32(sceneVertices.size());
    doorOpen=false;doorAngle=0;
    std::string doorPath=std::string(SDL_GetBasePath()?SDL_GetBasePath():"")+"assets/models/medieval_door.glb";
    bool importedDoor=loadGLB(doorPath.c_str(),0,0,0,1,false);
    if(!importedDoor)importedDoor=loadGLB("assets/models/medieval_door.glb",0,0,0,1,false);
    if(importedDoor){
        // Fit the imported mesh into the existing opening, with the left edge as hinge.
        V lo=sceneVertices[staticCount].pos,hi=lo;
        for(size_t i=staticCount;i<sceneVertices.size();++i){
            V p=sceneVertices[i].pos;
            lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
            hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
        }
        float sx=1.9f/std::max(.001f,hi.x-lo.x),sy=2.35f/std::max(.001f,hi.y-lo.y);
        for(size_t i=staticCount;i<sceneVertices.size();++i){
            auto& v=sceneVertices[i];
            v.pos={ (v.pos.x-lo.x)*sx,(v.pos.y-lo.y)*sy,v.pos.z-(lo.z+hi.z)*.5f };
            V n={v.normal.x/sx,v.normal.y/sy,v.normal.z};
            float len=std::sqrt(n.x*n.x+n.y*n.y+n.z*n.z);
            if(len>0)v.normal={n.x/len,n.y/len,n.z/len};
        }
    }else{
        SDL_Log("Door model missing; using fallback wooden slab");
        boxDraw({0,0,-.06f,1.9f,2.35f,.12f,.46f,.24f,.10f,true});
    }
    Uint32 doorCount=Uint32(sceneVertices.size())-staticCount;
    for(size_t i=staticCount;i<sceneVertices.size();++i)sceneVertices[i].part=20;
    bakeGlass();
    bakeCreekWater();
    Farm::water();
    Uint32 swordStart=Uint32(sceneVertices.size());
    std::string swordPath=std::string(SDL_GetBasePath()?SDL_GetBasePath():"")+"assets/models/medieval_sword.glb";
    if(!loadGLB(swordPath.c_str(),0,0,0,1,false))
        loadGLB("assets/models/medieval_sword.glb",0,0,0,1,false);
    Uint32 swordCount=Uint32(sceneVertices.size())-swordStart;
    for(Uint32 i=swordStart;i<sceneVertices.size();++i)sceneVertices[i].part=-3;
    if(!swordCount)SDL_Log("Sword model missing: copy assets/models/medieval_sword.glb");
    MagazineEffects magazines;
    magazines.start=Uint32(sceneVertices.size());
    const std::string magPath=std::string(SDL_GetBasePath()?SDL_GetBasePath():"")+"assets/models/rifle_magazine.glb";
    if(!loadGLB(magPath.c_str(),0,0,0,1,false))
        loadGLB("assets/models/rifle_magazine.glb",0,0,0,1,false);
    magazines.count=Uint32(sceneVertices.size())-magazines.start;
    // Keep separate draw ranges for world instances and the first-person pass.
    for(Uint32 j=0;j<magazines.count;++j){
        auto& v=sceneVertices[magazines.start+j];
        v.part=.375f;
        Vertex held=v;held.part=-6;sceneVertices.push_back(held);
    }
    Uint32 rifleStart=Uint32(sceneVertices.size());
    std::string riflePath=std::string(SDL_GetBasePath()?SDL_GetBasePath():"")+"assets/models/modern_rifle_game_prop.glb";
    if(!loadGLB(riflePath.c_str(),0,0,0,1,false,false,magazines.count!=0))
        loadGLB("assets/models/modern_rifle_game_prop.glb",0,0,0,1,false,false,magazines.count!=0);
    Uint32 rifleCount=Uint32(sceneVertices.size())-rifleStart;
    float muzzle=0;
    for(size_t j=rifleStart;j<sceneVertices.size();++j){
        auto& v=sceneVertices[j];
        // Model faces +X; rotate into camera-forward +Z.
        V p=v.pos,n=v.normal;
        v.pos={-p.z*.65f,(p.y-.155f)*.65f,p.x*.65f};
        v.normal={-n.z,n.y,n.x};v.part=-4;
        muzzle=std::max(muzzle,v.pos.z);
    }
    Uint32 flashStart=Uint32(sceneVertices.size());
    if(rifleCount){
        // Small stylized emissive star, visible only during the shot effect.
        V center{0,0,muzzle+.03f};
        for(int j=0;j<8;++j){
            float a=j*pi/4,b=(j+.5f)*pi/4;
            V p{.065f*std::cos(a),.065f*std::sin(a),muzzle+.03f};
            V q{.022f*std::cos(b),.022f*std::sin(b),muzzle+.03f};
            V r{.065f*std::cos(a+pi/4),.065f*std::sin(a+pi/4),muzzle+.03f};
            for(V v:{center,p,q,center,q,r})sceneVertices.push_back({v,{0,0,0},{1,.76f,.24f},-5});
        }
    }
    Uint32 flashCount=Uint32(sceneVertices.size())-flashStart;
    // First-person flashlight: a compact dark handle and pale front lens.
    Uint32 flashlightStart=Uint32(sceneVertices.size());
    // Tapered barrel with rubber grip, brass ring and a recessed lens.
    auto torchBand=[](float z0,float z1,float r0,float r1,V color){
        auto rim=[](int i,float r,float z){
            float a=i*pi/12.f;
            return V{r*std::cos(a),r*std::sin(a),z};
        };
        for(int i=0;i<24;++i){
            float shade=.69f+.31f*std::sin((i+.5f)*pi/12);
            meshColor(color.x*shade,color.y*shade,color.z*shade);
            quad(rim(i,r0,z0),rim(i+1,r0,z0),rim(i+1,r1,z1),rim(i,r1,z1));
        }
    };
    V rubber{.16f,.19f,.23f},steel{.34f,.39f,.44f},amber{1,.61f,.15f};
    torchBand(-.26f,-.26f,0,.05f,steel);
    torchBand(-.26f,.08f,.05f,.05f,rubber);
    for(int i=0;i<9;i++)torchBand(-.23f+.027f*i,-.222f+.027f*i,.052f,.052f,steel);
    torchBand(.08f,.15f,.05f,.083f,steel);
    torchBand(.15f,.24f,.083f,.083f,rubber);
    torchBand(.162f,.18f,.084f,.084f,amber);
    torchBand(.24f,.24f,.083f,.071f,steel);
    torchBand(.24f,.235f,.071f,0,{.88f,.91f,.92f});
    meshColor(1,1,1);
    for(size_t j=flashlightStart;j<sceneVertices.size();++j)sceneVertices[j].part=-7.f;
    Uint32 flashlightCount=Uint32(sceneVertices.size())-flashlightStart;
    Uint32 playerShadowStart=Uint32(sceneVertices.size());
    appendPlayerShadowProxy(sceneVertices);
    Uint32 playerShadowCount=Uint32(sceneVertices.size())-playerShadowStart;
    auto* w=SDL_CreateWindow("3dGameTest | SDL_GPU",1280,720,SDL_WINDOW_RESIZABLE|SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if(!w){SDL_Log("%s",SDL_GetError());SDL_Quit();return 1;}
    GpuRenderer renderer;
    if(!renderer.init(w,sceneVertices)){
        SDL_Log("SDL_GPU initialization failed: %s",SDL_GetError());
        renderer.shutdown();SDL_DestroyWindow(w);SDL_Quit();return 1;
    }
    // CPU mesh is no longer needed after upload. Collision blocks remain on CPU.
    std::vector<Vertex>().swap(sceneVertices);
    SDL_SetWindowRelativeMouseMode(w,true);
    // Spawn above the open central meadow, then let gravity settle the
    // player onto the terrain. Starting slightly airborne avoids an initial
    // ground-contact state being mistaken for a raised floor/platform.
    V pos{0,0,0};
    bool spawnFound=false;
    const V spawnCandidates[]={{0,0,0},{-2.5f,0,0},{2.5f,0,0},{0,0,3.0f},{0,0,-3.0f},{-4.0f,0,3.0f},{4.0f,0,3.0f}};
    for(const V& candidate:spawnCandidates){
        float floor=terrainHeight(candidate.x,candidate.z);
        if(!blocked(candidate.x,floor+.10f,candidate.z)){
            pos={candidate.x,floor+eye+1.25f,candidate.z};
            spawnFound=true;break;
        }
    }
    if(!spawnFound)pos={0,terrainHeight(0,0)+eye+1.25f,0};
    float yaw=0,pitch=0,vy=0; bool fly=false, grounded=false;
    bool seatedOnSofa=false,seatTransition=false;
    bool tvSeat=false;
    float tvTime=0;
    bool tvPlaying=false;
    // Pelican, friendship, ghost story. Shuffle each set without repeating at the boundary.
    constexpr float episodeSeconds[]={16.f,24.f,28.f};
    int playlist[]={0,1,2},nextEpisode=3,episode=-1;
    auto tuneNext=[&](){
        if(nextEpisode==3){
            for(int i=2;i>0;--i)std::swap(playlist[i],playlist[SDL_rand(i+1)]);
            if(playlist[0]==episode)std::swap(playlist[0],playlist[1+SDL_rand(2)]);
            nextEpisode=0;
        }
        episode=playlist[nextEpisode++];
    };
    V preSitPosition{},seatMoveStart{},seatMoveTarget{};
    float preSitYaw=0,preSitPitch=0,seatYawStart=0,seatYawTarget=0;
    float seatPitchStart=0,seatPitchTarget=0,seatTransitionTime=0;
    constexpr float seatTransitionDuration=.72f;
    auto beginSeatTransition=[&](V target,float targetYaw,float targetPitch){
        seatMoveStart=pos;seatMoveTarget=target;
        seatYawStart=yaw;seatYawTarget=yaw+std::remainder(targetYaw-yaw,360.f);
        seatPitchStart=pitch;seatPitchTarget=targetPitch;
        seatTransitionTime=0;seatTransition=true;
    };
    struct SitSpot { float x,z,yaw; const char* label; bool watchesTV=false; };
    // All usable seats: living-room sofa, four dining stools, and the desk chair.
    const SitSpot sitSpots[]={
        {HX+1.80f,HZ+.14f,1.6f,"sofa",true},
        {HX-3.35f,HZ-1.48f,pi,"dining stool"},
        {HX-2.35f,HZ-1.48f,pi,"dining stool"},
        {HX-3.35f,HZ+.18f,0.0f,"dining stool"},
        {HX-2.35f,HZ+.18f,0.0f,"dining stool"},
        {HX-3.30f,HZ+3.22f,-pi*.5f,"desk chair"}
    };
    GrassInteraction grassInteraction;
    bool running=true,locked=true,wire=false,flashlightOn=true;
    enum class Menu { Closed, Settings, World };
    Menu menu=Menu::Closed;
    auto setMenu=[&](Menu next){
        menu=next;
        locked=menu==Menu::Closed;
        SDL_SetWindowRelativeMouseMode(w,locked);
    };
    auto teleport=[&](float x,float z,float heading=0.f,float tilt=0.f){
        seatedOnSofa=seatTransition=fly=false;
        pos={x,terrainHeight(x,z)+eye+.08f,z};
        yaw=heading;pitch=tilt;vy=0;grounded=true;
    };
    Inventory inventory;
    int rounds=12,reserve=48;
    float shotEffect=0,reloadTime=0,hitEffect=0;
    constexpr int gameMagazine=12;
    const float attackDurations[3]={.55f,.45f,.66f};
    int attackType=0,nextAttack=0;
    float swingDuration=attackDurations[0],swingTime=swingDuration;
    float comboIdle=0;
    bool queuedAttack=false;
    // A short visual impulse, independent of the patrol and collision position.
    constexpr float recoilDuration=.48f;
    float recoilAge=recoilDuration;
    V recoilImpulse{},recoilStart{},zombieRecoil{};
    auto reactToHit=[&](V direction,float strength,float twist){
        recoilStart=zombieRecoil;
        recoilAge=0;
        float horizontal=std::max(.001f,std::hypot(direction.x,direction.z));
        recoilImpulse={strength*direction.x/horizontal,twist,strength*direction.z/horizontal};
    };
    auto clearZombiePath=[&](V dir,float distance){
        V hit,normal;
        return !raycastWorld(pos,dir,house,zombieCollider,SIZE_MAX,distance,hit,normal);
    };
    auto swordContact=[&](){
        if(!zombieLoaded || !swordCount)return;
        float a=yaw*pi/180.f,b=pitch*pi/180.f;
        V aim{std::sin(a)*std::cos(b),std::sin(b),-std::cos(a)*std::cos(b)};
        V delta{zombieX-pos.x,0,zombieZ-pos.z};
        float range=std::hypot(delta.x,delta.z);
        delta.y=std::clamp(pos.y+range*std::tan(b),.35f,1.85f)-pos.y;
        float distance=std::hypot(range,delta.y);
        if(distance<.001f || distance>(attackType==1?2.65f:2.3f))return;
        V dir=times(delta,1/distance);
        float alignment=aim.x*dir.x+aim.y*dir.y+aim.z*dir.z;
        if(alignment<(attackType==0?.72f:.88f) || !clearZombiePath(dir,distance))return;
        if(attackType==0)dir=plus(dir,{-.65f*std::cos(a),0,-.65f*std::sin(a)});
        reactToHit(dir,attackType==2?.52f:.42f,attackType==0?.38f:-.14f);
    };
    auto startAttack=[&](){attackType=nextAttack;nextAttack=(nextAttack+1)%3;swingDuration=attackDurations[attackType];swingTime=0;comboIdle=0;queuedAttack=false;};
    auto toggleInventory=[&](){
        if(inventory.open){if(!inventory.close())return;locked=true;}
        else{inventory.open=true;locked=false;}
        SDL_SetWindowRelativeMouseMode(w,locked);
    };
    auto lookingAtPicture=[&](){
        if(!pictureFrameLoaded)return false;
        const float a=yaw*pi/180.f,b=pitch*pi/180.f;
        V dir{std::sin(a)*std::cos(b),std::sin(b),-std::cos(a)*std::cos(b)};
        const float planeZ=pictureZ+.096f;
        if(dir.z>=-.05f)return false;
        const float t=(planeZ-pos.z)/dir.z;
        if(t<0.f||t>3.8f)return false;
        const float hitX=pos.x+dir.x*t,hitY=pos.y+dir.y*t;
        return std::abs(hitX-pictureX)<=.42f&&
               hitY>=pictureY+.05f&&hitY<=pictureY+.63f;
    };
    enum class Action { None, Stand, Picture, Sit, Door };
    struct Interaction {
        Action action;
        const char* prompt;
        const SitSpot* seat=nullptr;
    };
    // Both the HUD and E use this priority and the same distance checks.
    auto interaction=[&]()->Interaction{
        if(seatTransition)return {Action::None,nullptr};
        if(seatedOnSofa)return {Action::Stand,"STAND UP"};
        if(lookingAtPicture())return {Action::Picture,"CHANGE PICTURE"};
        if(!fly && pos.y<3){
            const SitSpot* nearest=nullptr;
            float best=1.45f;
            for(const auto& seat:sitSpots){
                float d=std::hypot(pos.x-seat.x,pos.z-seat.z);
                if(d<best){best=d;nearest=&seat;}
            }
            if(nearest)return {Action::Sit,"SIT DOWN",nearest};
            if(std::hypot(pos.x-HX,pos.z-(HZ+4.8f))<3)
                return {Action::Door,doorOpen?"CLOSE DOOR":"OPEN DOOR"};
        }
        return {Action::None,nullptr};
    };
    auto chooseAndLoadPicture=[&](){
        const bool restoreMouse=locked;
        if(restoreMouse){SDL_SetWindowRelativeMouseMode(w,false);locked=false;}
        std::string path;
        if(choosePictureFile(path)){
            std::vector<Vertex> imageMesh;
            if(buildPictureImageMesh(path.c_str(),pictureX,pictureY,pictureZ,pictureYaw,imageMesh)){
                if(!renderer.uploadPicture(imageMesh))
                    SDL_Log("Could not upload selected picture to SDL_GPU.");
                else SDL_Log("Picture frame image loaded: %s",path.c_str());
            }else SDL_Log("Could not build picture image mesh; previous picture remains.");
        }
        if(restoreMouse){SDL_SetWindowRelativeMouseMode(w,true);locked=true;}
    };
    GameClock clock;
    bool chatting=false;
    std::string chatInput,chatReply;
    Uint64 replyUntil=0;
    auto closeChat=[&](){
        SDL_StopTextInput(w);
        chatting=false;
        chatInput.clear();
    };
    float sheepTime=0,actualX=6.5f,actualZ=3.5f,actualYaw=-pi/2;
    float sheepTargetX=6.5f,sheepTargetZ=3.5f,sheepPause=0;
    float cowTargetX=cowX,cowTargetZ=cowZ,cowPause=0;
    float zombieTargetX=2.8f,zombieTargetZ=5.8f,zombiePause=0;
    Uint32 animalRng=0x51A7BEEFu;
    auto animalRandom=[&](){animalRng^=animalRng<<13;animalRng^=animalRng>>17;animalRng^=animalRng<<5;return float(animalRng&0xffffffu)/16777216.f;};
    auto chooseTarget=[&](float cx,float cz,float radius,float& tx,float& tz){
        for(int attempt=0;attempt<18;++attempt){float a=animalRandom()*2*pi,r=radius*(.25f+.75f*std::sqrt(animalRandom()));float x=cx+std::cos(a)*r,z=cz+std::sin(a)*r;if(std::abs(x)>groundHalfExtent-4||std::abs(z)>groundHalfExtent-4)continue;if(std::abs(x-creekCenter(z))<creekBankWidth(z)+1.5f)continue;if(std::hypot(x-HX,z-HZ)<8.f)continue;tx=x;tz=z;return;}
        tx=cx;tz=cz;
    };
    float logTime=0,playerGait=0,playerWalkPhase=0,playerWalkBlend=0;
    Uint64 last=SDL_GetTicksNS(),lastAnimalTick=last;
    while(running){
        Uint64 now=SDL_GetTicksNS();
        if(menu!=Menu::World)clock.advance(double(now-last)*1e-9);
        float dt=std::min(.05f,float(now-last)*1e-9f);last=now;
        float animalDt=std::min(.25f,float(now-lastAnimalTick)*1e-9f);lastAnimalTick=now;
        playerGait=0;
        sheepTime+=animalDt;
        shotEffect=std::max(0.f,shotEffect-animalDt);
        hitEffect=std::max(0.f,hitEffect-animalDt);
        float previousReload=reloadTime;
        if(reloadTime>0){
            reloadTime=std::max(0.f,reloadTime-animalDt);
            if(reloadTime==0){int n=std::min(gameMagazine-rounds,reserve);rounds+=n;reserve-=n;}
        }
        magazines.update(animalDt,previousReload,reloadTime,pos,yaw,pitch);
        recoilAge=std::min(recoilDuration,recoilAge+animalDt);
        float previousSwing=swingTime;
        swingTime=std::min(swingDuration,swingTime+animalDt);
        // Cross the impact frame once even when a frame is skipped.
        float contact=swingDuration*(attackType==0?.42f:.50f);
        if(!inventory.open && inventory.swordEquipped() && previousSwing<contact && swingTime>=contact)
            swordContact();
        if(inventory.open||!inventory.swordEquipped()){
            swingTime=swingDuration;queuedAttack=false;nextAttack=0;comboIdle=0;
        }else if(swingTime>=swingDuration){
            if(queuedAttack)startAttack();
            else {comboIdle+=animalDt;if(comboIdle>1.2f)nextAttack=0;}
        }
        // Sheep wanders a broad meadow region and pauses to graze between destinations.
        sheepPause=std::max(0.f,sheepPause-animalDt);
        float sheepDx=sheepTargetX-actualX,sheepDz=sheepTargetZ-actualZ,sheepDistance=std::hypot(sheepDx,sheepDz);
        if(sheepDistance<.45f&&sheepPause<=0.f){sheepPause=1.2f+animalRandom()*3.2f;chooseTarget(6.5f,3.5f,17.f,sheepTargetX,sheepTargetZ);}
        bool sheepWalking=sheepPause<=0.f&&sheepDistance>=.45f;
        if(sheepWalking){float step=std::min(sheepDistance,1.05f*animalDt),nx=actualX+sheepDx/sheepDistance*step,nz=actualZ+sheepDz/sheepDistance*step;Block candidate=house[sheepCollider];candidate.x=nx-1.1f;candidate.z=nz-.65f;bool blockedAnimal=false;for(size_t bi=0;bi<house.size();++bi){if(bi==sheepCollider||bi==cowCollider||bi==zombieCollider)continue;const auto& b=house[bi];if(b.solid&&b.y<1.5f&&candidate.x<b.x+b.w&&candidate.x+candidate.w>b.x&&candidate.z<b.z+b.d&&candidate.z+candidate.d>b.z){blockedAnimal=true;break;}}if(!blockedAnimal&&std::abs(nx)<groundHalfExtent-2&&std::abs(nz)<groundHalfExtent-2){actualX=nx;actualZ=nz;house[sheepCollider]=candidate;}else{chooseTarget(6.5f,3.5f,17.f,sheepTargetX,sheepTargetZ);sheepPause=.5f;}}
        if(sheepWalking&&sheepDistance>.001f)actualYaw=std::atan2(sheepDx,sheepDz);
        float gait=sheepWalking?std::sin(sheepTime*8.f)*.55f:0.f;
        // Cow explores its own larger meadow patch with independent random turns.
        cowPause=std::max(0.f,cowPause-animalDt);
        float cdx=cowTargetX-cowX,cdz=cowTargetZ-cowZ,cdist=std::hypot(cdx,cdz);
        if(cdist<.65f&&cowPause<=0.f){cowPause=2.f+animalRandom()*4.f;chooseTarget(-3.5f,-5.5f,21.f,cowTargetX,cowTargetZ);}
        bool cowWalking=cowPause<=0.f&&cdist>=.65f;
        if(cowWalking){float step=std::min(cdist,.72f*animalDt),nx=cowX+cdx/cdist*step,nz=cowZ+cdz/cdist*step;Block candidate=house[cowCollider];candidate.x=nx-.78f;candidate.z=nz-1.45f;bool blockedAnimal=false;for(size_t bi=0;bi<house.size();++bi){if(bi==cowCollider||bi==sheepCollider||bi==zombieCollider)continue;const auto& b=house[bi];if(b.solid&&b.y<2.1f&&candidate.x<b.x+b.w&&candidate.x+candidate.w>b.x&&candidate.z<b.z+b.d&&candidate.z+candidate.d>b.z){blockedAnimal=true;break;}}if(!blockedAnimal&&std::abs(nx)<groundHalfExtent-3&&std::abs(nz)<groundHalfExtent-3){cowX=nx;cowZ=nz;house[cowCollider].x=nx-.78f;house[cowCollider].z=nz-1.45f;}else{chooseTarget(-3.5f,-5.5f,21.f,cowTargetX,cowTargetZ);cowPause=1.f;}}
        if(cowWalking&&cdist>.001f)cowYaw=std::atan2(cdx,cdz);
        cowGait+=((cowWalking?1.f:0.f)-cowGait)*std::min(1.f,animalDt*5.f);
        cowPhase+=cowWalking?animalDt*5.f:0.f;
        logTime+=animalDt;
        if(logTime>=2){logTime=0;SDL_Log("Sheep animation: x=%.2f, gait=%.2f",actualX,gait);}
        SDL_Event e;
        while(SDL_PollEvent(&e)){
            if(e.type==SDL_EVENT_QUIT)running=false;
            const bool enter=e.type==SDL_EVENT_KEY_DOWN && !e.key.repeat &&
                (e.key.scancode==SDL_SCANCODE_RETURN || e.key.scancode==SDL_SCANCODE_KP_ENTER);
            if(chatting){
                if(enter){
                    auto reply=clock.submit(chatInput);
                    if(!reply.empty()){
                        chatReply=reply;
                        replyUntil=SDL_GetTicks()+6500;
                    }
                    closeChat();
                }else if(e.type==SDL_EVENT_TEXT_INPUT){
                    // SDL commits complete UTF-8 sequences. Never truncate a character.
                    if(chatInput.size()+std::strlen(e.text.text)<=48)chatInput+=e.text.text;
                }else if(e.type==SDL_EVENT_KEY_DOWN){
                    if(e.key.scancode==SDL_SCANCODE_ESCAPE)closeChat();
                    else if(e.key.scancode==SDL_SCANCODE_BACKSPACE && !chatInput.empty()){
                        size_t i=chatInput.size()-1;
                        while(i && (chatInput[i]&0xc0)==0x80)--i;
                        chatInput.resize(i);
                    }
                }
                continue;
            }
            if(menu==Menu::World){
                if(e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat &&
                   (e.key.scancode==SDL_SCANCODE_P||e.key.scancode==SDL_SCANCODE_ESCAPE))
                    setMenu(Menu::Closed);
                const bool click=e.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&e.button.button==SDL_BUTTON_LEFT;
                if(click||e.type==SDL_EVENT_MOUSE_MOTION){
                    int ww,hh;SDL_GetWindowSize(w,&ww,&hh);
                    inventory.pointer(click?e.button.x:e.motion.x,click?e.button.y:e.motion.y,ww,hh);
                    if(click)if(const auto* button=inventory.worldHit()){
                        using A=Inventory::WorldAction;
                        switch(button->action){
                        case A::Spawn:teleport(0,0);break;
                        case A::House:teleport(HX,HZ+8);break;
                        case A::Farm:teleport(20,4,69,-10);break;
                        case A::Flight:
                            if(fly)teleport(HX,HZ+8);
                            else{seatedOnSofa=seatTransition=false;fly=true;vy=0;}
                            break;
                        case A::Preset:clock.setMinutes(button->minutes);continue;
                        case A::Adjust:clock.adjustMinutes(button->minutes);continue;
                        case A::Close:break;
                        }
                        setMenu(Menu::Closed);
                    }
                }
                continue;
            }
            if(enter && !inventory.open && menu==Menu::Closed){
                chatting=SDL_StartTextInput(w);
                if(!chatting)SDL_Log("Chat input: %s",SDL_GetError());
                continue;
            }
            if(e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat){
                auto sc=e.key.scancode;
                if(menu==Menu::Settings){if(sc==SDL_SCANCODE_ESCAPE)setMenu(Menu::Closed);continue;}
                if(sc==SDL_SCANCODE_B||(inventory.open&&sc==SDL_SCANCODE_ESCAPE)){toggleInventory();continue;}
                if(sc>=SDL_SCANCODE_1&&sc<=SDL_SCANCODE_9){inventory.select(int(sc-SDL_SCANCODE_1));continue;}
                if(inventory.open)continue;
                if(sc==SDL_SCANCODE_ESCAPE){setMenu(Menu::Settings);continue;}
                if(sc==SDL_SCANCODE_P){setMenu(Menu::World);continue;}
                if(e.key.scancode==SDL_SCANCODE_R&&inventory.rifleEquipped()&&rounds<gameMagazine&&reserve>0&&rifleCount&&reloadTime==0)reloadTime=MagazineEffects::duration;
                if(sc==SDL_SCANCODE_F && inventory.flashlightEquipped())flashlightOn=!flashlightOn;
                if(sc==SDL_SCANCODE_H)teleport(HX,HZ+8);
                if(sc==SDL_SCANCODE_E){
                    const auto target=interaction();
                    switch(target.action){
                    case Action::Stand:
                        beginSeatTransition(preSitPosition,preSitYaw,preSitPitch);
                        seatedOnSofa=false;vy=0;grounded=true;
                        break;
                    case Action::Picture:
                        chooseAndLoadPicture();
                        break;
                    case Action::Sit:
                        preSitPosition=pos;preSitYaw=yaw;preSitPitch=pitch;
                        tvSeat=target.seat->watchesTV;
                        beginSeatTransition({target.seat->x,1.12f,target.seat->z},target.seat->yaw,tvSeat?6.4f:0.f);
                        seatedOnSofa=true;vy=0;grounded=true;
                        SDL_Log("Sitting on %s. Press E to stand.",target.seat->label);
                        break;
                    case Action::Door:
                        if(!doorOpen)doorOpenSign=pos.z>HZ+4.8f?1.f:-1.f;
                        doorOpen=!doorOpen;
                        break;
                    case Action::None:break;
                    }
                }
                if(e.key.scancode==SDL_SCANCODE_SPACE && grounded && !fly){vy=5.0f;grounded=false;}
            }
            if(menu==Menu::Settings){
                if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&e.button.button==SDL_BUTTON_LEFT){
                    int ww=0,hh=0;SDL_GetWindowSize(w,&ww,&hh);
                    switch(inventory.settingsClick(e.button.x,e.button.y,ww,hh)){
                        case 0:renderer.sunShadows=!renderer.sunShadows;break;
                        case 1:renderer.grassTexture=!renderer.grassTexture;break;
                        case 2:wire=!wire;break;
                        case 3:SDL_SetWindowFullscreen(w,(SDL_GetWindowFlags(w)&SDL_WINDOW_FULLSCREEN)==0);break;
                        case 4:setMenu(Menu::Closed);break;
                    }
                }
                continue;
            }
            if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button==SDL_BUTTON_LEFT &&
               locked && !inventory.open && inventory.flashlightEquipped()){
                flashlightOn=!flashlightOn;
                continue;
            }
            if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&e.button.button==SDL_BUTTON_LEFT&&locked&&!inventory.open&&inventory.rifleEquipped()&&rifleCount&&reloadTime==0&&shotEffect==0&&rounds>0){
                --rounds;shotEffect=.18f;
                // Abstract arcade hit detection against the existing fictional zombie.
                float a=yaw*pi/180.f,b=pitch*pi/180.f;
                V direction{std::sin(a)*std::cos(b),std::sin(b),-std::cos(a)*std::cos(b)};
                bool hitZombie=false;
                if(zombieLoaded){
                    float distance=0;
                    V normal;
                    if(rayBlock(pos,direction,house[zombieCollider],30.f,distance,normal)
                       && clearZombiePath(direction,distance)){
                        float height=pos.y+direction.y*distance;
                        float side=(pos.x-zombieX)*direction.z-(pos.z-zombieZ)*direction.x;
                        reactToHit(direction,height>1.55f?.45f:.32f,side<0?-.22f:.22f);
                        hitEffect=.25f;hitZombie=true;
                    }
                }
                if(!hitZombie){
                    V hitPos{0,0,0},hitNormal{0,1,0};
                    if(raycastWorld(pos,direction,house,zombieCollider,sheepCollider,45.f,hitPos,hitNormal)){
                        bulletHoles.push_back({plus(hitPos,times(hitNormal,.006f)),hitNormal,.085f});
                        if(bulletHoles.size()>64)bulletHoles.erase(bulletHoles.begin());
                        auto decalMesh=buildBulletHoleMesh(bulletHoles);
                        if(!renderer.uploadBulletHoles(decalMesh))SDL_Log("Could not upload bullet-hole decals: %s",SDL_GetError());
                    }
                }
            }
            if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&e.button.button==SDL_BUTTON_LEFT&&locked&&!inventory.open&&inventory.swordEquipped()&&swordCount){
                if(swingTime>=swingDuration)startAttack();
                else queuedAttack=true;
            }
            if(e.type==SDL_EVENT_MOUSE_WHEEL && !inventory.open){if(e.wheel.y>0)inventory.scroll(1);else if(e.wheel.y<0)inventory.scroll(-1);}
            if(inventory.open&&(e.type==SDL_EVENT_MOUSE_MOTION||e.type==SDL_EVENT_MOUSE_BUTTON_DOWN)){
                int ww=0,hh=0;SDL_GetWindowSize(w,&ww,&hh);
                float mx=0,my=0;SDL_GetMouseState(&mx,&my);inventory.pointer(mx,my,ww,hh);
                if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&(e.button.button==SDL_BUTTON_LEFT||e.button.button==SDL_BUTTON_RIGHT))inventory.click(e.button.button==SDL_BUTTON_RIGHT);
            }
            if(e.type==SDL_EVENT_MOUSE_MOTION&&locked&&!inventory.open&&!seatTransition){
                yaw+=e.motion.xrel*.12f;pitch=std::clamp(pitch-e.motion.yrel*.12f,-89.f,89.f);
            }
        }
        // Sweep the hinge in small angular steps; stop if the leaf would hit the player.
        float desiredDoor=doorOpen?doorOpenSign*pi*.5f:0.f;
        float deltaDoor=std::clamp(desiredDoor-doorAngle,-2.8f*dt,2.8f*dt);
        int doorSteps=std::max(1,int(std::ceil(std::abs(deltaDoor)/.025f)));
        for(int j=0;j<doorSteps;++j){
            float next=doorAngle+deltaDoor/doorSteps;
            if(!fly&&doorHits(pos.x,pos.y-eye,pos.z,next))break;
            doorAngle=next;
        }
        if(seatTransition){
            seatTransitionTime=std::min(seatTransitionDuration,seatTransitionTime+dt);
            float t=seatTransitionTime/seatTransitionDuration;
            // Smoothstep easing gives a gentle lean-down/stand-up camera movement.
            float eased=t*t*(3.f-2.f*t);
            pos={seatMoveStart.x+(seatMoveTarget.x-seatMoveStart.x)*eased,
                 seatMoveStart.y+(seatMoveTarget.y-seatMoveStart.y)*eased,
                 seatMoveStart.z+(seatMoveTarget.z-seatMoveStart.z)*eased};
            yaw=seatYawStart+(seatYawTarget-seatYawStart)*eased;
            pitch=seatPitchStart+(seatPitchTarget-seatPitchStart)*eased;
            if(t>=1.f){seatTransition=false;pos=seatMoveTarget;yaw=seatYawTarget;pitch=seatPitchTarget;}
        }
        if(!chatting&&menu==Menu::Closed&&!inventory.open&&!seatedOnSofa&&!seatTransition){
        const bool* k=SDL_GetKeyboardState(nullptr);
        float a=yaw*pi/180, f=float(k[SDL_SCANCODE_W])-float(k[SDL_SCANCODE_S]),s=float(k[SDL_SCANCODE_D])-float(k[SDL_SCANCODE_A]);
        float len=std::max(1.f,std::sqrt(f*f+s*s)),speed=(k[SDL_SCANCODE_LSHIFT]?10.f:5.f)*dt/len;
        float dx=(std::sin(a)*f+std::cos(a)*s)*speed,dz=(-std::cos(a)*f+std::sin(a)*s)*speed;
        const V beforeMove=pos;
        if(fly){
            pos.x+=dx;pos.z+=dz;
            pos.y=std::max(terrainHeight(pos.x,pos.z)+eye+.20f,pos.y+5*dt*(float(k[SDL_SCANCODE_SPACE])-float(k[SDL_SCANCODE_LCTRL])));
        }else{
            // Walking stays on visible terrain; free-flight mode remains unrestricted.
            constexpr float edge=groundHalfExtent-radius;
            dx=std::clamp(pos.x+dx,-edge,groundEast-radius)-pos.x;
            dz=std::clamp(pos.z+dz,-edge,edge)-pos.z;
            movePlayer(pos,dx,dz,grounded);
            float feet=pos.y-eye;
            vy-=12*dt;
            float next=feet+vy*dt;
            float floorY=support(pos.x,pos.z,feet+.001f);
            if(vy<=0 && next<=floorY){pos.y=floorY+eye;vy=0;grounded=true;}
            else if(vy>0 && blocked(pos.x,next,pos.z)){vy=0;grounded=false;}
            else {pos.y=next+eye;grounded=false;}
            // Recovery guard: if a stale save/teleport or an earlier physics
            // frame leaves the camera below the terrain, restore ground contact.
            float actualGround=terrainHeight(pos.x,pos.z);
            if(!fly && pos.y-eye<actualGround-.05f){
                pos.y=actualGround+eye+.06f;vy=0;grounded=true;
            }
        }
        float walked=std::hypot(pos.x-beforeMove.x,pos.z-beforeMove.z);
        // Ignore collision jitter and cap displacement spikes so the shadow
        // gait only responds to intentional, smooth player movement.
        float safeDt=std::clamp(dt,1.f/240.f,1.f/20.f);
        float rawWalkSpeed=walked/safeDt;
        float walkSpeed=std::clamp(rawWalkSpeed,0.f,3.2f);
        bool reallyWalking=!fly && walked>0.0025f && walkSpeed>0.22f;
        float targetBlend=reallyWalking?std::clamp((walkSpeed-.22f)/1.8f,0.f,1.f):0.f;
        playerWalkBlend+=std::clamp(targetBlend-playerWalkBlend,-4.5f*safeDt,4.5f*safeDt);
        if(reallyWalking){
            float phaseRate=(walkSpeed/1.35f)*2*pi;
            playerWalkPhase=std::fmod(playerWalkPhase+phaseRate*safeDt,2*pi);
        }
        playerGait=std::sin(playerWalkPhase)*playerWalkBlend;
        }else{playerWalkBlend=0.f;}
        // Quick recoil, small counter-swing, then settle. Blend from the
        // current pose on repeated hits rather than resetting to upright.
        auto smooth=[](float t){t=std::clamp(t,0.f,1.f);return t*t*(3-2*t);};
        float rise=smooth(recoilAge/.085f);
        float settle=1-smooth((recoilAge-.085f)/.255f);
        float rebound=.13f*smooth((recoilAge-.23f)/.11f)*(1-smooth((recoilAge-.34f)/.14f));
        zombieRecoil=plus(times(recoilStart,1-rise),times(recoilImpulse,rise*settle-rebound));
        if(zombieLoaded){
            // Passive zombie patrol with a larger roaming radius and random destinations.
            zombiePause=std::max(0.f,zombiePause-animalDt);
            float zdx=zombieTargetX-zombieX,zdz=zombieTargetZ-zombieZ,zdistance=std::hypot(zdx,zdz);
            if(zdistance<.55f&&zombiePause<=0.f){zombiePause=1.f+animalRandom()*2.8f;chooseTarget(2.8f,5.8f,18.f,zombieTargetX,zombieTargetZ);}
            float moved=0;bool zombieWalking=recoilAge>=.25f&&zombiePause<=0.f&&zdistance>=.55f;
            if(zombieWalking){float targetYaw=std::atan2(zdx,-zdz),diff=std::remainder(targetYaw-zombieYaw,2*pi);zombieYaw+=std::clamp(diff,-4.2f*animalDt,4.2f*animalDt);if(std::abs(diff)<.65f){float step=std::min(zdistance,.82f*animalDt),nx=zombieX+zdx/zdistance*step,nz=zombieZ+zdz/zdistance*step;auto freeAt=[&](float x,float z){auto hit=[&](const Block& b){return b.solid&&b.y<1.9f&&b.y+b.h>.23f&&x+.35f>b.x&&x-.35f<b.x+b.w&&z+.35f>b.z&&z-.35f<b.z+b.d;};for(size_t i=0;i<house.size();++i)if(i!=zombieCollider&&i!=sheepCollider&&i!=cowCollider&&hit(house[i]))return false;return !hit(doorBlock())&&(std::abs(pos.y-eye)>1.9f||std::hypot(x-pos.x,z-pos.z)>1.0f);};if(freeAt(nx,nz)&&std::abs(nx)<groundHalfExtent-2&&std::abs(nz)<groundHalfExtent-2){moved=std::hypot(nx-zombieX,nz-zombieZ);zombieX=nx;zombieZ=nz;}else{chooseTarget(2.8f,5.8f,18.f,zombieTargetX,zombieTargetZ);zombiePause=.7f;}}}
            zombiePhase+=moved>0?animalDt*6.f:0;
            float targetGait=moved>0?1.f:0.f;zombieGait+=std::clamp(targetGait-zombieGait,-6*animalDt,6*animalDt);
            house[zombieCollider].x=zombieX-.35f;house[zombieCollider].z=zombieZ-.35f;
        }
        int uiW=0,uiH=0;SDL_GetWindowSize(w,&uiW,&uiH);
        if(inventory.open){float mx=0,my=0;SDL_GetMouseState(&mx,&my);inventory.pointer(mx,my,uiW,uiH);}
        const bool watching=tvLoaded && seatedOnSofa && tvSeat && !seatTransition;
        if(watching && !tvPlaying){
            nextEpisode=3;
            tuneNext();
            tvTime=0;
        }else if(watching){
            tvTime+=animalDt;
            const float duration=episodeSeconds[episode];
            if(tvTime>=duration){
                tvTime-=duration;
                tuneNext();
            }
        }
        tvPlaying=watching;
        const auto& uiMesh=menu==Menu::World?inventory.drawWorld(uiW,uiH,clock.time(),fly):
            menu==Menu::Settings?inventory.drawSettings(uiW,uiH,renderer.sunShadows,renderer.grassTexture,wire,(SDL_GetWindowFlags(w)&SDL_WINDOW_FULLSCREEN)!=0):inventory.draw(uiW,uiH,rounds,reserve,reloadTime>0,hitEffect>0,flashlightOn,watching);
        if(menu==Menu::Closed && !inventory.open && (chatting || SDL_GetTicks()<replyUntil))
            inventory.drawChat(chatting,chatInput,chatReply);
        if(menu==Menu::Closed && !inventory.open && !chatting){
            if(const char* prompt=interaction().prompt)inventory.drawInteraction(prompt,watching);
        }
        bool showRifle=menu==Menu::Closed&&!inventory.open&&inventory.rifleEquipped()&&rifleCount>0;
        bool showSword=menu==Menu::Closed&&!inventory.open&&inventory.swordEquipped()&&swordCount>0;
        bool showFlashlight=inventory.flashlightEquipped()&&menu==Menu::Closed&&!inventory.open;
        bool beamOn=inventory.flashlightEquipped()&&flashlightOn;
        bool grassTouching=!fly&&grounded&&std::abs(pos.y-eye-terrainHeight(pos.x,pos.z))<.23f;
        grassInteraction.update(pos,animalDt,grassTouching);
        if(!renderer.render(pos,yaw,pitch,seatedOnSofa?0.f:playerGait,wire,terrainCount,staticCount,doorCount,doorOpen,sheepStart,sheepCount,playerShadowStart,seatedOnSofa?0u:playerShadowCount,legStart,legCount,actualX,actualZ,actualYaw,gait,uiMesh,swordStart,showSword?swordCount:0,swingTime/swingDuration,attackType,zombieX,zombieZ,zombieYaw,std::sin(zombiePhase)*zombieGait,zombieRecoil,cowX,cowZ,cowYaw,cowGait*std::sin(cowPhase),beamOn,flashlightStart,showFlashlight?flashlightCount:0,rifleStart,showRifle?rifleCount:0,flashStart,showRifle&&shotEffect>.12f?flashCount:0,shotEffect/.18f,reloadTime>0?1.f-reloadTime/MagazineEffects::duration:0.f,magazines,watching?tvTime:-1.f,episode,sheepTime,clock.phase(),grassInteraction.contacts)){
            SDL_Log("SDL_GPU rendering failed: %s",SDL_GetError());running=false;
        }
    }
    inventory.shutdownText();renderer.shutdown();SDL_DestroyWindow(w);SDL_Quit();return 0;
}
