#pragma once
#include <map>
#include <cstdlib>
unsigned grassHash(unsigned n);

namespace Wild {

unsigned seed=1;
int tile(float x){return int(std::floor(x/size));}
unsigned hash(int x,int z,unsigned salt=0){
    return grassHash(seed^unsigned(x)*73856093u^unsigned(z)*19349663u^salt);
}
float outside(float x,float z){
    return std::max({x-groundEast,-groundHalfExtent-x,std::abs(z)-groundHalfExtent});
}
float smooth(float t){
    t=std::clamp(t,0.f,1.f);
    return t*t*(3-2*t);
}
float noise(float x,float z,float scale,unsigned salt){
    x/=scale;z/=scale;
    int i=int(std::floor(x)),j=int(std::floor(z));
    float a=smooth(x-i),b=smooth(z-j);
    auto value=[&](int u,int v){return (hash(u,v,salt)&65535)/65535.f;};
    return ((1-a)*value(i,j)+a*value(i+1,j))*(1-b)+
           ((1-a)*value(i,j+1)+a*value(i+1,j+1))*b;
}
float relief(float x,float z){
    float range=smooth((noise(x,z,94,3967)-.31f)*1.8f);
    float ridge=1-std::abs(2*noise(x,z,51,539)-1);
    return 1.4f+6*noise(x,z,65,41)+range*(10+22*ridge*ridge)
           +3*noise(x,z,23,777)+.68f*noise(x,z,9,173);
}
// Each parcel is inset from the tile edge. Its apron fades to the same
// continuous height function on both sides of every tile boundary.
struct Parcel {
    float x,z,rx,rz,base;
    unsigned key;
    bool cultivated;
    Parcel(int i,int j){
        key=hash(i,j,5723);
        x=i*size+16+int(key%5)-2;z=j*size+16+int((key>>4)%5)-2;
        rx=6+((key>>8)%4);rz=5+((key>>12)%5);
        base=relief(x,z);
        cultivated=outside(x,z)>32 && base<13 && (key>>20)%5!=0;
    }
    float edge(float a,float b)const{return std::max(std::abs(a-x)-rx,std::abs(b-z)-rz);}
};
float profile(float x,float z,float original){
    float d=outside(x,z);
    if(d<=0)return original;
    float h=relief(x,z);
    Parcel p(tile(x),tile(z));
    if(p.cultivated){
        float e=p.edge(x,z);
        h+=(p.base-h)*smooth(1-e/5);
        h+=.23f*std::max(0.f,1-std::abs(e));
    }
    return original+(h-original)*smooth(d/32);
}
float trail(float x){
    float distance=std::max(0.f,x-groundEast);
    return 4+smooth(distance/24)*(noise(x,0,41,979)-.5f)*26;
}
void initialize(){
    const char* value=SDL_getenv("GAME_WORLD_SEED");
    seed=value&&*value?unsigned(std::strtoul(value,nullptr,10)):grassHash(unsigned(SDL_GetPerformanceCounter()));
    SDL_Log("World seed: %u",seed);
}
}
