#include "Crane.h"

#include <cmath>

#include "Fixtures.h"
#include "Palette.h"
#include "Primitives.h"

namespace team29 {

using namespace citylab;

namespace {

constexpr float kPi = 3.14159265358979f;

}  // namespace

void BaleCrane::reset(const glm::vec3& basePos) {
    base_ = basePos;
    update(0.0);
}

void BaleCrane::update(double time) {
    // Smooth continuous periodic joint angles (zero jumps, all 3 joints active).
    const float phase = 2.0f * kPi * static_cast<float>(time) / kCyclePeriod;
    turretYawDeg_ = kTurretSweepDeg * std::sin(phase);

    // Boom and forearm oscillate at 2x frequency so the crane dips at each end
    // of the sweep and rises cleanly across the middle (natural arc motion).
    const float lift01 = 0.5f + 0.5f * std::cos(2.0f * phase);
    boomPitchDeg_ = kBoomMinDeg + (kBoomMaxDeg - kBoomMinDeg) * lift01;
    forearmPitchDeg_ = kForearmMinDeg + (kForearmMaxDeg - kForearmMinDeg) * (1.0f - lift01);
}

void BaleCrane::draw() const {
    // Level 0 (Root): crane base in plot frame. Moving base_ moves the entire
    // crane together with all its animated child frames.
    glPushMatrix();
    glTranslatef(base_.x, base_.y, base_.z);

    // Concrete plinth & steel pedestal column
    paint(palette::kConcrete);
    prim::blockOnGround(2.4f, 0.45f, 2.4f);
    paint(palette::kSteelDark);
    glPushMatrix();
    glTranslatef(0.0f, 0.45f, 0.0f);
    shapes::cylinder(0.65f, kPedestalHeight - 0.45f, 14);
    glPopMatrix();

    // Level 1 (Joint 1): rotating turret slewing about +y
    glTranslatef(0.0f, kPedestalHeight, 0.0f);
    glRotatef(turretYawDeg_, 0.0f, 1.0f, 0.0f);

    // Slewing ring, operator cab and counterweight
    paint(palette::kSafetyYellow);
    prim::blockOnGround(1.6f, 0.35f, 1.5f);
    glPushMatrix();
    glTranslatef(-0.55f, 0.35f, 0.0f);
    paint(palette::kRecycleGreen);
    prim::blockOnGround(1.1f, 1.25f, 1.3f);  // housing & counterweight
    paint(palette::kSteelDark);
    glTranslatef(-0.62f, 0.25f, 0.0f);
    prim::blockOnGround(0.28f, 0.75f, 1.2f);
    glPopMatrix();

    // Operator glass cabin on the side of the turret
    glPushMatrix();
    glTranslatef(0.35f, 0.35f, 0.72f);
    paint(palette::kFrame);
    prim::blockOnGround(1.0f, 1.35f, 0.85f);
    paint(palette::kGlass);
    glTranslatef(0.12f, 0.75f, 0.0f);
    prim::block(0.84f, 0.7f, 0.88f);
    glPopMatrix();

    // Shoulder bracket
    paint(palette::kSteelDark);
    glPushMatrix();
    glTranslatef(0.0f, kShoulderOffsetY, 0.0f);
    prim::block(0.45f, 0.55f, 0.7f);
    glPopMatrix();

    // Level 2 (Joint 2): main boom pitching about +z at the shoulder
    glTranslatef(0.0f, kShoulderOffsetY, 0.0f);
    glRotatef(boomPitchDeg_, 0.0f, 0.0f, 1.0f);

    // Boom girder along +x from 0 to kBoomLength
    paint(palette::kSafetyYellow);
    glPushMatrix();
    glTranslatef(0.5f * kBoomLength, 0.0f, 0.0f);
    prim::block(kBoomLength, 0.36f, 0.34f);
    glPopMatrix();
    // Hydraulic cylinder accent along the underside
    paint(palette::kSteel);
    glPushMatrix();
    glTranslatef(0.42f * kBoomLength, -0.26f, 0.0f);
    prim::block(0.55f * kBoomLength, 0.12f, 0.12f);
    glPopMatrix();

    // Elbow pivot drum
    paint(palette::kSteelDark);
    glPushMatrix();
    glTranslatef(kBoomLength, 0.0f, 0.0f);
    prim::block(0.38f, 0.38f, 0.46f);
    glPopMatrix();

    // Level 3 (Joint 3): forearm pitching about +z at the elbow
    glTranslatef(kBoomLength, 0.0f, 0.0f);
    glRotatef(forearmPitchDeg_, 0.0f, 0.0f, 1.0f);

    paint(palette::kRecycleGreen);
    glPushMatrix();
    glTranslatef(0.5f * kForearmLength, 0.0f, 0.0f);
    prim::block(kForearmLength, 0.28f, 0.26f);
    glPopMatrix();

    // Level 4 (End-effector): counter-levelled vertical grapple + carried bale
    // Counter-rotating by -(boomPitch + forearmPitch) keeps the cable vertical
    // while its tip sweeps a natural 3D arc (Animation Principle: Arcs).
    glTranslatef(kForearmLength, 0.0f, 0.0f);
    glRotatef(-(boomPitchDeg_ + forearmPitchDeg_), 0.0f, 0.0f, 1.0f);

    paint(palette::kSteelDark);
    glPushMatrix();
    glTranslatef(0.0f, -0.45f, 0.0f);
    prim::block(0.10f, 0.90f, 0.10f);  // suspension rod
    glPopMatrix();

    // Spreader bar and two clamping jaws
    glTranslatef(0.0f, -0.95f, 0.0f);
    paint(palette::kSafetyYellow);
    prim::block(1.25f, 0.14f, 0.36f);
    paint(palette::kSteelDark);
    for (const float s : {-1.0f, 1.0f}) {
        glPushMatrix();
        glTranslatef(s * 0.58f, -0.42f, 0.0f);
        prim::block(0.08f, 0.80f, 0.30f);
        glPopMatrix();
    }

    // Carried compressed plastic bale hanging between the jaws
    glPushMatrix();
    glTranslatef(0.0f, -0.82f, 0.0f);
    fixtures::bale(Stream::Plastic);
    glPopMatrix();

    glPopMatrix();  // pop root crane frame
}

}  // namespace team29
