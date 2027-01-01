// The wind over the plot. MyZone updates it first each frame; flags and
// fountain spray both read it, so they always agree.
#pragma once

#include <cmath>

#include <glm/glm.hpp>

#include "Motion.h"

namespace team09 {

class Wind {
public:
    // Direction and strength drift slowly with time (no random jumps).
    void update(float time) {
        headingDeg_ = wave(time, kMeanHeadingDeg, kHeadingSwingDeg, kHeadingPeriodS, 0.0f);
        speed_ = wave(time, kMeanSpeed, kGustSpeed, kGustPeriodS, 1.0f);
    }
    void reset() { update(0.0f); }

    // Where the wind blows towards, in the xz plane, in m/s.
    glm::vec3 velocity() const {
        const float a = glm::radians(headingDeg_);
        return {speed_ * std::sin(a), 0.0f, speed_ * std::cos(a)};
    }
    float speed() const { return speed_; }  // m/s
    float headingDeg() const { return headingDeg_; }

private:
    static constexpr float kMeanHeadingDeg = 110.0f;  // 0 = towards +z, 90 = towards +x
    static constexpr float kHeadingSwingDeg = 30.0f;
    static constexpr float kHeadingPeriodS = 27.0f;
    static constexpr float kMeanSpeed = 2.5f;          // m/s, a light breeze
    static constexpr float kGustSpeed = 1.5f;
    static constexpr float kGustPeriodS = 11.0f;
    float headingDeg_ = kMeanHeadingDeg;
    float speed_ = kMeanSpeed;
};

}  // namespace team09
