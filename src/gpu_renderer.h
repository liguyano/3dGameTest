#pragma once
#include "combat.h"
#include "livestock.h"
#include "grass_interaction.h"
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_loadso.h>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <d3dcompiler.h>
#include <map>
#include <cstddef>
#include <cstring>

static const char* shaderSource=R"HLSL(
cbuffer Camera : register(b0, space1) {
    float4 eyePosition; // xyz camera, w selects the TV episode
    float4 rightAxis;
    float4 upAxis;
    float4 forwardAxis;
    float4 projection;
    float4 animal; // x,z,yaw, enabled
    float4 joint; // local pivot x,y,z, swing angle
    float4 weapon; // attack phase, attack type, door angle, TV seconds (-1 off)
    float4 reservedPose;
    float4 rifle; // cosmetic animation, reload animation, flash, environment time
    float4 playerShadow; // world x, world z, yaw radians, feet world height
    float4 playerShadowMotion; // player gait
    float4 cow; // world x, world z, yaw, gait
    float4 grassContacts[8]; // x,z,terrain height, remaining pressure
    float4 mobs[30];
    float4 spray[8];
    float4 koi[96]; // two vectors per swimming fish
    float4 propAxes[40]; // gun, held magazine and eight world instances
    float4 arrowPose[48];
    float4 furnishings[16];
    float4 railPose[4];
};
cbuffer ShadowMatrices : register(b1, space1) {
    float4 shadowCenter;
    float4 shadowRight;
    float4 shadowUp;
    float4 shadowForward;
    float4 shadowParams; // inverse radius, inverse depth range, bias, texel size
};
Texture2D<float> shadowMap : register(t0, space2);
Texture2D<float> flashlightShadowMap : register(t1, space2);
SamplerState shadowSampler : register(s0, space2);
SamplerState flashlightShadowSampler : register(s1, space2);
cbuffer Lighting : register(b0, space3) {
    float4 houseOrigin; // w = game day fraction
    float4 viewer; // w = animation seconds
    float4 lamps[11]; // local centre and strength
    float4 sunDirection; // world-space direction toward the sun
    float4 lampBlockCount[11];
    float4 lampBlockMin[264];
    float4 lampBlockMax[264];
    float4 flashlightDirection; // world-space beam direction and enabled flag
    float4 flashlightShadowCenter;
    float4 flashlightShadowRight;
    float4 flashlightShadowUp;
    float4 flashlightShadowForward;
    float4 ripples[8];
    float4 riverRocks[12];
    float4 flashlightShadowParams; // projection scale, depth coefficients, texel size
    float4 townOrigin;
};
struct VSInput { float3 pos:TEXCOORD0; float3 normal:TEXCOORD1; float3 color:TEXCOORD2; float part:TEXCOORD3; };
struct VSOutput { float4 pos:SV_Position; float3 normal:TEXCOORD0; float3 color:TEXCOORD1; float alpha:TEXCOORD2; float3 surface:TEXCOORD3; float4 shadowPos:TEXCOORD4; nointerpolation int material:TEXCOORD5; };
float3 propRotate(uint base,float3 p){
    return propAxes[base].xyz*p.x+propAxes[base+1].xyz*p.y+propAxes[base+2].xyz*p.z;
}
float3 rotateHit(float3 v,float3 axis,float sine,float cosine){
    return v*cosine+cross(axis,v)*sine+axis*dot(axis,v)*(1-cosine);
}
VSOutput VSMain(VSInput i,uint instance:SV_InstanceID) {
    VSOutput o=(VSOutput)0;
    o.alpha=1;
    o.surface=float3(0,0,0);
    o.material=-1;
    o.shadowPos=float4(0,0,1,1);
    float3 worldPos=i.pos;
    float3 normal=i.normal;
    if(i.part<=-9){
        float draw=reservedPose.x;
        float3 q=i.pos;
        float limb=saturate(abs(q.y)/.52);
        if(i.part==-11){
            // Nock follows the string while the shaft rests beside the grip.
            q.z-=.15+.41*draw;
            q.x-=.023;
        }else if(i.part==-10){
            q.z-=lerp(.41,.12,limb)*draw;
            q.x-=.023*(1-limb);
            q.y*=1-.115*draw;
        }else{
            q.z-=.12*limb*limb*draw;
            q.y*=1-.115*limb*draw;
        }
        float tilt=.52-.26*draw;
        float c=cos(tilt),s=sin(tilt);
        q.xy=float2(c*q.x+s*q.y,c*q.y-s*q.x);
        q+=lerp(float3(.32,-.19,.89),float3(.115,-.098,.83),draw);
        o.pos=float4(q.x*projection.x,q.y*projection.y,q.z*projection.z+projection.w,q.z);
        o.normal=float3(0,0,0);
        o.color=i.color*(.72+.28*abs(i.normal.x));
        return o;
    }
    if(i.part==-8){
        // Interpolate an unnormalised camera ray over a full-screen triangle.
        o.pos=float4(i.pos.xy,1,1);
        o.surface=forwardAxis.xyz + rightAxis.xyz*(i.pos.x/projection.x)
                                  + upAxis.xyz*(i.pos.y/projection.y);
        o.material=-3;
        o.normal=forwardAxis.xyz;o.color=float3(0,0,0);
        return o;
    }
    if(i.part<-6.5){
        float3 q=i.pos+float3(.35-.22*i.pos.z,-.29+.13*i.pos.z,.71);
        o.pos=float4(q.x*projection.x,q.y*projection.y,q.z*projection.z+projection.w,q.z);
        o.normal=float3(0,0,0);o.color=i.color;return o;
    }
    if(i.part<-3.5){
        uint base=i.part==-6 ? 4u : 0u;
        float3 q=propRotate(base,i.pos)+propAxes[base+3].xyz;
        o.pos=float4(q.x*projection.x,q.y*projection.y,q.z*projection.z+projection.w,q.z);
        o.normal=i.part==-5 ? float3(0,0,0) : propRotate(base,i.normal);
        o.color=i.color;return o;
    }
    if(i.part<-2.5){
        // Camera-space view model. Each attack returns exactly to the same idle pose.
        float t=saturate(weapon.x);
        float mode=weapon.y;
        float wind=smoothstep(0,.22,t);
        float hit=smoothstep(.22,.52,t);
        float back=smoothstep(.52,1,t);
        float prepare=wind-hit;
        float impact=hit-back;
        float3 grip=float3(.48,-.43,1.05);
        float pitch=.30,roll=.48,yaw=-.16;
        if(mode<.5){
            // Horizontal sweep: raise blade sideways, rotate it around the vertical axis.
            pitch+=.40*prepare+1.03*impact;
            roll+=-1.15*prepare+.85*impact;
            yaw+=1.05*prepare-1.45*impact;
            grip+=float3(.20,-.02,-.08)*prepare+float3(-.64,.08,.22)*impact;
        }else if(mode<1.5){
            // Thrust: align blade with camera forward, pull back and extend.
            pitch+=1.10*(prepare+impact);
            roll-=.48*(prepare+impact);
            yaw+=.16*(prepare+impact);
            grip+=float3(-.12,.06,-.30)*prepare+float3(-.26,.10,.62)*impact;
        }else{
            // Overhead chop: lift the grip, then swing down in the vertical plane.
            pitch-=.85*prepare;
            pitch+=1.72*impact;
            roll-=.36*(prepare+impact);
            yaw+=.16*(prepare+impact);
            grip+=float3(-.12,.64,.05)*prepare+float3(-.22,-.13,.23)*impact;
        }
        float3 q=(i.pos-float3(0,.105,0))*.72;
        float3 nn=i.normal;
        float sx=sin(pitch),cx=cos(pitch),sy=sin(yaw),cy=cos(yaw),sz=sin(roll),cz=cos(roll);
        q=float3(cz*q.x-sz*q.y,sz*q.x+cz*q.y,q.z);
        nn=float3(cz*nn.x-sz*nn.y,sz*nn.x+cz*nn.y,nn.z);
        q=float3(q.x,cx*q.y-sx*q.z,sx*q.y+cx*q.z);
        nn=float3(nn.x,cx*nn.y-sx*nn.z,sx*nn.y+cx*nn.z);
        q=float3(cy*q.x+sy*q.z,q.y,-sy*q.x+cy*q.z);
        nn=float3(cy*nn.x+sy*nn.z,nn.y,-sy*nn.x+cy*nn.z);
        q+=grip;
        o.pos=float4(q.x*projection.x,q.y*projection.y,q.z*projection.z+projection.w,q.z);
        o.normal=nn;o.color=i.color;return o;
    }
    if(i.part<-1.5){o.alpha=.26;}
    else if(i.part<-.5){
        o.alpha=saturate((-i.part-.5)*2.0);
        o.pos=float4(i.pos.xy,0,1);o.normal=float3(0,0,0);o.color=i.color;return o;
    }
    if(i.part==7.f){
        // Translucent creek, lit by moving ripples without displacing the shoreline.
        o.alpha=.72;
    }else if(i.part>=8.f&&i.part<=9.f){
        // Bend blade tips in a gentle wind while leaving their roots fixed.
        float bend=saturate(i.part-8.f);
        float gust=sin(rifle.w*1.8+i.pos.x*.31+i.pos.z*.27);
        float flutter=sin(rifle.w*3.1+i.pos.z*.86);
        worldPos.x+=bend*bend*(.025+.055*gust+.015*flutter);
        worldPos.z+=bend*bend*(.012+.025*gust);
        // Press the grass outward from the player's feet and recent footsteps.
        // Select only the strongest impression so overlapping samples never
        // add up into an exaggerated deformation.
        float pressure=0.f;
        float2 away=float2(0.f,0.f);
        [unroll] for(int j=0;j<8;++j){
            float4 contact=grassContacts[j];
            float2 delta=i.pos.xz-contact.xy;
            float d2=dot(delta,delta);
            float falloff=saturate(1.f-d2/(.92f*.92f));
            float vertical=saturate(1.f-abs(i.pos.y-contact.z)*.65f);
            float influence=contact.w*falloff*falloff*vertical;
            if(influence>pressure){
                pressure=influence;
                away=delta*rsqrt(max(d2,.035f));
            }
        }
        float bendPressure=pressure*bend*bend;
        worldPos.xz+=away*(.34f*bendPressure);
        worldPos.y-=.11f*bendPressure;
    }else if(i.part>=40 && i.part<48){
        int car=int(i.part-40)/4;
        int piece=int(i.part-40)-4*car;
        float4 origin=railPose[2*car];
        float3 along=railPose[2*car+1].xyz;
        float3 lateral=float3(.999838,0,-.018);
        float3 vertical=cross(along,lateral);
        float slide=piece==1?-.65:(piece==2?.65:0);
        worldPos=origin.xyz+lateral*i.pos.x+vertical*i.pos.y+along*(i.pos.z+slide*origin.w);
        normal=lateral*i.normal.x+vertical*i.normal.y+along*i.normal.z;
    }else if(i.part>=30.f && i.part<35.f){
        float3 q=i.pos;float3 pivot=float3(0,0,0);float angle=0;
        float gait=playerShadowMotion.x*.62;
        if(i.part==31.f){pivot=float3(-.12,.91,0);angle=gait;}
        else if(i.part==32.f){pivot=float3(.12,.91,0);angle=-gait;}
        else if(i.part==33.f){pivot=float3(-.31,1.36,0);angle=-gait*.48;}
        else if(i.part==34.f){pivot=float3(.31,1.36,0);angle=gait*.48;}
        if(i.part!=30.f){float3 v=q-pivot;float s=sin(angle),c=cos(angle);q=pivot+float3(v.x,c*v.y-s*v.z,s*v.y+c*v.z);normal=float3(normal.x,c*normal.y-s*normal.z,s*normal.y+c*normal.z);}
        float s=sin(playerShadow.z),c=cos(playerShadow.z);
        worldPos=float3(playerShadow.x+c*q.x+s*q.z,playerShadow.w+q.y,playerShadow.y-s*q.x+c*q.z);
        normal=float3(c*normal.x+s*normal.z,normal.y,-s*normal.x+c*normal.z);
    }else if(i.part>=200){
        float4 furniture=furnishings[int(i.part)-200];
        if(furniture.w<0){o.pos=float4(0,0,-1,1);return o;}
        float a=furniture.w*1.57079633;
        float c=cos(a),s=sin(a);
        worldPos=furniture.xyz+float3(c*i.pos.x+s*i.pos.z,i.pos.y,c*i.pos.z-s*i.pos.x);
        normal=float3(c*normal.x+s*normal.z,normal.y,c*normal.z-s*normal.x);
    }else if(i.part>=100){
        int slot=int((i.part-100)*.125);
        int limb=int(i.part-100)-8*slot;
        float4 root=mobs[slot*3],motion=mobs[slot*3+1],impact=mobs[slot*3+2];
        if(impact.w<.5){o.pos=float4(0,0,-1,1);return o;}
        float kind=motion.x,age=motion.w;
        float drop=smoothstep(0,.66,age);
        float gait=motion.y*(1-drop);
        float recoil=smoothstep(0,.062,impact.z)*(1-smoothstep(.062,.36,impact.z));
        float3 q=i.pos;
        float s,c;
        if(kind==1){
            float stretch=.1*gait-.19*recoil-.86*smoothstep(.05,.44,age);
            q.y*=1+stretch;q.xz*=1-.45*stretch;
        }else if(kind==2&&limb>=3){
            float side=limb==3?-1:1;
            float3 pivot=float3(side*.2,.38,0);
            q-=pivot;
            sincos(side*(.67*gait+1.24*drop),s,c);
            q.xy=float2(c*q.x-s*q.y,s*q.x+c*q.y);
            normal.xy=float2(c*normal.x-s*normal.y,s*normal.x+c*normal.y);
            q+=pivot;
        }else if(limb!=0){
            float3 pivot=float3(0,limb<=2?.83:1.48,0);
            float angle=(limb==1||limb==4?1:-1)*gait*(limb<=2?.43:.23);
            if(limb>=3)angle+=.65*recoil+.68*drop;
            q-=pivot;sincos(angle,s,c);
            q.yz=float2(c*q.y-s*q.z,s*q.y+c*q.z);
            normal.yz=float2(c*normal.y-s*normal.z,s*normal.y+c*normal.z);
            q+=pivot;
        }
        sincos(root.w,s,c);
        q.xz=float2(c*q.x+s*q.z,-s*q.x+c*q.z);
        normal.xz=float2(c*normal.x+s*normal.z,-s*normal.x+c*normal.z);
        float3 axis=float3(impact.y,0,-impact.x);
        bool upright=kind==0||kind==3;
        float fall=smoothstep(0,1,age*(kind==3?1.12:1.58));
        float lean=upright&&limb!=1&&limb!=2?.31*recoil:0;
        if(lean>0){
            sincos(lean,s,c);q.y-=.86;q=rotateHit(q,axis,s,c);q.y+=.86;
            normal=rotateHit(normal,axis,s,c);
        }
        float tilt=upright?1.57*fall:(kind==2?.82*drop:0);
        if(tilt>0){
            sincos(tilt,s,c);q=rotateHit(q,axis,s,c);normal=rotateHit(normal,axis,s,c);
            q.y+=s*(kind==3?.4:.26);
        }
        q.xz+=impact.xy*(.13*recoil+.23*drop);
        q.y+=motion.z*(1-drop)+.04*abs(gait);
        worldPos=root.xyz+q*(1-smoothstep(2.7,3.5,age));
    }else if(i.part>19.5){
        float s=sin(weapon.z),c=cos(weapon.z);
        worldPos=float3(9.05+c*i.pos.x+s*i.pos.z,.12+i.pos.y,-2.20-s*i.pos.x+c*i.pos.z);
        normal=float3(c*normal.x+s*normal.z,normal.y,-s*normal.x+c*normal.z);
    }else if(i.part==18.f){
        float3 tip=arrowPose[instance*2].xyz;
        float3 axis=normalize(arrowPose[instance*2+1].xyz);
        float3 right=normalize(cross(abs(axis.y)>.99?float3(1,0,0):float3(0,1,0),axis));
        float3 up=cross(axis,right);
        worldPos=tip+right*i.pos.x+up*i.pos.y+axis*(i.pos.z-.72);
        normal=right*i.normal.x+up*i.normal.y+axis*i.normal.z;
    }else if(i.part==17.f){
        float4 pose=koi[2*instance], swim=koi[2*instance+1];
        float3 q=i.pos;
        float wave=sin(swim.y+q.z*8);
        float bend=saturate((.07-q.z)*3);
        q.x+=wave*.085*bend*bend;
        float s=sin(pose.w),c=cos(pose.w);
        worldPos=pose.xyz+float3(c*q.x+s*q.z,q.y,c*q.z-s*q.x)*swim.x;
        normal=float3(c*normal.x+s*normal.z,normal.y,c*normal.z-s*normal.x);
        if(swim.z<.34)i.color*=float3(1,.69,.28);
        else if(swim.z>.76 && i.color.g<.4)i.color*=float3(.17,.33,.48);
    }else if(i.part==16.f){
        float4 source=spray[instance];
        float t=source.w;
        float altitude=t*(i.color.y-4.905*t);
        if(altitude<=0){o.pos=float4(0,0,-1,1);return o;}
        worldPos=source.xyz+i.pos+float3(i.color.x*t,altitude,i.color.z*t);
        i.color=float3(.78,.95,1);
    }else if(i.part==15.f){
        float sn=sin(cow.z),cs=cos(cow.z);
        worldPos=float3(cow.x+cs*i.pos.x+sn*i.pos.z,i.pos.y,cow.y-sn*i.pos.x+cs*i.pos.z);
        normal=float3(cs*normal.x+sn*normal.z,normal.y,-sn*normal.x+cs*normal.z);
    }else if(i.part>0.5){
        float3 q=i.pos-float3(6.5,0,3.5);
        float3 pivot=float3(i.part<2.5?-.34:.34,.73,(i.part==1||i.part==3)?-.53:.53);
        float angle=i.part>4.5?0:((i.part==1||i.part==4)?joint.w:-joint.w);
        float3 v=q-pivot;
        float s=sin(angle),c=cos(angle);
        q=pivot+float3(v.x,c*v.y-s*v.z,s*v.y+c*v.z);
        normal=float3(normal.x,c*normal.y-s*normal.z,s*normal.y+c*normal.z);
        s=sin(animal.z);c=cos(animal.z);
        worldPos=float3(animal.x+c*q.x+s*q.z,q.y,animal.y-s*q.x+c*q.z);
        normal=float3(c*normal.x+s*normal.z,normal.y,-s*normal.x+c*normal.z);
    }
    if(i.part==.375){
        uint base=8u+instance*4u;
        worldPos=propRotate(base,i.pos)+propAxes[base+3].xyz;
        normal=propRotate(base,i.normal);
    }
    o.surface=worldPos;
    o.material=i.part==.25 ? 1 : (i.part==.125 ? -2 : 0);
    float3 p=worldPos-eyePosition.xyz;
    float z=dot(p,forwardAxis.xyz);
    o.pos=float4(dot(p,rightAxis.xyz)*projection.x,
                 dot(p,upAxis.xyz)*projection.y,
                 z*projection.z+projection.w,projection.w>0 ? 1 : z);
    float3 shadowRel=worldPos-shadowCenter.xyz;
    o.shadowPos=float4(dot(shadowRel,shadowRight.xyz)*shadowParams.x,
                       dot(shadowRel,shadowUp.xyz)*shadowParams.x,
                       dot(shadowRel,shadowForward.xyz)*shadowParams.y+.5,1);
    o.normal=normal;
    o.color=i.color;
    if(i.part>=40 && i.part<48)o.material=-11;
    if(i.part==43 || i.part==47){
        bool head=(i.part==47)==(railPose[1].w>0);
        o.color=head?float3(1,.97,.74):float3(1,.08,.025);
    }
    if(i.part>=100 && i.part<200){
        float age=mobs[int((i.part-100)*.125)*3+2].z;
        o.color=lerp(o.color,float3(1,.54,.22),.65*(1-smoothstep(0,.145,age)));
    }
    if(i.part==.1875)o.material=-7;
    if(i.part==.20)o.material=-8;
    if(i.part==.21)o.material=-9;
    if(i.part==.45){
        o.material=-4-int(eyePosition.w);
        o.color.z=weapon.w;
        if(weapon.w<0)o.pos=float4(0,0,-1,1);
    }
    if(i.part==7.f){
        o.material=-10; // depth and horizontal current in vertex colour
    }
    return o;
}
// Split light at solid partitions, with a little spill through the open doorways.
float roomLight(float3 p,float3 l){
    float amount=1;
    if(p.y>3.02){
        if(p.z<.08 && p.x>-.89)amount=.15;
        if((p.z>.08)!=(l.z>.08))amount=.05;
        bool bath=p.x>.64 && p.z>-1.34 && (p.x<2.8 || p.z>2.2);
        bool bathLamp=l.x>.64 && l.z>-1.34 && (l.x<2.8 || l.z>2.2);
        if(bath || bathLamp)amount=bath==bathLamp ? 1 : .035;
        else if(p.x>-.89 && l.x>-.89)amount=1;
    }else{
        if((p.z>.87)!=(l.z>.87) && p.x>.85)amount=.38;
        if((p.x<-1.31 && p.z>1)!=(l.x<-1.31 && l.z>1))amount=.04;
    }
    if((p.z>4.78)!=(l.z>4.78) || (p.y>3.02)!=(l.y>3.02))amount=0;
    return amount;
}
void ShadowPSMain(VSOutput i) { }
float sampleSunShadow(float4 shadowPos,float3 normalWS,float3 light) {
    float3 q=shadowPos.xyz;
    if(q.x < -1 || q.x > 1 || q.y < -1 || q.y > 1 || q.z < 0 || q.z > 1) return 1;
    float2 uv=float2(q.x*.5+.5,.5-q.y*.5);
    float bias=0.0015+0.0025*(1-saturate(dot(normalWS,light)));
    float sum=0.0;
    [unroll] for(int y=-1;y<=1;y++) {
        [unroll] for(int x=-1;x<=1;x++) {
            float2 offset=float2((float)x,(float)y)*(1.0/2048.0);
            float stored=shadowMap.SampleLevel(shadowSampler,uv+offset,0);
            sum += (q.z-bias <= stored) ? 1.0 : 0.0;
        }
    }
    return sum/9.0;
}
// Segment-box occlusion with a small inset to avoid self-shadowing.
float lampOcclusion(float3 p,float3 l,int k){
    float3 ray=l-p;
    float3 inv=1.0/(sign(ray+1e-7)*max(abs(ray),1e-5));
    float visibility=1;
    [loop] for(int j=0;j<(int)lampBlockCount[k].x;j++){
        int index=k*24+j;
        float3 lo=lampBlockMin[index].xyz+.025;
        float3 hi=lampBlockMax[index].xyz-.025;
        if(any(hi<=lo))continue;
        if(all(p>=lo-.055)&&all(p<=hi+.055))continue;
        if(all(l>=lo-.055)&&all(l<=hi+.055))continue;
        float3 a=(lo-p)*inv,b=(hi-p)*inv;
        float3 nearT=min(a,b),farT=max(a,b);
        float enter=max(max(nearT.x,nearT.y),nearT.z);
        float leave=min(min(farT.x,farT.y),farT.z);
        if(leave>max(enter,.025)&&enter<.97){
            visibility=min(visibility,.12+.88*(1-smoothstep(0,.035,leave-max(enter,.025))));
        }
    }
    return visibility;
}
// Signed integer lattice hash (including negative world coordinates).
// No repeating UV tile, trigonometric hash, or periodic colour bands.
uint terrainHash(int2 cell){
    uint h=asuint(cell.x)*0x9e3779b9u ^ asuint(cell.y)*0x85ebca6bu;
    h^=h>>16; h*=0x7feb352du;
    h^=h>>15; h*=0x846ca68bu;
    return h^(h>>16);
}
float2 terrainGradient(int2 cell){
    uint h=terrainHash(cell);
    float2 g=float2(float(h&65535u),float(h>>16))*(2.0/65535.0)-1.0;
    return g*rsqrt(max(dot(g,g),1e-8));
}
// Quintic gradient noise: value and analytic derivatives in lattice space.
// Adjacent cells agree at their edges, including their first derivatives.
float3 terrainNoise(float2 p){
    int2 cell=int2(floor(p));
    float2 f=frac(p);
    float2 u=f*f*f*(f*(f*6.0-15.0)+10.0);
    float2 du=30.0*f*f*(f-1.0)*(f-1.0);
    float2 g00=terrainGradient(cell);
    float2 g10=terrainGradient(cell+int2(1,0));
    float2 g01=terrainGradient(cell+int2(0,1));
    float2 g11=terrainGradient(cell+int2(1,1));
    float a=dot(g00,f);
    float b=dot(g10,f-float2(1,0));
    float c=dot(g01,f-float2(0,1));
    float d=dot(g11,f-float2(1,1));
    float lo=lerp(a,b,u.x), hi=lerp(c,d,u.x);
    float dx=lerp(lerp(g00.x,g10.x,u.x)+(b-a)*du.x,
                  lerp(g01.x,g11.x,u.x)+(d-c)*du.x,u.y);
    float dy=lerp(lerp(g00.y,g10.y,u.x),lerp(g01.y,g11.y,u.x),u.y)
             +(hi-lo)*du.y;
    return float3(lerp(lo,hi,u.y),dx,dy);
}
float terrainBandwidth(float footprint){
    // Fade to the zero mean of each octave before it becomes unresolved.
    return 1.0-smoothstep(.25,.70,footprint);
}
float terrainFootprint(float2 dx,float2 dy){
    // Upper bound on projected pixel width, also for grazing/oblique views.
    return sqrt(dot(dx,dx)+dot(dy,dy));
}
float2 terrainRotate(float2 p){
    return float2(.8*p.x-.6*p.y,.6*p.x+.8*p.y);
}
float terrainFbm(float2 p,float footprint){
    float2 q=terrainRotate(p)*.48+float2(19.4,-32.7);
    float width=footprint*.48;
    float amplitude=.55;
    float result=0;
    [unroll] for(int octave=0;octave<5;++octave){
        float weight=terrainBandwidth(width);
        [branch] if(weight>0.0)result+=amplitude*weight*terrainNoise(q).x;
        q=terrainRotate(q)*2.03+float2(37.1,11.7);
        width*=2.03;
        amplitude*=.5;
    }
    // Keep amplitudes fixed: distant terrain converges to the base colour,
    // rather than amplifying the remaining low-frequency octaves.
    return result;
}
float terrainMeadow(float2 p,float2 dpdx,float2 dpdy,float distanceToEye){
    // A small distance-based floor complements the actual pixel derivatives.
    float footprint=max(terrainFootprint(dpdx,dpdy),distanceToEye*.0015);
    const float warpFrequency=.24;
    const float warpAmplitude=1.65;
    float warpWeight=terrainBandwidth(footprint*warpFrequency);
    [branch] if(warpWeight>0.0){
        float3 wx=terrainNoise(p*warpFrequency+float2(13.7,-27.4));
        float3 wz=terrainNoise(p*warpFrequency+float2(-61.3,47.2));
        float strength=warpAmplitude*warpWeight;
        p+=strength*float2(wx.x,wz.x);
        // Chain rule: use the local warped footprint, without taking screen
        // derivatives in a divergent material branch. Never sharpen due to warp.
        float2 wxGrad=wx.yz*(strength*warpFrequency);
        float2 wzGrad=wz.yz*(strength*warpFrequency);
        float2 warpedDx=dpdx+float2(dot(wxGrad,dpdx),dot(wzGrad,dpdx));
        float2 warpedDy=dpdy+float2(dot(wxGrad,dpdy),dot(wzGrad,dpdy));
        footprint=max(footprint,terrainFootprint(warpedDx,warpedDy));
    }
    return terrainFbm(p,footprint);
}
// Jittered points on the celestial dome. Keep the core at least pixel-sized
// and soften its edge as the camera moves across the sky.
float3 starLayer(float2 uv,float footprint,float density,float seconds){
    float2 cellPos=uv*density;
    uint h=terrainHash(int2(floor(cellPos)));
    float2 center=.14+.72*float2(h&255u,(h>>8)&255u)/255.0;
    float2 delta=frac(cellPos)-center;
    float magnitude=float((h>>16)&1023u)/1023.0;
    float bright=pow(magnitude,6);
    float width=density*max(.00023+.00054*bright,.57*footprint);
    float d2=dot(delta,delta)/(width*width);
    float glint=exp2(-1.4*d2)+.14*bright*exp2(-.12*d2);
    float flicker=.91+.09*sin(seconds*(1.3+2*magnitude)+float(h>>24));
    float3 tint=lerp(float3(.64,.80,1),float3(1,.88,.66),float(h>>26)/63.0);
    return tint*glint*flicker*(.025+1.14*bright);
}
float3 nightSky(float3 sky,float3 ray,float3 viewPlane,float3 forward,float night){
    float angle=6.2831853*houseOrigin.w;
    float sn=sin(angle),cs=cos(angle);
    float2 rotated=float2(cs*ray.x-sn*ray.z,sn*ray.x+cs*ray.z);
    float2 uv=rotated/(1+max(ray.y,0));
    float pixel=max(length(ddx(uv)),length(ddy(uv)));
    float horizon=smoothstep(.005,.19,ray.y);
    float3 stars=starLayer(uv,pixel,74,viewer.w)+.52*starLayer(uv+3.7,pixel,137,viewer.w);
    // A faint, broken band of distant starlight.
    float dust=terrainNoise(uv*9).x+.45*terrainNoise(uv*31).x+.2*terrainNoise(uv*83).x;
    float band=dot(float3(rotated.x,ray.y,rotated.y),normalize(float3(.74,.46,-.61)))+.075*dust;
    float mist=exp(-32*band*band)*saturate(.56+dust);
    sky+=night*horizon*(stars*(.72+mist)+float3(.064,.074,.13)*mist);

    // Rise in the east at 18:00, pass above the northern horizon at midnight.
    float3 moon=float3(-sn,.766*cs,-.6428*cs);
    float distanceToMoon=length(ray-moon);
    float visibility=night*smoothstep(-.03,.06,moon.y)*smoothstep(-.005,.02,ray.y);
    float3 glow=float3(.44,.64,1);
    sky+=visibility*glow*(.27*exp(-21*distanceToMoon)+.095*exp(-4*distanceToMoon));
    float3 offset=viewPlane*max(.01,dot(forward,moon))-moon;
    float radius=length(offset)/.029;
    float aa=max(.001,.55*fwidth(radius));
    float mask=1-smoothstep(1-aa,1+aa,radius);
    [branch] if(mask>0){
        float3 east=normalize(cross(float3(0,1,0),moon));
        float2 q=float2(dot(offset,east),dot(offset,cross(moon,east)))/.029;
        float seas=terrainNoise(q*2.6+1.2).x+.34*terrainNoise(q*7).x+.14*terrainNoise(q*16).x;
        float albedo=.98-.22*smoothstep(.03,.39,seas)-.13*pow(saturate(radius),4);
        float3 moonColor=lerp(float3(1,.78,.54),float3(.91,.96,1),smoothstep(0,.32,moon.y));
        sky=lerp(sky,moonColor*albedo,mask*visibility);
    }
    return sky;
}
float3 skyRadiance(float3 viewPlane,float3 cameraForward,float3 sun){
    float3 ray=normalize(viewPlane);
    float day=smoothstep(-.16,.16,sun.y);
    float dusk=smoothstep(-.20,-.025,sun.y)*(1-smoothstep(.0,.38,sun.y));
    float altitude=saturate(ray.y);
    float3 zenith=lerp(float3(.024,.042,.109),float3(.18,.49,.83),day);
    float3 horizon=lerp(float3(.10,.15,.245),float3(.82,.91,.995),day);
    float facing=saturate(dot(ray,sun));
    horizon=lerp(horizon,float3(1,.51,.23),dusk*(.32+.68*facing));
    float3 sky=lerp(horizon,zenith,1-exp(-2.65*altitude));

    // Chord distance is stable even near the centre of the solar disc.
    float r=length(ray-sun);
    // Project the small disc onto the view plane so wide angles do not
    // stretch it at the edges. Keep atmospheric scattering in angular space.
    float z=dot(cameraForward,sun);
    float radius=length(viewPlane*max(.01,z)-sun);
    float edge=max(.0002,.55*fwidth(radius));
    float disc=1-smoothstep(.011-edge,.011+edge,radius);
    float3 tint=lerp(float3(1,.54,.20),float3(1,.985,.92),smoothstep(.0,.35,sun.y));
    float scatter=.36*exp(-3.8*r)+.55*exp(-19*r)+.64*exp(-76*r);
    float visible=smoothstep(-.07,.015,sun.y);
    sky=lerp(sky,tint,visible*(1-exp(-1.45*scatter)));
    float3 core=lerp(float3(1,.81,.44),float3(1,1,.995),smoothstep(.0,.22,sun.y));
    float night=1-smoothstep(-.26,-.02,sun.y);
    sky=lerp(sky,core,disc*visible*smoothstep(-.003,.003,ray.y));
    [branch] if(night>0)sky=nightSky(sky,ray,viewPlane,cameraForward,night);
    return sky;
}
)HLSL"
#include "pelican_tv.inc"
#include "friendship_tv.inc"
#include "umbrella_tv.inc"
R"HLSL(
float4 PSMain(VSOutput i):SV_Target0 {
    // Derivatives must be evaluated before any material-dependent branch or
    // early return. World position stays perspective-correct; material is flat.
    float2 terrainDx=ddx_fine(i.surface.xz);
    float2 terrainDy=ddy_fine(i.surface.xz);
    [branch] if(i.material==-6)return float4(umbrellaShow(i.color.xy,i.color.z),1);
    [branch] if(i.material==-5)return float4(friendshipShow(i.color.xy,i.color.z),1);
    [branch] if(i.material==-4)return float4(pelicanShow(i.color.xy,i.color.z),1);
    if(i.material==-3)return float4(skyRadiance(i.surface,i.normal,sunDirection.xyz),1);
    [branch] if(i.material==-10){
        float depth=max(0,i.color.x);
        float2 flow=i.color.yz;
        float speed=length(flow);
        float time=viewer.w;
        float2 p=i.surface.xz;
        float range=length(viewer.xyz-i.surface);
        float footprint=max(length(terrainDx),length(terrainDy));
        // Two overlapping phases advect ripples without stretching at bends.
        float a=frac(time*.29),b=frac(a+.5);
        float2 u=p-flow*a*3.45,v=p-flow*b*3.45;
        float3 current=lerp(terrainNoise(u*2.6),terrainNoise(v*2.6),abs(2*a-1));
        float3 swell=terrainNoise(p*1.14+time*float2(.21,-.37));
        float3 small=terrainNoise(p*8.3+time*float2(-.7,.49));
        float2 slope=(.05*swell.yz+.073*current.yz*(.45+speed)
                     +.033*small.yz*(1-smoothstep(.018,.11,footprint)));
        // Long, broken filaments ride the current. Cross-fading two advected
        // samples avoids discontinuities when the local flow map resets.
        float2 tangent=flow/max(.001,speed);
        float2 across=float2(tangent.y,-tangent.x);
        float detail=1-smoothstep(.035,.16,footprint);
        float froth=0;
        [branch] if(detail>0){
            float mixPhase=abs(2*a-1);
            float contrast=rsqrt(mixPhase*mixPhase+(1-mixPhase)*(1-mixPhase));
            float streak=lerp(terrainNoise(u*4.2).x,terrainNoise(v*4.2).x,mixPhase);
            float sideA=lerp(terrainNoise((u+.14*tangent)*4.2).x,terrainNoise((v+.14*tangent)*4.2).x,mixPhase);
            float sideB=lerp(terrainNoise((u-.14*tangent)*4.2).x,terrainNoise((v-.14*tangent)*4.2).x,mixPhase);
            float fine=lerp(terrainNoise(u*14).x,terrainNoise(v*14).x,mixPhase);
            float strand=((streak+sideA+sideB)*.333+.16*fine)*contrast;
            float rapid=saturate(.27+speed+(.43-depth)*.62);
            froth=detail*rapid*(.54*smoothstep(.14,.31,strand)+
                  .68*smoothstep(.32,.51,fine*contrast)*smoothstep(-.14,.23,current.x));
        }
        [branch] if(range<22){
            [loop] for(int k=0;k<12;++k){
                float4 rock=riverRocks[k];
                if(rock.w==0)continue;
                float2 d=p-rock.xy;
                if(dot(d,d)>5)continue;
                float along=dot(d,tangent);
                float width=rock.z*.85+.31*max(0,along);
                float lateral=abs(dot(d,across)+.1*current.x);
                float fringe=abs(lateral-width);
                float wake=(1-smoothstep(.015,.18,fringe))*smoothstep(-.3,.08,along)
                          *(1-smoothstep(.16,1.72,along));
                float rim=1-smoothstep(.01,.16,abs(length(d)-.86*rock.z));
                float crest=max(rim,wake)*(.68+.31*sin(17*along-7*time+current.x*4));
                crest*=smoothstep(.003,.011,rock.w);
                slope+=.17*crest*d/max(.015,length(d));
                froth+=crest*saturate(.68+small.x+.4*speed);
            }
        }
        [branch] if(range<65){
            [loop] for(int j=0;j<8;++j){
                float4 ring=ripples[j];
                float age=ring.w;
                if(age>=1.65||abs(ring.y-i.surface.y)>.6)continue;
                float2 d=p-ring.xz-flow*age*.48;
                float dist=length(d);
                float front=dist-(.06+1.8*age-.3*age*age);
                float fade=(1-smoothstep(.16,1.65,age))*smoothstep(0,.06,age);
                float band=fade*(1-smoothstep(.02,.31,abs(front+.08)));
                slope+=.24*band*sin(36*front)*d/max(.015,dist);
                float crest=1-smoothstep(.003,.048,abs(front+.044*small.x+.033*swell.x));
                froth+=fade*crest*saturate(.47+.79*current.x+.31*small.x);
            }
        }
        float3 normal=normalize(float3(slope.x,1,slope.y));
        float3 eye=normalize(viewer.xyz-i.surface);
        float3 ray=reflect(-eye,normal);
        float3 sun=normalize(sunDirection.xyz);
        float day=smoothstep(-.16,.16,sun.y);
        float facing=saturate(dot(normal,eye));
        float fresnel=.045+.87*pow(1-facing,4);
        float3 horizon=lerp(float3(.1,.15,.245),float3(.82,.91,.995),day);
        float3 sky=lerp(horizon,lerp(float3(.024,.042,.109),float3(.18,.49,.83),day),saturate(ray.y*1.45));
        float tintDepth=smoothstep(.02,.9,depth+.045*current.x+.085*swell.x);
        float3 water=lerp(float3(.18,.49,.42),float3(.028,.265,.32),tintDepth);
        float shade=fmod(sunDirection.w,2.0)>.5?1:sampleSunShadow(i.shadowPos,normal,sun);
        float sparkle=pow(saturate(dot(ray,sun)),230)*shade*smoothstep(.015,.22,sun.y);
        float3 result=lerp(water*(.13+day*(.44+.44*shade)),sky,fresnel);
        result+=sparkle*float3(1,.91,.69);
        float wash=1-smoothstep(.025,.19,depth+.064*current.x);
        float foam=saturate(froth+wash*smoothstep(.04,.37,current.x+.38*small.x)*(.3+.66*speed));
        result=lerp(result,float3(.86,.97,.95)*(.18+.82*day),foam);
        result=lerp(result,horizon,smoothstep(57,124,range));
        return float4(result,saturate(.35+.39*tintDepth+.46*fresnel+foam));
    }
    if(i.alpha<.99)return float4(i.color,i.alpha);
    if(dot(i.normal,i.normal)<0.001)return float4(i.color,1);
    float3 light=normalize(sunDirection.xyz);
    float3 normalWS=normalize(i.normal);
    float shadow=(i.material==-1 || fmod(sunDirection.w,2.0)>.5) ? 1.0 : saturate(sampleSunShadow(i.shadowPos,normalWS,light));
    float day=smoothstep(-.10,.20,light.y);
    float sunPower=smoothstep(0,.18,light.y);
    float sunDiffuse=saturate(dot(normalWS,light))*shadow*sunPower;
    float skyFill=lerp(.075,.38+.10*saturate(normalWS.y),day);
    float3 sunTint=lerp(float3(.65,.76,1),lerp(float3(1,.64,.38),float3(1,.94,.84),smoothstep(.05,.45,light.y)),day);
    float3 albedo=i.color;
    if(i.material==-2 && sunDirection.w<1.5){
        float terrainVariation=terrainMeadow(i.surface.xz,terrainDx,terrainDy,length(i.surface-viewer.xyz));
        float grass=smoothstep(.015,.12,i.color.g-i.color.r);
        // Keep creek gravel, hill tint, and vegetation distinct. Limit contrast
        // so low noise values never become nearly black grooves.
        float3 variation=lerp(float3(.10,.085,.065),float3(.23,.32,.105),grass);
        albedo=saturate(i.color+terrainVariation*variation);
    }
    [branch] if(i.material==-7 || i.material==-8 || i.material==-9){
        float2 f=i.surface.xz;
        float pixel=max(length(terrainDx),length(terrainDy));
        float patch=terrainNoise(f*.65).x;
        float grit=terrainNoise(f*9).x*(1-smoothstep(.04,.16,pixel));
        float fine=terrainNoise(f*42).x*(1-smoothstep(.01,.04,pixel));
        if(i.material==-7){
            float row=(f.x-.049*sin(f.y*1.7+f.x)+.034*patch)*12.56637;
            float ridge=-cos(row)*(1-smoothstep(.10,.29,pixel));
            albedo*=1+.23*ridge+.29*patch+.37*grit+.44*fine;
        }else{
            float lateral=i.material==-9?i.color.z:f.y-4;
            float track=abs(abs(lateral+.023*patch)-.59);
            if(i.material==-9){
                float shoulder=smoothstep(1.04,1.47,abs(lateral)+.16*patch+.055*grit);
                albedo=lerp(float3(.61,.535,.415),float3(i.color.xy,.18),shoulder);
            }
            albedo*=1-.18*(1-smoothstep(.06,.17,track))+.13*patch+.16*grit+.21*fine;
        }
    }
    float3 daylight=albedo*(skyFill+0.72*sunDiffuse)*sunTint;
    // Town::street has three lamps ten metres apart. Evaluate the nearest
    // pool and storefront only, with a smooth cutoff before the next bay.
    float3 streetPos=i.surface-townOrigin.xyz;
    float xTown=abs(streetPos.x);
    [branch] if(xTown<9.1 && streetPos.z>6 && streetPos.z<37 && streetPos.y<4.5 && streetPos.y>=0){
        float lampZ=11+10*clamp(round((streetPos.z-11)*.1),0,2);
        float3 toLamp=float3(1.6,4.42,lampZ)-streetPos;
        float pool=1-smoothstep(.6,5,length(toLamp.xz));
        pool*=saturate(toLamp.y)*(.23+.77*saturate(dot(normalWS,normalize(toLamp))));
        daylight+=albedo*float3(1,.84,.58)*pool*(1-day)*.86;
        float bay=clamp(round((streetPos.z-15)/9),0,2);
        float along=abs(streetPos.z-(15+9*bay));
        if(streetPos.x<0 || bay!=1){
            float window=(1-smoothstep(2.65,3.4,along))*(1-smoothstep(2.84,3.15,streetPos.y));
            float interior=smoothstep(3.55,4,xTown)*(1-smoothstep(8.9,9.1,xTown));
            float spill=smoothstep(.3,3.8,xTown)*(1-interior)*(1-smoothstep(3.5,4,xTown));
            float3 tint=(streetPos.x<0 && bay<2)?float3(.86,.95,1):float3(1,.79,.53);
            daylight+=albedo*tint*window*(.56*interior+.43*spill*(1-day));
        }
    }
    // Warm ceiling fixtures along the apartment galleries and in the open studios.
    [branch] if(streetPos.x>13 && streetPos.x<45 && streetPos.y>=0 && streetPos.y<8.4){
        float dz=abs(streetPos.z-24);
        bool south=streetPos.z>24;
        float blockX=south?(streetPos.x<29?21:38):22;
        float u=(streetPos.x-blockX)*(south?-1:1);
        if(abs(u)<6.36 && streetPos.y<(blockX==21?5.6:8.4)){
            float porch=smoothstep(4.5,7.4,dz)*(1-smoothstep(7.7,8,dz));
            float studio=(u>2.1 && streetPos.y<2.8)?smoothstep(7.5,8,dz)*(1-smoothstep(13,13.3,dz)):0;
            daylight+=albedo*float3(1,.86,.65)*(.46*studio+(.18+.22*(1-day))*porch);
        }
    }
    if(i.material==-11)daylight=max(daylight,albedo*float3(.48,.49,.5));
    float3 flashlightContribution=0;
    float3 p=i.surface-houseOrigin.xyz;
    // Fade the whole beam on sunlit outdoor surfaces, keeping shade and interiors lit.
    bool indoors=abs(p.x)<4.8 && abs(p.z)<4.8 && p.y>.1 && p.y<6.12;
    float beamWeight=indoors ? 1.0 : 1.0-smoothstep(.025,.24,sunDiffuse);
    [branch] if(flashlightDirection.w>.5 && i.material!=-1 && beamWeight>0){
        float3 delta=i.surface-flashlightShadowCenter.xyz;
        float z=dot(delta,flashlightShadowForward.xyz);
        float dist=max(length(delta),.001);
        float cone=z/dist;
        [branch] if(cone>.895 && z>.08 && dist<32){
            float2 xy=float2(dot(delta,flashlightShadowRight.xyz),dot(delta,flashlightShadowUp.xyz));
            float2 uv=.5+float2(.5,-.5)*xy*flashlightShadowParams.x/z;
            float facing=saturate(dot(normalWS,-delta/dist));
            // Offset the receiver in world units before perspective depth conversion.
            float bias=.003+z*(.001+.004*(1-facing));
            float depth=flashlightShadowParams.y-flashlightShadowParams.z/max(.08,z-bias);
            float visible=0;
            [unroll] for(int y=-1;y<=1;++y)
            [unroll] for(int x=-1;x<=1;++x){
                float2 tap=uv+float2(x,y)*flashlightShadowParams.w;
                visible+=depth<=flashlightShadowMap.SampleLevel(flashlightShadowSampler,tap,0)?1:0;
            }
            float spot=smoothstep(.895,.966,cone)*(.52+.48*smoothstep(.962,.998,cone));
            float power=5.6*spot*(1-smoothstep(19,32,dist))/(1+.012*dist*dist);
            float3 energy=albedo*float3(1,.96,.87)*power*(.28+.72*facing)*(visible/9);
            flashlightContribution=beamWeight*energy/(1+.8*energy);
        }
    }
    if(i.material==-1 || abs(p.x)>4.81 || p.z< -4.81 || p.z>6.56 || p.y>6.12)
    {
        float haze=i.material==-1?0:smoothstep(57,124,length(i.surface-viewer.xyz));
        float3 mist=lerp(float3(.10,.15,.245),float3(.82,.91,.995),smoothstep(-.16,.16,light.y));
        return float4(lerp(saturate(daylight+flashlightContribution),mist,haze),1);
    }

    float3 n=normalize(i.normal);
    float diffuse=saturate(dot(n,light))*shadow*sunPower;
    float3 viewRay=i.surface-viewer.xyz;
    float rayLength=max(length(viewRay),.001);
    viewRay/=rayLength;
    float illumination=0, haze=0;
    [loop] for(int k=0;k<11;k++){
        float3 l=lamps[k].xyz;
        float3 d=l-p;
        float d2=dot(d,d);
        float visibility=roomLight(p,l);
        if(visibility==0)continue;
        if(d2>=16)continue;
        visibility*=lampOcclusion(p+n*.035,l,k);
        float cosine=saturate(dot(n,d)*rsqrt(max(d2,.001)));
        float falloff=saturate(1-d2/16);
        illumination+=visibility*lamps[k].w*(.18+.82*cosine)*falloff*falloff/(1+.58*d2);
        // A small halo around the shade, clipped to the visible part of the view ray.
        float3 offset=d-viewRay*clamp(dot(d,viewRay),-rayLength,0);
        haze+=visibility*.23*exp2(-12*dot(offset,offset));
    }
    float3 warm=float3(1,.68,.34);
    float3 base=p.z>4.78 ? daylight : albedo*(lerp(.09,.38,day)+.19*diffuse);
    float3 lit=base+illumination*warm*(albedo+.055);
    if(i.material==1)lit=float3(1,.91,.58);
    return float4(saturate(lit+warm*haze+flashlightContribution),1);
}
)HLSL";

