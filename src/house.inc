// Procedural two-storey timber house and simple player collision.
#include <vector>
struct Block {float x,y,z,w,h,d,r,g,b; bool solid;bool glass=false;};
std::vector<Block> house;
constexpr float HX=10, HZ=-7;
struct GlassRange { Uint32 first,count; V center; };
std::vector<GlassRange> glassRanges;
bool doorOpen=false;
float doorOpenSign=1.f;
float doorAngle=0;
constexpr float doorX=HX-.95f,doorY=.12f,doorZ=HZ+4.80f;
void add(float x,float y,float z,float w,float h,float d,float r,float g,float b,bool solid=true){
    house.push_back({HX+x,y,HZ+z,w,h,d,r,g,b,solid});
}
void wood(float x,float y,float z,float w,float h,float d,bool solid=true){add(x,y,z,w,h,d,.24f,.13f,.075f,solid);}
void plaster(float x,float y,float z,float w,float h,float d){add(x,y,z,w,h,d,.91f,.88f,.79f);}
void stone(float x,float y,float z,float w,float h,float d,bool solid=true){add(x,y,z,w,h,d,.43f,.45f,.44f,solid);}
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
// Window wall segment with optional washi infill; filled=false leaves a real opening.
void windowPanel(float x,float y,float z,float span,float height,bool side,bool filled=true){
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
    // First-floor shoji retain their warm washi panels. Upper-floor windows can be open.
    if(filled){
        if(side)add(x+.09f,y+sill,z+inset,.04f,wh,1.8f,.91f,.87f,.74f,false);
        else add(x+inset,y+sill,z+.09f,1.8f,wh,.04f,.91f,.87f,.74f,false);
    }
    frame(inset-.065f,sill-.065f,.13f,wh+.13f);
    frame(inset+1.735f,sill-.065f,.13f,wh+.13f);
    frame(inset-.065f,sill-.065f,1.93f,.13f);
    frame(inset-.065f,sill+wh-.065f,1.93f,.13f);
    // Fine kumiko lattice: four vertical divisions and three cross rails.
    for(int i=1;i<=4;++i){
        float u=inset+1.8f*float(i)/5.f-.035f;
        frame(u,sill,.07f,wh);
    }
    for(int j=1;j<=3;++j){
        float v=sill+wh*float(j)/4.f-.035f;
        frame(inset,v,1.8f,.07f);
    }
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
    // Window apertures on both storeys; the rear ground-floor wall is now clear.
    for(float x:{-5.f,4.78f}){
        for(float z:{-5.f,0.f}){
            windowPanel(x,.12f,z,5,3,true,true);  // Ground floor: shoji paper.
            windowPanel(x,3.12f,z,5,3,true,false); // Upper floor: open lattice.
        }
        for(float z:{-5.f,-.09f,4.82f})wood(x-.04f,.12f,z,.3f,6,.18f,false);
    }
    plaster(-4.78f,.12f,-5,9.56f,3,.22f);
    windowPanel(-4.78f,3.12f,-5,4.78f,3,false,false);
    windowPanel(0,3.12f,-5,4.78f,3,false,false);
    // Front entrance and flanking windows.
    windowPanel(-5,.12f,4.78f,4,3,false,true);
    windowPanel(1,.12f,4.78f,4,3,false,true);
    plaster(-1,2.47f,4.78f,2,.65f,.22f);
    windowPanel(-5,3.12f,4.78f,5,3,false,false); // Upper front: open lattice.
    windowPanel(0,3.12f,4.78f,5,3,false,false);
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
    // Cedar planks, an inset stone genkan and a woven border around the sitting area.
    for(int i=0;i<26;++i){
        float tint=.018f*((i*7)%5);
        add(-4.69f,.12f,-4.68f+i*.36f,9.38f,.008f,.354f,.53f+tint,.32f+tint,.18f+tint,false);
    }
    for(int i=0;i<5;++i)for(int j=0;j<3;++j)
        add(-1.20f+.48f*i,.129f,3.20f+.48f*j,.47f,.01f,.47f,.36f,.38f,.39f,false);
    add(.48f,.13f,-2.63f,2.37f,.01f,3.23f,.13f,.25f,.31f,false);
    add(.55f,.14f,-2.56f,2.23f,.005f,3.09f,.86f,.63f,.31f,false);
    add(.58f,.145f,-2.53f,2.17f,.005f,3.03f,.21f,.39f,.4f,false);

    // Study off the entrance hall. Both storeys use the same framed side opening.
    plaster(-4.78f,.12f,.93f,3.54f,2.8f,.14f);
    wood(-4.75f,.13f,.90f,3.5f,.14f,.20f,false);
    auto divider=[](float x,float y,float start,float end,float opening){
        plaster(x,y,start,.14f,2.8f,opening-start);
        plaster(x,y,opening+1.28f,.14f,2.8f,end-opening-1.28f);
        plaster(x,y+2.23f,opening,.14f,.57f,1.28f);
        for(float z:{opening-.08f,opening+1.26f})
            wood(x-.03f,y,z,.2f,2.8f,.10f);
        wood(x-.04f,y+2.16f,opening-.08f,.22f,.11f,1.44f);
        wood(x-.03f,y+2.67f,start,.20f,.13f,end-start,false);
    };
    divider(-1.38f,.12f,1.07f,4.78f,1.89f);
    divider(-.96f,3.12f,-4.78f,.02f,-1.85f);
    // Slatted screen behind the sofa leaves the central passage and stair approach clear.
    wood(.85f,.12f,.81f,2.05f,.13f,.12f);
    wood(.85f,2.78f,.81f,2.05f,.14f,.12f);
    for(int i=0;i<13;++i)wood(.85f+.164f*i,.25f,.81f,.078f,2.53f,.12f);
    // Overhead rails and kitchen backsplash.
    for(float z:{-3.2f,.94f,3.35f})wood(-4.76f,2.75f,z,7.55f,.17f,.15f,false);
    for(int i=0;i<10;++i)for(int j=0;j<3;++j)
        add(-4.52f+.29f*i,1.04f+.22f*j,-4.78f,.282f,.212f,.035f,.43f,.63f,.58f,false);
    wood(-4.53f,1.78f,-4.77f,2.91f,.075f,.29f,false);

    // Upper floor with a stairwell along the right wall.
    wood(-4.78f,2.92f,-4.78f,7.58f,.20f,9.56f);
    wood(2.8f,2.92f,-4.78f,1.98f,.20f,2.28f);
    wood(2.8f,2.92f,3.5f,1.98f,.20f,1.28f);
    for(int i=0;i<15;++i)wood(2.9f,.12f,3.5f-(i+1)*.4f,1.7f,(i+1)*.2f,.4f);
    // Upper landing and guard rail.
    wood(2.65f,3.12f,-2.5f,.12f,.85f,5.5f);

    // Exposed ceiling joist supporting the tea-room pendant.
    wood(-4.75f,5.92f,2.16f,5.35f,.18f,.20f,false);
    wood(-4.75f,5.92f,-1.54f,3.93f,.18f,.20f,false);
    // Main upstairs tatami room: keep the original room intact.
    plaster(-4.62f,3.12f,.02f,4.00f,2.80f,.18f);       // Rear partition; doorway left open.
    plaster(.52f,3.12f,.10f,.18f,2.80f,4.55f);         // Divider beside the small side space.
    wood(-.70f,3.12f,-.06f,.14f,2.80f,.24f,false);     // Tatami-room doorway frame.
    wood(.45f,3.12f,-.06f,.14f,2.80f,.24f,false);
    wood(-.70f,5.76f,-.06f,1.29f,.16f,.24f,false);
    // Shoji panels remain parked beside the opening.
    for(float sx:{-1.72f,-1.18f}){
        add(sx,3.18f,-.105f,.50f,2.52f,.045f,.91f,.88f,.77f,false);
        wood(sx,3.18f,-.15f,.055f,2.52f,.08f,false);
        wood(sx+.445f,3.18f,-.15f,.055f,2.52f,.08f,false);
        wood(sx,3.18f,-.15f,.50f,.07f,.08f,false);
        wood(sx,5.63f,-.15f,.50f,.07f,.08f,false);
        for(int rail=1;rail<=2;++rail)
            wood(sx+.08f+rail*.11f,3.25f,-.15f,.035f,2.38f,.08f,false);
        for(int rail=1;rail<=2;++rail)
            wood(sx,3.25f+rail*.76f,-.15f,.50f,.035f,.08f,false);
    }

    // Tatami mats restored in the original 3-by-4 arrangement.
    for(int col=0;col<3;++col){
        for(int row=0;row<4;++row){
            float tx=-4.55f+col*1.68f;
            float tz=.48f+row*.92f;
            add(tx,3.12f,tz,1.62f,.055f,.86f,.20f,.30f,.19f,false);
            add(tx+.055f,3.135f,tz+.055f,1.51f,.055f,.75f,.78f,.73f,.55f,false);
            add(tx+.075f,3.143f,tz+.075f,1.47f,.012f,.018f,.67f,.62f,.46f,false);
        }
    }
    // Low table and floor cushions in the tatami room.
    wood(-2.72f,3.12f,1.92f,.09f,.28f,.09f);
    wood(-1.55f,3.12f,1.92f,.09f,.28f,.09f);
    wood(-2.72f,3.12f,2.55f,.09f,.28f,.09f);
    wood(-1.55f,3.12f,2.55f,.09f,.28f,.09f);
    wood(-2.78f,3.40f,1.86f,1.55f,.10f,.82f);
    add(-3.72f,3.12f,2.05f,.56f,.08f,.56f,.22f,.29f,.43f,false);
    add(-1.10f,3.12f,2.05f,.56f,.08f,.56f,.55f,.20f,.17f,false);

    // Compact toilet-and-bath suite in the narrow space beside the tatami room
    // (between its right partition and the upstairs stair guard rail).
    // Outer right wall and rear wall; the tatami partition forms the suite's left wall.
    plaster(2.42f,3.12f,-1.35f,.16f,2.80f,5.82f);
    plaster(.70f,3.12f,4.35f,1.88f,2.80f,.16f);
    // Extend the left and right sides into the small upper-stair landing alcove.
    // This borrows only the unused platform to the left of the stair top; the stair run stays clear.
    plaster(.70f,3.12f,-1.35f,.18f,2.80f,1.40f);

    // Front entrance moved to the new edge of the enlarged suite; keep a wide landing doorway.
    plaster(.70f,3.12f,-1.35f,.38f,2.80f,.16f);
    plaster(2.00f,3.12f,-1.35f,.42f,2.80f,.16f);
    wood(1.04f,3.12f,-1.39f,.10f,2.80f,.18f,false);
    wood(1.96f,3.12f,-1.39f,.10f,2.80f,.18f,false);
    wood(1.04f,5.76f,-1.39f,1.02f,.14f,.18f,false);

    // Ceramic floor tiles in the newly reclaimed landing alcove.
    for(int ix=0;ix<4;++ix){
        for(int iz=0;iz<4;++iz){
            float tx=.76f+ix*.42f;
            float tz=-1.28f+iz*.34f;
            float tone=((ix+iz)%2==0)?.82f:.76f;
            add(tx,3.125f,tz,.40f,.025f,.32f,tone,tone*.99f,tone*.95f,false);
        }
    }
    // A small square floor drain near the shower-side edge.
    add(2.18f,3.151f,-.22f,.16f,.012f,.16f,.30f,.32f,.31f,false);

    // Toilet zone at the entrance; a half partition separates it from the bathing area.
    plaster(.70f,3.12f,1.48f,.58f,2.80f,.14f);
    plaster(1.92f,3.12f,1.48f,.56f,2.80f,.14f);
    wood(1.22f,3.12f,1.44f,.10f,2.80f,.12f,false);
    wood(1.88f,3.12f,1.44f,.10f,2.80f,.12f,false);
    wood(1.22f,5.76f,1.44f,.76f,.14f,.12f,false);

    // Compact ceramic toilet with tank, placed along the outer wall.
    add(1.72f,3.14f,.36f,.62f,.28f,.78f,.91f,.92f,.88f,true);
    add(1.77f,3.40f,.43f,.52f,.13f,.62f,.98f,.98f,.94f,false);
    add(1.78f,3.52f,1.03f,.48f,.72f,.22f,.91f,.92f,.89f,true);
    add(1.84f,4.16f,1.02f,.36f,.08f,.26f,.84f,.87f,.84f,false);

    // Small hand basin near the toilet.
    add(.94f,3.12f,.40f,.36f,.68f,.38f,.48f,.31f,.20f,true);
    add(.92f,3.80f,.36f,.42f,.10f,.44f,.90f,.91f,.87f,false);
    add(1.08f,3.90f,.42f,.07f,.18f,.07f,.55f,.58f,.57f,false);

    // Bathing zone at the rear: a compact deep Japanese ofuro tub.
    add(1.56f,3.14f,2.65f,.94f,.46f,1.42f,.72f,.75f,.72f,true);
    add(1.62f,3.58f,2.71f,.82f,.12f,1.30f,.90f,.92f,.88f,false);
    add(1.67f,3.59f,2.78f,.72f,.045f,1.16f,.30f,.59f,.69f,false);
    // Raised tub rim.
    add(1.56f,3.60f,2.65f,.94f,.12f,.10f,.86f,.88f,.84f,false);
    add(1.56f,3.60f,3.97f,.94f,.12f,.10f,.86f,.88f,.84f,false);
    add(1.56f,3.60f,2.75f,.10f,.12f,1.22f,.86f,.88f,.84f,false);
    add(2.40f,3.60f,2.75f,.10f,.12f,1.22f,.86f,.88f,.84f,false);

    // Shower fixture on the side wall, with a hose and shower head.
    add(2.18f,3.12f,1.80f,.18f,.78f,.18f,.63f,.65f,.64f,true);
    add(2.02f,3.82f,1.83f,.34f,.09f,.14f,.73f,.75f,.73f,false);
    add(2.18f,3.91f,1.88f,.08f,.54f,.08f,.58f,.60f,.59f,false);
    add(1.88f,4.43f,1.84f,.54f,.10f,.30f,.66f,.69f,.68f,false);

    // Washing stool and small counter in front of the tub.
    add(.96f,3.12f,2.05f,.42f,.24f,.38f,.48f,.31f,.19f,true);
    add(.91f,3.38f,2.00f,.52f,.08f,.48f,.55f,.38f,.25f,false);
    add(.88f,3.12f,2.62f,.52f,.58f,.40f,.49f,.34f,.22f,true);
    add(.84f,3.72f,2.56f,.60f,.10f,.50f,.90f,.91f,.87f,false);

    // Small frosted privacy window on the rear wall.
    add(1.18f,4.12f,4.29f,.92f,.78f,.035f,.73f,.82f,.80f,false);
    wood(1.14f,4.08f,4.26f,1.00f,.08f,.08f,false);
    wood(1.14f,4.90f,4.26f,1.00f,.08f,.08f,false);
    wood(1.14f,4.08f,4.26f,.08f,.90f,.08f,false);
    wood(2.06f,4.08f,4.26f,.08f,.90f,.08f,false);

    // Dining table and chairs.
    wood(-3.7f,.12f,-1.3f,1.7f,.75f,1.25f);
    wood(-4.1f,.12f,-1.05f,.35f,.48f,.55f);
    wood(-1.65f,.12f,-1.05f,.35f,.48f,.55f);
    // Fireplace and chimney removed to open up the living-room wall.
    // Upstairs bed and chest.
    wood(-4.2f,3.12f,-3.8f,1.8f,.3f,2.6f);
    add(-4.1f,3.42f,-3.7f,1.6f,.23f,2.4f,.65f,.14f,.12f);
    add(-4.05f,3.65f,-3.65f,1.5f,.17f,.6f,.94f,.9f,.78f);
    wood(1.72f,3.12f,-4.55f,1.10f,.65f,.65f);

    // Japanese engawa veranda: low timber deck, posts and a simple canopy.
    add(-3.5f,.015f,5.05f,7.0f,.12f,1.35f,.34f,.23f,.13f,false);
    for(float x:{-3.15f,-1.45f,1.32f,3.02f})
        wood(x,.12f,6.12f,.13f,2.45f,.13f,false);
    wood(-3.25f,2.48f,5.98f,6.5f,.16f,.42f,false);
    wood(-3.35f,2.64f,4.96f,6.7f,.16f,1.58f,false);

    // Indigo noren curtain above the entrance, split into two hanging panels.
    add(-1.00f,1.68f,5.025f,.94f,.91f,.065f,.12f,.18f,.29f,false);
    add(.06f,1.68f,5.025f,.94f,.91f,.065f,.12f,.18f,.29f,false);
    wood(-1.12f,2.61f,5.00f,2.24f,.10f,.12f,false);

    // A compact stone tōrō lantern beside the front approach.
    stone(5.72f,.02f,4.45f,.78f,.18f,.78f,false);
    stone(5.91f,.20f,4.64f,.40f,.72f,.40f,false);
    add(5.80f,.94f,4.53f,.62f,.48f,.62f,.82f,.69f,.43f,false);
    stone(5.58f,1.43f,4.31f,1.06f,.16f,1.06f,false);
    stone(5.68f,1.59f,4.41f,.86f,.17f,.86f,false);
}
void drawHouse(){
    // Give overlapping facade surfaces a deterministic depth separation.
    // Collision geometry remains unchanged.
    for(size_t i=0;i<house.size();++i){
        Block b=house[i];
        if(b.glass)continue;
        if(b.z>=HZ+4.55f&&b.z<=HZ+5.15f){
            float inset=.0015f+float(i%17)*.00035f;
            if(b.d>.025f){b.z+=inset;b.d-=2*inset;}
        }
        boxDraw(b);
    }
    meshPush();meshTranslate(HX,0,HZ);

    // White plaster gables with exposed dark timber braces.
    meshColor(.91f,.88f,.79f);
    tri({-5,6.12f,5.08f},{5,6.12f,5.08f},{0,8.70f,5.08f});
    tri({5,6.12f,-5.08f},{-5,6.12f,-5.08f},{0,8.70f,-5.08f});
    meshColor(.22f,.115f,.065f);
    quad({-5.02f,6.10f,5.12f},{-4.82f,6.10f,5.12f},{.08f,8.72f,5.12f},{-.10f,8.72f,5.12f});
    quad({4.82f,6.10f,5.12f},{5.02f,6.10f,5.12f},{.10f,8.72f,5.12f},{-.08f,8.72f,5.12f});
    quad({-4.95f,6.30f,5.13f},{4.95f,6.30f,5.13f},{4.95f,6.45f,5.13f},{-4.95f,6.45f,5.13f});
    quad({5.02f,6.10f,-5.12f},{4.82f,6.10f,-5.12f},{-.08f,8.72f,-5.12f},{.10f,8.72f,-5.12f});
    quad({-4.82f,6.10f,-5.12f},{-5.02f,6.10f,-5.12f},{-.10f,8.72f,-5.12f},{.08f,8.72f,-5.12f});
    quad({4.95f,6.30f,-5.13f},{-4.95f,6.30f,-5.13f},{-4.95f,6.45f,-5.13f},{4.95f,6.45f,-5.13f});

    // Broad charcoal kawara-inspired roof with slightly lifted eave corners.
    auto roofPoint=[](float side,float u,float z){
        float edge=std::pow(std::abs(z)/5.72f,4.f);
        return V{side*(5.68f*(1.f-u)),
                 6.02f+2.66f*u+.22f*edge*(1.f-u),
                 z};
    };
    meshColor(.17f,.19f,.21f);
    for(float side:{-1.f,1.f}){
        quad(roofPoint(side,0,-5.72f),roofPoint(side,1,-5.72f),
             roofPoint(side,1,5.72f),roofPoint(side,0,5.72f));
        // Raised horizontal tile courses following the roof slope.
        for(int row=1;row<12;++row){
            float u=float(row)/12.f;
            V a=roofPoint(side,u-.012f,-5.70f),b=roofPoint(side,u+.012f,-5.70f);
            V d=roofPoint(side,u-.012f,5.70f),e=roofPoint(side,u+.012f,5.70f);
            a.y+=.025f;b.y+=.025f;d.y+=.025f;e.y+=.025f;
            meshColor(row%2?.25f:.21f,row%2?.27f:.23f,row%2?.29f:.25f);
            quad(a,b,e,d);
        }
        // Narrow seams divide the courses into individual roof tiles.
        meshColor(.12f,.14f,.16f);
        for(int seam=1;seam<17;++seam){
            float z=-5.70f+11.40f*float(seam)/17.f;
            V a=roofPoint(side,0,z-.012f),b=roofPoint(side,1,z-.012f);
            V d=roofPoint(side,1,z+.012f),e=roofPoint(side,0,z+.012f);
            a.y+=.018f;b.y+=.018f;d.y+=.018f;e.y+=.018f;
            quad(a,b,d,e);
        }
    }

    // Ridge cap and heavy eave fascia, characteristic of a traditional roof.
    meshColor(.12f,.13f,.15f);
    quad({-.22f,8.57f,-5.78f},{.22f,8.57f,-5.78f},{.22f,8.84f,5.78f},{-.22f,8.84f,5.78f});
    quad({-.22f,8.84f,-5.78f},{.22f,8.84f,-5.78f},{.22f,8.57f,5.78f},{-.22f,8.57f,5.78f});
    meshColor(.24f,.13f,.075f);
    quad({-5.72f,5.98f,-5.72f},{-5.72f,6.14f,-5.72f},{-5.72f,6.14f,5.72f},{-5.72f,5.98f,5.72f});
    quad({5.72f,5.98f,5.72f},{5.72f,6.14f,5.72f},{5.72f,6.14f,-5.72f},{5.72f,5.98f,-5.72f});

    // Eave-end caps and a subtle front fascia.
    meshColor(.20f,.105f,.06f);
    quad({-5.72f,5.98f,5.60f},{5.72f,5.98f,5.60f},{5.72f,6.14f,5.60f},{-5.72f,6.14f,5.60f});
    quad({5.72f,5.98f,-5.60f},{-5.72f,5.98f,-5.60f},{-5.72f,6.14f,-5.60f},{5.72f,6.14f,-5.60f});
    meshPop();
}
constexpr float radius=.26f, eye=1.65f, body=1.75f;
bool overlap(const Block& b,float x,float z){
    return x+radius>b.x && x-radius<b.x+b.w && z+radius>b.z && z-radius<b.z+b.d;
}
bool blocked(float x,float feet,float z){
    if(feet<terrainHeight(x,z)-.001f)return true;
    auto hit=[&](const Block& b){return b.solid&&overlap(b,x,z)&&feet+body>b.y+.001f&&feet<b.y+b.h-.001f;};
    for(const auto& b:house)if(hit(b))return true;
    return doorHits(x,feet,z,doorAngle);
}
float support(float x,float z,float limit){
    float y=terrainHeight(x,z);
    for(const auto& b:house)if(b.solid&&overlap(b,x,z)&&b.y+b.h<=limit+.001f)y=std::max(y,b.y+b.h);
    return y;
}
void movePlayer(V& p,float dx,float dz,bool grounded){
    float feet=p.y-eye;
    auto move=[&](float x,float z){
        // Grounded players follow gentle hills immediately, including downhill.
        // Raised house/shrine floors still use the existing step and gravity logic.
        float oldGround=terrainHeight(p.x,p.z),newGround=terrainHeight(x,z);
        if(grounded&&std::abs(feet-oldGround)<.02f&&
           std::abs(newGround-feet)<=.23f&&!blocked(x,newGround,z)){
            feet=newGround;p.y=feet+eye;p.x=x;p.z=z;return;
        }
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
