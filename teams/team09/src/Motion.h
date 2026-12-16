#pragma once

#include <algorithm>

namespace team09 {

// Shared easing helper for Phase 2. Input is clamped to [0, 1].
inline float smoothstep(float u) {
    u = std::clamp(u, 0.0f, 1.0f);
    return u * u * (3.0f - 2.0f * u);
}

// Minimal tween state; implementation will be completed when animations are added.
class Tween {
public:
    void reset() { active_ = false; elapsed_ = 0.0f; }
    bool active() const { return active_; }

private:
    float from_ = 0.0f;
    float to_ = 0.0f;
    float duration_ = 1.0f;
    float elapsed_ = 0.0f;
    bool active_ = false;
};

}  // namespace team09
