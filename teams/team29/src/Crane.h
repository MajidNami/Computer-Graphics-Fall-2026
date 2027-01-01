#pragma once

// Section 2: Hierarchical animated bale-handling crane in the industrial yard.
// 4 nested levels, 3 simultaneous joints (turret yaw, boom pitch, forearm
// pitch), plus a counter-levelled grapple carrying a recycled plastic bale
// along a smooth arc. All motion comes purely from the OpenGL matrix stack.

#include <citylab/CityLab.h>

namespace team29 {

class BaleCrane {
public:
    // Named geometric and motion constants (metres, degrees, seconds).
    static constexpr float kPedestalHeight = 2.4f;   // m
    static constexpr float kShoulderOffsetY = 0.6f;  // m above turret base
    static constexpr float kBoomLength = 3.6f;       // m
    static constexpr float kForearmLength = 2.6f;    // m

    static constexpr float kCyclePeriod = 12.0f;     // s per full sweep
    static constexpr float kTurretSweepDeg = 55.0f;  // +/-55 deg = 110 deg total
    static constexpr float kBoomMinDeg = 25.0f;      // deg
    static constexpr float kBoomMaxDeg = 60.0f;      // deg (35 deg range)
    static constexpr float kForearmMinDeg = -85.0f;  // deg
    static constexpr float kForearmMaxDeg = -40.0f;  // deg (45 deg range)

    void reset(const glm::vec3& basePos);
    void update(double time);
    void draw() const;

    const glm::vec3& base() const { return base_; }
    float turretYawDeg() const { return turretYawDeg_; }
    float boomPitchDeg() const { return boomPitchDeg_; }
    float forearmPitchDeg() const { return forearmPitchDeg_; }

private:
    glm::vec3 base_{-11.0f, 0.0f, -23.0f};
    float turretYawDeg_ = 0.0f;
    float boomPitchDeg_ = 42.5f;
    float forearmPitchDeg_ = -62.5f;
};

}  // namespace team29
