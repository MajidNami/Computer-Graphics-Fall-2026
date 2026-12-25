#pragma once

// Phase 2 - shared animation maths: easing functions, an eased "go to target" value that can be
// re-targeted in mid-motion without a jump, and small angle helpers.
//
// Every duration is in seconds, every angle in degrees, every speed in m/s or deg/s (see the
// constants in each motion's own header).

#include <algorithm>
#include <cmath>

#include "PrisonTypes.h"

namespace team24::motion {

constexpr float kRadToDeg = 180.0f / kPi;
constexpr float kDegToRad = kPi / 180.0f;

inline float clamp01(float u) { return std::min(1.0f, std::max(0.0f, u)); }

// smoothstep: s(u) = u^2 (3 - 2u); s'(u) = 6u (1 - u), so s'(0) = s'(1) = 0 (slow in AND slow out).
inline float smoothstep(float u) {
    u = clamp01(u);
    return u * u * (3.0f - 2.0f * u);
}

// Smoothstep with ANTICIPATION: during the first kAnticipationShare of the move the part first
// travels a little the wrong way (a guard "winds up"), then smoothstep carries it to the target.
//   s(u) = smoothstep(u) - kDip * sin^2(pi u / kShare)   for u < kShare
// The sin^2 term and its derivative are 0 at u = 0 and u = kShare, so s'(0) = 0 and s(1) = 1 still hold.
inline float smoothstepAnticipated(float u) {
    constexpr float kShare = 0.30f;  // fraction of the move used by the wind-up
    constexpr float kDip = 0.20f;    // depth of the wind-up, as a fraction of the full travel
    u = clamp01(u);
    float s = smoothstep(u);
    if (u < kShare) {
        const float w = std::sin(kPi * u / kShare);
        s -= kDip * w * w;
    }
    return s;
}

inline float lerp(float a, float b, float s) { return a + (b - a) * s; }

// Wraps an angle to (-180, 180].
inline float wrapDegrees(float a) {
    a = std::fmod(a, 360.0f);
    if (a > 180.0f) a -= 360.0f;
    if (a <= -180.0f) a += 360.0f;
    return a;
}

// Moves an angle towards a target with a first-order lag of time constant tau (follow-through):
// a <- a + (target - a) * (1 - exp(-dt / tau)). Works on the shortest way round.
inline float approachDegrees(float current, float target, float dt, float tauSeconds) {
    const float k = 1.0f - std::exp(-dt / tauSeconds);
    return wrapDegrees(current + wrapDegrees(target - current) * k);
}

// A value that eases from where it IS to a new target in `duration` seconds. Asking for a new
// target in the middle of a move starts the new move from the CURRENT value, so nothing jumps.
class EasedValue {
public:
    enum class Curve { Smoothstep, Anticipated };

    EasedValue() = default;
    EasedValue(float initial, float durationSeconds, Curve curve)
        : initial_(initial), from_(initial), to_(initial), value_(initial), duration_(durationSeconds), curve_(curve) {}

    // Start a move to `target` at time `now` (seconds). Ignored when already heading there.
    void moveTo(float target, double now) {
        if (target == to_) return;
        from_ = value_;
        to_ = target;
        start_ = now;
        moving_ = true;
    }

    void update(double now) {
        if (!moving_) return;
        const float u = clamp01(static_cast<float>((now - start_) / duration_));
        const float s = (curve_ == Curve::Anticipated) ? smoothstepAnticipated(u) : smoothstep(u);
        value_ = lerp(from_, to_, s);
        if (u >= 1.0f) {
            value_ = to_;
            moving_ = false;
        }
    }

    void reset() {
        from_ = to_ = value_ = initial_;
        start_ = 0.0;
        moving_ = false;
    }

    float value() const { return value_; }
    float target() const { return to_; }
    bool moving() const { return moving_; }

private:
    float initial_ = 0.0f;
    float from_ = 0.0f;
    float to_ = 0.0f;
    float value_ = 0.0f;
    float duration_ = 1.0f;
    double start_ = 0.0;
    bool moving_ = false;
    Curve curve_ = Curve::Smoothstep;
};

}  // namespace team24::motion
