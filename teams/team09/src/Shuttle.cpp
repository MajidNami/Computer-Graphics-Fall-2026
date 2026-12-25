// Hotel shuttle. Each frame:
//   v moves towards the allowed speed (limited acceleration and braking)
//   s += v dt;  pos = B(s), heading from B'(s)
//   wheel angle += v dt / r
// Allowed speed = cruise speed, lowered for tight curves, and zero just
// before the arm when the barrier is down.
#include "Shuttle.h"

#include <algorithm>
#include <cmath>

#include "Draw.h"
#include "Motion.h"

namespace team09 {
namespace {

using namespace palette;
namespace shapes = citylab::shapes;

constexpr float kCruise = 6.0f;          // m/s (about 22 km/h inside the hotel grounds)
constexpr float kAccel = 1.5f;           // m/s^2
constexpr float kBrake = 2.5f;           // m/s^2, comfortable braking
constexpr float kLookAhead = 20.0f;      // m of path checked for curves
constexpr float kLookStep = 0.5f;
constexpr float kHalfLength = 2.4f;      // the van is 4.8 m long
constexpr float kStopMargin = 1.5f;      // stops this far before the arm
constexpr float kHoldZone = 6.0f;        // closer than this to the arm, the barrier waits
constexpr float kWheelRadius = 0.36f;
constexpr float kPitchPerAccel = 0.9f;   // degrees of body pitch per m/s^2
constexpr float kPitchResponse = 4.0f;   // 1/s, how fast the body settles
constexpr float kBarrierLane = 2.0f;     // lanes at x = +-2
constexpr Color kBody{0.95f, 0.95f, 0.93f};

// Forward distance from a to b along a loop of length L.
float ahead(float a, float b, float L) {
    float d = std::fmod(b - a, L);
    return d < 0.0f ? d + L : d;
}

void drawWheel(float spinDeg) {
    glRotatef(spinDeg, 1.0f, 0.0f, 0.0f);          // roll about the axle (x)
    glPushMatrix();
    glRotatef(90.0f, 0.0f, 0.0f, 1.0f);            // the cylinder's axis (y) onto x
    glTranslatef(0.0f, -0.13f, 0.0f);
    setColor(kCharcoal);
    shapes::cylinder(kWheelRadius, 0.26f, 10);
    glPopMatrix();
    block(kSteel, 0.0f, 0.0f, 0.0f, 0.28f, 0.08f, 0.5f);  // hub bar, shows the spin
}

void drawVan() {
    block(kCharcoal, 0.0f, 0.42f, 0.0f, 1.9f, 0.25f, 4.6f);
    block(kBody, 0.0f, 1.25f, -0.1f, 2.0f, 1.45f, 4.4f);
    block(kBody, 0.0f, 0.95f, 2.0f, 2.0f, 0.85f, 0.6f);
    block(kGlass, 0.0f, 1.55f, 1.75f, 1.8f, 0.6f, 0.1f);
    for (float side : {-1.0f, 1.0f}) {
        block(kGlass, side * 1.0f, 1.55f, -0.3f, 0.04f, 0.55f, 3.2f);
        block(kTeal, side * 1.0f, 0.9f, -0.1f, 0.04f, 0.18f, 4.4f);
        lamp(kWarmLight, side * 0.7f, 0.95f, 2.31f, 0.35f, 0.15f, 0.04f, 0.8f);
        lamp(kCoral, side * 0.8f, 1.0f, -2.31f, 0.25f, 0.2f, 0.04f, 0.6f);
    }
    block(kGold, 0.0f, 2.05f, -0.4f, 1.2f, 0.18f, 0.5f);              // HOTEL sign on the roof
}

}  // namespace

void Shuttle::init(citylab::Context& ctx) {
    (void)ctx;
    // Where the path crosses the barrier line: in on x = +2, out on x = -2.
    // (Environment puts the barrier 9.2 m inside the gate.)
    const float z = ctx.plot().depth * 0.5f - 9.2f;
    crossing_[0] = path_->distanceTo({kBarrierLane, z});
    crossing_[1] = path_->distanceTo({-kBarrierLane, z});
    reset();
}

void Shuttle::reset() {
    mode_ = Mode::Normal;
    param_ = 0.0f;

    s_ = 0.0f;
    speed_ = kCruise * 0.5f;  // already rolling at the start
    wheelDeg_ = 0.0f;
    pitchDeg_ = 0.0f;
    pos_ = path_->point(s_);
    dir_ = path_->direction(s_);
}

float Shuttle::allowedSpeed() const {
    const float L = path_->length();
    float v = kCruise;
    // Curves ahead: arrive at each one slow enough, braking at kBrake on the way.
    for (float d = 0.0f; d <= kLookAhead; d += kLookStep)
        v = std::min(v, std::sqrt(path_->speedLimit(s_ + d) * path_->speedLimit(s_ + d) + 2.0f * kBrake * d));
    // Barrier down: stop with the nose kStopMargin before the arm.
    if (barrier_ && !barrier_->open()) {
        for (float c : crossing_) {
            const float toArm = ahead(s_, c, L) - kHalfLength;  // from the nose to the arm
            if (toArm < 0.0f) continue;  // already under the arm (it closed behind us): drive on
            const float gap = std::max(toArm - kStopMargin, 0.0f);
            if (gap < kLookAhead) v = std::min(v, std::sqrt(2.0f * kBrake * gap));
        }
    }
    return v;
}

bool Shuttle::underBarrier() const {
    const float L = path_->length();
    for (float c : crossing_) {
        const float d = ahead(s_, c, L);  // how far ahead the arm is
        if (d < kHoldZone + kHalfLength || d > L - kHalfLength - 1.0f) return true;
    }
    return false;
}

void Shuttle::update(const citylab::Frame& frame) {
    const float dt = frame.dt;
    const float before = speed_;
    const glm::vec2 from = pos_;
    if (mode_ == Mode::EqualSteps) {
        const float segments = static_cast<float>(path_->segmentCount());
        param_ = std::fmod(param_ + dt * segments * kCruise / path_->length(), segments);
        s_ = path_->distanceAt(param_);
        pos_ = path_->pointAtParameter(param_);
        dir_ = path_->directionAtParameter(param_);
        speed_ = dt > 0.0f ? glm::length(pos_ - from) / dt : 0.0f;
    } else {
        if (mode_ == Mode::ConstantSpeed) {
            speed_ = kCruise;
        } else {
            const float target = allowedSpeed();
            speed_ = std::clamp(target, speed_ - kBrake * 1.6f * dt, speed_ + kAccel * dt);
            speed_ = std::max(speed_, 0.0f);
        }
        s_ = std::fmod(s_ + speed_ * dt, path_->length());
        pos_ = path_->point(s_);
        dir_ = path_->direction(s_);
    }
    wheelDeg_ = std::fmod(wheelDeg_ + glm::degrees(glm::length(pos_ - from) / kWheelRadius), 360.0f);
    const float accel = dt > 0.0f ? (speed_ - before) / dt : 0.0f;
    const float pitchTarget = std::clamp(-accel * kPitchPerAccel, -3.0f, 3.0f);
    pitchDeg_ += (pitchTarget - pitchDeg_) * std::min(1.0f, kPitchResponse * dt);
}


void Shuttle::draw(const citylab::Context& ctx) const {
    (void)ctx;
    glPushMatrix();
    glTranslatef(pos_.x, 0.0f, pos_.y);                                 // on the path
    glRotatef(glm::degrees(std::atan2(dir_.x, dir_.y)), 0.0f, 1.0f, 0.0f);  // nose (+z) along B'(s)
    for (float x : {-0.95f, 0.95f})
        for (float z : {-1.5f, 1.5f}) {
            glPushMatrix();
            glTranslatef(x, kWheelRadius, z);
            drawWheel(wheelDeg_);
            glPopMatrix();
        }
    glTranslatef(0.0f, kWheelRadius, 0.0f);                            // body pivots at axle height
    glRotatef(pitchDeg_, 1.0f, 0.0f, 0.0f);
    glTranslatef(0.0f, -kWheelRadius, 0.0f);
    drawVan();
    glPopMatrix();
}

void Shuttle::onKey(int key) {
    if (key != 'v') return;
    if (mode_ == Mode::Normal) {
        mode_ = Mode::ConstantSpeed;
    } else if (mode_ == Mode::ConstantSpeed) {
        mode_ = Mode::EqualSteps;
        param_ = path_->parameterAt(s_);
    } else {
        mode_ = Mode::Normal;
    }
}

}  // namespace team09
