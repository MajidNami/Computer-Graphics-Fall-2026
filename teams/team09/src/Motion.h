// Shared motion helpers: easing functions and a Tween (current value -> target).
#pragma once

#include <algorithm>
#include <cmath>

namespace team09 {

constexpr float kPi = 3.14159265f;
constexpr float kTwoPi = 2.0f * kPi;

// Smoothstep e(u) = 3u^2 - 2u^3: zero speed at both ends. Input is clamped to [0, 1].
inline float smoothstep(float u) {
    u = std::clamp(u, 0.0f, 1.0f);
    return u * u * (3.0f - 2.0f * u);
}

// Smoothstep with anticipation: the first `share` of the move backs off by
// `dip` (fraction of the travel), then goes to 1. Speed is zero at the start,
// at the turn and at the end.
inline float anticipate(float u, float dip, float share = 0.2f) {
    u = std::clamp(u, 0.0f, 1.0f);
    if (u < share) return -dip * smoothstep(u / share);
    return -dip + (1.0f + dip) * smoothstep((u - share) / (1.0f - share));
}

// Periodic motion x(t) = c + A sin(2 pi t / T + phase).
inline float wave(float time, float centre, float amplitude, float periodS, float phase) {
    return centre + amplitude * std::sin(kTwoPi * time / periodS + phase);
}

// A value that eases to a target. A new move mid-way starts from the current value.
class Tween {
public:
    void reset(float value) {
        from_ = to_ = value_ = value;
        elapsed_ = duration_ = 0.0f;
        dip_ = 0.0f;
    }

    // Move to `to` in `seconds`; `dip` > 0 adds an anticipation dip first.
    void start(float to, float seconds, float dip = 0.0f) {
        from_ = value_;
        to_ = to;
        duration_ = std::max(seconds, 1e-3f);
        elapsed_ = 0.0f;
        dip_ = dip;
    }

    void update(float dt) {
        if (!active()) return;
        elapsed_ = std::min(elapsed_ + dt, duration_);
        const float u = elapsed_ / duration_;
        const float e = dip_ > 0.0f ? anticipate(u, dip_) : smoothstep(u);
        value_ = from_ + (to_ - from_) * e;
    }

    float value() const { return value_; }
    float target() const { return to_; }
    bool active() const { return elapsed_ < duration_; }

private:
    float from_ = 0.0f, to_ = 0.0f, value_ = 0.0f;
    float duration_ = 0.0f, elapsed_ = 0.0f;
    float dip_ = 0.0f;
};

}  // namespace team09
