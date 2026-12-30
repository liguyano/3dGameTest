#pragma once
#include "world.h"
#include <string>

namespace Rail {
constexpr float spacing=500, halfCar=7.5f, platform=1.12f;
constexpr int last=4;
constexpr const char* names[]={"HOME","RIVERSIDE","GROVE","HILL","TOWN"};
constexpr float east=.018f, north=.999838f;
constexpr V across{north,0,-east};

// Chainage includes the elevation change. Invert a small table of integrated
// grade lengths only on the climbing section between stations 0 and 1.
inline float elevation(float along){
    return 12*TownRoute::smooth((along-60)/400);
}
inline float chainage(float along){
    static const auto lengths=[]{
        struct Table {float m[401]{};} t;
        double sum=0;
        for(int i=1;i<=400;++i){
            sum+=std::hypot(1.,double(elevation(60+i)-elevation(59+i)));
            t.m[i]=float(sum);
        }
        return t;
    }();
    if(along<=60)return along;
    if(along>=460)return along+lengths.m[400]-400;
    int i=int(along-60);
    return 60+lengths.m[i]+(along-60-i)*(lengths.m[i+1]-lengths.m[i]);
}
inline V point(float meters){
    float a=meters;
    for(int i=0;i<2;++i)a+=meters-chainage(a);
    return {-6+east*a,elevation(a),29+north*a};
}
inline float axis(float z){return -6+(z-29)*east/north;}
inline float clearance(float x,float z){
    if(z<0||z>2060||x< -20||x>65)return 100;
    float a=(z-29)/north, dx=x-axis(z);
    float d=std::max({std::abs(dx)-3,-19-a,a-2019});
    int i=std::clamp(int(std::round(a/spacing)),0,last);
    float span=std::abs(a-spacing*i);
    float pad=std::max({-3-dx,dx-6,span-18});
    // A level path runs from each platform to the road or the back of town.
    float path=std::max({-dx,x-(i==last?53:TownRoute::center(z)),std::abs(a-spacing*i+(i==last?7.5f:11.f))-2});
    return std::min({d,pad,path});
}
inline float surface(float x,float z,float h){
    float d=clearance(x,z);
    if(d>=12)return h;
    float blend=1-TownRoute::smooth(d/12);
    float y=elevation((z-29)/north);
    // Grade pedestrian links gradually to the road instead of making a cliff
    // at the edge of its shoulder. Preserve the flat town and rail footprints.
    if(z<1993 && x>axis(z)+3){
        float road=TownRoute::center(z);
        float t=TownRoute::smooth((x-axis(z)-5)/std::max(1.f,road-axis(z)-10));
        y+=(TownRoute::grade(z)-y)*t;
        blend*=TownRoute::smooth((road-x-4.8f)/1.2f);
    }
    return h+(y-h)*blend;
}

struct Shuttle {
    static constexpr float dwell=10, travel=30, ramp=7;
    int stop=0,dir=1,car=0;
    float phase=1;
    bool riding=false;
    size_t body=0;
    bool stopped()const{return phase<dwell;}
    float open()const{return TownRoute::smooth(std::min(phase,dwell-phase)/.8f);}
    float position()const{
        float t=std::max(0.f,phase-dwell);
        float v=spacing/(travel-ramp);
        float u=t<ramp?v*t*t/(2*ramp):t<travel-ramp?v*(t-ramp*.5f):
                spacing-v*(travel-t)*(travel-t)/(2*ramp);
        return spacing*stop+dir*u;
    }
    void next(){
        stop+=dir;
        if(stop==0||stop==last)dir=-dir;
        phase=0;
    }
    void advance(float dt){
        phase+=dt;
        while(phase>=dwell+travel){
            float remaining=phase-dwell-travel;
            next();phase=remaining;
        }
    }
    void wait(int station){
        if(station<0||station>last)return;
        do{next();}while(stop!=station);
        phase=1;
    }
    int stationAt(V pos)const{
        int i=std::clamp(int(std::round((pos.z-29)/spacing)),0,last);
        V delta=sub(pos,point(i*spacing));
        float x=delta.x*north-delta.z*east;
        return std::abs(delta.z)<15.8f && x>1.4f && x<4.9f &&
               std::abs(delta.y-eye-platform)<.32f?i:-1;
    }
    bool ready(int i)const{return i==stop && open()>.9f;}
    V center(int i)const{return point(position()+(i?halfCar:-halfCar));}
    V passenger()const{return plus(center(car),{0,platform+1.48f,0});}
    V exitPoint()const{return plus(plus(center(car),times(across,2.65f)),{0,platform+eye,0});}
    void sync()const{
        for(int i=0;i<2;++i){
            V p=center(i);
            house[body+i]={p.x-1.38f,p.y+.15f,p.z-7.38f,2.76f,3.66f,14.76f,0,0,0,true};
        }
    }
    void pack(float* data)const{
        for(int i=0;i<2;++i){
            V p=center(i);
            V tangent=unit(sub(point(position()+(i?halfCar: -halfCar)+5),
                               point(position()+(i?halfCar: -halfCar)-5)));
            data[0]=p.x;data[1]=p.y;data[2]=p.z;data[3]=open();
            data[4]=tangent.x;data[5]=tangent.y;data[6]=tangent.z;data[7]=float(dir);
            data+=8;
        }
    }
    std::string status()const{
        if(stopped())return std::string(names[stop])+"   "+std::to_string(int(std::ceil(dwell-phase)))+" S   TO "+names[stop+dir];
        return std::string("NEXT  ")+names[stop+dir]+"   "+std::to_string(int(std::ceil(std::abs(position()-spacing*(stop+dir)))))+" M";
    }
};
void bake(Shuttle&);
}
