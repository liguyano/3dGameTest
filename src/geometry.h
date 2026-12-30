#pragma once
#include <SDL3/SDL.h>
#include <vector>
#include <algorithm>
#include <cmath>

constexpr float pi=3.14159265359f;
struct V { float x,y,z; };
inline V sub(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
// Mesh builder: generates world-space triangle vertices once at startup.
struct Vertex { V pos,normal,color; float part=0; };
inline V plus(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline V times(V a,float s){return {a.x*s,a.y*s,a.z*s};}
inline V unit(V a){float l=std::sqrt(a.x*a.x+a.y*a.y+a.z*a.z);return times(a,1.f/l);}

extern std::vector<Vertex> sceneVertices;
extern V meshTint;
void appendPlayerShadowProxy(std::vector<Vertex>& out);
void meshColor(float,float,float);
void meshColorVec(const float*);
void meshPush();
void meshPop();
void meshTranslate(float,float,float);
void meshScale(float,float,float);
void tri(V,V,V);
void quad(V,V,V,V);
void cube();
void pyramid();
void sphere();
void cylinder(bool cone);
V ring(float,float,float);
V spherePoint(float,float);
