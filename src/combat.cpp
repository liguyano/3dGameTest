#include "combat.h"

V aimDirection(float yaw,float pitch){
    float a=yaw*pi/180,b=pitch*pi/180;
    return V{std::sin(a)*std::cos(b),std::sin(b),-std::cos(a)*std::cos(b)};
}

void Combat::reload(){
    if(state.rounds<gameMagazine && state.reserve>0 && scene.rifleCount && state.reloadTime==0)
        state.reloadTime=MagazineEffects::duration;
}

void Combat::attack(){
    if(state.swingTime>=state.swingDuration) startAttack();
    else queuedAttack=true;
}

void Combat::startAttack(){
    state.attackType=nextAttack;
    nextAttack=(nextAttack+1)%3;
    state.swingDuration=attackDurations[state.attackType];
    state.swingTime=comboIdle=0;
    queuedAttack=false;
}

bool Combat::updateAim(bool enabled,float dt){
    if(!enabled || state.reloadTime>0) trigger=aiming=false;
    state.aimZoom+=((aiming?1.f:0.f)-state.aimZoom)*(1-std::exp(-18.f*dt));
    return trigger;
}

void Combat::strike(int id,V direction,int damage){
    state.killed=scene.monsters.damage(id,direction,damage);
    state.hitEffect=state.killed?.36f:.16f;
}

bool Combat::shoot(V pos,float yaw,float pitch){
    if(cooldown>0||state.reloadTime>0||!state.rounds||!scene.rifleCount)return false;
    // Resolve this shot before applying its impulse to subsequent shots.
    const auto angles=sight(yaw,pitch);
    const V dir=aimDirection(angles.yaw,angles.pitch);
    recoil.fire(state.aimZoom);
    --state.rounds;cooldown=.125f;state.shotEffect=.14f;
    V point,normal;
    size_t collider;
    if(!raycastWorld(pos,dir,house,SIZE_MAX,SIZE_MAX,60,point,normal,&collider))return false;
    if(scene.waterFX.impact(pos,dir,point))return false;
    int id=scene.monsters.index(collider);
    if(id>=0){
        const auto& box=house[collider];
        auto kind=scene.monsters.mob[id].kind;
        bool critical=(kind==Monsters::Zombie||kind==Monsters::Golem)&&point.y>box.y+.77f*box.h;
        strike(id,dir,critical?2:1);
    }else if(collider!=scene.cowCollider&&collider!=scene.sheepCollider){
        bulletHoles.push_back({plus(point,times(normal,.006f)),normal,.07f});
        if(bulletHoles.size()>64)bulletHoles.erase(bulletHoles.begin());
        return true;
    }
    return false;
}

void Combat::swordContact(V pos,V aim){
    if(!scene.swordCount)return;

    for(int i=0;i<Monsters::count;++i){
        const auto& box=house[scene.monsters.first+i];
        if(!box.solid)continue;
        V delta=sub({box.x+box.w*.5f,box.y+box.h*.55f,box.z+box.d*.5f},pos);
        float range=std::sqrt(delta.x*delta.x+delta.y*delta.y+delta.z*delta.z);
        if(range<.001f||range>(state.attackType==1?2.85f:2.55f))continue;
        V dir=times(delta,1/range),point,normal;
        if(aim.x*dir.x+aim.y*dir.y+aim.z*dir.z<(state.attackType==0?.64f:.82f))continue;
        size_t collider;
        if(raycastWorld(pos,dir,house,SIZE_MAX,SIZE_MAX,range,point,normal,&collider)&&scene.monsters.index(collider)==i)
            strike(i,dir,state.attackType==2?3:2);
    }
}

