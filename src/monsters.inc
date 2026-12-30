#pragma once
// Each slot owns one immutable mesh and one collider. Pose data is shared by
// the visible mesh and both shadow passes.
struct Monsters {
    enum Kind { Zombie, Slime, Bat, Golem };
    struct Type {float radius,height,speed;int health;};
    static constexpr Type types[]={{.35f,2.02f,.82f,3},{.49f,.86f,1.21f,2},
                                    {.38f,.68f,1.95f,2},{.64f,2.44f,.62f,5}};
    static constexpr int count=10;
    struct Mob {
        Kind kind=Zombie;
        V pos{},home{},target{},impulse{};
        int hp=0;
        float yaw=0,phase=0,wait=0,hit=1,dead=0,gait=0;
        unsigned rng=1;
        float random(){return grassRandom(rng);}
    } mob[count];
    size_t first=0;
    bool loaded[4]{};
    int index(size_t collider)const{
        return collider>=first&&collider<first+count?int(collider-first):-1;
    }
    void bake(){
        // Decode each species once. Named rigid parts share the zombie limb IDs.
        const char* files[]={"zombie.glb","slime.glb","night_bat.glb","rock_golem.glb"};
        std::vector<Vertex> meshes[4];
        const auto start=sceneVertices.size();
        for(int kind=0;kind<4;++kind){
            std::string path=std::string("assets/models/")+files[kind];
            std::string full=std::string(SDL_GetBasePath()?SDL_GetBasePath():"")+path;
            loaded[kind]=loadGLB(full.c_str(),0,0,0,1,false,true)||
                         loadGLB(path.c_str(),0,0,0,1,false,true);
            if(!loaded[kind])SDL_Log("Skipping missing monster: %s",files[kind]);
            meshes[kind].assign(sceneVertices.begin()+start,sceneVertices.end());
            sceneVertices.resize(start);
        }
        first=house.size();
        const V homes[count]={{2.8f,0,5.8f},{-4,0,-8},{3,0,-8},{-7,0,-14},
            {29,0,-4},{35,0,8},{44,0,-7},{158,0,-8},{169,0,7},{178,0,-5}};
        for(int i=0;i<count;++i){
            auto& m=mob[i];
            m.kind=i?Kind(1+(i-1)%3):Zombie;
            auto t=types[m.kind];
            m.rng=grassHash(Wild::seed+unsigned(i));m.phase=m.random()*6;
            m.home=m.pos=m.target=homes[i];
            m.pos.y=terrainHeight(m.pos.x,m.pos.z);
            m.hp=t.health;m.yaw=pi;
            for(Vertex v:meshes[m.kind]){
                v.part=100+i*8+(v.part-10);
                sceneVertices.push_back(v);
            }
            house.push_back({m.pos.x-t.radius,m.pos.y,m.pos.z-t.radius,2*t.radius,t.height,2*t.radius,0,0,0,false});
        }
    }
    bool damage(int i,V dir,int amount){
        auto& m=mob[i];
        if(m.hp<=0)return false;
        float n=std::max(.001f,std::hypot(dir.x,dir.z));
        m.impulse={dir.x/n,0,dir.z/n};m.hit=0;
        m.hp=std::max(0,m.hp-amount);
        if(!m.hp){m.dead=0;house[first+i].solid=false;}
        return !m.hp;
    }
    void update(float dt,V player){
        for(int i=0;i<count;++i){
            auto& m=mob[i];auto t=types[m.kind];auto& b=house[first+i];
            if(!loaded[m.kind])continue;
            auto distance=[&](V p){return std::hypot(p.x-player.x,p.z-player.z);};
            auto clear=[&](float x,float y,float z){
                auto overlaps=[&](const Block& a){
                    return a.solid&&a.y<y+t.height&&a.y+a.h>y+.1f&&x+t.radius>a.x&&
                        x-t.radius<a.x+a.w&&z+t.radius>a.z&&z-t.radius<a.z+a.d;
                };
                if(overlaps(doorBlock()))return false;
                for(const auto& a:house)if(&a!=&b&&overlaps(a))return false;
                return std::hypot(x-player.x,z-player.z)>t.radius+.5f;
            };
            m.hit+=dt;
            if(m.hp<=0){
                m.dead+=dt;
                if(m.dead<16)continue;
                b.solid=false;
            }
            // The last group follows exploration, spawning outside the immediate view.
            bool relocate=i>=7&&distance(m.pos)>52&&Wild::outside(player.x,player.z)>15;
            if(!b.solid){
                if(m.hp<=0&&distance(m.home)<9)continue;
                if(relocate){
                    float a=m.random()*2*pi,r=19+m.random()*16;
                    m.home={player.x+std::cos(a)*r,0,player.z+std::sin(a)*r};
                }
                V p=m.home;
                if(m.hp<=0){p.x+=m.random()*6-3;p.z+=m.random()*6-3;}
                p.y=terrainHeight(p.x,p.z);
                if(!clear(p.x,p.y,p.z)){
                    if(m.hp>0)m.home={m.pos.x+6*m.random()-3,0,m.pos.z+6*m.random()-3};
                    continue;
                }
                m.pos=m.target=p;m.hp=t.health;m.dead=0;m.hit=1;b.solid=true;
            }else if(relocate){b.solid=false;continue;}
            if(distance(m.pos)>85)continue;
            m.wait-=dt;
            V delta=sub(m.target,m.pos);
            float d=std::hypot(delta.x,delta.z);
            if(d<.4f&&m.wait<=0){
                float angle=m.random()*2*pi,r=(i==0?16.f:8.f)*(.3f+.7f*m.random());
                m.target={m.home.x+r*std::sin(angle),0,m.home.z+r*std::cos(angle)};
                m.wait=.45f+m.random()*2;
            }
            bool walk=m.wait<=0&&d>=.4f&&m.hit>.22f;
            if(walk){
                float diff=std::remainder(std::atan2(-delta.x,-delta.z)-m.yaw,2*pi);
                m.yaw+=std::clamp(diff,-4*dt,4*dt);
                float step=t.speed*dt/d;
                float x=m.pos.x+delta.x*step,z=m.pos.z+delta.z*step;
                float y=terrainHeight(x,z);
                if(std::abs(diff)>.7f)walk=false;
                else if(clear(x,y,z))m.pos={x,y,z};
                else{walk=false;m.target=m.pos;}
            }
            m.gait+=std::clamp(float(walk)-m.gait,-dt*6,dt*6);
            m.phase+=dt*(m.kind==Bat?10.f:5.8f);
            float lift=m.kind==Bat?1.36f+.2f*std::sin(.44f*m.phase):
                       m.kind==Slime?.47f*m.gait*std::max(0.f,std::sin(m.phase)):0.f;
            b.x=m.pos.x-t.radius;b.y=m.pos.y+lift;b.z=m.pos.z-t.radius;
        }
    }
    void pack(float* out)const{
        for(int i=0;i<count;++i,out+=12){
            const auto& m=mob[i];const auto& b=house[first+i];
            out[0]=m.pos.x;out[1]=m.pos.y;out[2]=m.pos.z;out[3]=m.yaw;
            out[4]=float(m.kind);out[5]=std::sin(m.phase)*(m.kind==Bat?1:m.gait);
            out[6]=b.y-m.pos.y;out[7]=m.dead;
            out[8]=m.impulse.x;out[9]=m.impulse.z;out[10]=m.hit;
            out[11]=b.solid||(m.hp<=0&&m.dead<3.5f);
        }
    }
};
