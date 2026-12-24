#pragma once
#include <algorithm>
#include <cmath>

namespace team22 {
inline float eased(float u) {
    const float t = std::clamp(u, 0.f, 1.f);
    return t*t*(3-2*t);
}

// A reversible movement starts at its current value, never at the old endpoint.
class BarrierMotion {
public:
    static constexpr float openDegrees = 78.f;
    static constexpr float travelSeconds = 2.2f;
    void toggle() {
        open_ = !open_;
        start_ = angle_;
        elapsed_ = 0;
    }
    void update(float dt) {
        elapsed_ = std::min(travelSeconds, elapsed_ + std::max(0.f, dt));
        const float target = open_ ? openDegrees : 0.f;
        angle_ = start_ + (target-start_)*eased(elapsed_/travelSeconds);
    }
    float angle() const { return angle_; }
    void reset() { *this = BarrierMotion{}; }
private:
    bool open_ = false;
    float start_ = 0, angle_ = 0, elapsed_ = 0;
};

inline float repeatingEase(double seconds, float cycleSeconds, float start,
                           float duration, float closeStart) {
    const float phase = float(std::fmod(seconds, cycleSeconds));
    return eased((phase-start)/duration) * (1-eased((phase-closeStart)/duration));
}
}
