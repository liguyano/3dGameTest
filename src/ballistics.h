#pragma once
#include "world.h"

struct BulletHole { V pos,normal; float radius=.085f; };
bool raycastWorld(V origin,V direction,const std::vector<Block>& blocks,size_t ignoreA,size_t ignoreB,
                  float maxDistance,V& hitPos,V& hitNormal,size_t* collider=nullptr);
std::vector<Vertex> buildBulletHoleMesh(const std::vector<BulletHole>& holes);
