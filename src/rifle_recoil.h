#pragma once
#include <algorithm>
#include <array>
#include <cmath>

// Angular displacement in degrees. Mouse input stays in the player's base
// angles, so recovery never overwrites movement made while firing.
class RifleRecoil {
public:
    struct Angles { float yaw=0, pitch=0; };

    Angles sight(float yaw, float pitch) const {
        return {yaw + offset.yaw, std::clamp(pitch + offset.pitch, -89.f, 89.f)};
    }

    void fire(float zoom) {
        // A repeatable pattern lets the player learn to counter a burst.
        static constexpr std::array<float,12> drift{
            .08f, -.16f, .25f, .42f, .35f, -.22f,
            -.48f, -.55f, -.28f, .32f, .53f, .38f
        };
        const float scale = 1.f - .43f * zoom;
        const float rise = .92f + .14f * std::min(shots, 4);
        target.pitch = std::min(11.f, target.pitch + rise * scale);
        target.yaw = std::clamp(target.yaw + drift[shots % drift.size()] * scale, -2.f, 2.f);
        ++shots;
        age = 0;
    }

    void update(float dt) {
        if (!shots) return;
        // Integrate only the portion of this frame past the recovery delay.
        constexpr float delay = .15f;
        const float recovery = std::clamp(age + dt - delay, 0.f, dt);
        age += dt;
        const float lift = 1.f - std::exp(-48.f * (dt - recovery));
        const float settle = std::exp(-9.f * recovery);
        auto advance = [=](float& current, float& goal) {
            current += (goal - current) * lift;
            current *= settle;
            goal *= settle;
        };
        advance(offset.pitch, target.pitch);
        advance(offset.yaw, target.yaw);
        if (age > .35f && offset.pitch < .01f) *this = {};
    }

private:
    Angles offset{}, target{};
    int shots=0;
    float age=0;
};
