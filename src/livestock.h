#pragma once
#include "world.h"

class Livestock {
public:
    struct Pose { float x,z,yaw,gait=0; };
    const Pose& sheep() const { return lamb.pose; }
    const Pose& cow() const { return cattle.pose; }
    void update(float dt, size_t sheepCollider, size_t cowCollider);

private:
    struct Animal {
        Pose pose;
        float targetX=pose.x,targetZ=pose.z,pause=0;
    };
    struct Habitat {
        float x,z,range,speed,arrival,rest,jitter;
        float offsetX,offsetZ,height,margin,retry;
    };
    Animal lamb{{6.5f,3.5f,-pi/2}}, cattle{{-3.5f,-5.5f,0}};
    float elapsed=0, cowPhase=0, cowBlend=0;
    Uint32 rng=0x51A7BEEFu;
    float random();
    void chooseTarget(Animal&,const Habitat&);
    bool walk(Animal&,const Habitat&,float dt,size_t self,size_t other);
};
