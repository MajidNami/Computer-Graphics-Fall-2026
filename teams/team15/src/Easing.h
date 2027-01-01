#pragma once
// Easing helpers shared by every timed motion of the plot (phase 2).
#include <algorithm>
#include <cmath>

namespace team15 {

inline constexpr float kPi = 3.14159265358979323846f;
inline constexpr float kDegPerRad = 180.0f / kPi;

// Smoothstep s(u) = 3u^2 - 2u^3. It gives s(0)=0, s(1)=1 and s'(0)=s'(1)=0,
// so a motion driven by it starts slowly and stops slowly.
inline float smoothstep(float u) {
    u = std::clamp(u, 0.0f, 1.0f);
    return u * u * (3.0f - 2.0f * u);
}

// Derivative of smoothstep: s'(u) = 6u(1-u).
inline float smoothstepSlope(float u) {
    u = std::clamp(u, 0.0f, 1.0f);
    return 6.0f * u * (1.0f - u);
}

// A part that moves between 0 and 1 when a key is pressed. A second press in
// the middle of the motion starts from the current value, so nothing jumps.
class EasedMove {
public:
    explicit EasedMove(float fullSeconds = 1.0f) : fullSeconds_(fullSeconds) {}

    float value() const { return value_; }
    float target() const { return to_; }
    bool moving() const { return moving_; }

    void retarget(float target, double now) {
        from_ = value_;
        to_ = target;
        start_ = now;
        // A shorter remaining distance takes proportionally less time.
        duration_ = fullSeconds_ * std::fabs(to_ - from_);
        moving_ = duration_ > 0.0f;
        if (!moving_) value_ = to_;
    }
    void toggle(double now) { retarget(to_ > 0.5f ? 0.0f : 1.0f, now); }

    void update(double now) {
        if (!moving_) return;
        const float u = static_cast<float>((now - start_) / duration_);
        if (u >= 1.0f) {
            value_ = to_;
            moving_ = false;
        } else {
            value_ = from_ + (to_ - from_) * smoothstep(u);
        }
    }
    void reset() {
        value_ = from_ = to_ = 0.0f;
        start_ = 0.0;
        duration_ = 0.0f;
        moving_ = false;
    }

private:
    float fullSeconds_;
    float value_ = 0.0f, from_ = 0.0f, to_ = 0.0f, duration_ = 0.0f;
    double start_ = 0.0;
    bool moving_ = false;
};

// A repeating motion: wait at 0, ease up to 1, wait at 1, ease back to 0.
// It is a pure function of time, so F8 (time back to 0) restarts it.
struct HoldMoveCycle {
    float holdLowSeconds, riseSeconds, holdHighSeconds, fallSeconds;

    float periodSeconds() const { return holdLowSeconds + riseSeconds + holdHighSeconds + fallSeconds; }

    float value(double timeSeconds) const {
        float x = static_cast<float>(std::fmod(timeSeconds, static_cast<double>(periodSeconds())));
        if (x < holdLowSeconds) return 0.0f;
        x -= holdLowSeconds;
        if (x < riseSeconds) return smoothstep(x / riseSeconds);
        x -= riseSeconds;
        if (x < holdHighSeconds) return 1.0f;
        x -= holdHighSeconds;
        return 1.0f - smoothstep(x / fallSeconds);
    }
};

}  // namespace team15
