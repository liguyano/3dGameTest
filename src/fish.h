#pragma once
#include "geometry.h"
#include <array>

class FishSchool {
public:
    static constexpr unsigned capacity=48;
    struct Pose {
        V position;
        float heading,scale,tail,pattern;
    };
    std::array<Pose,capacity> fish{};
    Uint32 first=0,vertices=0,count=0;

    void bake();
    void update(V viewer,float time);
};
