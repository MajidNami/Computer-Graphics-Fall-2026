#pragma once
// Time-based motion primitives shared by the animated parts.

#include "Config.h"

namespace team02 {

// ---- A value that moves to a target over a fixed time, with easing ---------
// Cubic Hermite interpolation from (position p0, velocity v0) to (p1, 0).
// Starting from rest (v0 = 0) this is exactly lerp(p0, p1, 3u^2 - 2u^3), i.e.
// smoothstep easing. If it is retargeted mid-motion, it keeps its current
// position AND velocity, so nothing jumps or stops suddenly.
class EasedValue {
public:
    void set(float value) {
        p0_ = p1_ = value;
        v0_ = 0.0f;
        t_ = dur_ = 1.0f;
    }
    void moveTo(float target, float seconds) {
        const float p = value();
        const float v = velocity();
        p0_ = p;
        v0_ = v;
        p1_ = target;
        t_ = 0.0f;
        dur_ = seconds;
    }
    void update(float dt) { t_ = std::min(t_ + dt, dur_); }

    bool  done() const { return t_ >= dur_; }
    float target() const { return p1_; }
    float value() const {
        const float u = t_ / dur_;
        const float s = u * u * (3.0f - 2.0f * u);      // easing: slow - fast - slow
        const float h = u * (1.0f - u) * (1.0f - u);    // carries the starting velocity
        return p0_ + (p1_ - p0_) * s + v0_ * dur_ * h;
    }
    float velocity() const {
        if (done()) return 0.0f;
        const float u = t_ / dur_;
        const float ds = 6.0f * u * (1.0f - u);
        const float dh = (1.0f - u) * (1.0f - 3.0f * u);
        return (p1_ - p0_) * ds / dur_ + v0_ * dh;
    }

private:
    float p0_ = 0.0f, p1_ = 0.0f, v0_ = 0.0f, t_ = 1.0f, dur_ = 1.0f;
};

}  // namespace team02
