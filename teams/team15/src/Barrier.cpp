#include "RailMotion.h"

namespace team15 {
namespace {
constexpr float openAngleDeg = 80.0f;     // how far the arm lifts
constexpr float armLengthMeters = 3.7f;   // spans the 3.1 m ramp plus the posts
constexpr float hingeHeightMeters = 1.05f;
constexpr float hingeOffsetFromRampMeters = 2.0f;
constexpr float rampMouthGapMeters = 0.9f;  // distance past the bottom of the ramp
constexpr int stripeCount = 6;
}  // namespace

void Barrier::init(const Layout& l) {
    // The hinge post stands beside the foot of the pedestrian ramp.
    const float rampFootZ = l.platformZ() + Layout::halfPlatformDepth + Layout::rampLength;
    hinge_ = glm::vec3(l.rampX() + hingeOffsetFromRampMeters, hingeHeightMeters, rampFootZ + rampMouthGapMeters);
    reset();
}

void Barrier::update(const citylab::Frame& frame) {
    now_ = frame.time;
    move_.update(now_);
}

void Barrier::reset() {
    move_.reset();
    now_ = 0.0;
}

void Barrier::draw() const {
    // Fixed parts: footing, post and the hinge housing.
    box(hinge_.x + 0.3f, 0.05f, hinge_.z, 0.9f, 0.1f, 0.8f, paving);
    box(hinge_.x + 0.3f, 0.6f, hinge_.z, 0.5f, 1.1f, 0.5f, navy);
    box(hinge_.x + 0.3f, 1.2f, hinge_.z, 0.56f, 0.1f, 0.56f, yellow);

    // The arm is modelled about its own centre, hinge at its +x end.
    const float hingeInArm = armLengthMeters / 2.0f;
    place(hinge_.x - hingeInArm, hinge_.y, hinge_.z);  // closed position: arm lies across the ramp
    glTranslatef(hingeInArm, 0, 0);                    // T(p): hinge back to its place
    glRotatef(-openAngleDeg * move_.value(), 0, 0, 1); // R: lift about the hinge (z axis)
    glTranslatef(-hingeInArm, 0, 0);                   // T(-p): hinge to the origin
    box(0, 0, 0, armLengthMeters, 0.14f, 0.12f, white);
    for (int i = 0; i < stripeCount; i += 2) {
        const float x = -armLengthMeters / 2.0f + (static_cast<float>(i) + 0.5f) * armLengthMeters / stripeCount;
        box(x, 0, 0, armLengthMeters / stripeCount, 0.145f, 0.125f, Color{0.8f, 0.12f, 0.12f});
    }
    box(hingeInArm + 0.1f, 0, 0, 0.35f, 0.22f, 0.22f, navy);  // counterweight
    endPlace();
}

}  // namespace team15
