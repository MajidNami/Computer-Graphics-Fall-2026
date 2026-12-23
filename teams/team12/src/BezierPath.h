#pragma once

#include <array>

#include <glm/glm.hpp>

namespace team12 {

class BezierPath {
public:
    static constexpr int segmentCount = 6;
    using Controls = std::array<glm::vec3, 4>;
    using Waypoints = std::array<glm::vec3, segmentCount>;

    struct Pose {
        glm::vec3 position;
        glm::vec3 tangent;
    };

    void build(const Waypoints& waypoints);
    Pose atDistance(double distance) const;
    double trackingDistance(glm::vec3 target, double fromDistance) const;
    float length() const { return distances_.back(); }
    const Controls& controls(int segment) const { return segments_[segment]; }
    glm::vec3 position(int segment, float t) const;
    glm::vec3 derivative(int segment, float t) const;

private:
    static constexpr int stepsPerSegment = 128;
    static constexpr int sampleCount = segmentCount * stepsPerSegment + 1;
    std::array<Controls, segmentCount> segments_{};
    std::array<glm::vec2, sampleCount> planSamples_{};
    std::array<float, sampleCount> distances_{};
};

}  // namespace team12
