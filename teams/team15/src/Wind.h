#pragma once
// One shared breeze for the whole plot. It pushes the particles and sets how
// far the hanging lanterns sway, so those parts move together.
#include <cmath>

#include <citylab/CityLab.h>

#include "Easing.h"

namespace team15 {

inline constexpr float windBaseMetersPerSecond = 1.0f;
inline constexpr float windGainMetersPerSecond = 3.0f;
inline constexpr float windSlowPeriodSeconds = 11.0f;
inline constexpr float windFastPeriodSeconds = 4.3f;

struct Wind {
    glm::vec3 velocity{0.0f};  // m/s, blows towards +x (along the platform)
    float gust = 0.0f;         // 0 = calm, 1 = strongest gust
};

inline Wind windAt(double timeSeconds) {
    const float t = static_cast<float>(timeSeconds);
    const float slow = std::sin(2.0f * kPi * t / windSlowPeriodSeconds);
    const float fast = std::sin(2.0f * kPi * t / windFastPeriodSeconds + 1.1f);
    Wind w;
    w.gust = std::clamp(0.5f + 0.35f * slow + 0.15f * fast, 0.0f, 1.0f);
    w.velocity = glm::vec3(windBaseMetersPerSecond + windGainMetersPerSecond * w.gust, 0.0f, 0.0f);
    return w;
}

}  // namespace team15
