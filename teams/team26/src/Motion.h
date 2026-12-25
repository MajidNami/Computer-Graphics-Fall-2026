#pragma once

// Shared motion helpers. Mobin reads these and does not edit this file.

#include <algorithm>
#include <cmath>

namespace team26 {

// Smoothstep. Derivative 6u(1-u) is 0 at u = 0 and u = 1, so a sweep
// starts and stops without a jump in speed.
inline float easeInOut(float u) {
    u = std::clamp(u, 0.0f, 1.0f);
    return u * u * (3.0f - 2.0f * u);
}

// A sweep from the current value to a target. Starting again mid-way
// keeps the current angle, so the part does not jump.
struct Sweep {
    float value = 0.0f;
    float from = 0.0f;
    float to = 0.0f;
    float elapsed = 0.0f;
    float duration = 1.0f;
    bool moving = false;

    void setHome(float home) {
        value = from = to = home;
        elapsed = 0.0f;
        moving = false;
    }

    void start(float target) {
        from = value;
        to = target;
        elapsed = 0.0f;
        moving = std::fabs(to - from) > 0.05f;
        if (!moving) value = to;
    }

    void advance(float dt) {
        if (!moving) return;
        elapsed += dt;
        const float u = elapsed / duration;
        if (u >= 1.0f) {
            value = to;
            moving = false;
            return;
        }
        value = from + (to - from) * easeInOut(u);
    }
};

}  // namespace team26
