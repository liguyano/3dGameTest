#pragma once
namespace Rivers {
struct Rock {float x,z,radius;};
extern std::vector<Rock> creekRocks;
int basin(float x);
float center(int id,float z);
bool surface(float x,float z,float& level);

struct Effects {
    struct Contact {V p{};float age=2;};
    Contact rings[8];
    int cursor=0;
    bool wet=false;
    V last{};
    Uint32 start=0,count=0;
    void bake(){
        start=Uint32(sceneVertices.size());
        unsigned rng=8311;
        for(int i=0;i<18;++i){
            float angle=i*2.4f,speed=.48f+grassRandom(rng)*1.25f;
            V velocity{speed*std::cos(angle),1.14f+grassRandom(rng)*1.96f,speed*std::sin(angle)};
            float r=.009f+.014f*grassRandom(rng);
            V top{0,r*1.64f,0},base{0,-r*1.64f,0};
            V rim[]={{r,0,0},{0,0,r},{-r,0,0},{0,0,-r},{r,0,0}};
            for(int j=0;j<4;++j)
                for(V p:{rim[j],top,rim[j+1],rim[j],rim[j+1],base})
                    sceneVertices.push_back({p,{0,1,0},velocity,16.f});
        }
        count=Uint32(sceneVertices.size())-start;
    }
    void splash(V p){
        rings[cursor]={p,0};cursor=(cursor+1)%8;
    }
    void step(V player,bool walking,float dt){
        for(auto& ring:rings)ring.age=std::min(2.f,ring.age+dt);
        float level;
        if(!walking||!surface(player.x,player.z,level)||player.y-eye>level+.02f){
            wet=false;return;
        }
        if(!wet||std::hypot(last.x-player.x,last.z-player.z)>.76f){
            last={player.x,level,player.z};splash(last);
        }
        wet=true;
    }
    bool impact(V origin,V dir,V hit){
        float level;
        if(dir.y>=-.001f||!surface(hit.x,hit.z,level)||hit.y>level||origin.y<level)return false;
        // Bisect along the visible ray to place the splash on the surface,
        // not on the submerged terrain behind it.
        V lo=origin,hi=hit;
        for(int i=0;i<11;++i){
            V mid{(lo.x+hi.x)*.5f,(lo.y+hi.y)*.5f,(lo.z+hi.z)*.5f};
            if(surface(mid.x,mid.z,level)&&mid.y<=level)hi=mid;
            else lo=mid;
        }
        splash(hi);return true;
    }
};
}
