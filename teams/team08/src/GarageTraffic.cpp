#include "GarageTraffic.h"

#include <algorithm>
#include <cmath>

#include <citylab/CityLab.h>

#include "Buildings.h"
#include "Parts.h"

namespace team08 {

using namespace citylab;

namespace {
constexpr float kQuarterCircle = 1.65685f;  // tangent length / radius for a quarter-circle Bezier
constexpr float kPickupLoopRadius = 4.5f;   // the car's path round the island
constexpr float kAisleTurnRadius = 4.0f;    // the swing into the aisle, and back into the bay
constexpr float kStraightTangent = 8.0f;    // tangent length on the straight-ish parts
constexpr float kMaxSteerDegrees = 35.0f;
constexpr float kBoomBand = 0.3f;           // half-thickness of the boom's band across the driveway

float follow(float current, float target, float dt, float seconds) {
    return current + (target - current) * (1.0f - std::exp(-dt / seconds));
}
}  // namespace

void GarageTraffic::init(const SiteLayout& layout) {
    using anim::Knot;
    using glm::vec3;
    // The empty bay 2 of the back row on the ground level (garage frame
    // x = -9.8 + 2.8 * 2, z = -10.5), lined up with the gap of bay 2 in the
    // front row, through which the car drives in and out.
    const float bayX = layout.garage.x - 4.2f, bayZ = layout.garage.z - 10.5f;
    const float frontZ = layout.garage.z + kGarageDepth * 0.5f;  // the open front of the garage
    const float aisleZ = layout.garage.z;                        // the middle of the aisle
    const float outLaneX = layout.driveX - 1.8f, inLaneX = layout.driveX + 2.0f;
    const float boomZ = layout.barrier.z;
    const vec3 pick(layout.pickup.x, 0.0f, layout.pickup.z);
    const float R = kPickupLoopRadius, tq = kQuarterCircle * kPickupLoopRadius;
    const float r = kAisleTurnRadius, ta = kQuarterCircle * kAisleTurnRadius, ts = kStraightTangent;

    legs_.assign(3, Leg{});
    // Leg A: out of the bay, through the garage, down the out lane, then a
    // quarter turn onto the turnaround to the pick-up point by the kerb.
    legs_[0].path.build({{{bayX, 0.0f, bayZ}, {0.0f, 0.0f, ts}},
                         {{bayX, 0.0f, frontZ - 4.0f}, {0.0f, 0.0f, ts}},
                         {{outLaneX, 0.0f, boomZ - 1.0f}, {0.0f, 0.0f, ts}},
                         {pick + vec3(-R, 0.0f, 0.0f), {0.0f, 0.0f, tq}},
                         {pick + vec3(0.0f, 0.0f, R), {tq, 0.0f, 0.0f}}},
                        false);
    // Leg B: on round the island, up the in lane, through the gap into the
    // garage, and a right turn into the aisle.
    legs_[1].path.build({{pick + vec3(0.0f, 0.0f, R), {tq, 0.0f, 0.0f}},
                         {pick + vec3(R, 0.0f, 0.0f), {0.0f, 0.0f, -tq}},
                         {{inLaneX, 0.0f, boomZ + 2.0f}, {0.0f, 0.0f, -ts}},
                         {{inLaneX, 0.0f, boomZ - 3.0f}, {0.0f, 0.0f, -ts}},
                         {{bayX, 0.0f, frontZ - 2.0f}, {0.0f, 0.0f, -ts}},
                         {{bayX, 0.0f, aisleZ + r}, {0.0f, 0.0f, -ta}},
                         {{bayX + r, 0.0f, aisleZ}, {ta, 0.0f, 0.0f}}},
                        false);
    // Leg C (reversing): the tangents point the way the car moves, i.e. backwards.
    legs_[2].path.build({{{bayX + r, 0.0f, aisleZ}, {-ta, 0.0f, 0.0f}},
                         {{bayX, 0.0f, aisleZ - r}, {0.0f, 0.0f, -ta}},
                         {{bayX, 0.0f, bayZ}, {0.0f, 0.0f, -ta}}},
                        false);
    legs_[2].reverse = true;

    // The timetable: durations from the lengths and the named speeds.
    legs_[0].start = kParkedSeconds;
    legs_[0].duration = legs_[0].path.length() / kCarDriveSpeed;
    legs_[1].start = legs_[0].start + legs_[0].duration + kPickupSeconds;
    legs_[1].duration = legs_[1].path.length() / kCarDriveSpeed;
    legs_[2].start = legs_[1].start + legs_[1].duration + kBeforeReverseSeconds;
    legs_[2].duration = legs_[2].path.length() / kCarReverseSpeed;
    cycle_ = legs_[2].start + legs_[2].duration + kParkedSeconds;

    // When does the car occupy the boom's line? Scan the cycle, and lift the
    // boom so that it is fully up kBoomLeadSeconds before each visit.
    boomWindows_.clear();
    bool inside = false;
    float enter = 0.0f;
    for (float t = 0.0f; t <= cycle_; t += 0.01f) {
        const Pose p = poseAt(t);
        const float yaw = glm::radians(p.yawDegrees);
        const float reach = std::abs(std::cos(yaw)) * kCarHalfLength + std::abs(std::sin(yaw)) * kCarHalfWidth;
        const bool now = p.position.z + reach > boomZ - kBoomBand && p.position.z - reach < boomZ + kBoomBand;
        if (now && !inside) enter = t;
        if (!now && inside) boomWindows_.push_back({enter - kBoomLeadSeconds - kBoomSeconds, t + kBoomTrailSeconds});
        inside = now;
    }
    reset();
}

void GarageTraffic::reset() {
    t_ = 0.0f;
    pose_ = poseAt(0.0f);
    wheelDegrees_ = steerDegrees_ = pitchDegrees_ = 0.0f;
    boom_ = boomAt(0.0f);
}

GarageTraffic::Pose GarageTraffic::poseAt(float t) const {
    const Leg* leg = &legs_.back();
    float u = 1.0f;  // fraction of the leg done
    for (const Leg& l : legs_) {
        if (t < l.start) {  // waiting before this leg: at its first point
            leg = &l;
            u = 0.0f;
            break;
        }
        if (t <= l.start + l.duration) {
            leg = &l;
            u = (t - l.start) / l.duration;
            break;
        }
    }
    const float length = leg->path.length();
    const float s = length * anim::easeInOut(u);  // eased distance along the leg
    const float param = leg->path.paramAtDistance(s);
    const glm::vec3 d = leg->path.derivative(param);
    const float sign = leg->reverse ? -1.0f : 1.0f;  // reversing: the nose points against the motion

    Pose pose;
    pose.position = leg->path.point(param);
    pose.yawDegrees = std::atan2(sign * d.x, sign * d.z) * anim::kDegPerRad;
    // s(t) = L e(u), u = t / T  ->  s'' = L e''(u) / T^2
    pose.acceleration = sign * length * anim::easeInOutBend(u) / (leg->duration * leg->duration);
    pose.curvature = sign * leg->path.groundCurvature(param);
    return pose;
}

float GarageTraffic::odometerAt(float t) const {
    float total = 0.0f;
    for (const Leg& l : legs_) {
        const float sign = l.reverse ? -1.0f : 1.0f;
        if (t <= l.start) break;
        total += sign * l.path.length() * anim::easeInOut((t - l.start) / l.duration);
    }
    return total;
}

float GarageTraffic::boomAt(float t) const {
    float degrees = 0.0f;
    for (const glm::vec2& w : boomWindows_) {  // up with one eased motion, down with another
        degrees += kBoomOpenDegrees * (anim::easeInOut((t - w.x) / kBoomSeconds) -
                                       anim::easeInOut((t - w.y) / kBoomSeconds));
    }
    return degrees;
}

void GarageTraffic::update(float dt) {
    float next = t_ + dt;
    float driven = odometerAt(std::min(next, cycle_)) - odometerAt(t_);
    if (next >= cycle_) {  // a new cycle: the car is parked at both ends, so nothing jumps
        next = std::fmod(next, cycle_);
        driven += odometerAt(next);
    }
    t_ = next;
    pose_ = poseAt(t_);
    boom_ = boomAt(t_);

    wheelDegrees_ = std::fmod(wheelDegrees_ + driven / kCarWheelRadius * anim::kDegPerRad, 360.0f);
    const float steer = std::atan(kCarWheelbase * pose_.curvature) * anim::kDegPerRad;
    steerDegrees_ = follow(steerDegrees_, std::clamp(steer, -kMaxSteerDegrees, kMaxSteerDegrees), dt,
                           kSteerFollowSeconds);
    // Braking (a < 0) dips the nose: a positive pitch about +x.
    pitchDegrees_ = follow(pitchDegrees_, -kPitchPerAcceleration * pose_.acceleration, dt, kPitchFollowSeconds);
}

void GarageTraffic::drawCar() const {
    glPushMatrix();
    glTranslatef(pose_.position.x, pose_.position.y, pose_.position.z);
    glRotatef(pose_.yawDegrees, 0.0f, 1.0f, 0.0f);
    drawMovingCar(kShopperCarColour, wheelDegrees_, steerDegrees_, pitchDegrees_);
    glPopMatrix();
}

}  // namespace team08
