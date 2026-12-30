#pragma once
#include "ballistics.h"
#include "railway.h"
#include <string>
#include "magazine.h"
#include "fish.h"
#include "furniture.h"
#include "water_fx.inc"

namespace Wild {
constexpr int size=32;
extern unsigned seed;
float outside(float x,float z);
int tile(float x);
void generate(int tx,int tz,std::vector<Rivers::Rock>& rocks);
}
namespace Rivers { void append(int tx,int tz); }

bool loadGLB(const char* path,float x,float y,float z,float scale,bool collision=true,
             bool monsterParts=false,bool separateMagazine=false);
#include "monsters.inc"

// Bottom centres shared by the GLB instances and the fragment shader.
constexpr V houseLamps[]={
    {-2.22f,1.78f,5.64f},{2.22f,1.78f,5.64f},
    {-2.85f,2.06f,-.65f},{-2.82f,2.06f,2.62f},{1.85f,2.06f,-1.55f},
    {-.05f,2.06f,3.42f},{-2.07f,5.06f,2.26f},{-2.68f,5.06f,-1.44f},
    {1.73f,5.25f,.37f},{2.63f,5.25f,3.49f},{3.67f,5.16f,-3.12f}
};
static_assert(sizeof(houseLamps)/sizeof(V)==11);

struct Scene {
    Uint32 terrainCount{},staticCount{},doorCount{};
    Uint32 bowStart{},bowCount{},arrowStart{},arrowCount{};
    Uint32 swordStart{},swordCount{},rifleStart{},rifleCount{},flashStart{},flashCount{};
    Uint32 flashlightStart{},flashlightCount{},playerShadowStart{},playerShadowCount{};
    Uint32 sheepStart{},sheepCount{};
    size_t cowCollider{},sheepCollider{},permanentBlocks{};
    bool tvLoaded=false,pictureFrameLoaded=false;
    static constexpr float pictureX=HX-3.9f,pictureY=4.10f,pictureZ=HZ-4.78f,pictureYaw=0.0f;

    Rail::Shuttle train;
    Monsters monsters;
    MagazineEffects magazines;
    Rivers::Effects waterFX;
    FishSchool school;
    Furniture furniture;
    void bake();
private:
    void makeSheep(float x,float z);
    void furnish();
    void bakeDoor();
    void bakeEquipment();
};
