#include "BezierPath.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace team12 {

void BezierPath::build(const Waypoints& waypoints) {
    for (int i = 0; i < segmentCount; ++i) {
        const auto& previous = waypoints[(i + segmentCount - 1) % segmentCount];
        const auto& start = waypoints[i];
        const auto& end = waypoints[(i + 1) % segmentCount];
        const auto& next = waypoints[(i + 2) % segmentCount];
        segments_[i] = {start, start + (end - previous) / 6.0f,
                        end - (next - start) / 6.0f, end};
    }

    distances_[0] = 0.0f;
    auto previous = waypoints.front();
    planSamples_[0] = {previous.x, previous.z};
    int index = 0;
    for (int i = 0; i < segmentCount; ++i) {
        for (int step = 1; step <= stepsPerSegment; ++step) {
            const auto point = position(i, static_cast<float>(step) / stepsPerSegment);
            distances_[index + 1] = distances_[index] + glm::length(point - previous);
            planSamples_[index + 1] = {point.x, point.z};
            previous = point;
            ++index;
        }
    }
}

double BezierPath::trackingDistance(glm::vec3 target, double fromDistance) const {
    constexpr int stride = 4;
    constexpr double travelWeight = 0.12;
    const glm::vec2 targetOnPlan{target.x, target.z};
    double bestCost = std::numeric_limits<double>::infinity();
    double bestDistance = fromDistance;
    for (int i = 0; i + stride < sampleCount; i += stride) {
        const auto start = planSamples_[i];
        const auto chord = planSamples_[i + stride] - start;
        const float u = std::clamp(glm::dot(targetOnPlan - start, chord) / glm::dot(chord, chord), 0.0f, 1.0f);
        const float station = glm::mix(distances_[i], distances_[i + stride], u);
        const auto error = targetOnPlan - (start + u * chord);
        // Prefer useful nearby stations when the two sides of the loop see the ball equally well.
        const double travel = std::remainder(station - fromDistance, length());
        const double cost = glm::dot(error, error) + travelWeight * travel * travel;
        if (cost < bestCost) {
            bestCost = cost;
            bestDistance = fromDistance + travel;
        }
    }
    return bestDistance;
}

glm::vec3 BezierPath::position(int segment, float t) const {
    const auto& b = segments_[segment];
    const auto a0 = b[0] + t * (b[1] - b[0]);
    const auto a1 = b[1] + t * (b[2] - b[1]);
    const auto a2 = b[2] + t * (b[3] - b[2]);
    const auto c0 = a0 + t * (a1 - a0);
    const auto c1 = a1 + t * (a2 - a1);
    return c0 + t * (c1 - c0);
}

glm::vec3 BezierPath::derivative(int segment, float t) const {
    const auto& b = segments_[segment];
    const float s = 1.0f - t;
    return 3.0f * (s * s * (b[1] - b[0])
                 + 2.0f * s * t * (b[2] - b[1])
                 + t * t * (b[3] - b[2]));
}

BezierPath::Pose BezierPath::atDistance(double distance) const {
    if (length() <= 0.0f) {
        return {position(0, 0.0f), derivative(0, 0.0f)};
    }
    const double remainder = std::fmod(distance, length());
    const double wrapped = remainder < 0.0 ? remainder + length() : remainder;
    const int upper = static_cast<int>(std::upper_bound(distances_.begin(), distances_.end(), wrapped)
                                       - distances_.begin());
    if (upper == sampleCount) {
        return {position(0, 0.0f), derivative(0, 0.0f)};
    }
    const int lower = upper - 1;
    const float fraction = static_cast<float>((wrapped - distances_[lower])
                                              / (distances_[upper] - distances_[lower]));
    const int segment = lower / stepsPerSegment;
    const float t = (static_cast<float>(lower % stepsPerSegment) + fraction) / stepsPerSegment;
    return {position(segment, t), derivative(segment, t)};
}

}  // namespace team12
