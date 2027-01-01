#pragma once

// Phase 2 - a patrol drone that flies a closed cubic Bezier loop over the compound.
//
// The loop is a closed Catmull-Rom spline through kWaypoints, converted to one cubic Bezier segment
// per span (C1 at every joint, including last -> first). Heading comes from the derivative B'(t);
// the drone banks into turns with a lag (follow-through); its rotors spin faster the faster it flies.

#include <vector>

#include <glm/glm.hpp>

#include "BezierPath.h"

namespace team24 {

namespace drone {
constexpr float kCruiseSpeed_mPerS = 7.0f;       // believable for a large patrol UAV (5..10 m/s)
constexpr float kRotorBaseRate_degPerS = 1500.0f;
constexpr float kRotorRatePerSpeed_degPerS_perMPerS = 90.0f;  // rotor rate grows with ground speed
constexpr float kBankPerYawRate_degPerDegPerS = 0.9f;
constexpr float kMaxBank_deg = 18.0f;
constexpr float kBankLag_s = 0.35f;              // time constant of the bank (follow-through)
constexpr float kNoseDown_deg = 6.0f;
constexpr float kEqualTStepsPerS = 0.18f;        // segments per second in the "equal steps in t" mode
constexpr float kBodySpan_m = 2.6f;              // rotor-to-rotor distance
}  // namespace drone

class PatrolDrone {
public:
    PatrolDrone();

    void update(float dt, bool constantSpeed);
    void reset();

    void draw() const;                 // the aircraft (opaque)
    void drawPath() const { path_.drawOverlay(); }
    glm::vec3 position() const { return position_; }
    float speed_mPerS() const { return speed_; }
    float yawDeg() const { return yaw_deg_; }
    const BezierPath& path() const { return path_; }

private:
    void place();

    BezierPath path_;
    float distance_m_ = 0.0f;   // arc length travelled (constant-speed mode)
    float globalT_ = 0.0f;      // path parameter, segment index + local t
    glm::vec3 position_{0.0f};
    glm::vec3 lastPosition_{0.0f};
    float speed_ = 0.0f;
    float yaw_deg_ = 0.0f;
    float bank_deg_ = 0.0f;
    float rotor_deg_ = 0.0f;
    bool primed_ = false;
};

}  // namespace team24
