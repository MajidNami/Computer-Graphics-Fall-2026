// Flags point downwind (same Wind as the spray) and swing around it:
//   yaw_i(t) = downwind + A sin(2 pi t / T + phi_i),   phi_i = i pi / 2
// The cloth is four hinged strips; each folds a little later than the one
// before it, so a wave runs from the pole to the free end.
#include "Flags.h"

#include <cmath>

#include "Draw.h"
#include "Motion.h"

namespace team09 {
namespace {

using namespace palette;

constexpr float kSwingDeg = 10.0f;        // A, at the mean wind speed
constexpr float kSwingPeriodS = 3.2f;     // T
constexpr float kFoldDeg = 12.0f;         // ripple of each strip
constexpr float kFoldPeriodS = 1.1f;
constexpr float kFoldLag = 0.9f;          // radians of phase between neighbour strips
constexpr float kMeanWind = 2.5f;         // m/s
constexpr float kClothLength = 1.1f, kClothHeight = 0.7f;
constexpr float kClothBottomY = 6.1f;     // on the 7 m pole
constexpr Color kFlagColors[Flags::kCount] = {
    {0.80f, 0.15f, 0.15f}, {0.15f, 0.30f, 0.65f}, {0.95f, 0.80f, 0.20f}, {0.95f, 0.95f, 0.95f}};

}  // namespace

void Flags::init(citylab::Context& ctx) {
    (void)ctx;
    reset();
}

void Flags::reset() { pose(0.0f); }

void Flags::update(const citylab::Frame& frame) { pose(frame.time); }

void Flags::pose(float t) {
    const glm::vec3 w = wind_ ? wind_->velocity() : glm::vec3(1.0f, 0.0f, 0.0f);
    const float gust = wind_ ? wind_->speed() / kMeanWind : 1.0f;      // stronger wind, livelier flag
    const float downwind = glm::degrees(std::atan2(-w.z, w.x));        // turns local +x onto the wind
    for (int i = 0; i < kCount; ++i) {
        const float phase = i * kPi * 0.5f;
        yawDeg_[i] = wave(t, downwind, kSwingDeg * gust, kSwingPeriodS, phase);
        for (int k = 0; k < kStrips; ++k)
            foldDeg_[i][k] = wave(t, 0.0f, kFoldDeg * gust, kFoldPeriodS, phase - k * kFoldLag);
    }
}

void Flags::draw(const citylab::Context& ctx) const {
    (void)ctx;
    const float strip = kClothLength / kStrips;
    for (int i = 0; i < kCount && i < static_cast<int>(poles_.size()); ++i) {
        glPushMatrix();
        glTranslatef(poles_[i].x, kClothBottomY + kClothHeight * 0.5f, poles_[i].z);  // on the pole
        glRotatef(yawDeg_[i], 0.0f, 1.0f, 0.0f);                                     // fly downwind
        for (int k = 0; k < kStrips; ++k) {
            glRotatef(foldDeg_[i][k], 0.0f, 1.0f, 0.0f);   // hinge at the strip's leading edge
            block(kFlagColors[i], strip * 0.5f, 0.0f, 0.0f, strip + 0.01f, kClothHeight, 0.02f);
            glTranslatef(strip, 0.0f, 0.0f);               // the next strip hangs on this one's end
        }
        glPopMatrix();
    }
}

void Flags::onKey(int key) { (void)key; }

}  // namespace team09
