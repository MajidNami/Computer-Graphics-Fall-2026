#pragma once

// Tower, then a yawing nacelle, then a spinning rotor.

#include <array>

#include "Motion.h"
#include "Turbine.h"

namespace team26 {

inline constexpr float kRotorDegreesPerSecond = 36.0f;  // 6 revolutions per minute
inline constexpr float kNacelleSweepSeconds = 5.0f;
inline constexpr float kNacelleYawMin = -15.0f;
inline constexpr float kNacelleYawMax = 60.0f;  // 75 degrees, more than the required 30

struct TurbineMotion {
    std::array<float, 5> home{};
    Sweep nacelle;
    bool towardMax = true;

    void capture(const std::array<TurbineData, 5>& turbines) {
        for (std::size_t i = 0; i < turbines.size(); ++i) home[i] = turbines[i].rotorAngle;
        reset();
    }

    void reset() {
        nacelle.setHome(0.0f);
        nacelle.duration = kNacelleSweepSeconds;
        towardMax = true;
        nacelle.start(kNacelleYawMax);
    }

    void advance(float dt, std::array<TurbineData, 5>& turbines) {
        for (std::size_t i = 0; i < turbines.size(); ++i) {
            turbines[i].rotorAngle += kRotorDegreesPerSecond * dt;
            if (turbines[i].rotorAngle > 360.0f) turbines[i].rotorAngle -= 360.0f;
        }
        nacelle.advance(dt);
        if (!nacelle.moving) {
            towardMax = !towardMax;
            nacelle.duration = kNacelleSweepSeconds;
            nacelle.start(towardMax ? kNacelleYawMax : kNacelleYawMin);
        }
        for (auto& turbine : turbines) turbine.nacelleYaw = nacelle.value;
    }

    void restoreHomes(std::array<TurbineData, 5>& turbines) const {
        for (std::size_t i = 0; i < turbines.size(); ++i) turbines[i].rotorAngle = home[i];
    }
};

}  // namespace team26
