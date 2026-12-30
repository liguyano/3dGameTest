#pragma once
#include "geometry.h"
#include "town_route.h"

struct Block {float x,y,z,w,h,d,r,g,b; bool solid;bool glass=false;};
constexpr float HX=10, HZ=-7;
struct GlassRange { Uint32 first,count; V center; };
constexpr float doorX=HX-.95f,doorY=.12f,doorZ=HZ+4.80f;
constexpr float radius=.26f, eye=1.65f, body=1.75f;
constexpr int groundHalfExtent=50,groundEast=108;

extern std::vector<Block> house;
extern std::vector<GlassRange> glassRanges;
extern bool doorOpen;
extern float doorAngle,doorOpenSign;
void boxDraw(const Block&);
Block doorBlock();
bool doorHits(float x,float feet,float z,float angle);
bool blocked(float x,float feet,float z);
float support(float x,float z,float limit);
void movePlayer(V& p,float dx,float dz,bool grounded);
float terrainHeight(float x,float z);
V terrainVertex(int x,int z);
float creekCenter(float z);
float creekBankWidth(float z);
unsigned grassHash(unsigned n);
float grassRandom(unsigned& seed);
V exploreDestination(unsigned trip);
