#include "scene.h"

void FishSchool::bake(){
    first=Uint32(sceneVertices.size());
    const char* path="assets/models/river_koi.glb";
    const char* base=SDL_GetBasePath();
    std::string full=std::string(base?base:"")+path;
    if(!loadGLB(full.c_str(),0,0,0,1,false) && !loadGLB(path,0,0,0,1,false)){
        SDL_Log("Missing fish model: %s",path);
        return;
    }
    vertices=Uint32(sceneVertices.size())-first;
    for(size_t i=first;i<sceneVertices.size();++i)sceneVertices[i].part=17;
}

void FishSchool::update(V viewer,float time){
    count=0;
    if(!vertices)return;
    // One stable school per reach. Returning to a tile doesn't reroll the fish.
    const int basin=Rivers::basin(viewer.x);
    const int nearest=int(std::round(viewer.z/8.f));
    for(int reach=nearest-4;reach<=nearest+4;++reach){
        const float home=reach*8.f;
        if(std::abs(Rivers::center(basin,home)-viewer.x)>38)continue;
        unsigned seed=grassHash(unsigned(reach)*73856093u ^ unsigned(basin)*19349663u ^ 397u);
        auto random=[&](){return grassRandom(seed);};
        float phase=random()*2*pi;
        float speed=.22f+.14f*random();
        int population=3+int(random()*3);
        for(int i=0;i<population && count<capacity;++i){
            float angle=phase+time*speed+i*.32f;
            float lane=(i-(population-1)*.5f)*.37f;
            float radius=2.1f+.78f*random();
            float scale=.72f+.46f*random();
            float tail=time*(8.f+random()*4.f)+i*2.f;
            float depth=.18f+.12f*random()+.025f*std::sin(angle*3+i);
            float pattern=random();
            // Elliptical turns follow the local river tangent.
            float z=home+radius*std::sin(angle);
            float x=Rivers::center(basin,z)+lane+.52f*std::cos(angle);
            float distance=std::hypot(viewer.x-x,viewer.z-z);
            if(distance>=28)continue;
            float dz=radius*std::cos(angle);
            float slope=Rivers::center(basin,z+.5f)-Rivers::center(basin,z-.5f);
            float dx=slope*dz-.52f*std::sin(angle);
            float heading=std::atan2(dx,dz);
            // Check the head and tail as well as the centre at shallow fords.
            float floor=-1e6f,ceiling=1e6f;
            for(float along:{-.27f,0.f,.21f}){
                float px=x+along*scale*std::sin(heading),pz=z+along*scale*std::cos(heading);
                float level;
                if(!Rivers::surface(px,pz,level)){ceiling=-1e6f;break;}
                floor=std::max(floor,terrainHeight(px,pz));
                ceiling=std::min(ceiling,level);
            }
            float margin=.105f*scale;
            if(ceiling-floor<2*margin)continue;
            float y=std::clamp(ceiling-depth,floor+margin,ceiling-margin);
            scale*=std::clamp((28-distance)/5.f,0.f,1.f);
            fish[count++]={{x,y,z},heading,scale,tail,pattern};
        }
    }
}
