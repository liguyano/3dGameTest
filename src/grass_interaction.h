#pragma once
#include "world.h"

// The current foot contact and a short trail of previous contacts are sent to
// the vertex shader. No grass vertices or collision blocks need CPU updates.
constexpr int grassContactCount=8;
struct GrassContact {float x=0,z=0,y=0,strength=0;};
struct GrassInteraction {
    GrassContact contacts[grassContactCount]{};
    GrassContact anchor{};
    int next=1;
    bool active=false;
    void stamp(GrassContact contact){
        contact.strength=1.f;
        contacts[next]=contact;
        next=next==grassContactCount-1?1:next+1;
    }
    void update(V pos,float dt,bool touching){
        // The impression springs back in roughly half a second.
        for(int i=1;i<grassContactCount;++i)
            contacts[i].strength=std::max(0.f,contacts[i].strength-dt/.60f);
        if(!touching){
            if(active)stamp(contacts[0]);
            contacts[0].strength=0;
            active=false;
            return;
        }
        GrassContact current{pos.x,pos.z,terrainHeight(pos.x,pos.z),1.f};
        if(!active){
            anchor=current;
        }else{
            float dx=current.x-anchor.x,dz=current.z-anchor.z;
            float d2=dx*dx+dz*dz;
            if(d2>9.f){
                // Teleporting is not a walk across the intervening meadow.
                for(int i=1;i<grassContactCount;++i)contacts[i].strength=0;
                anchor=current;
            }else if(d2>=.50f*.50f){
                stamp(anchor);
                anchor=current;
            }
        }
        contacts[0]=current;
        active=true;
    }
};
