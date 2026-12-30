#include "scene.h"
#include "scene_build.h"
#include "inventory.inc"
#include "farm.h"
#include "wilderness.h"
#include "rivers.h"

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
static float naturalProfile(float x,float z){
    if(Farm::contains(x,z))return Farm::height(x,z);
    if(Wild::outside(x,z)>=32)return Rivers::carve(x,z,Wild::profile(x,z,0));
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
    return Rivers::carve(x,z,Wild::profile(x,z,bed*(1.f-blend)+y*blend));
}
float terrainProfile(float x,float z){
    return Rail::surface(x,z,TownRoute::surface(x,z,naturalProfile(x,z)));
}
V terrainVertex(int x,int z){
    return {float(x),terrainProfile(float(x),float(z)),float(z)};
}
// Interpolate the exact two triangles used by ground(), rather than the
// analytic hill, so the walking surface always matches the visible mesh.
float terrainHeight(float x,float z){
    int ix=int(std::floor(x)),iz=int(std::floor(z));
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
// Blend both meshes in world space. The signed distance may cross zero
// anywhere in the transition, but shared vertices must always agree.
float wildWeight(float x,float z){
    float d=Wild::outside(x,z);
    if(d<=-20) return 0;
    if(d>=20) return 1;
    float warp=13*(Wild::noise(x,z,15,213)-.5f)+5*(Wild::noise(x,z,5,214)-.5f);
    return Wild::smooth(.5f+(d+warp)/22.f);
}

V meadowTint(float x,float z,float height,V normal){
    auto mix=[](V a,V b,float t){return plus(times(a,1-t),times(b,t));};
    float weight=wildWeight(x,z);
    V grass=times({.235f,.49f,.16f},1.f+.035f*height);
    if(weight<1){
        float d=std::abs(x-creekCenter(z));
        float bank=Wild::smooth((creekBankWidth(z)-d)/(creekBankWidth(z)-1.25f));
        grass=mix(grass,{.41f,.365f,.275f},bank);
    }
    if(weight==0) return grass;
    V hill=mix({.32f,.51f,.18f},{.26f,.43f,.24f},Wild::smooth((height-15)/6));
    hill=mix(hill,{.46f,.45f,.38f},Wild::smooth((.88f-normal.y)/.18f));
    return mix(grass,hill,weight);
}

void ground(){
    auto vertex=[&](int x,int z,float cellX,float cellZ){
        bool road=Farm::path(cellX,cellZ)||(cellX>=Farm::east&&cellZ>=3&&cellZ<5);
        if(road||Farm::contains(cellX,cellZ)){
            V tint{.39f,.46f,.17f};
            float part=.125f;
            if(road){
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
        V point=terrainVertex(x,z),normal=terrainNormal(x,z);
        sceneVertices.push_back({point,normal,meadowTint(point.x,point.z,point.y,normal),.125f});
    };
    for(int x=-groundHalfExtent;x<groundEast;++x)for(int z=-groundHalfExtent;z<groundHalfExtent;++z){
        auto corner=[&](int a,int b){vertex(a,b,x+.5f,z+.5f);};
        corner(x,z);corner(x,z+1);corner(x+1,z+1);
        corner(x,z);corner(x+1,z+1);corner(x+1,z);
    }
}
namespace Rivers {
std::vector<Rock> creekRocks;
float center(int id,float z){
    int row=int(std::floor(z));
    float a=sample(id,row).center;
    return a+(sample(id,row+1).center-a)*(z-row);
}
// Match the three water meshes. The streamed surface varies linearly in z.
bool surface(float x,float z,float& level){
    if(Wild::outside(x,z)<=0){
        if(Farm::contains(x,z)&&z>=1.25f&&z<=2.8f&&!Farm::crossing(x))level=-.064f;
        else if(std::abs(x-creekCenter(z))<=creekBankWidth(z)+.8f)level=creekWaterY;
        else return false;
    }else{
        int row=int(std::floor(z)),id=basin(x);
        auto a=sample(id,row),b=sample(id,row+1);
        if(std::min(a.edge(x),b.edge(x))>1.5f)return false;
        level=a.level+(b.level-a.level)*(z-row);
    }
    return terrainHeight(x,z)<level-.008f;
}
}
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
        for(Uint32 i=first;i<sceneVertices.size();++i){
            auto& vertex=sceneVertices[i];auto p=vertex.pos;
            auto stream=Rivers::flow(p.x,int(std::round(p.z)));
            vertex.color={p.y-terrainHeight(p.x,p.z),stream.y,stream.z};
            vertex.part=7.f;
        }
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
        if(y<creekWaterY+.04f&&y+size*.9f>creekWaterY-.05f)
            Rivers::creekRocks.push_back({x,z,size});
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
    if(Rail::clearance(x,z)<.8f)return false;
    if(Farm::contains(x,z)||Farm::path(x,z)||(x>=Farm::east&&std::abs(z-4)<1))return false;
    constexpr float margin=.40f;
    auto rect=[&](float x0,float z0,float x1,float z1){
        return x>=x0-margin&&x<=x1+margin&&z>=z0-margin&&z<=z1+margin;
    };
    // Keep all paving, building footprints, and the bridge approaches clear.
    if(rect(HX-5.9f,HZ-5.9f,HX+6.9f,HZ+6.7f)||
       rect(shrineX-3.8f,shrineZ-4.1f,shrineX+3.8f,shrineZ+3.8f)||
       rect(-1.35f,7.f,11.35f,9.7f)||rect(-1.6f,9.7f,5.6f,50)||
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
    constexpr int grid=int(2*groundHalfExtent/spacing)+1;
    for(int iz=0;iz<grid;++iz)for(int ix=0;ix<grid+int((groundEast-groundHalfExtent)/spacing)+1;++ix){
        unsigned seed=grassHash(unsigned(ix+1)*73856093u^unsigned(iz+1)*19349663u);
        float x=-groundHalfExtent+.5f+(ix+.12f+.76f*grassRandom(seed))*spacing;
        float z=-groundHalfExtent+.5f+(iz+.12f+.76f*grassRandom(seed))*spacing;
        if(Wild::outside(x,z)>0)continue;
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
        density*=1.f-.71f*wildWeight(x,z);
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
    makeTree(-8.4f,4,1.0f,17);
    makeTree(-10,37,.85f,29);
    makeTree(14,5,1.15f,43);
    makeTree(18,-5,1.0f,61);
    makeTree(3,-13,1.1f,73);
    makeTree(-10,-5,.95f,97);
    makeTree(-9.5f,13,1.2f,113); // Keep this tree on the dry east bank.
    // Frame the expanded meadow and shrine without blocking the approach.
    makeTree(6.7f,32,1.15f,131);
    makeTree(17,26,1.18f,151);
    makeTree(7.4f,43,1.30f,173);
    makeTree(94,19,1.08f,191);
    makeTree(-22,18,1.18f,211);
    makeTree(-31,-17,1.30f,239);
    makeTree(96,-23,1.25f,251);
    makeTree(93,31,1.1f,271);
    makeTree(-27,34,1.15f,293);
}

#include "town_route.inc"
#include "railway.inc"
#include "wilderness.inc"
#include "farm_signs.inc"
#include "town.inc"

V exploreDestination(unsigned trip){
    float x=160+96*(trip%120);
    if(trip==0){
        auto bend=Rivers::sample(1,int(Wild::trail(x)));
        x=std::min(bend.center-bend.radius,bend.arm-bend.sideRadius)-4;
    }
    for(int step=0;step<14;++step){
        float z=Wild::trail(x);
        if(Rivers::sample(Rivers::basin(x),int(z)).edge(x)>2)break;
        x-=2;
    }
    return {x,0,Wild::trail(x)};
}
