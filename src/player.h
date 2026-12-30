#pragma once
#include "world.h"

class Player {
public:
    V pos{},spawnPoint{};
    float yaw=0,pitch=0,vy=0; bool fly=false, grounded=false;
    bool seated=false,seatTransition=false;
    bool tvSeat=false;

    void spawn();
    void teleport(float x,float z,float heading=0,float tilt=0);
    void sit(float x,float z,float heading,bool watchesTV);
    void stand();
    void updateSeat(float dt);
    void move(float dt,bool enabled);
    float gait() const { return seated ? 0.f : playerGait; }
private:
    float playerGait=0,playerWalkPhase=0,playerWalkBlend=0;
    V preSitPosition{},seatMoveStart{},seatMoveTarget{};
    float preSitYaw=0,preSitPitch=0,seatYawStart=0,seatYawTarget=0;
    float seatPitchStart=0,seatPitchTarget=0,seatTransitionTime=0;
    static constexpr float seatTransitionDuration=.72f;
    void beginSeatTransition(V target,float targetYaw,float targetPitch);
};