void Combat::update(float dt,V pos,float yaw,float pitch,bool swordEquipped){
    recoil.update(dt);
    state.shotEffect=std::max(0.f,state.shotEffect-dt);
    state.hitEffect=std::max(0.f,state.hitEffect-dt);
    updateArrows(dt);
    float previousReload=state.reloadTime;
    if(state.reloadTime>0){
        state.reloadTime=std::max(0.f,state.reloadTime-dt);
        if(state.reloadTime==0){int n=std::min(gameMagazine-state.rounds,state.reserve);state.rounds+=n;state.reserve-=n;}
    }
    const auto angles=sight(yaw,pitch);
    scene.magazines.update(dt,previousReload,state.reloadTime,pos,angles.yaw,angles.pitch);
    cooldown=std::max(0.f,cooldown-dt);
    float previousSwing=state.swingTime;
    state.swingTime=std::min(state.swingDuration,state.swingTime+dt);
    // Cross the impact frame once even when a frame is skipped.
    float contact=state.swingDuration*(state.attackType==0?.42f:.50f);
    if(swordEquipped && previousSwing<contact && state.swingTime>=contact)
        swordContact(pos,aimDirection(angles.yaw,angles.pitch));
    if(!swordEquipped){
        state.swingTime=state.swingDuration;queuedAttack=false;nextAttack=0;comboIdle=0;
    }else if(state.swingTime>=state.swingDuration){
        if(queuedAttack)startAttack();
        else {comboIdle+=dt;if(comboIdle>1.2f)nextAttack=0;}
    }
}

void Combat::beginDraw(){
    if(scene.bowCount && scene.arrowCount && state.release<=0)state.drawing=true;
}

void Combat::cancelDraw(){
    if(state.drawing){
        state.drawing=false;
        state.draw=0;
    }
}

void Combat::releaseArrow(V origin,float yaw,float pitch){
    if(!state.drawing)return;
    const auto angles=sight(yaw,pitch);
    V dir=aimDirection(angles.yaw,angles.pitch);
    const float speed=10.f+32.f*state.draw;
    const int damage=state.draw>=.95f?4:(state.draw>.4f?2:1);
    if(state.arrows.size()>=arrowLimit)state.arrows.erase(state.arrows.begin());
    state.arrows.push_back({origin,times(dir,speed),damage});
    state.drawing=false;
    state.release=.27f;
}

void Combat::updateArrows(float dt){
    state.release=std::max(0.f,state.release-dt);
    if(state.drawing)state.draw=std::min(1.f,state.draw+dt/.9f);
    else state.draw=std::max(0.f,state.draw-14.f*dt);

    for(auto& arrow:state.arrows){
        arrow.age+=dt;
        if(arrow.stuck)continue;
        // Sweep the entire travelled segment so fast arrows cannot skip thin surfaces.
        float remaining=dt;
        while(remaining>0){
            float step=std::min(remaining,1.f/60.f);
            remaining-=step;
            V delta=times(arrow.velocity,step);
            delta.y-=4.905f*step*step;
            arrow.velocity.y-=9.81f*step;
            float length=std::hypot(delta.x,delta.y,delta.z);
            if(length<1e-7f)continue;
            V direction=times(delta,1.f/length),hit{},normal{};
            size_t collider=SIZE_MAX;
            bool solid=raycastWorld(arrow.tip,direction,house,SIZE_MAX,SIZE_MAX,length,hit,normal,&collider);
            V next=solid?hit:plus(arrow.tip,delta);
            if(scene.waterFX.impact(arrow.tip,direction,next)){
                arrow.age=12;
                break;
            }
            arrow.tip=next;
            if(!solid)continue;
            int id=scene.monsters.index(collider);
            if(id>=0){
                strike(id,direction,arrow.damage);
                arrow.age=12;
            }else if(collider==scene.cowCollider || collider==scene.sheepCollider){
                arrow.age=12;
            }else{
                arrow.stuck=true;
                arrow.tip=plus(hit,times(direction,.05f));
            }
            break;
        }
    }
    auto expired=[](const Arrow& arrow){return arrow.age>=12.f;};
    state.arrows.erase(std::remove_if(state.arrows.begin(),state.arrows.end(),expired),state.arrows.end());
}
