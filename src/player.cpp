#include "player.h"

void Player::spawn(){
    // Spawn above the open central meadow, then let gravity settle the
    // player onto the terrain. Starting slightly airborne avoids an initial
    // ground-contact state being mistaken for a raised floor/platform.
    bool spawnFound=false;
    const V spawnCandidates[]={{0,0,-3.f},{0,0,0},{-2.5f,0,0},{2.5f,0,0},{0,0,3.0f},{-4.0f,0,3.0f},{4.0f,0,3.0f}};
    for(const V& candidate:spawnCandidates){
        float floor=terrainHeight(candidate.x,candidate.z);
        if(!blocked(candidate.x,floor+.10f,candidate.z)){
            pos={candidate.x,floor+eye+1.25f,candidate.z};
            spawnFound=true;break;
        }
    }
    if(!spawnFound)pos={0,terrainHeight(0,0)+eye+1.25f,0};
    spawnPoint=pos;
}

void Player::sit(float x,float z,float heading,bool watchesTV){
    preSitPosition=pos;
    preSitYaw=yaw;
    preSitPitch=pitch;
    tvSeat=watchesTV;
    beginSeatTransition({x,1.12f,z},heading,tvSeat?6.4f:0.f);
    seated=true;
    vy=0;
    grounded=true;
}

void Player::stand(){
    beginSeatTransition(preSitPosition,preSitYaw,preSitPitch);
    seated=false;
    vy=0;
    grounded=true;
}

void Player::beginSeatTransition(V target,float targetYaw,float targetPitch){
    seatMoveStart=pos;seatMoveTarget=target;
    seatYawStart=yaw;seatYawTarget=yaw+std::remainder(targetYaw-yaw,360.f);
    seatPitchStart=pitch;seatPitchTarget=targetPitch;
    seatTransitionTime=0;seatTransition=true;
}

void Player::teleport(float x,float z,float heading,float tilt){
    seated=seatTransition=fly=false;
    pos={x,terrainHeight(x,z)+eye+.08f,z};
    yaw=heading;pitch=tilt;vy=0;grounded=true;
}

void Player::updateSeat(float dt){
    if(seatTransition){
        seatTransitionTime=std::min(seatTransitionDuration,seatTransitionTime+dt);
        float t=seatTransitionTime/seatTransitionDuration;
        // Smoothstep easing gives a gentle lean-down/stand-up camera movement.
        float eased=t*t*(3.f-2.f*t);
        pos={seatMoveStart.x+(seatMoveTarget.x-seatMoveStart.x)*eased,
             seatMoveStart.y+(seatMoveTarget.y-seatMoveStart.y)*eased,
             seatMoveStart.z+(seatMoveTarget.z-seatMoveStart.z)*eased};
        yaw=seatYawStart+(seatYawTarget-seatYawStart)*eased;
        pitch=seatPitchStart+(seatPitchTarget-seatPitchStart)*eased;
        if(t>=1.f){seatTransition=false;pos=seatMoveTarget;yaw=seatYawTarget;pitch=seatPitchTarget;}
    }
}

void Player::move(float dt,bool enabled){
    playerGait=0;
    if(!enabled || seated || seatTransition){
        playerWalkBlend=0;
        return;
    }
    const bool* k=SDL_GetKeyboardState(nullptr);
    float a=yaw*pi/180, f=float(k[SDL_SCANCODE_W])-float(k[SDL_SCANCODE_S]),s=float(k[SDL_SCANCODE_D])-float(k[SDL_SCANCODE_A]);
    float len=std::max(1.f,std::sqrt(f*f+s*s)),speed=(k[SDL_SCANCODE_LSHIFT]?10.f:5.f)*dt/len;
    float dx=(std::sin(a)*f+std::cos(a)*s)*speed,dz=(-std::cos(a)*f+std::sin(a)*s)*speed;
    const V beforeMove=pos;
    if(fly){
        pos.x+=dx;pos.z+=dz;
        pos.y=std::max(terrainHeight(pos.x,pos.z)+eye+.20f,pos.y+5*dt*(float(k[SDL_SCANCODE_SPACE])-float(k[SDL_SCANCODE_LCTRL])));
    }else{
        // Walking stays on visible terrain; free-flight mode remains unrestricted.
        movePlayer(pos,dx,dz,grounded);
        float feet=pos.y-eye;
        vy-=12*dt;
        float next=feet+vy*dt;
        float floorY=support(pos.x,pos.z,feet+.001f);
        if(vy<=0 && next<=floorY){pos.y=floorY+eye;vy=0;grounded=true;}
        else if(vy>0 && blocked(pos.x,next,pos.z)){vy=0;grounded=false;}
        else {pos.y=next+eye;grounded=false;}
        // Recovery guard: if a stale save/teleport or an earlier physics
        // frame leaves the camera below the terrain, restore ground contact.
        float actualGround=terrainHeight(pos.x,pos.z);
        if(!fly && pos.y-eye<actualGround-.05f){
            pos.y=actualGround+eye+.06f;vy=0;grounded=true;
        }
    }
    float walked=std::hypot(pos.x-beforeMove.x,pos.z-beforeMove.z);
    // Ignore collision jitter and cap displacement spikes so the shadow
    // gait only responds to intentional, smooth player movement.
    float safeDt=std::clamp(dt,1.f/240.f,1.f/20.f);
    float rawWalkSpeed=walked/safeDt;
    float walkSpeed=std::clamp(rawWalkSpeed,0.f,3.2f);
    bool reallyWalking=!fly && walked>0.0025f && walkSpeed>0.22f;
    float targetBlend=reallyWalking?std::clamp((walkSpeed-.22f)/1.8f,0.f,1.f):0.f;
    playerWalkBlend+=std::clamp(targetBlend-playerWalkBlend,-4.5f*safeDt,4.5f*safeDt);
    if(reallyWalking){
        float phaseRate=(walkSpeed/1.35f)*2*pi;
        playerWalkPhase=std::fmod(playerWalkPhase+phaseRate*safeDt,2*pi);
    }
    playerGait=std::sin(playerWalkPhase)*playerWalkBlend;
}
