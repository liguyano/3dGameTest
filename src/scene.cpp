#include "scene.h"
#include "resource_pack.inc"
#include "model_loader.inc"
#include "nameplate.inc"
#include "scene_build.h"
#include "house.inc"

// Small faceted sheep, facing +Z. All geometry is baked once into the GPU mesh.
void sheepPart(V center,V size,V color,unsigned seed,bool wool=false){
    for(int j=0;j<6;++j)for(int i=0;i<12;++i){
        float k=wool? .92f+.08f*float((seed+unsigned(i*31+j*17))%19)/18.f:1.f;
        meshColor(color.x*k,color.y*k,color.z*k);
        quad(leafPoint(center,size,i,j,seed),leafPoint(center,size,i,j+1,seed),
             leafPoint(center,size,i+1,j+1,seed),leafPoint(center,size,i+1,j,seed));
    }
}
void Scene::makeSheep(float x,float z){
    Uint32 legStart[4]{},legCount[4]{};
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



void Scene::bake(){
    const char* executableBase=SDL_GetBasePath();
    const std::string packPath=std::string(executableBase?executableBase:"")+"game.pak";
    gameResources.open(packPath);
    Wild::initialize();
    buildHouse();
    ground();drawStoneRoad();
    terrainCount=Uint32(sceneVertices.size());
    void (*shapes[])()={cube,pyramid,sphere};
    float colors[][3]={{.9f,.32f,.2f},{.95f,.75f,.2f},{.25f,.65f,.95f},{.65f,.35f,.85f},{.95f,.55f,.2f}};
    for(int i=0;i<5;++i){
        meshPush();meshTranslate((i-2)*2.8f,0,0);
        meshColorVec(colors[i]);
        if(i<3)shapes[i]();else cylinder(i==4);
        meshPop();
    }
    furnish();
    drawTrees();
    Farm::utilities();
    Farm::roadSigns();
    drawShrine();
    drawTown();
    Rail::bake(train);
    drawCreekScenery();
    float cowX=-3.5f,cowZ=-5.5f;
    makeCow(cowX,cowZ);
    cowCollider=house.size();
    house.push_back({cowX-.78f,0,cowZ-1.45f,1.56f,2.45f,3.50f,0,0,0,true});
    // Resolve assets relative to the executable, then the current directory.
    std::string modelPath=std::string(SDL_GetBasePath()?SDL_GetBasePath():"")+"assets/models/medieval_cart.glb";
    if(!loadGLB(modelPath.c_str(),0,0,5.0f,1.0f))
        loadGLB("assets/models/medieval_cart.glb",0,0,5.0f,1.0f);
    drawGrass();
    Farm::grow();

    monsters.bake();
    makeSheep(6.5f,3.5f);
    staticCount=Uint32(sceneVertices.size());
    bakeDoor();
    bakeGlass();
    bakeCreekWater();
    Farm::water();
    bakeEquipment();
    waterFX.bake();
    school.bake();
    playerShadowStart=Uint32(sceneVertices.size());
    appendPlayerShadowProxy(sceneVertices);
    playerShadowCount=Uint32(sceneVertices.size())-playerShadowStart;
    permanentBlocks=house.size();
}

void Scene::furnish(){
    // Replace the three original upstairs bed blocks only when the model loads.
    const size_t originalHouseSize=house.size();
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
        if(collision){
            Block box{mn.x,mn.y,mn.z,mx.x-mn.x,mx.y-mn.y,mx.z-mn.z,0,0,0,true};
            furniture.registerMesh(file,first,house.size()-originalHouseSize,box);
            house.push_back(box);
        }
        return true;
    };
    // Import furniture first; omit old procedural furniture when its GLB is available.
    // Furniture import adds only one collision block per model; do not draw those as boxes.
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
    bool dollLoaded=nightstandLoaded&&loadFurniture("doraemon_doll.glb",HX-2.05f,3.755f,HZ-4.02f,0.0f,true);
    if(!dollLoaded)SDL_Log("Optional doraemon_doll.glb or nightstand model not found in assets/models");
    // Wall-mounted picture frame on the solid section of the upstairs rear wall.
    pictureFrameLoaded=loadFurniture("medieval_picture_frame.glb",pictureX,pictureY,pictureZ,pictureYaw,false);
    if(!pictureFrameLoaded)SDL_Log("Optional medieval_picture_frame.glb not found in assets/models");
    // Align the television's horizontal centre with the living-room tea table.
    constexpr float tvScale=1.36f;
    constexpr V tvBase{HX+1.90f,.82f,HZ-3.48f};
    tvLoaded=loadFurniture("television.glb",tvBase.x,tvBase.y,tvBase.z,0,true,tvScale);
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
    furniture.bind(house.size(),furnitureColliders.size());
    house.insert(house.end(),furnitureColliders.begin(),furnitureColliders.end());
}

