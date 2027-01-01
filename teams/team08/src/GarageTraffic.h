#pragma once

// Phase 2, section 3 (started by time) and the car-and-gate coordination.
//
// A shopper's car repeats one cycle of kCycle seconds:
//   1. parked, backed into a bay on the garage's ground level;
//   2. leg A: drives out of the garage and down the driveway; the boom lifts
//      before the car reaches it; the car stops at the pick-up point on the
//      turnaround by the street;
//   3. waits there while its passengers get in;
//   4. leg B: round the island, back up the driveway (the boom lifts again),
//      into the garage, and swings right into the aisle;
//   5. leg C: reverses round into its bay, as it was at the start.
// Each leg is a C1 Bezier spline, and the distance along it follows the
// easing function, so the car starts and stops gently (slow in, slow out).
// The boom's joint is eased too: it turns 80 degrees about its hinge in
// kBoomSeconds, at times worked out from the car's own timetable.
//
// The car's wheels turn by (distance) / r, the front wheels steer with the
// curvature of the path, and the body dips when the car brakes and squats
// when it pulls away (follow-through: it lags the acceleration a little).

#include <vector>

#include "Animation.h"
#include "Layout.h"

namespace team08 {

constexpr float kCarDriveSpeed = 4.0f;          // m/s, average over a forward leg (peak 1.5x = 6 m/s)
constexpr float kCarReverseSpeed = 1.6f;        // m/s, average while reversing into the bay
constexpr float kParkedSeconds = 5.0f;          // at each end of the cycle (10 s parked in all)
constexpr float kPickupSeconds = 4.0f;          // waiting at the pick-up point
constexpr float kBeforeReverseSeconds = 1.5f;   // stopped in the aisle before reversing
constexpr float kBoomSeconds = 2.0f;            // one eased lift or lowering of the boom
constexpr float kBoomLeadSeconds = 0.5f;        // the boom is up this long before the car reaches it
constexpr float kBoomTrailSeconds = 0.6f;       // and starts down this long after the car has passed
constexpr float kPitchPerAcceleration = 1.2f;   // degrees of nose dip per m/s^2 of braking
constexpr float kPitchFollowSeconds = 0.25f;    // how quickly the body catches up with the acceleration
constexpr float kSteerFollowSeconds = 0.15f;
constexpr float kCarWheelRadius = 0.33f;        // m (as in drawCar)
constexpr float kCarWheelbase = 2.7f;           // m
constexpr float kCarHalfLength = 2.1f, kCarHalfWidth = 0.9f;

class GarageTraffic {
public:
    void init(const SiteLayout& layout);
    void update(float dt);
    void reset();
    void drawCar() const;

    float boomDegrees() const { return boom_; }
    float cycleSeconds() const { return cycle_; }
    float legLength(int i) const { return legs_[i].path.length(); }
    float legSeconds(int i) const { return legs_[i].duration; }

private:
    struct Leg {
        anim::BezierPath path;
        float start = 0.0f, duration = 0.0f;  // seconds into the cycle
        bool reverse = false;                 // the car backs along this leg
    };
    struct Pose {
        glm::vec3 position{0.0f};
        float yawDegrees = 0.0f;   // Ry(yaw) turns the car's nose (+z) onto its heading
        float acceleration = 0.0f; // m/s^2 along the heading
        float curvature = 0.0f;    // 1/m, positive when the car turns to its left
    };
    Pose poseAt(float t) const;
    float odometerAt(float t) const;  // signed distance driven since the start of the cycle
    float boomAt(float t) const;

    std::vector<Leg> legs_;
    float cycle_ = 1.0f;
    std::vector<glm::vec2> boomWindows_;  // (start lifting, start lowering), seconds into the cycle

    // State, changed only in update() and read by drawCar().
    float t_ = 0.0f;
    Pose pose_;
    float wheelDegrees_ = 0.0f, steerDegrees_ = 0.0f, pitchDegrees_ = 0.0f, boom_ = 0.0f;
};

}  // namespace team08
