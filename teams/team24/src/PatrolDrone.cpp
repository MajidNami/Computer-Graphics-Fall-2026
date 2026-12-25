#include "PatrolDrone.h"

#include <cmath>

#include <citylab/CityLab.h>

#include "MotionMath.h"
#include "PrisonTypes.h"

namespace team24 {

using namespace citylab;
namespace {

// Eight waypoints (x, y, z) in plot-local metres. Heights 22..26 m clear every roof (18 m) and keep
// 6+ m away from the 31.8 m radar spire; every point is inside the fence (|x| < 34, |z| < 42).
const std::vector<glm::vec3>& waypoints() {
    static const std::vector<glm::vec3> kWaypoints = {
        {-28.0f, 22.0f, 26.0f}, {0.0f, 26.0f, 34.0f},  {28.0f, 22.0f, 26.0f}, {31.0f, 26.0f, -8.0f},
        {24.0f, 22.0f, -38.0f}, {-4.0f, 26.0f, -40.0f}, {-30.0f, 22.0f, -34.0f}, {-32.0f, 26.0f, 2.0f},
    };
    return kWaypoints;
}

}  // namespace

PatrolDrone::PatrolDrone() : path_(BezierPath::closedCatmullRom(waypoints())) { reset(); }

void PatrolDrone::reset() {
    distance_m_ = 0.0f;
    globalT_ = 0.0f;
    speed_ = 0.0f;
    bank_deg_ = 0.0f;
    rotor_deg_ = 0.0f;
    primed_ = false;
    place();
    lastPosition_ = position_;
    const glm::vec3 tg = path_.tangentAtT(0.0f);
    yaw_deg_ = std::atan2(tg.x, tg.z) * motion::kRadToDeg;
}

void PatrolDrone::place() {
    position_ = path_.positionAtT(globalT_);
}

void PatrolDrone::update(float dt, bool constantSpeed) {
    if (dt <= 0.0f) return;
    if (constantSpeed) {
        // uniform distance per second  ->  uniform speed in m/s
        distance_m_ += drone::kCruiseSpeed_mPerS * dt;
        globalT_ = path_.tAtDistance(distance_m_);
    } else {
        // equal steps in t: the speed changes with |B'(t)|, so it is NOT uniform
        globalT_ = std::fmod(globalT_ + drone::kEqualTStepsPerS * dt, static_cast<float>(path_.segmentCount()));
        distance_m_ = 0.0f;
    }
    lastPosition_ = position_;
    place();
    speed_ = glm::length(position_ - lastPosition_) / dt;

    // heading from the derivative of the curve (horizontal part)
    const glm::vec3 tg = path_.tangentAtT(globalT_);
    const float newYaw = std::atan2(tg.x, tg.z) * motion::kRadToDeg;
    const float yawRate = motion::wrapDegrees(newYaw - yaw_deg_) / dt;  // deg/s
    yaw_deg_ = newYaw;

    // bank into the turn with a lag: forward is +z, so +x is on the left; turning towards +x (positive
    // yaw rate) lowers the +x side, which is a NEGATIVE roll about z.
    float targetBank = -drone::kBankPerYawRate_degPerDegPerS * yawRate;
    targetBank = std::max(-drone::kMaxBank_deg, std::min(drone::kMaxBank_deg, targetBank));
    bank_deg_ = motion::approachDegrees(bank_deg_, targetBank, dt, drone::kBankLag_s);

    // rotors spin faster the faster the drone flies (coordination of two parts)
    rotor_deg_ = motion::wrapDegrees(rotor_deg_ + (drone::kRotorBaseRate_degPerS +
                                                   drone::kRotorRatePerSpeed_degPerS_perMPerS * speed_) * dt);
}

void PatrolDrone::draw() const {
    glPushMatrix();
    glTranslatef(position_.x, position_.y, position_.z);
    glRotatef(yaw_deg_, 0.0f, 1.0f, 0.0f);                      // face the direction of travel (+z forward)
    glRotatef(bank_deg_, 0.0f, 0.0f, 1.0f);                     // bank into the turn
    glRotatef(drone::kNoseDown_deg, 1.0f, 0.0f, 0.0f);          // nose a little down in forward flight

    // fuselage
    glColor3fv(palette::kBarrierWhite);
    glPushMatrix();
    glScalef(0.80f, 0.34f, 1.30f);
    shapes::box(1.0f, 1.0f, 1.0f);
    glPopMatrix();
    // nose camera gimbal (red = front, so the heading is readable)
    glColor3fv(palette::kBeaconRed);
    glPushMatrix();
    glTranslatef(0.0f, -0.18f, 0.55f);
    shapes::sphere(0.16f, 8, 6);
    glPopMatrix();

    const float arm = drone::kBodySpan_m * 0.5f;
    for (int i = 0; i < 4; ++i) {
        const float sx = (i & 1) ? 1.0f : -1.0f;
        const float sz = (i & 2) ? 1.0f : -1.0f;
        const float armYaw = std::atan2(sx, sz) * motion::kRadToDeg;
        const float reach = arm * 0.7071f;  // each motor sits on a 45 degree diagonal
        // arm (a thin bar from the body to the motor)
        glColor3fv(palette::kSteelDark);
        glPushMatrix();
        glRotatef(armYaw, 0.0f, 1.0f, 0.0f);
        glTranslatef(0.0f, 0.02f, arm * 0.5f);
        glScalef(0.09f, 0.07f, arm);
        shapes::box(1.0f, 1.0f, 1.0f);
        glPopMatrix();
        // motor + rotor (level 3: the rotor turns about its own vertical axis)
        glPushMatrix();
        glTranslatef(sx * reach, 0.05f, sz * reach);
        glColor3fv(palette::kIronPicket);
        shapes::cylinder(0.11f, 0.16f, 8, true);
        glTranslatef(0.0f, 0.18f, 0.0f);
        glRotatef(((i == 0 || i == 3) ? 1.0f : -1.0f) * rotor_deg_, 0.0f, 1.0f, 0.0f);
        glColor3fv(palette::kSafetyYellow);
        glPushMatrix();
        glScalef(1.10f, 0.025f, 0.09f);
        shapes::box(1.0f, 1.0f, 1.0f);
        glPopMatrix();
        glPopMatrix();
    }
    glPopMatrix();
}

}  // namespace team24
