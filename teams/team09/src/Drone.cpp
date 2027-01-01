#include "Drone.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "Draw.h"
#include "Motion.h"

namespace team09 {
namespace {

using namespace palette;
namespace shapes = citylab::shapes;

constexpr int kWaypointCount = 6;
constexpr float kOrbitRadius = 20.0f;
constexpr float kHeights[kWaypointCount] = {11.0f, 14.0f, 17.0f, 13.0f, 16.0f, 12.0f};

constexpr float kCruiseSpeed = 5.0f;
constexpr float kGravity = 9.81f;
constexpr float kMaxBankDeg = 25.0f;
constexpr float kBankResponse = 3.0f;
constexpr float kForwardTiltDeg = 6.0f;
constexpr float kRotorDegPerS = 1440.0f;

constexpr float kArmLength = 1.3f;
constexpr float kRotorOffset = 0.46f;
constexpr float kBladeLength = 0.62f;

std::vector<glm::vec3> waypoints(float centreZ) {
    std::vector<glm::vec3> w;
    for (int i = 0; i < kWaypointCount; ++i) {
        const float angle = kTwoPi * i / kWaypointCount;
        w.push_back({kOrbitRadius * std::cos(angle), kHeights[i], centreZ + kOrbitRadius * std::sin(angle)});
    }
    return w;
}

void drawRotor(float spinDeg) {
    glRotatef(spinDeg, 0.0f, 1.0f, 0.0f);
    block(kCharcoal, 0.0f, 0.0f, 0.0f, 0.08f, 0.08f, 0.08f);
    block(kSteel, 0.0f, 0.06f, 0.0f, kBladeLength, 0.015f, 0.06f);
    block(kSteel, 0.0f, 0.06f, 0.0f, 0.06f, 0.015f, kBladeLength);
}

}  // namespace

void Drone::init(citylab::Context& ctx) {
    path_.build(waypoints(centreZ_));
    ctx.log("drone path: " + std::to_string(path_.segmentCount()) + " Bezier segments from Catmull-Rom, " +
            std::to_string(path_.length()) + " m, C1 error " + std::to_string(path_.continuityError()) + " m");
    reset();
}

void Drone::reset() {
    s_ = 0.0f;
    pos_ = path_.point(s_);
    const glm::vec3 d = path_.direction(s_);
    yawDeg_ = glm::degrees(std::atan2(d.x, d.z));
    rollDeg_ = 0.0f;
    pitchDeg_ = kForwardTiltDeg;
    rotorDeg_ = 0.0f;
}

void Drone::onKey(int key) {
    (void)key;
}

void Drone::update(const citylab::Frame& frame) {
    const float dt = frame.dt;
    s_ = std::fmod(s_ + kCruiseSpeed * dt, path_.length());
    pos_ = path_.point(s_);
    const glm::vec3 d = path_.direction(s_);
    const float yaw = glm::degrees(std::atan2(d.x, d.z));
    if (dt > 0.0f) {
        const float turnDeg = std::remainder(yaw - yawDeg_, 360.0f);
        const float yawRate = glm::radians(turnDeg) / dt;
        const float bank =
            std::clamp(-glm::degrees(std::atan2(kCruiseSpeed * yawRate, kGravity)), -kMaxBankDeg, kMaxBankDeg);
        rollDeg_ += (bank - rollDeg_) * std::min(1.0f, kBankResponse * dt);
    }
    yawDeg_ = yaw;
    rotorDeg_ = std::fmod(rotorDeg_ + kRotorDegPerS * dt, 360.0f);
}

void Drone::draw(const citylab::Context& ctx) const {
    (void)ctx;
    glPushMatrix();
    glTranslatef(pos_.x, pos_.y, pos_.z);
    glRotatef(yawDeg_, 0.0f, 1.0f, 0.0f);
    glRotatef(rollDeg_, 0.0f, 0.0f, 1.0f);
    glRotatef(pitchDeg_, 1.0f, 0.0f, 0.0f);
    block(kCharcoal, 0.0f, 0.0f, 0.0f, 0.34f, 0.12f, 0.5f);
    block(kCoral, 0.0f, 0.02f, 0.27f, 0.14f, 0.08f, 0.06f);
    block(kWhite, 0.0f, 0.075f, 0.0f, 0.3f, 0.03f, 0.44f);
    glPushMatrix();
    glRotatef(45.0f, 0.0f, 1.0f, 0.0f);
    block(kSlate, 0.0f, 0.0f, 0.0f, kArmLength, 0.05f, 0.06f);
    glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
    block(kSlate, 0.0f, 0.0f, 0.0f, kArmLength, 0.05f, 0.06f);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(0.0f, -0.12f, 0.18f);
    setColor(kCharcoal);
    shapes::sphere(0.1f, 6, 4);
    glPopMatrix();
    for (int i = 0; i < kRotors; ++i) {
        const float x = (i % 2 == 0 ? 1.0f : -1.0f) * kRotorOffset;
        const float z = (i < 2 ? 1.0f : -1.0f) * kRotorOffset;
        glPushMatrix();
        glTranslatef(x, 0.05f, z);
        drawRotor(rotorDeg_ * (i == 0 || i == 3 ? 1.0f : -1.0f));
        glPopMatrix();
    }
    glPopMatrix();
}

}  // namespace team09
