// Procedural two-storey timber house and simple player collision.
#include <vector>
struct Block {float x,y,z,w,h,d,r,g,b; bool solid;bool glass=false;};
std::vector<Block> house;
constexpr float HX=10, HZ=-7;
struct GlassRange { Uint32 first,count; V center; };
std::vector<GlassRange> glassRanges;
bool doorOpen=false;
float doorAngle=0;
constexpr float doorX=HX-.95f,doorY=.12f,doorZ=HZ+4.80f;
void add(float x,float y,float z,float w,float h,float d,float r,float g,float b,bool solid=true){
    house.push_back({HX+x,y,HZ+z,w,h,d,r,g,b,solid});
}
void wood(float x,float y,float z,float w,float h,float d,bool solid=true){add(x,y,z,w,h,d,.43f,.25f,.12f,solid);}
void plaster(float x,float y,float z,float w,float h,float d){add(x,y,z,w,h,d,.86f,.75f,.55f);}
void stone(float x,float y,float z,float w,float h,float d,bool solid=true){add(x,y,z,w,h,d,.48f,.49f,.46f,solid);}
void boxDraw(const Block& b){
    meshColor(b.r,b.g,b.b);meshPush();
    meshTranslate(b.x+b.w/2,b.y,b.z+b.d/2);
    meshScale(b.w/2,b.h/2,b.d/2);cube();meshPop();
}
Block doorBlock(){
    float c=std::cos(doorAngle),s=std::sin(doorAngle);
    float x=doorX+1.9f*c,z=doorZ-1.9f*s;
    return {std::min(doorX,x)-.08f,doorY,std::min(doorZ,z)-.08f,std::abs(x-doorX)+.16f,2.35f,std::abs(z-doorZ)+.16f,.46f,.24f,.10f,true};
}
bool doorHits(float x,float feet,float z,float angle){
    if(feet>=doorY+2.35f||feet+1.75f<=doorY)return false;
    float dx=x-doorX,dz=z-doorZ,c=std::cos(angle),s=std::sin(angle);
    float u=c*dx-s*dz,v=s*dx+c*dz;
    float du=u-std::clamp(u,0.f,1.9f),dv=v-std::clamp(v,-.08f,.08f);
    return du*du+dv*dv<.26f*.26f;
}
// Window wall segment: actual opening, solid glass collision, timber frame.
void windowPanel(float x,float y,float z,float span,float height,bool side){
    float inset=(span-1.8f)*.5f, sill=.90f, wh=1.28f;
    auto wall=[&](float u,float v,float w,float h){
        if(side)plaster(x,y+v,z+u,.22f,h,w);
        else plaster(x+u,y+v,z,w,h,.22f);
    };
    auto frame=[&](float u,float v,float w,float h){
        if(side)wood(x-.06f,y+v,z+u,.34f,h,w);
        else wood(x+u,y+v,z-.06f,w,h,.34f);
    };
    wall(0,0,span,sill);wall(0,sill+wh,span,height-sill-wh);
    wall(0,sill,inset,wh);wall(inset+1.8f,sill,inset,wh);
    if(side)add(x+.09f,y+sill,z+inset,.04f,wh,1.8f,.62f,.82f,.92f);
    else add(x+inset,y+sill,z+.09f,1.8f,wh,.04f,.62f,.82f,.92f);
    house.back().glass=true;
    frame(inset-.065f,sill-.065f,.13f,wh+.13f);
    frame(inset+1.735f,sill-.065f,.13f,wh+.13f);
    frame(inset-.065f,sill-.065f,1.93f,.13f);
    frame(inset-.065f,sill+wh-.065f,1.93f,.13f);
    frame(inset+.85f,sill,.10f,wh);
    frame(inset,sill+wh*.5f-.05f,1.8f,.10f);
}
void bakeGlass(){
    for(const auto& b:house){
        if(!b.glass)continue;
        Uint32 first=Uint32(sceneVertices.size());
        meshColor(b.r,b.g,b.b);
        if(b.w<b.d){
            float x=b.x+b.w*.5f;
            quad({x,b.y,b.z},{x,b.y+b.h,b.z},{x,b.y+b.h,b.z+b.d},{x,b.y,b.z+b.d});
        }else{
            float z=b.z+b.d*.5f;
            quad({b.x,b.y,z},{b.x+b.w,b.y,z},{b.x+b.w,b.y+b.h,z},{b.x,b.y+b.h,z});
        }
        for(Uint32 i=first;i<sceneVertices.size();++i)sceneVertices[i].part=-2;
        glassRanges.push_back({first,Uint32(sceneVertices.size())-first,{b.x+b.w*.5f,b.y+b.h*.5f,b.z+b.d*.5f}});
    }
}

