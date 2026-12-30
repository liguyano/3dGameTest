#pragma once
#include "world.h"

// Shared by the house and outdoor mesh builders.
V leafPoint(V,V,int,int,unsigned);
void ground();
void drawStoneRoad();
void drawTrees();
void drawShrine();
void drawTown();
void drawCreekScenery();
void drawGrass();
void bakeCreekWater();
namespace Farm { void utilities(); void grow(); void water(); void roadSigns(); }
namespace Wild { void initialize(); }

void add(float,float,float,float,float,float,float,float,float,bool=true);
void wood(float,float,float,float,float,float,bool=true);
void stone(float,float,float,float,float,float,bool=true);
void plaster(float,float,float,float,float,float);
