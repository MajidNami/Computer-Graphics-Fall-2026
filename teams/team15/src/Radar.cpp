#include "PlazaMotion.h"
#include "Easing.h"

namespace team15 {
namespace {
// Tower roof in plot space: Station.cpp::controlTower places the roof slab at
// y = 10 with a 0.5 m thickness, on a tower placed at y = 0.02.
constexpr float groundOffsetMeters = 0.02f;
constexpr float roofTopMeters = 10.25f;
constexpr float roofCornerMeters = 3.3f;
constexpr float yawDegPerSecond = 72.0f;     // 12 turns per minute
constexpr float pitchCentreDeg = 25.0f;
constexpr float pitchAmplitudeDeg = 15.0f;   // nods between 10 and 40 degrees
constexpr float pitchPeriodSeconds = 8.0f;
constexpr float pedestalHeightMeters = 0.7f;
constexpr float turntableHeightMeters = 0.25f;
constexpr float axleHeightMeters = 1.55f;
constexpr float panelWidthMeters = 2.6f;
constexpr float panelHeightMeters = 1.4f;
}  // namespace

void Radar::init(const Layout& l) {
    base_ = glm::vec3(l.towerX() + roofCornerMeters, groundOffsetMeters + roofTopMeters, l.towerZ() + roofCornerMeters);
    reset();
}

void Radar::update(const citylab::Frame& frame) {
    const float t = static_cast<float>(frame.time);
    yawDeg_ = std::fmod(yawDegPerSecond * t, 360.0f);
    pitchDeg_ = pitchCentreDeg + pitchAmplitudeDeg * std::sin(2.0f * kPi * t / pitchPeriodSeconds);
}

void Radar::draw() const {
    // Level 1: fixed pedestal on the roof.
    place(base_.x, base_.y, base_.z);
    cylinder(0, 0, 0, 0.55f, pedestalHeightMeters, steel, 12);
    // Level 2: turntable, joint 1 turns it about the vertical axis.
    place(0, pedestalHeightMeters, 0);
    glRotatef(yawDeg_, 0, 1, 0);
    cylinder(0, 0, 0, 0.75f, turntableHeightMeters, navy, 12);
    for (const float side : {-1.0f, 1.0f})
        box(side * (panelWidthMeters / 2.0f + 0.14f), turntableHeightMeters + axleHeightMeters / 2.0f, 0, 0.16f,
            axleHeightMeters, 0.3f, steel);
    // Level 3: antenna panel, joint 2 nods it about the horizontal axle.
    place(0, turntableHeightMeters + axleHeightMeters, 0);
    glRotatef(pitchDeg_, 1, 0, 0);
    box(0, 0, 0, panelWidthMeters, panelHeightMeters, 0.14f, white);
    box(0, 0, -0.14f, panelWidthMeters - 0.3f, panelHeightMeters - 0.3f, 0.14f, steel);
    box(0, panelHeightMeters / 2.0f + 0.06f, 0.05f, panelWidthMeters, 0.1f, 0.24f, navy);
    box(0, 0, 0.6f, 0.14f, 0.14f, 1.1f, steel);  // feed arm
    box(0, 0, 1.2f, 0.34f, 0.34f, 0.18f, yellow);
    endPlace();
    endPlace();
    endPlace();
}

}  // namespace team15
