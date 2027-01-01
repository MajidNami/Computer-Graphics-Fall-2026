#pragma once

namespace team21 {

inline float ease(float u) {
    return u * u * (3 - 2 * u);
}

struct PalaceDoors {
    float angle = 0;
    float start = 0;
    float target = 0;
    float progress = 1;

    void reverse() {
        constexpr float openDegrees = 85;
        start = angle;
        target = target == 0 ? openDegrees : 0;
        progress = 0;
    }

    void update(float dt) {
        constexpr float duration = 2;
        progress += dt / duration;
        if (progress > 1) progress = 1;
        angle = start + (target - start) * ease(progress);
    }
};

}  // namespace team21
