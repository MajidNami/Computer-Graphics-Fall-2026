#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <string>

namespace team13 {

constexpr float kPi = 3.141592654f;
constexpr float kWheelStartDegrees = 8.0f;
constexpr float kWheelDegreesPerSecond = 10.0f;
constexpr float kCarouselDegreesPerSecond = -21.0f;
constexpr float kHorseTravelAmplitudeM = 0.30f;
constexpr float kHorseCycleSeconds = 3.2f;
constexpr int kHorseCount = 12;

inline float wrappedAngle(double seconds, float degreesPerSecond) {
    return static_cast<float>(std::fmod(seconds * degreesPerSecond, 360.0));
}

inline float smoothstep(float u) {
    return u * u * (3.0f - 2.0f * u);
}

inline float interpolate(float a, float b, float u) {
    return a + (b - a) * u;
}

inline float horseHeight(double seconds, int horse) {
    const double cycle = std::fmod(seconds / kHorseCycleSeconds, 1.0);
    const float phase = 2 * kPi * static_cast<float>(cycle + static_cast<double>(horse) / kHorseCount);
    return kHorseTravelAmplitudeM * std::sin(phase);
}

struct GateMotion {
    static constexpr float kOpenDegrees = 82.0f;
    static constexpr float kNarrowDegrees = 36.0f;
    static constexpr float kTravelSeconds = 2.0f;

    void update(float dt, bool toggle) {
        if (toggle) {
            elapsed_ = 0;
            start_ = angle;
            startSpeed_ = speed_;
            target_ = target_ == kOpenDegrees ? kNarrowDegrees : kOpenDegrees;
        }
        elapsed_ = std::min(kTravelSeconds, elapsed_ + dt);
        const float u = elapsed_ / kTravelSeconds;
        // Cubic Hermite keeps the current velocity on a reversal and ends at rest.
        const float carry = u * (1 - u) * (1 - u);
        angle = interpolate(start_, target_, smoothstep(u)) + carry * kTravelSeconds * startSpeed_;
        speed_ = (target_ - start_) * 6 * u * (1 - u) / kTravelSeconds +
                 startSpeed_ * (1 - u) * (1 - 3 * u);
    }

    float angle = kOpenDegrees;

private:
    float elapsed_ = kTravelSeconds;
    float start_ = kOpenDegrees;
    float target_ = kOpenDegrees;
    float speed_ = 0;
    float startSpeed_ = 0;
};

class BoardingBoom {
public:
    bool load(const std::string& path);
    float angle(float seconds) const;

private:
    struct Keyframe {
        float seconds;
        float degrees;
    };

    std::array<Keyframe, 4> keyframes_{{{0, 18}, {1.5f, 70}, {4.5f, 70}, {6, 18}}};
};

} // namespace team13
