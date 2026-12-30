#include "livestock.h"

float Livestock::random(){
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return float(rng & 0xffffffu)/16777216.f;
}

void Livestock::chooseTarget(Animal& animal,const Habitat& home){
    for(int attempt=0; attempt<18; ++attempt){
        float angle=random()*2*pi;
        float distance=home.range*(.25f+.75f*std::sqrt(random()));
        float x=home.x+std::cos(angle)*distance, z=home.z+std::sin(angle)*distance;
        if(std::abs(x)>groundHalfExtent-4 || std::abs(z)>groundHalfExtent-4) continue;
        if(std::abs(x-creekCenter(z))<creekBankWidth(z)+1.5f) continue;
        if(std::hypot(x-HX,z-HZ)<8.f) continue;
        animal.targetX=x;
        animal.targetZ=z;
        return;
    }
    animal.targetX=home.x;
    animal.targetZ=home.z;
}

bool Livestock::walk(Animal& animal,const Habitat& h,float dt,size_t self,size_t other){
    auto& pose=animal.pose;
    animal.pause=std::max(0.f,animal.pause-dt);
    if(animal.pause>0) return false;
    float dx=animal.targetX-pose.x, dz=animal.targetZ-pose.z;
    float distance=std::hypot(dx,dz);
    if(distance<h.arrival){
        animal.pause=h.rest+random()*h.jitter;
        chooseTarget(animal,h);
        return false;
    }
    pose.yaw=std::atan2(dx,dz);
    float step=std::min(distance,h.speed*dt);
    float x=pose.x+dx/distance*step, z=pose.z+dz/distance*step;
    Block candidate=house[self];
    candidate.x=x-h.offsetX;
    candidate.z=z-h.offsetZ;
    bool clear=std::abs(x)<groundHalfExtent-h.margin && std::abs(z)<groundHalfExtent-h.margin;
    for(size_t i=0;clear && i<house.size();++i){
        if(i==self || i==other) continue;
        const auto& b=house[i];
        if(b.solid && b.y<h.height && candidate.x<b.x+b.w && candidate.x+candidate.w>b.x &&
           candidate.z<b.z+b.d && candidate.z+candidate.d>b.z) clear=false;
    }
    if(clear){
        pose.x=x;
        pose.z=z;
        house[self]=candidate;
    }else{
        chooseTarget(animal,h);
        animal.pause=h.retry;
    }
    return true;
}

void Livestock::update(float dt,size_t sheepCollider,size_t cowCollider){
    constexpr Habitat pasture{6.5f,3.5f,17,1.05f,.45f,1.2f,3,1.1f,.65f,1.5f,2,.5f};
    constexpr Habitat meadow{-3.5f,-5.5f,21,.72f,.65f,2,4,.78f,1.45f,2.1f,3,1};
    elapsed+=dt;
    bool moving=walk(lamb,pasture,dt,sheepCollider,cowCollider);
    lamb.pose.gait=moving ? std::sin(elapsed*8.f)*.55f : 0.f;
    moving=walk(cattle,meadow,dt,cowCollider,sheepCollider);
    cowBlend+=((moving?1.f:0.f)-cowBlend)*std::min(1.f,dt*5.f);
    if(moving) cowPhase+=dt*5.f;
    cattle.pose.gait=cowBlend*std::sin(cowPhase);
}