class GpuRenderer {
    SDL_Window* window=nullptr;
    SDL_GPUDevice* device=nullptr;
    SDL_GPUBuffer* vertices=nullptr;
    SDL_GPUBuffer* uiBuffer=nullptr;
    SDL_GPUTransferBuffer* uiTransfer=nullptr;
    SDL_GPUBuffer* pictureBuffer=nullptr;
    SDL_GPUTransferBuffer* pictureTransfer=nullptr;
    Uint32 pictureVertexCount=0;
    static constexpr Uint32 pictureCapacity=(192u*192u*6u+6u)*sizeof(Vertex);
    SDL_GPUBuffer* bulletHoleBuffer=nullptr;
    SDL_GPUTransferBuffer* bulletHoleTransfer=nullptr;
    Uint32 bulletHoleVertexCount=0;
    static constexpr Uint32 bulletHoleCapacity=64u*192u*sizeof(Vertex);
    SDL_GPUGraphicsPipeline* uiPipeline=nullptr;
    Uint32 skyStart=0;
    SDL_GPUGraphicsPipeline* glassPipeline=nullptr;
    static constexpr Uint32 uiCapacity=120000*sizeof(Vertex);
    SDL_GPUTexture* depth=nullptr;
    SDL_GPUTexture* shadowMapTexture=nullptr;
    SDL_GPUTexture* flashlightShadowMapTexture=nullptr;
    SDL_GPUSampler* shadowSamplerObject=nullptr;
    SDL_GPUGraphicsPipeline* shadowPipeline=nullptr;
    SDL_GPUGraphicsPipeline* solid=nullptr;
    SDL_GPUGraphicsPipeline* lines=nullptr;
    Uint32 depthWidth=0,depthHeight=0;
    bool claimed=false;
    SDL_GPUTextureFormat depthFormat=SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
    SDL_GPUShader* compile(SDL_SharedObject* dll,bool vertex,const char* customEntry=nullptr,bool shadowFragment=false){
        auto compiler=reinterpret_cast<decltype(&D3DCompile)>(SDL_LoadFunction(dll,"D3DCompile"));
        if(!compiler){SDL_Log("D3DCompile not found: %s",SDL_GetError());return nullptr;}
        ID3DBlob *bytecode=nullptr,*errors=nullptr;
        const char* entry=customEntry?customEntry:(vertex?"VSMain":"PSMain");
        HRESULT hr=compiler(shaderSource,std::strlen(shaderSource),"scene.hlsl",nullptr,nullptr,
            entry,vertex?"vs_5_1":"ps_5_1",
            D3DCOMPILE_ENABLE_STRICTNESS|D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&bytecode,&errors);
        if(errors){
            SDL_Log("HLSL: %.*s",int(errors->GetBufferSize()),static_cast<const char*>(errors->GetBufferPointer()));
            errors->Release();
        }
        if(FAILED(hr)||!bytecode){
            SDL_Log("HLSL compilation failed: 0x%08lx",static_cast<unsigned long>(hr));
            if(bytecode)bytecode->Release();
            return nullptr;
        }
        SDL_GPUShaderCreateInfo info{};
        info.code=static_cast<const Uint8*>(bytecode->GetBufferPointer());
        info.code_size=bytecode->GetBufferSize();
        info.entrypoint=entry;
        info.format=SDL_GPU_SHADERFORMAT_DXBC;
        info.stage=vertex?SDL_GPU_SHADERSTAGE_VERTEX:SDL_GPU_SHADERSTAGE_FRAGMENT;
        info.num_uniform_buffers=vertex?2:(shadowFragment?0:1);
        info.num_samplers=(!vertex&&!shadowFragment)?2:0;
        SDL_GPUShader* shader=SDL_CreateGPUShader(device,&info);
        bytecode->Release();
        return shader;
    }
    SDL_GPUGraphicsPipeline* makeShadowPipeline(SDL_GPUShader* vs,SDL_GPUShader* ps){
        SDL_GPUVertexBufferDescription desc{};
        desc.slot=0;desc.pitch=sizeof(Vertex);desc.input_rate=SDL_GPU_VERTEXINPUTRATE_VERTEX;
        SDL_GPUVertexAttribute attributes[4]{};
        for(Uint32 i=0;i<3;++i){attributes[i].location=i;attributes[i].buffer_slot=0;attributes[i].format=SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;}
        attributes[0].offset=offsetof(Vertex,pos);attributes[1].offset=offsetof(Vertex,normal);attributes[2].offset=offsetof(Vertex,color);
        attributes[3].location=3;attributes[3].buffer_slot=0;attributes[3].format=SDL_GPU_VERTEXELEMENTFORMAT_FLOAT;attributes[3].offset=offsetof(Vertex,part);
        SDL_GPUGraphicsPipelineCreateInfo p{};
        p.vertex_shader=vs;p.fragment_shader=ps;
        p.vertex_input_state.vertex_buffer_descriptions=&desc;p.vertex_input_state.num_vertex_buffers=1;
        p.vertex_input_state.vertex_attributes=attributes;p.vertex_input_state.num_vertex_attributes=4;
        p.primitive_type=SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        p.rasterizer_state.fill_mode=SDL_GPU_FILLMODE_FILL;p.rasterizer_state.cull_mode=SDL_GPU_CULLMODE_NONE;
        p.rasterizer_state.front_face=SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;p.rasterizer_state.enable_depth_clip=true;
        p.multisample_state.sample_count=SDL_GPU_SAMPLECOUNT_1;
        p.depth_stencil_state.compare_op=SDL_GPU_COMPAREOP_LESS;
        p.depth_stencil_state.enable_depth_test=true;p.depth_stencil_state.enable_depth_write=true;
        p.target_info.num_color_targets=0;p.target_info.has_depth_stencil_target=true;p.target_info.depth_stencil_format=depthFormat;
        return SDL_CreateGPUGraphicsPipeline(device,&p);
    }
    SDL_GPUGraphicsPipeline* makePipeline(SDL_GPUShader* vs,SDL_GPUShader* ps,bool wire,bool overlay=false,bool transparent=false){
        SDL_GPUVertexBufferDescription desc{};
        desc.slot=0;desc.pitch=sizeof(Vertex);desc.input_rate=SDL_GPU_VERTEXINPUTRATE_VERTEX;
        SDL_GPUVertexAttribute attributes[4]{};
        for(Uint32 i=0;i<3;++i){
            attributes[i].location=i;attributes[i].buffer_slot=0;
            attributes[i].format=SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
        }
        attributes[0].offset=offsetof(Vertex,pos);
        attributes[1].offset=offsetof(Vertex,normal);
        attributes[2].offset=offsetof(Vertex,color);
        attributes[3].location=3;attributes[3].buffer_slot=0;
        attributes[3].format=SDL_GPU_VERTEXELEMENTFORMAT_FLOAT;
        attributes[3].offset=offsetof(Vertex,part);
        SDL_GPUColorTargetDescription target{};
        target.format=SDL_GetGPUSwapchainTextureFormat(device,window);
        if(transparent){
            target.blend_state.enable_blend=true;
            target.blend_state.src_color_blendfactor=SDL_GPU_BLENDFACTOR_SRC_ALPHA;
            target.blend_state.dst_color_blendfactor=SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
            target.blend_state.color_blend_op=SDL_GPU_BLENDOP_ADD;
            target.blend_state.src_alpha_blendfactor=SDL_GPU_BLENDFACTOR_ONE;
            target.blend_state.dst_alpha_blendfactor=SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
            target.blend_state.alpha_blend_op=SDL_GPU_BLENDOP_ADD;
        }
        SDL_GPUGraphicsPipelineCreateInfo p{};
        p.vertex_shader=vs;p.fragment_shader=ps;
        p.vertex_input_state.vertex_buffer_descriptions=&desc;
        p.vertex_input_state.num_vertex_buffers=1;
        p.vertex_input_state.vertex_attributes=attributes;
        p.vertex_input_state.num_vertex_attributes=4;
        p.primitive_type=SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        p.rasterizer_state.fill_mode=wire?SDL_GPU_FILLMODE_LINE:SDL_GPU_FILLMODE_FILL;
        p.rasterizer_state.cull_mode=SDL_GPU_CULLMODE_NONE;
        p.rasterizer_state.front_face=SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;
        p.rasterizer_state.enable_depth_clip=true;
        p.multisample_state.sample_count=SDL_GPU_SAMPLECOUNT_1;
        p.depth_stencil_state.compare_op=SDL_GPU_COMPAREOP_LESS;
        p.depth_stencil_state.enable_depth_test=!overlay;
        p.depth_stencil_state.enable_depth_write=!overlay&&!transparent;
        p.target_info.color_target_descriptions=&target;
        p.target_info.num_color_targets=1;
        p.target_info.has_depth_stencil_target=true;
        p.target_info.depth_stencil_format=depthFormat;
        return SDL_CreateGPUGraphicsPipeline(device,&p);
    }
    bool resizeDepth(Uint32 w,Uint32 h){
        if(depth&&w==depthWidth&&h==depthHeight)return true;
        SDL_GPUTextureCreateInfo info{};
        info.type=SDL_GPU_TEXTURETYPE_2D;info.format=depthFormat;
        info.usage=SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
        info.width=w;info.height=h;info.layer_count_or_depth=1;
        info.num_levels=1;info.sample_count=SDL_GPU_SAMPLECOUNT_1;
        auto* next=SDL_CreateGPUTexture(device,&info);
        if(!next)return false;
        if(depth)SDL_ReleaseGPUTexture(device,depth);
        depth=next;depthWidth=w;depthHeight=h;return true;
    }
#include "terrain_stream.inc"
    bool sunShadows=true, grassTexture=true;
    GpuRenderer()=default;
    GpuRenderer(const GpuRenderer&)=delete;
    GpuRenderer& operator=(const GpuRenderer&)=delete;
    ~GpuRenderer(){shutdown();}
    void shutdown(){
        if(!device)return;
        SDL_WaitForGPUIdle(device);
        if(depth)SDL_ReleaseGPUTexture(device,depth);
        if(shadowMapTexture)SDL_ReleaseGPUTexture(device,shadowMapTexture);
        if(flashlightShadowMapTexture)SDL_ReleaseGPUTexture(device,flashlightShadowMapTexture);
        if(shadowSamplerObject)SDL_ReleaseGPUSampler(device,shadowSamplerObject);
        if(shadowPipeline)SDL_ReleaseGPUGraphicsPipeline(device,shadowPipeline);
        for(auto& entry:tiles)if(entry.second.buffer)SDL_ReleaseGPUBuffer(device,entry.second.buffer);
        tiles.clear();
        if(vertices)SDL_ReleaseGPUBuffer(device,vertices);
        if(uiBuffer)SDL_ReleaseGPUBuffer(device,uiBuffer);
        if(uiTransfer)SDL_ReleaseGPUTransferBuffer(device,uiTransfer);
        if(pictureBuffer)SDL_ReleaseGPUBuffer(device,pictureBuffer);
        if(pictureTransfer)SDL_ReleaseGPUTransferBuffer(device,pictureTransfer);
        if(bulletHoleBuffer)SDL_ReleaseGPUBuffer(device,bulletHoleBuffer);
        if(bulletHoleTransfer)SDL_ReleaseGPUTransferBuffer(device,bulletHoleTransfer);
        if(uiPipeline)SDL_ReleaseGPUGraphicsPipeline(device,uiPipeline);
        if(glassPipeline)SDL_ReleaseGPUGraphicsPipeline(device,glassPipeline);
        if(solid)SDL_ReleaseGPUGraphicsPipeline(device,solid);
        if(lines)SDL_ReleaseGPUGraphicsPipeline(device,lines);
        if(claimed)SDL_ReleaseWindowFromGPUDevice(device,window);
        SDL_DestroyGPUDevice(device);device=nullptr;
    }
    bool init(SDL_Window* w,const std::vector<Vertex>& mesh){
        window=w;
        device=SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_DXBC,false,"direct3d12");
        if(!device)return false;
        if(!SDL_ClaimWindowForGPUDevice(device,w))return false;
        claimed=true;
        SDL_Log("SDL_GPU backend: %s",SDL_GetGPUDeviceDriver(device));
        SDL_SetWindowTitle(w,"3dGameTest | SDL_GPU / D3D12 | B inventory / H house / E interact / F2 fly");
        SDL_GPUTextureUsageFlags shadowUsage=SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET|SDL_GPU_TEXTUREUSAGE_SAMPLER;
        if(!SDL_GPUTextureSupportsFormat(device,depthFormat,SDL_GPU_TEXTURETYPE_2D,shadowUsage))depthFormat=SDL_GPU_TEXTUREFORMAT_D16_UNORM;
        if(!SDL_GPUTextureSupportsFormat(device,depthFormat,SDL_GPU_TEXTURETYPE_2D,shadowUsage))return false;
        SDL_GPUTextureCreateInfo sm{};sm.type=SDL_GPU_TEXTURETYPE_2D;sm.format=depthFormat;sm.usage=shadowUsage;
        sm.width=2048;sm.height=2048;sm.layer_count_or_depth=1;sm.num_levels=1;sm.sample_count=SDL_GPU_SAMPLECOUNT_1;
        shadowMapTexture=SDL_CreateGPUTexture(device,&sm);if(!shadowMapTexture){SDL_Log("Shadow map texture creation failed: %s",SDL_GetError());return false;}
        sm.width=1024;sm.height=1024;
        flashlightShadowMapTexture=SDL_CreateGPUTexture(device,&sm);if(!flashlightShadowMapTexture){SDL_Log("Flashlight shadow map creation failed: %s",SDL_GetError());return false;}
        SDL_GPUSamplerCreateInfo si{};si.min_filter=SDL_GPU_FILTER_NEAREST;si.mag_filter=SDL_GPU_FILTER_NEAREST;
        si.mipmap_mode=SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;si.address_mode_u=SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
        si.address_mode_v=SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;si.address_mode_w=SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
        shadowSamplerObject=SDL_CreateGPUSampler(device,&si);if(!shadowSamplerObject){SDL_Log("Shadow sampler creation failed: %s",SDL_GetError());return false;}
        auto* dll=SDL_LoadObject("d3dcompiler_47.dll");
        if(!dll)return false;
        auto* vs=compile(dll,true);
        auto* ps=compile(dll,false);
        auto* shadowPs=compile(dll,false,"ShadowPSMain",true);
        SDL_UnloadObject(dll);
        if(vs&&ps&&shadowPs){
            shadowPipeline=makeShadowPipeline(vs,shadowPs);
            solid=makePipeline(vs,ps,false);
            if(solid)lines=makePipeline(vs,ps,true);
            uiPipeline=makePipeline(vs,ps,false,true,true);
            glassPipeline=makePipeline(vs,ps,false,false,true);
        }
        if(vs)SDL_ReleaseGPUShader(device,vs);
        if(ps)SDL_ReleaseGPUShader(device,ps);
        if(shadowPs)SDL_ReleaseGPUShader(device,shadowPs);
        if(!shadowPipeline||!solid||!uiPipeline||!glassPipeline)return false;
        SDL_GPUBufferCreateInfo ub{};ub.usage=SDL_GPU_BUFFERUSAGE_VERTEX;ub.size=uiCapacity;
        uiBuffer=SDL_CreateGPUBuffer(device,&ub);
        SDL_GPUTransferBufferCreateInfo ut{};ut.usage=SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;ut.size=uiCapacity;
        uiTransfer=SDL_CreateGPUTransferBuffer(device,&ut);
        if(!uiBuffer||!uiTransfer)return false;
        SDL_GPUBufferCreateInfo pb{};pb.usage=SDL_GPU_BUFFERUSAGE_VERTEX;pb.size=pictureCapacity;
        pictureBuffer=SDL_CreateGPUBuffer(device,&pb);
        SDL_GPUTransferBufferCreateInfo pt{};pt.usage=SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;pt.size=pictureCapacity;
        pictureTransfer=SDL_CreateGPUTransferBuffer(device,&pt);
        if(!pictureBuffer||!pictureTransfer)return false;
        SDL_GPUBufferCreateInfo bhb{};bhb.usage=SDL_GPU_BUFFERUSAGE_VERTEX;bhb.size=bulletHoleCapacity;
        bulletHoleBuffer=SDL_CreateGPUBuffer(device,&bhb);
        SDL_GPUTransferBufferCreateInfo bht{};bht.usage=SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;bht.size=bulletHoleCapacity;
        bulletHoleTransfer=SDL_CreateGPUTransferBuffer(device,&bht);
        if(!bulletHoleBuffer||!bulletHoleTransfer)return false;
        if(!lines)SDL_Log("Wireframe unavailable; F1 will use solid rendering.");
        constexpr Vertex skyTriangle[]={{{-1,-1,0},{},{},-8},{{3,-1,0},{},{},-8},{{-1,3,0},{},{},-8}};
        skyStart=Uint32(mesh.size());
        Uint32 meshBytes=Uint32(mesh.size()*sizeof(Vertex));
        Uint32 bytes=meshBytes+sizeof(skyTriangle);
        SDL_GPUBufferCreateInfo b{};b.usage=SDL_GPU_BUFFERUSAGE_VERTEX;b.size=bytes;
        vertices=SDL_CreateGPUBuffer(device,&b);
        if(!vertices)return false;
        SDL_GPUTransferBufferCreateInfo t{};t.usage=SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;t.size=bytes;
        auto* transfer=SDL_CreateGPUTransferBuffer(device,&t);
        if(!transfer)return false;
        void* data=SDL_MapGPUTransferBuffer(device,transfer,false);
        if(!data){SDL_ReleaseGPUTransferBuffer(device,transfer);return false;}
        std::memcpy(data,mesh.data(),meshBytes);
        std::memcpy(static_cast<Uint8*>(data)+meshBytes,skyTriangle,sizeof(skyTriangle));
        SDL_UnmapGPUTransferBuffer(device,transfer);
        auto* cmd=SDL_AcquireGPUCommandBuffer(device);
        if(!cmd){SDL_ReleaseGPUTransferBuffer(device,transfer);return false;}
        auto* copy=SDL_BeginGPUCopyPass(cmd);
        SDL_GPUTransferBufferLocation src{};src.transfer_buffer=transfer;
        SDL_GPUBufferRegion dst{};dst.buffer=vertices;dst.size=bytes;
        SDL_UploadToGPUBuffer(copy,&src,&dst,false);
        SDL_EndGPUCopyPass(copy);
        bool ok=SDL_SubmitGPUCommandBuffer(cmd);
        SDL_ReleaseGPUTransferBuffer(device,transfer);
        SDL_Log("Static GPU mesh: %u vertices, %u bytes (one upload)",Uint32(mesh.size()),bytes);
        return ok;
    }
    bool uploadPicture(const std::vector<Vertex>& mesh){
        if(mesh.empty()){pictureVertexCount=0;return true;}
        Uint32 bytes=Uint32(mesh.size()*sizeof(Vertex));
        if(bytes>pictureCapacity){SDL_Log("Picture image mesh too large: %u bytes",bytes);return false;}
        void* mapped=SDL_MapGPUTransferBuffer(device,pictureTransfer,true);
        if(!mapped)return false;
        std::memcpy(mapped,mesh.data(),bytes);
        SDL_UnmapGPUTransferBuffer(device,pictureTransfer);
        auto* cmd=SDL_AcquireGPUCommandBuffer(device);
        if(!cmd)return false;
        auto* copy=SDL_BeginGPUCopyPass(cmd);
        if(!copy){SDL_CancelGPUCommandBuffer(cmd);return false;}
        SDL_GPUTransferBufferLocation src{};src.transfer_buffer=pictureTransfer;
        SDL_GPUBufferRegion dst{};dst.buffer=pictureBuffer;dst.size=bytes;
        SDL_UploadToGPUBuffer(copy,&src,&dst,true);
        SDL_EndGPUCopyPass(copy);
        if(!SDL_SubmitGPUCommandBuffer(cmd))return false;
        pictureVertexCount=Uint32(mesh.size());
        SDL_Log("Picture image uploaded: %u vertices",pictureVertexCount);
        return true;
    }

    bool uploadBulletHoles(const std::vector<Vertex>& mesh){
        if(mesh.empty()){bulletHoleVertexCount=0;return true;}
        Uint32 bytes=Uint32(mesh.size()*sizeof(Vertex));
        if(bytes>bulletHoleCapacity){SDL_Log("Bullet-hole mesh exceeds GPU buffer capacity.");return false;}
        void* mapped=SDL_MapGPUTransferBuffer(device,bulletHoleTransfer,true);
        if(!mapped)return false;
        std::memcpy(mapped,mesh.data(),bytes);
        SDL_UnmapGPUTransferBuffer(device,bulletHoleTransfer);
        auto* cmd=SDL_AcquireGPUCommandBuffer(device);
        if(!cmd)return false;
        auto* copy=SDL_BeginGPUCopyPass(cmd);
        if(!copy){SDL_CancelGPUCommandBuffer(cmd);return false;}
        SDL_GPUTransferBufferLocation src{};src.transfer_buffer=bulletHoleTransfer;
        SDL_GPUBufferRegion dst{};dst.buffer=bulletHoleBuffer;dst.size=bytes;
        SDL_UploadToGPUBuffer(copy,&src,&dst,true);
        SDL_EndGPUCopyPass(copy);
        if(!SDL_SubmitGPUCommandBuffer(cmd))return false;
        bulletHoleVertexCount=Uint32(mesh.size());
        return true;
    }
    struct Frame {
        V pos;
        float yaw,pitch,playerGait;
        bool seated,wire;
        const Livestock& animals;
        const Combat::View& weapon;
        bool showSword,showRifle,showFlashlight,beamOn,showBow;
        float tvTime;
        int episode;
        float elapsed,dayPhase;
        const GrassContact* contacts;
    };

    bool render(const Scene& scene,const Frame& frame,const std::vector<Vertex>& ui){
        const V pos=frame.pos;
        const float yaw=frame.yaw,pitch=frame.pitch,playerGait=frame.playerGait;
        const auto& sheep=frame.animals.sheep();
        const auto& cow=frame.animals.cow();
        const auto& weapon=frame.weapon;
        const Uint32 playerShadowCount=frame.seated ? 0 : scene.playerShadowCount;
        const Uint32 swordCount=frame.showSword ? scene.swordCount : 0;
        const Uint32 rifleCount=frame.showRifle ? scene.rifleCount : 0;
        const Uint32 flashCount=rifleCount && weapon.shotEffect>.098f ? scene.flashCount : 0;
        const Uint32 flashlightCount=frame.showFlashlight ? scene.flashlightCount : 0;
        const float swingPhase=weapon.swingTime/weapon.swingDuration;
        const float kick=std::pow(weapon.shotEffect/.14f,2.f)*(1.f-.43f*weapon.aimZoom);
        const float reloadPose=weapon.reloadTime>0 ? 1.f-weapon.reloadTime/MagazineEffects::duration : 0.f;

        auto* cmd=SDL_AcquireGPUCommandBuffer(device);
        if(!cmd)return false;
        SDL_GPUTexture* back=nullptr;Uint32 w=0,h=0;
        if(!SDL_WaitAndAcquireGPUSwapchainTexture(cmd,window,&back,&w,&h)){
            SDL_CancelGPUCommandBuffer(cmd);return false;
        }
        if(!back)return SDL_SubmitGPUCommandBuffer(cmd);
        if(!resizeDepth(w,h)){SDL_SubmitGPUCommandBuffer(cmd);return false;}
        Uint32 uiBytes=Uint32(ui.size()*sizeof(Vertex));
        if(uiBytes>uiCapacity){SDL_SubmitGPUCommandBuffer(cmd);return false;}
        if(uiBytes){
            void* mapped=SDL_MapGPUTransferBuffer(device,uiTransfer,true);
            if(!mapped){SDL_SubmitGPUCommandBuffer(cmd);return false;}
            std::memcpy(mapped,ui.data(),uiBytes);SDL_UnmapGPUTransferBuffer(device,uiTransfer);
            auto* copy=SDL_BeginGPUCopyPass(cmd);
            SDL_GPUTransferBufferLocation src{};src.transfer_buffer=uiTransfer;
            SDL_GPUBufferRegion dst{};dst.buffer=uiBuffer;dst.size=uiBytes;
            SDL_UploadToGPUBuffer(copy,&src,&dst,true);SDL_EndGPUCopyPass(copy);
        }
        float a=yaw*pi/180.f,b=pitch*pi/180.f;
        float sy=std::sin(a),cy=std::cos(a),sp=std::sin(b),cp=std::cos(b);
        constexpr float n=.1f,f=150.f;
        float scale=1/std::tan((60.f-21.f*weapon.aimZoom)*pi/360.f);
        static_assert(FishSchool::capacity==48);
        constexpr int cameraFloats=52+grassContactCount*4+120+32+8*FishSchool::capacity+160+8*Combat::arrowLimit+4*Furniture::capacity+16;
        float camera[cameraFloats]={pos.x,pos.y,pos.z,float(frame.episode),cy,0,sy,0,
            -sy*sp,cp,cy*sp,0,sy*cp,sp,-cy*cp,0,
            scale*float(h)/float(w),scale,f/(f-n),-n*f/(f-n),sheep.x,sheep.z,sheep.yaw,1,0,0,0,sheep.gait,swingPhase,float(weapon.attackType),doorAngle,frame.tvTime,0,0,0,0,kick,reloadPose,flashCount?1.f:0.f,frame.elapsed};
        camera[40]=pos.x;camera[41]=pos.z;camera[42]=yaw*pi/180.f;camera[43]=pos.y-1.65f;
        camera[44]=playerGait;
        static_assert(Monsters::count==10);
        scene.monsters.pack(camera+52+grassContactCount*4);
        camera[48]=cow.x;camera[49]=cow.z;camera[50]=cow.yaw;camera[51]=cow.gait;
        static_assert(grassContactCount==8,"HLSL and camera contact counts must match");
        for(int i=0;i<grassContactCount;++i){
            camera[52+i*4]=frame.contacts[i].x;
            camera[53+i*4]=frame.contacts[i].z;
            camera[54+i*4]=frame.contacts[i].y;
            camera[55+i*4]=frame.contacts[i].strength;
        }
        float* spray=camera+52+grassContactCount*4+120;
        for(int i=0;i<8;++i){
            const auto& ring=scene.waterFX.rings[i];
            spray[4*i]=ring.p.x;spray[4*i+1]=ring.p.y;spray[4*i+2]=ring.p.z;spray[4*i+3]=ring.age;
        }
        float* koi=spray+32;
        for(Uint32 i=0;i<scene.school.count;++i){
            const auto& fish=scene.school.fish[i];
            float* dst=koi+8*i;
            dst[0]=fish.position.x;dst[1]=fish.position.y;dst[2]=fish.position.z;
            dst[3]=fish.heading;dst[4]=fish.scale;dst[5]=fish.tail;dst[6]=fish.pattern;
        }
        static_assert(Combat::arrowLimit==24);
        static_assert(Furniture::capacity==16);
        scene.furniture.pack(camera+cameraFloats-16-4*Furniture::capacity);
        scene.train.pack(camera+cameraFloats-16);
        camera[32]=weapon.draw;
        float* axes=koi+8*FishSchool::capacity;
        Uint32 flyingCount=0;
        for(const auto& arrow:weapon.arrows){
            const V p=arrow.tip,v=arrow.velocity;
            if(!arrow.stuck && arrow.age<.09f && std::hypot(p.x-pos.x,p.y-pos.y,p.z-pos.z)<.85f)continue;
            float* dst=axes+160+8*flyingCount++;
            dst[0]=p.x;dst[1]=p.y;dst[2]=p.z;
            dst[4]=v.x;dst[5]=v.y;dst[6]=v.z;
        }
        auto gun=MagazineEffects::gun(reloadPose,kick);
        auto mag=MagazineEffects::held(reloadPose,kick);
        V aimOffset{-.18f*weapon.aimZoom,.045f*weapon.aimZoom,.11f*weapon.aimZoom};
        gun.origin=plus(gun.origin,aimOffset);
        mag.origin=plus(mag.origin,aimOffset);
        gun.pack(axes);mag.pack(axes+16);
        for(size_t i=0;i<scene.magazines.drops.size();++i)
            scene.magazines.drops[i].pose.pack(axes+32+i*16);
        // Build a directional-light view centred on the playable outdoor area.
        const float solarAngle=2.f*pi*frame.dayPhase-pi*.5f;
        const float solarElevation=std::sin(solarAngle);
        const float solarAzimuth=2.f*pi*(frame.dayPhase-.25f);
        const float horizontalSun=std::cos(solarAngle);
        V sun{horizontalSun*std::cos(solarAzimuth),solarElevation,-horizontalSun*std::sin(solarAzimuth)};
        const float daylightAmount=std::clamp((sun.y+.10f)/.30f,0.f,1.f);
        const float dayBlend=daylightAmount*daylightAmount*(3.f-2.f*daylightAmount);
        const float twilight=dayBlend*(1.f-std::clamp(sun.y/.45f,0.f,1.f));
        float sunLength=std::sqrt(sun.x*sun.x+sun.y*sun.y+sun.z*sun.z);
        sun={sun.x/sunLength,sun.y/sunLength,sun.z/sunLength};
        V lightForward{-sun.x,-sun.y,-sun.z};
        V worldUp{0,1,0};
        V lightRight=cross(worldUp,lightForward);
        float rightLength=std::sqrt(lightRight.x*lightRight.x+lightRight.y*lightRight.y+lightRight.z*lightRight.z);
        // At solar noon the light direction approaches world-up; choose a
        // secondary reference axis to keep the shadow camera basis well-defined.
        if(rightLength<.001f){
            worldUp={0,0,1};
            lightRight=cross(worldUp,lightForward);
            rightLength=std::sqrt(lightRight.x*lightRight.x+lightRight.y*lightRight.y+lightRight.z*lightRight.z);
        }
        lightRight={lightRight.x/rightLength,lightRight.y/rightLength,lightRight.z/rightLength};
        V lightUp=cross(lightForward,lightRight);
        float upLength=std::sqrt(lightUp.x*lightUp.x+lightUp.y*lightUp.y+lightUp.z*lightUp.z);
        lightUp={lightUp.x/upLength,lightUp.y/upLength,lightUp.z/upLength};
        V shadowCenterWorld{HX,5.f,HZ};
        if(std::hypot(pos.x-HX,pos.z-HZ)>32)
            shadowCenterWorld={std::round(pos.x),std::round(pos.y),std::round(pos.z)};
        constexpr float shadowRadius=48.f,shadowDepthRange=100.f;
        constexpr float shadowMapResolution=2048.f;
        float shadowData[5][4]={{shadowCenterWorld.x,shadowCenterWorld.y,shadowCenterWorld.z,1},
            {lightRight.x,lightRight.y,lightRight.z,0},{lightUp.x,lightUp.y,lightUp.z,0},
            {lightForward.x,lightForward.y,lightForward.z,0},
            {1.f/shadowRadius,1.f/shadowDepthRange,.0015f,1.f/shadowMapResolution}};
        float shadowCamera[cameraFloats];std::memcpy(shadowCamera,camera,sizeof(camera));
        shadowCamera[0]=shadowCenterWorld.x;shadowCamera[1]=shadowCenterWorld.y;shadowCamera[2]=shadowCenterWorld.z;
        shadowCamera[4]=lightRight.x;shadowCamera[5]=lightRight.y;shadowCamera[6]=lightRight.z;
        shadowCamera[8]=lightUp.x;shadowCamera[9]=lightUp.y;shadowCamera[10]=lightUp.z;
        shadowCamera[12]=lightForward.x;shadowCamera[13]=lightForward.y;shadowCamera[14]=lightForward.z;
        shadowCamera[16]=1.f/shadowRadius;shadowCamera[17]=1.f/shadowRadius;
        shadowCamera[18]=1.f/shadowDepthRange;shadowCamera[19]=.5f;
        SDL_PushGPUVertexUniformData(cmd,0,shadowCamera,sizeof(shadowCamera));
        SDL_PushGPUVertexUniformData(cmd,1,shadowData,sizeof(shadowData));
        SDL_GPUDepthStencilTargetInfo shadowDepth{};shadowDepth.texture=shadowMapTexture;shadowDepth.clear_depth=1.f;
        shadowDepth.load_op=SDL_GPU_LOADOP_CLEAR;shadowDepth.store_op=SDL_GPU_STOREOP_STORE;shadowDepth.cycle=true;
        shadowDepth.stencil_load_op=SDL_GPU_LOADOP_DONT_CARE;shadowDepth.stencil_store_op=SDL_GPU_STOREOP_DONT_CARE;
        auto* shadowPass=SDL_BeginGPURenderPass(cmd,nullptr,0,&shadowDepth);
        if(!shadowPass){SDL_Log("Sun shadow pass failed: %s",SDL_GetError());SDL_CancelGPUCommandBuffer(cmd);return false;}
        SDL_BindGPUGraphicsPipeline(shadowPass,shadowPipeline);
        SDL_GPUBufferBinding shadowBinding{};shadowBinding.buffer=vertices;SDL_BindGPUVertexBuffers(shadowPass,0,&shadowBinding,1);
        SDL_DrawGPUPrimitives(shadowPass,scene.sheepStart-scene.terrainCount,1,scene.terrainCount,0);
        SDL_DrawGPUPrimitives(shadowPass,scene.doorCount,1,scene.staticCount,0);
        SDL_DrawGPUPrimitives(shadowPass,scene.sheepCount,1,scene.sheepStart,0);
        SDL_DrawGPUPrimitives(shadowPass,playerShadowCount,1,scene.playerShadowStart,0);
        drawTerrainTiles(shadowPass,pos,84);
        SDL_EndGPURenderPass(shadowPass);
        // A separate perspective shadow pass follows the player's flashlight.
        // Offset the emitter from the eye so occluders cast visible shadows.
        V forward{sy*cp,sp,-cy*cp},right{cy,0,sy},up{-sy*sp,cp,cy*sp};
        V offset=plus(plus(times(right,.36f),times(up,-.265f)),times(forward,.28f));
        V lightPos=plus(pos,offset);
        if(frame.beamOn){
            V hit,n;
            float reach=std::sqrt(.36f*.36f+.265f*.265f+.28f*.28f);
            if(raycastWorld(pos,unit(offset),house,SIZE_MAX,SIZE_MAX,reach+.08f,hit,n)){
                V d=sub(hit,pos);
                float length=std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z);
                lightPos=plus(pos,times(unit(offset),std::max(0.f,length-.09f)));
            }
        }
        V flashForward=unit(sub(plus(pos,times(forward,6.f)),lightPos));
        V flashRight=unit(cross(flashForward,up)),flashUp=cross(flashRight,flashForward);
        constexpr float flashNear=.08f,flashDepth=32.f,flashScale=1.7320508f;
        const float depthA=flashDepth/(flashDepth-flashNear),depthB=flashNear*depthA;
        if(frame.beamOn){
            constexpr float flashRadius=15.f;
            float flashShadowData[5][4]={{lightPos.x,lightPos.y,lightPos.z,1},
                {flashRight.x,flashRight.y,flashRight.z,0},
                {flashUp.x,flashUp.y,flashUp.z,0},
                {flashForward.x,flashForward.y,flashForward.z,0},
                {1.f/flashRadius,1.f/flashDepth,.0025f,1.f/1024.f}};
            float flashCamera[cameraFloats];std::memcpy(flashCamera,camera,sizeof(camera));
            flashCamera[0]=lightPos.x;flashCamera[1]=lightPos.y;flashCamera[2]=lightPos.z;
            flashCamera[4]=flashRight.x;flashCamera[5]=flashRight.y;flashCamera[6]=flashRight.z;
            flashCamera[8]=flashUp.x;flashCamera[9]=flashUp.y;flashCamera[10]=flashUp.z;
            flashCamera[12]=flashForward.x;flashCamera[13]=flashForward.y;flashCamera[14]=flashForward.z;
            // Perspective cone projection: 60-degree vertical field of view.
            flashCamera[16]=flashScale;flashCamera[17]=flashScale;
            flashCamera[18]=depthA;flashCamera[19]=-depthB;
            SDL_PushGPUVertexUniformData(cmd,0,flashCamera,sizeof(flashCamera));
            SDL_PushGPUVertexUniformData(cmd,1,flashShadowData,sizeof(flashShadowData));
            SDL_GPUDepthStencilTargetInfo flashDepthTarget{};flashDepthTarget.texture=flashlightShadowMapTexture;
            flashDepthTarget.clear_depth=1.f;flashDepthTarget.load_op=SDL_GPU_LOADOP_CLEAR;
            flashDepthTarget.store_op=SDL_GPU_STOREOP_STORE;flashDepthTarget.cycle=true;
            flashDepthTarget.stencil_load_op=SDL_GPU_LOADOP_DONT_CARE;
            flashDepthTarget.stencil_store_op=SDL_GPU_STOREOP_DONT_CARE;
            auto* flashPass=SDL_BeginGPURenderPass(cmd,nullptr,0,&flashDepthTarget);
            if(!flashPass){SDL_Log("Flashlight shadow pass failed: %s",SDL_GetError());SDL_CancelGPUCommandBuffer(cmd);return false;}
            SDL_BindGPUGraphicsPipeline(flashPass,shadowPipeline);
            SDL_BindGPUVertexBuffers(flashPass,0,&shadowBinding,1);
            SDL_DrawGPUPrimitives(flashPass,scene.terrainCount,1,0,0);
            SDL_DrawGPUPrimitives(flashPass,scene.sheepStart-scene.terrainCount,1,scene.terrainCount,0);
            SDL_DrawGPUPrimitives(flashPass,scene.doorCount,1,scene.staticCount,0);
            SDL_DrawGPUPrimitives(flashPass,scene.sheepCount,1,scene.sheepStart,0);
            // The camera proxy would block the player's own beam.
            if(!scene.magazines.drops.empty())
                SDL_DrawGPUPrimitives(flashPass,scene.magazines.count,Uint32(scene.magazines.drops.size()),scene.magazines.start,0);
            drawTerrainTiles(flashPass,pos,35);
            SDL_EndGPURenderPass(flashPass);
        }
        SDL_PushGPUVertexUniformData(cmd,0,camera,sizeof(camera));
        SDL_PushGPUVertexUniformData(cmd,1,shadowData,sizeof(shadowData));
        SDL_GPUTextureSamplerBinding shadowBindings[2]{};
        shadowBindings[0].texture=shadowMapTexture;shadowBindings[0].sampler=shadowSamplerObject;
        shadowBindings[1].texture=flashlightShadowMapTexture;shadowBindings[1].sampler=shadowSamplerObject;
        SDL_GPUColorTargetInfo color{};color.texture=back;
        color.clear_color={.025f+.505f*dayBlend+.30f*twilight,.035f+.745f*dayBlend-.22f*twilight,.09f+.86f*dayBlend-.35f*twilight,1};color.load_op=SDL_GPU_LOADOP_CLEAR;color.store_op=SDL_GPU_STOREOP_STORE;
        SDL_GPUDepthStencilTargetInfo d{};d.texture=depth;d.clear_depth=1;
        d.load_op=SDL_GPU_LOADOP_CLEAR;d.store_op=SDL_GPU_STOREOP_DONT_CARE;
        d.stencil_load_op=SDL_GPU_LOADOP_DONT_CARE;d.stencil_store_op=SDL_GPU_STOREOP_DONT_CARE;d.cycle=true;
        // Match the Lighting cbuffer. Each light has up to 24 box occluders.
        constexpr int lampCount=std::size(houseLamps);
        constexpr int sunSlot=2+lampCount, counts=sunSlot+1, lower=counts+lampCount;
        constexpr int upper=lower+24*lampCount, beam=upper+24*lampCount;
        constexpr int ripples=beam+5, rocks=ripples+8, shadowParams=rocks+12;
        float lighting[shadowParams+2][4]={{HX,0,HZ,frame.dayPhase},{pos.x,pos.y,pos.z,frame.elapsed}};
        for(int i=0;i<lampCount;++i){
            auto& l=lighting[i+2];
            l[0]=houseLamps[i].x;l[1]=houseLamps[i].y+.29f;l[2]=houseLamps[i].z;
            l[3]=l[2]>4.78f?1.35f:(i==8?1.45f:2.65f);
        }
        lighting[sunSlot][0]=sun.x;lighting[sunSlot][1]=sun.y;lighting[sunSlot][2]=sun.z;lighting[sunSlot][3]=(sunShadows?0.f:1.f)+(grassTexture?0.f:2.f);
        auto setLightVector=[&](int slot,V v){
            lighting[slot][0]=v.x;lighting[slot][1]=v.y;lighting[slot][2]=v.z;
        };
        setLightVector(shadowParams+1,TownRoute::origin);
        setLightVector(beam+0,flashForward);
        lighting[beam][3]=frame.beamOn?1.f:0.f;
        setLightVector(beam+1,lightPos);
        setLightVector(beam+2,flashRight);
        setLightVector(beam+3,flashUp);
        setLightVector(beam+4,flashForward);
        std::memcpy(lighting[ripples],spray,32*sizeof(float));
        // Select only nearby surface-breaking rocks. The falloff hides changes
        // in the active set while moving between tiles.
        auto addWake=[&](const Rivers::Rock& rock){
            float dx=pos.x-rock.x,dz=pos.z-rock.z,d2=dx*dx+dz*dz;
            if(d2>=400)return;
            float weight=1.f/(1+d2);
            int slot=rocks;
            for(int j=rocks+1;j<shadowParams;++j)if(lighting[j][3]<lighting[slot][3])slot=j;
            if(weight>lighting[slot][3]){
                setLightVector(slot,{rock.x,rock.z,rock.radius});
                lighting[slot][3]=weight;
            }
        };
        for(auto rock:Rivers::creekRocks)addWake(rock);
        for(auto& entry:tiles)for(auto rock:entry.second.rocks)addWake(rock);
        lighting[shadowParams][0]=flashScale;
        lighting[shadowParams][1]=depthA;
        lighting[shadowParams][2]=depthB;
        lighting[shadowParams][3]=1.f/1024.f;
        // Select nearby opaque collision proxies for each lamp. All coordinates
        // are house-local, matching the existing indoor lighting shader.
        for(int k=0;k<lampCount;++k){
            const auto& l=lighting[k+2];
            struct Candidate { Block b; float distance; };
            std::vector<Candidate> candidates;
            auto addCaster=[&](Block b){
                if(!b.solid||b.glass||b.w<.06f||b.h<.06f||b.d<.06f)return;
                b.x-=HX;b.z-=HZ;
                float dx=l[0]-std::clamp(l[0],b.x,b.x+b.w);
                float dy=l[1]-std::clamp(l[1],b.y,b.y+b.h);
                float dz=l[2]-std::clamp(l[2],b.z,b.z+b.d);
                float d2=dx*dx+dy*dy+dz*dz;
                if(d2<16.f&&d2>.0025f)candidates.push_back({b,d2});
            };
            for(const auto& b:house)addCaster(b);
            addCaster(doorBlock());
            std::sort(candidates.begin(),candidates.end(),[](const Candidate& a,const Candidate& b){return a.distance<b.distance;});
            int count=0;
            auto pack=[&](const Block& b){
                int index=k*24+count++;
                auto& lo=lighting[lower+index];auto& hi=lighting[upper+index];
                lo[0]=b.x;lo[1]=b.y;lo[2]=b.z;
                hi[0]=b.x+b.w;hi[1]=b.y+b.h;hi[2]=b.z+b.d;
            };
            if(playerShadowCount){
                Block player{pos.x-HX-.23f,pos.y-1.65f,pos.z-HZ-.16f,.46f,1.75f,.32f,0,0,0,true};
                pack(player);
            }
            for(const auto& candidate:candidates){if(count>=24)break;pack(candidate.b);}
            lighting[counts+k][0]=float(count);
        }
        SDL_PushGPUFragmentUniformData(cmd,0,lighting,sizeof(lighting));
        auto* pass=SDL_BeginGPURenderPass(cmd,&color,1,&d);
        // The sky has no depth writes. Draw scenery over it, then glass and HUD.
        SDL_BindGPUGraphicsPipeline(pass,uiPipeline);
        SDL_BindGPUFragmentSamplers(pass,0,shadowBindings,2);
        SDL_GPUBufferBinding binding{};binding.buffer=vertices;
        SDL_BindGPUVertexBuffers(pass,0,&binding,1);
        SDL_DrawGPUPrimitives(pass,3,1,skyStart,0);
        SDL_BindGPUGraphicsPipeline(pass,solid);
        SDL_DrawGPUPrimitives(pass,scene.terrainCount,1,0,0);
        drawTerrainTiles(pass,pos,128);
        SDL_BindGPUVertexBuffers(pass,0,&binding,1);
        if(frame.wire&&lines)SDL_BindGPUGraphicsPipeline(pass,lines);
        SDL_DrawGPUPrimitives(pass,scene.sheepStart-scene.terrainCount,1,scene.terrainCount,0);
        SDL_DrawGPUPrimitives(pass,scene.doorCount,1,scene.staticCount,0);
        SDL_DrawGPUPrimitives(pass,scene.sheepCount,1,scene.sheepStart,0);
        // User-selected picture pixels are a dynamic world-space mesh on the frame canvas.
        if(pictureVertexCount){
            SDL_BindGPUGraphicsPipeline(pass,solid);
            SDL_GPUBufferBinding pictureBinding{};pictureBinding.buffer=pictureBuffer;
            SDL_BindGPUVertexBuffers(pass,0,&pictureBinding,1);
            SDL_DrawGPUPrimitives(pass,pictureVertexCount,1,0,0);
            SDL_BindGPUVertexBuffers(pass,0,&binding,1);
        }
        // Bullet-hole decals are world-space triangles, offset slightly from the hit surface.
        if(bulletHoleVertexCount){
            SDL_BindGPUGraphicsPipeline(pass,solid);
            SDL_GPUBufferBinding holeBinding{};holeBinding.buffer=bulletHoleBuffer;
            SDL_BindGPUVertexBuffers(pass,0,&holeBinding,1);
            SDL_DrawGPUPrimitives(pass,bulletHoleVertexCount,1,0,0);
            SDL_BindGPUVertexBuffers(pass,0,&binding,1);
        }
        if(!scene.magazines.drops.empty()){
            SDL_BindGPUGraphicsPipeline(pass,solid);
            SDL_DrawGPUPrimitives(pass,scene.magazines.count,Uint32(scene.magazines.drops.size()),scene.magazines.start,0);
        }
        if(flyingCount)
            SDL_DrawGPUPrimitives(pass,scene.arrowCount,flyingCount,scene.arrowStart,0);
        if(scene.school.count)
            SDL_DrawGPUPrimitives(pass,scene.school.vertices,scene.school.count,scene.school.first,0);
        SDL_DrawGPUPrimitives(pass,scene.waterFX.count,8,scene.waterFX.start,0);
        // Draw glass after opaque geometry, farthest first, keeping opaque depth testing.
        binding.buffer=vertices;
        SDL_BindGPUVertexBuffers(pass,0,&binding,1);
        SDL_BindGPUGraphicsPipeline(pass,glassPipeline);
        drawTerrainTiles(pass,pos,128,true);
        SDL_BindGPUVertexBuffers(pass,0,&binding,1);
        auto panes=glassRanges;
        auto distance=[&](const GlassRange& p){V d=sub(p.center,pos);return d.x*d.x+d.y*d.y+d.z*d.z;};
        std::sort(panes.begin(),panes.end(),[&](const GlassRange& a,const GlassRange& b){return distance(a)>distance(b);});
        for(const auto& pane:panes)SDL_DrawGPUPrimitives(pass,pane.count,1,pane.first,0);
        // Clear depth only, preserving scene color, for a self-occluding view model.
        if(swordCount||rifleCount||flashlightCount||frame.showBow){
            SDL_EndGPURenderPass(pass);
            color.load_op=SDL_GPU_LOADOP_LOAD;
            d.load_op=SDL_GPU_LOADOP_CLEAR;
            pass=SDL_BeginGPURenderPass(cmd,&color,1,&d);
            SDL_BindGPUGraphicsPipeline(pass,solid);
            SDL_BindGPUVertexBuffers(pass,0,&binding,1);
            if(frame.showBow && scene.bowCount){
                SDL_DrawGPUPrimitives(pass,scene.bowCount,1,scene.bowStart,0);
                if(weapon.release<=0 && scene.arrowCount)
                    SDL_DrawGPUPrimitives(pass,scene.arrowCount,1,scene.arrowStart+scene.arrowCount,0);
            }
            if(flashlightCount)SDL_DrawGPUPrimitives(pass,flashlightCount,1,scene.flashlightStart,0);
            if(swordCount)SDL_DrawGPUPrimitives(pass,swordCount,1,scene.swordStart,0);
            if(rifleCount)SDL_DrawGPUPrimitives(pass,rifleCount,1,scene.rifleStart,0);
            if(rifleCount && scene.magazines.count && (reloadPose<=MagazineEffects::release || reloadPose>=.35f))
                SDL_DrawGPUPrimitives(pass,scene.magazines.count,1,scene.magazines.start+scene.magazines.count,0);
            if(rifleCount&&flashCount)SDL_DrawGPUPrimitives(pass,flashCount,1,scene.flashStart,0);
        }
        if(uiBytes){
            SDL_BindGPUGraphicsPipeline(pass,uiPipeline);
            binding.buffer=uiBuffer;SDL_BindGPUVertexBuffers(pass,0,&binding,1);
            SDL_DrawGPUPrimitives(pass,Uint32(ui.size()),1,0,0);
        }
        SDL_EndGPURenderPass(pass);
        return SDL_SubmitGPUCommandBuffer(cmd);
    }
};
