#include "RailMotion.h"

namespace team15 {
namespace {
constexpr float mastHeightMeters = 7.4f;
constexpr float armLengthMeters = 2.2f;
constexpr float armDropDeg = 45.0f;  // stop = level, proceed = 45 degrees down
constexpr float behindTrackMeters = 4.2f;
constexpr float mastXFraction = 0.65f;
constexpr Color signalRed{0.80f, 0.12f, 0.12f};
constexpr Color signalGreen{0.15f, 0.65f, 0.25f};
}  // namespace

void Semaphore::init(const Layout& l) {
    base_ = glm::vec3(l.x(mastXFraction), 0.0f, l.trackZ() - behindTrackMeters);
    reset();
}

void Semaphore::draw() const {
    box(base_.x, 0.15f, base_.z, 1.0f, 0.3f, 1.0f, paving);
    cylinder(base_.x, 0.3f, base_.z, 0.13f, mastHeightMeters - 0.3f, steel, 8);
    box(base_.x, mastHeightMeters + 0.1f, base_.z, 0.34f, 0.2f, 0.34f, navy);
    // Lamp box under the arm; its lens follows the arm (red = stop, green = proceed).
    const bool proceed = cycleValue_ > 0.5f;
    box(base_.x, mastHeightMeters - 1.7f, base_.z + 0.22f, 0.5f, 0.8f, 0.3f, navy);
    box(base_.x, mastHeightMeters - 1.7f, base_.z + 0.39f, 0.26f, 0.26f, 0.06f, proceed ? signalGreen : signalRed);

    // The arm pivots at its mast end, not at its centre.
    const float pivotInArm = -armLengthMeters / 2.0f + 0.15f;
    place(base_.x + 0.15f + armLengthMeters / 2.0f - 0.15f, mastHeightMeters - 0.35f, base_.z + 0.2f);
    glTranslatef(pivotInArm, 0, 0);                       // T(p): pivot back to the mast
    glRotatef(-armDropDeg * cycleValue_, 0, 0, 1);        // R: arm drops about the pivot
    glTranslatef(-pivotInArm, 0, 0);                      // T(-p): pivot to the origin
    box(0, 0, 0, armLengthMeters, 0.38f, 0.07f, signalRed);
    box(armLengthMeters / 2.0f - 0.45f, 0, 0.04f, 0.18f, 0.38f, 0.02f, white);  // white band
    box(pivotInArm - 0.05f, 0, 0, 0.14f, 0.5f, 0.12f, navy);                  // pivot boss
    endPlace();
}

}  // namespace team15
