#include "CoasterPath.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace team13 {
namespace {

// The four level station knots keep the central segment straight and tangent to the platform.
constexpr std::array<glm::vec3, CoasterPath::kSegments> kKnots{{
    {6.5f, kBoardingTrackY, kBoardingTrackZ}, {4.25f, kBoardingTrackY, kBoardingTrackZ},
    {-4.25f, kBoardingTrackY, kBoardingTrackZ}, {-6.5f, kBoardingTrackY, kBoardingTrackZ},
    {-9.55f, 1.32f, 14.1f}, {-10.65f, 2.0f, 7.4f}, {-10.2f, 3.8f, -3.0f}, {-7.5f, 7.2f, -14.0f},
    {0, 9.65f, -20.0f}, {7.5f, 7.2f, -14.0f}, {10.2f, 3.8f, -3.0f},
    {10.65f, 2.0f, 7.4f}, {9.55f, 1.32f, 14.1f}
}};

float rampDistance(float elapsed) {
    const float u = elapsed / kCoasterRampSeconds;
    // Integral of smoothstep(u), converted to metres.
    return kCoasterCruiseMps * kCoasterRampSeconds * u * u * u * (1 - 0.5f * u);
}

} // namespace

glm::vec3 BezierSegment::point(float t) const {
    const float u = 1 - t;
    return u * u * u * control[0] + 3 * t * u * u * control[1] +
           3 * t * t * u * control[2] + t * t * t * control[3];
}

glm::vec3 BezierSegment::derivative(float t) const {
    const float u = 1 - t;
    return 3 * u * u * (control[1] - control[0]) +
           6 * u * t * (control[2] - control[1]) + 3 * t * t * (control[3] - control[2]);
}

void CoasterPath::build() {
    for (int i = 0; i < kSegments; ++i) {
        const auto& previous = kKnots[(i + kSegments - 1) % kSegments];
        const auto& start = kKnots[i];
        const auto& end = kKnots[(i + 1) % kSegments];
        const auto& following = kKnots[(i + 2) % kSegments];
        // Catmull-Rom endpoint tangents are half the span between neighbouring knots.
        // A cubic Bezier handle has one third of the endpoint tangent vector.
        segments_[i].control = {start, start + (end - previous) / 6.0f,
                                end - (following - start) / 6.0f, end};
    }

    cumulative_[0] = 0;
    auto previous = segments_.front().point(0);
    for (std::size_t sample = 1; sample < cumulative_.size(); ++sample) {
        const auto next = atParameter(static_cast<float>(sample) / kSamplesPerSegment).position;
        cumulative_[sample] = cumulative_[sample - 1] + glm::length(next - previous);
        previous = next;
    }
}

RailPose CoasterPath::atParameter(float parameter) const {
    float wrapped = std::fmod(parameter, static_cast<float>(kSegments));
    if (wrapped < 0) wrapped += kSegments;
    if (wrapped >= kSegments) wrapped = 0;
    const int segment = static_cast<int>(wrapped);
    const float t = wrapped - segment;
    return {segments_[segment].point(t), glm::normalize(segments_[segment].derivative(t))};
}

RailPose CoasterPath::atDistance(float meters) const {
    float distance = std::fmod(meters, length());
    if (distance < 0) distance += length();
    if (distance >= length()) distance = 0;
    const auto next = std::upper_bound(cumulative_.begin(), cumulative_.end(), distance);
    const auto hi = std::distance(cumulative_.begin(), next);
    const auto lo = hi - 1;
    const float fraction = (distance - cumulative_[lo]) / (cumulative_[hi] - cumulative_[lo]);
    return atParameter((static_cast<float>(lo) + fraction) / kSamplesPerSegment);
}

float CoasterPath::boardingDistance() const {
    return cumulative_[kBoardingSegment * kSamplesPerSegment + kSamplesPerSegment / 2];
}

float CoasterPath::rideCycleSeconds() const {
    return kCoasterDwellSeconds + length() / kCoasterCruiseMps + kCoasterRampSeconds;
}

float CoasterPath::travelDistance(float cycleSeconds) const {
    if (cycleSeconds <= kCoasterDwellSeconds) return 0;
    const float runningSeconds = cycleSeconds - kCoasterDwellSeconds;
    const float remainingSeconds = rideCycleSeconds() - cycleSeconds;
    if (runningSeconds < kCoasterRampSeconds) return rampDistance(runningSeconds);
    if (remainingSeconds < kCoasterRampSeconds) return length() - rampDistance(remainingSeconds);
    return kCoasterCruiseMps * (runningSeconds - kCoasterRampSeconds / 2);
}

} // namespace team13
