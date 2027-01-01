#pragma once

// Phase 2, section 2: the moving hierarchy. A small Ferris wheel on the mall
// roof, beside the glass dome, seen from the street gate.
//
//   Roof frame        M_roof   = T(mall) . Ry(yaw) . T(0, 14, 0)          (from the mall, phase 1)
//   └─ Base           M_base   = M_roof . T(16.5, 0, -2.5)               platform, A-frames, axle
//      └─ Wheel       M_wheel  = M_base . T(0, hubY, 0) . Rz(theta(t))   joint 1: theta = w t
//         └─ Gondola  M_k      = M_wheel . Rz(45 k) . T(R, 0, 0) . Rz(-(theta + 45 k))
//                                                                   joint 2: keeps the cabin upright
//
// Each gondola's joint turns it back by exactly the angle its parents turned
// it, so the cabins stay level while they ride round (360 degrees per turn
// for both joints).

#include <citylab/CityLab.h>

#include "Layout.h"

namespace team08 {

constexpr float kWheelRpm = 1.2f;                                // turns per minute (7.2 degrees per second)
constexpr float kWheelDegreesPerSecond = kWheelRpm * 360.0f / 60.0f;
constexpr float kWheelRadius = 6.5f;                             // metres, to the gondola pivots
constexpr int kWheelGondolas = 8;

class FerrisWheel {
public:
    void init();  // compiles the rigid parts (base, wheel, gondolas) into display lists
    void update(float dt);
    void reset() { theta_ = 0.0f; }
    void draw(const SiteLayout& layout) const;  // all three levels, from the plot frame
    float theta() const { return theta_; }

private:
    float theta_ = 0.0f;  // degrees, joint 1
    GLuint base_ = 0, wheel_ = 0, gondolas_ = 0;  // gondolas_: kGondolaStyles lists in a row
};

}  // namespace team08