void buildHouse(){
    // Local bounds x=-5..5, z=-5..5. Entrance faces +z.
    wood(-5,0,-5,10,.12f,10);
    // Window apertures on both storeys; the rear ground floor retains the fireplace wall.
    for(float x:{-5.f,4.78f}){
        for(float z:{-5.f,0.f}){
            windowPanel(x,.12f,z,5,3,true);
            windowPanel(x,3.12f,z,5,3,true);
        }
        for(float z:{-5.f,-.09f,4.82f})wood(x-.04f,.12f,z,.3f,6,.18f,false);
    }
    plaster(-4.78f,.12f,-5,9.56f,3,.22f);
    windowPanel(-4.78f,3.12f,-5,4.78f,3,false);
    windowPanel(0,3.12f,-5,4.78f,3,false);
    // Front entrance and flanking windows.
    windowPanel(-5,.12f,4.78f,4,3,false);
    windowPanel(1,.12f,4.78f,4,3,false);
    plaster(-1,2.47f,4.78f,2,.65f,.22f);
    windowPanel(-5,3.12f,4.78f,5,3,false);
    windowPanel(0,3.12f,4.78f,5,3,false);
    for(float x:{-4.8f,-1.08f,.92f,4.6f})wood(x,.12f,4.67f,.22f,6,.38f,false);
    for(float y:{.12f,3.02f,5.92f}){
        wood(-5,y,4.68f,10,.2f,.36f,false);
        wood(-5,y,-5.05f,10,.2f,.36f,false);
        wood(-5.05f,y,-5,.36f,.2f,10,false);
        wood(4.69f,y,-5,.36f,.2f,10,false);
    }
    for(int i=0;i<10;++i){
        if(i<4||i>5)stone(-5+i,.12f,4.99f,.96f,.48f,.13f,false);
    }
    // Upper floor with a stairwell along the right wall.
    wood(-4.78f,2.92f,-4.78f,7.58f,.20f,9.56f);
    wood(2.8f,2.92f,-4.78f,1.98f,.20f,2.28f);
    wood(2.8f,2.92f,3.5f,1.98f,.20f,1.28f);
    for(int i=0;i<15;++i)wood(2.9f,.12f,3.5f-(i+1)*.4f,1.7f,(i+1)*.2f,.4f);
    // Upper landing and guard rail.
    wood(2.65f,3.12f,-2.5f,.12f,.85f,5.5f);
    // Dining table and chairs.
    wood(-3.7f,.12f,-1.3f,1.7f,.75f,1.25f);
    wood(-4.1f,.12f,-1.05f,.35f,.48f,.55f);
    wood(-1.65f,.12f,-1.05f,.35f,.48f,.55f);
    // Fireplace and chimney, decorative fire.
    stone(-1.3f,.12f,-4.75f,2.6f,.45f,.9f);
    stone(-1.3f,.57f,-4.75f,.4f,1.6f,.9f);
    stone(.9f,.57f,-4.75f,.4f,1.6f,.9f);
    stone(-1.3f,2.17f,-4.75f,2.6f,.35f,.9f);
    add(-.7f,.57f,-4.6f,1.4f,.5f,.45f,1,.37f,.06f,false);
    stone(-.65f,6.12f,-4.4f,1.3f,2.8f,1.1f,false);
    // Upstairs bed and chest.
    wood(-4.2f,3.12f,-3.8f,1.8f,.3f,2.6f);
    add(-4.1f,3.42f,-3.7f,1.6f,.23f,2.4f,.65f,.14f,.12f);
    add(-4.05f,3.65f,-3.65f,1.5f,.17f,.6f,.94f,.9f,.78f);
    wood(-1.5f,3.12f,-4.4f,1.5f,.65f,.8f);
    // Roof panels as sloped geometry, plus gables in drawHouse.
}
void drawHouse(){
    for(const auto& b:house)if(!b.glass)boxDraw(b);
    meshPush();meshTranslate(HX,0,HZ);
    meshColor(.31f,.12f,.08f);
    
    quad({-5.4f,6.12f,-5.4f},{-5.4f,6.12f,5.4f},{0,8.7f,5.4f},{0,8.7f,-5.4f});
    quad({0,8.7f,-5.4f},{0,8.7f,5.4f},{5.4f,6.12f,5.4f},{5.4f,6.12f,-5.4f});
    meshColor(.68f,.47f,.28f);
    tri({-5,6.12f,5},{5,6.12f,5},{0,8.7f,5});
    tri({5,6.12f,-5},{-5,6.12f,-5},{0,8.7f,-5});
    meshPop();
}
constexpr float radius=.26f, eye=1.65f, body=1.75f;
bool overlap(const Block& b,float x,float z){
    return x+radius>b.x && x-radius<b.x+b.w && z+radius>b.z && z-radius<b.z+b.d;
}
bool blocked(float x,float feet,float z){
    auto hit=[&](const Block& b){return b.solid&&overlap(b,x,z)&&feet+body>b.y+.001f&&feet<b.y+b.h-.001f;};
    for(const auto& b:house)if(hit(b))return true;
    return doorHits(x,feet,z,doorAngle);
}
float support(float x,float z,float limit){
    float y=0;
    for(const auto& b:house)if(b.solid&&overlap(b,x,z)&&b.y+b.h<=limit+.001f)y=std::max(y,b.y+b.h);
    return y;
}
void movePlayer(V& p,float dx,float dz,bool grounded){
    float feet=p.y-eye;
    auto move=[&](float x,float z){
        if(!blocked(x,feet,z)){p.x=x;p.z=z;return;}
        if(grounded){
            float step=support(x,z,feet+.23f);
            if(step>feet&&!blocked(x,step,z)){feet=step;p.y=feet+eye;p.x=x;p.z=z;}
        }
    };
    // Small substeps prevent tunneling through thin walls.
    int n=std::max(1,int(std::ceil(std::max(std::abs(dx),std::abs(dz))/.08f)));
    for(int i=0;i<n;++i){move(p.x+dx/n,p.z);move(p.x,p.z+dz/n);}
}
