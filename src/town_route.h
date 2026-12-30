#pragma once
#include "geometry.h"

namespace TownRoute {
// Local shop coordinates are relative to this point. One world unit is a metre.
inline constexpr V origin{52,12,1983};
inline constexpr float start=9.7f, end=origin.z+start;
inline float smooth(float t){
    t=std::clamp(t,0.f,1.f);
    return t*t*(3-2*t);
}
inline float center(float z){
    if(z<=50)return 2;
    if(z<290)return 2+(origin.x-2)*smooth((z-50)/240);
    float weight=smooth((z-290)/140)*smooth((end-z)/160);
    return origin.x+weight*(12*std::sin(z*.016f)+5*std::sin(z*.033f));
}
inline float grade(float z){
    float roll=smooth((z-290)/140)*smooth((end-z)/160);
    return origin.y*smooth((z-50)/240)+roll*(2.4f*std::sin(.018f*z)+1.2f*std::cos(.032f*z));
}
// Signed distance to the road shoulders or the town platform.
inline float clearance(float x,float z){
    float platform=std::max(std::abs(x-origin.x)-12,std::abs(z-origin.z-23)-17);
    float lane=std::max({std::abs(x-center(z))-4.8f,start-z,z-end});
    float homes=std::max(std::abs(x-origin.x-28)-20,std::abs(z-origin.z-24)-16);
    return std::min({platform,lane,homes});
}
inline float surface(float x,float z,float ground){
    if(z<=50||z>origin.z+72||x< -33||x>origin.x+78)return ground;
    float d=clearance(x,z);
    if(d>=30)return ground;
    // Preserve the original creek bed and banks on the west side.
    float blendWidth=x<center(z)?12.f+18.f*smooth((z-170)/120):30.f;
    float weight=1-smooth(d/blendWidth);
    return ground+(grade(z)-ground)*weight;
}
}
