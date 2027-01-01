#include "BookRoute.h"

#include <algorithm>
#include <cmath>

namespace team03 {

glm::vec2 BookRouteSegment::point(float u) const {
    const float v = 1.0f - u;
    return (v * v * v) * control[0] + (3.0f * v * v * u) * control[1] +
           (3.0f * v * u * u) * control[2] + (u * u * u) * control[3];
}

glm::vec2 BookRouteSegment::derivative(float u) const {
    const float v = 1.0f - u;
    return (3.0f * v * v) * (control[1] - control[0]) + (6.0f * v * u) * (control[2] - control[1]) +
           (3.0f * u * u) * (control[3] - control[2]);
}

void BookRoute::init() {
    const std::array<glm::vec2, SegmentCount> stops = {
        glm::vec2{-6, 0}, {-3, -5}, {4, -5}, {7, 0}, {3, 5}, {-3, 5},
    };

    // Convert the closed Catmull--Rom path to cubic Bezier control points.
    for (std::size_t i = 0; i < SegmentCount; ++i) {
        const auto& previous = stops[(i + SegmentCount - 1) % SegmentCount];
        const auto& start = stops[i];
        const auto& end = stops[(i + 1) % SegmentCount];
        const auto& next = stops[(i + 2) % SegmentCount];
        segments_[i].control = {start, start + (end - previous) / 6.0f, end - (next - start) / 6.0f, end};
    }

    distances_[0] = 0.0f;
    for (std::size_t i = 0; i < SegmentCount; ++i) {
        glm::vec2 previous = segments_[i].control.front();
        for (std::size_t j = 1; j <= SamplesPerSegment; ++j) {
            const glm::vec2 point = segments_[i].point(static_cast<float>(j) / SamplesPerSegment);
            const std::size_t index = i * SamplesPerSegment + j;
            distances_[index] = distances_[index - 1] + glm::length(point - previous);
            previous = point;
        }
    }
}

BookRoutePose BookRoute::sampleAtDistance(double metres) const {
    double distance = std::fmod(metres, static_cast<double>(length()));
    if (distance < 0.0) {
        distance += length();
    }
    const auto upper = std::upper_bound(distances_.begin() + 1, distances_.end(), distance);
    if (upper == distances_.end()) {
        return {segments_.front().control.front(), segments_.front().derivative(0.0f)};
    }
    const std::size_t index = static_cast<std::size_t>(upper - distances_.begin() - 1);
    const std::size_t segment = index / SamplesPerSegment;
    const float fraction = static_cast<float>((distance - distances_[index]) /
                                              (distances_[index + 1] - distances_[index]));
    const float u = (static_cast<float>(index % SamplesPerSegment) + fraction) / SamplesPerSegment;
    return {segments_[segment].point(u), segments_[segment].derivative(u)};
}

}  // namespace team03
