#pragma once
#include "scene.h"
#include "rifle_recoil.h"

class Combat {
public:
    explicit Combat(Scene& world) : scene(world) {}
    static constexpr unsigned arrowLimit=24;
    struct Arrow {
        V tip,velocity;
        int damage;
        float age=0;
        bool stuck=false;
    };
    struct View {
        std::vector<Arrow> arrows;
        float draw=0,release=0;
        bool drawing=false;
        int rounds=12,reserve=48;
        float shotEffect=0,reloadTime=0,hitEffect=0;
        int attackType=0;
        float swingDuration=.55f,swingTime=swingDuration;
        bool killed=false;
        float aimZoom=0;
    };
    const View& view() const { return state; }
    RifleRecoil::Angles sight(float yaw,float pitch) const { return recoil.sight(yaw,pitch); }
    void beginDraw();
    void cancelDraw();
    void releaseArrow(V origin,float yaw,float pitch);
    void reload();
    void attack();
    void update(float dt,V pos,float yaw,float pitch,bool swordEquipped);
    void aim(bool active){ aiming=active; }
    void holdTrigger(bool active){ trigger=active; }
    bool updateAim(bool enabled,float dt);
    // True only when the renderer needs to refresh its decal buffer.
    [[nodiscard]] bool shoot(V pos,float yaw,float pitch);
    std::vector<Vertex> decals() const { return buildBulletHoleMesh(bulletHoles); }

private:
    Scene& scene;
    View state;
    RifleRecoil recoil;
    static constexpr int gameMagazine=12;
    static constexpr float attackDurations[]={.55f,.45f,.66f};
    int nextAttack=0;
    float comboIdle=0,cooldown=0;
    bool queuedAttack=false,trigger=false,aiming=false;
    std::vector<BulletHole> bulletHoles;
    void strike(int id,V direction,int damage);
    void swordContact(V pos,V aim);
    void startAttack();
    void updateArrows(float dt);
};

V aimDirection(float yaw,float pitch);
