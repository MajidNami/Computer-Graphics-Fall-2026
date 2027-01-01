#pragma once

// Phase 2, bonus 1 (periodic motion): sale banners hanging from brackets on
// the boulevard lamp posts sway in the wind about their top edge:
//
//     angle_i(t) = c + A sin(2 pi t / T + phi_i),   c = 0, A = 9 degrees, T = 3.4 s
//
// phi_i grows along the boulevard, so a gust seems to travel from the gate
// to the mall. There are 10 banners, each with its own phase.

#include "Layout.h"

namespace team08 {

constexpr float kBannerAmplitudeDegrees = 9.0f;  // A
constexpr float kBannerPeriodSeconds = 3.4f;     // T
constexpr float kBannerPhasePerMetre = 0.12f;    // phi_i = 0.12 rad/m * (distance from the gate) + side offset

class SwayingBanners {
public:
    void update(float dt) { time_ += dt; }
    void reset() { time_ = 0.0f; }
    void draw(const SiteLayout& layout) const;

    // The angle of a banner on a lamp at plot depth z, on side -1 or +1.
    float angleDegrees(float z, float side, float halfDepth) const;

private:
    float time_ = 0.0f;  // seconds
};

}  // namespace team08
