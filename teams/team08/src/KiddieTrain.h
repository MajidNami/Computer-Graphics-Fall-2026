#pragma once

// Phase 2, section 4: the Bezier path. A trackless kiddie train (an engine
// and two open carriages) gives children rides on a closed loop round the
// fountain plaza and up the boulevard. The loop is six cubic Bezier segments
// built from knots with shared tangents (C1 at every joint, the last one to
// the first included); key P shows the curve and its control polygons.
//
// The engine's parameter u advances by equal steps per second, so it runs
// faster on the long straight-ish segments and slows in the tight turn by
// the gate (allowed: "equal steps in t"). The carriages keep a fixed distance
// behind it along the curve (arc-length table), every car faces along the
// derivative B'(u), and all the wheels turn by (distance travelled) / r.

#include <citylab/CityLab.h>

#include "Animation.h"
#include "Layout.h"

namespace team08 {

constexpr float kTrainAverageSpeed = 2.0f;   // m/s over a lap (1.1 m/s in the tight turn, 3.3 m/s at most)
constexpr float kTrainWheelRadius = 0.25f;   // m
constexpr int kTrainCarriages = 2;

class KiddieTrain {
public:
    // Builds the path from the fountain's position, and compiles the rigid
    // bodies of the cars and one wheel into display lists.
    void init(const SiteLayout& layout);
    void update(float dt);
    void reset();
    void draw() const;
    void drawPath() const;  // key P: curve, control polygons, and the B(0.5) check sphere

    const anim::BezierPath& path() const { return path_; }
    float parametersPerSecond() const { return rate_; }

private:
    anim::BezierPath path_;
    float rate_ = 0.0f;         // du/dt in segments per second
    float u_ = 0.0f;            // the engine's parameter
    float wheelDegrees_ = 0.0f;
    GLuint engine_ = 0, carriages_ = 0, wheel_ = 0;  // carriages_: kTrainCarriages lists in a row
};

}  // namespace team08
