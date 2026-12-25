#include "RailMotion.h"

namespace team15 {
namespace {
constexpr int portalCount = 8;                 // same spacing as the canopy portals in Railway.cpp
constexpr float canopyTrimMeters = 20.0f;      // roof is this much shorter than the platform
constexpr float beamBottomMeters = 4.375f;     // underside of the portal crossbeam
constexpr float beamOffsetZMeters = -2.0f;     // hangs on the track side of the white lights
constexpr float cordLengthMeters = 0.55f;
constexpr float centreOfMassMeters = 0.75f;    // pivot to the middle of the lantern
constexpr float baseSwingDeg = 2.0f;           // swing in a calm
constexpr float gustSwingDeg = 10.0f;          // extra swing at the strongest gust
constexpr float phaseStepRad = 1.1f;           // each lantern starts at a different phase
constexpr Color lanternGlow{0.98f, 0.90f, 0.62f};
}  // namespace

void Lanterns::init(const Layout& l) {
    const float roofLength = l.platformLength() - canopyTrimMeters;
    for (int i = 0; i < count; ++i) {
        // Portals 1..6 of 8 (the two end portals stay free).
        const float x = (roofLength - 5.0f) * ((static_cast<float>(i + 1)) / (portalCount - 1.0f) - 0.5f);
        pivots_[static_cast<size_t>(i)] = glm::vec3(x, beamBottomMeters, l.platformZ() + beamOffsetZMeters);
    }
    // Pendulum period T = 2 pi sqrt(L / g).
    periodSeconds_ = 2.0f * kPi * std::sqrt(centreOfMassMeters / gravityMetersPerSecond2);
    reset();
}

void Lanterns::update(const citylab::Frame& frame, const Wind& wind) {
    const float t = static_cast<float>(frame.time);
    const float amplitude = baseSwingDeg + gustSwingDeg * wind.gust;
    for (int i = 0; i < count; ++i)
        angles_[static_cast<size_t>(i)] =
            amplitude * std::sin(2.0f * kPi * t / periodSeconds_ + phaseStepRad * static_cast<float>(i));
}

void Lanterns::draw() const {
    for (int i = 0; i < count; ++i) {
        const glm::vec3& p = pivots_[static_cast<size_t>(i)];
        place(p.x, p.y, p.z);
        glRotatef(angles_[static_cast<size_t>(i)], 0, 0, 1);  // swing about the beam (pivot is the origin)
        box(0, -cordLengthMeters / 2.0f, 0, 0.03f, cordLengthMeters, 0.03f, navy);
        place(0, -cordLengthMeters - 0.1f, 0);
        cylinder(0, -0.30f, 0, 0.17f, 0.42f, lanternGlow, 8);
        box(0, 0.16f, 0, 0.42f, 0.05f, 0.42f, navy);
        box(0, -0.30f, 0, 0.36f, 0.05f, 0.36f, navy);
        endPlace();
        endPlace();
    }
}

}  // namespace team15