void Scene::bakeDoor(){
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
    doorCount=Uint32(sceneVertices.size())-staticCount;
    for(size_t i=staticCount;i<sceneVertices.size();++i)sceneVertices[i].part=20;
}

void Scene::bakeEquipment(){
    auto importProp=[](const char* path){
        std::string full=std::string(SDL_GetBasePath()?SDL_GetBasePath():"")+path;
        if(!loadGLB(full.c_str(),0,0,0,1,false))loadGLB(path,0,0,0,1,false);
    };
    bowStart=Uint32(sceneVertices.size());
    importProp("assets/models/yew_bow.glb");
    bowCount=Uint32(sceneVertices.size())-bowStart;
    for(size_t i=bowStart;i<sceneVertices.size();++i){
        auto& vertex=sceneVertices[i];
        // The linen string is the only cream material on the bow.
        vertex.part=vertex.color.y>.8f ? -10.f : -9.f;
    }
    arrowStart=Uint32(sceneVertices.size());
    importProp("assets/models/broadhead_arrow.glb");
    arrowCount=Uint32(sceneVertices.size())-arrowStart;
    for(Uint32 i=0;i<arrowCount;++i){
        auto& v=sceneVertices[arrowStart+i];
        v.part=18;
        auto held=v;
        held.part=-11;
        sceneVertices.push_back(held);
    }

    swordStart=Uint32(sceneVertices.size());
    std::string swordPath=std::string(SDL_GetBasePath()?SDL_GetBasePath():"")+"assets/models/medieval_sword.glb";
    if(!loadGLB(swordPath.c_str(),0,0,0,1,false))
        loadGLB("assets/models/medieval_sword.glb",0,0,0,1,false);
    swordCount=Uint32(sceneVertices.size())-swordStart;
    for(Uint32 i=swordStart;i<sceneVertices.size();++i)sceneVertices[i].part=-3;
    if(!swordCount)SDL_Log("Sword model missing: copy assets/models/medieval_sword.glb");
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
    rifleStart=Uint32(sceneVertices.size());
    std::string riflePath=std::string(SDL_GetBasePath()?SDL_GetBasePath():"")+"assets/models/modern_rifle_game_prop.glb";
    if(!loadGLB(riflePath.c_str(),0,0,0,1,false,false,magazines.count!=0))
        loadGLB("assets/models/modern_rifle_game_prop.glb",0,0,0,1,false,false,magazines.count!=0);
    rifleCount=Uint32(sceneVertices.size())-rifleStart;
    float muzzle=0;
    for(size_t j=rifleStart;j<sceneVertices.size();++j){
        auto& v=sceneVertices[j];
        // Model faces +X; rotate into camera-forward +Z.
        V p=v.pos,n=v.normal;
        v.pos={-p.z*.65f,(p.y-.155f)*.65f,p.x*.65f};
        v.normal={-n.z,n.y,n.x};v.part=-4;
        muzzle=std::max(muzzle,v.pos.z);
    }
    flashStart=Uint32(sceneVertices.size());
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
    flashCount=Uint32(sceneVertices.size())-flashStart;
    // First-person flashlight: a compact dark handle and pale front lens.
    flashlightStart=Uint32(sceneVertices.size());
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
    flashlightCount=Uint32(sceneVertices.size())-flashlightStart;
}
