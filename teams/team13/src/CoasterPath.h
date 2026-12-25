#pragma once

#include <array>
#include <glm/glm.hpp>

namespace team13 {

constexpr float kBoardingTrackY = 1.15f;
constexpr float kBoardingTrackZ = 16.2f;
constexpr int kCoasterCars = 4;
constexpr float kCarSpacingM = 2.2f;
constexpr float kCoasterDwellSeconds = 6.0f;
constexpr float kCoasterCruiseMps = 6.0f;
constexpr float kCoasterRampSeconds = 2.5f;
constexpr float kCoasterRampDistanceM = kCoasterCruiseMps * kCoasterRampSeconds / 2;

struct RailPose {
    glm::vec3 position{};
    glm::vec3 forward{1, 0, 0};
};

struct BezierSegment {
    std::array<glm::vec3, 4> control;
    glm::vec3 point(float t) const;
    glm::vec3 derivative(float t) const;
};

class CoasterPath {
public:
    static constexpr int kSegments = 13;
    static constexpr int kBoardingSegment = 1;
    static constexpr int kProofSegment = 6;

    void build();
    RailPose atParameter(float parameter) const;
    RailPose atDistance(float meters) const;
    float boardingDistance() const;
    float length() const { return cumulative_.back(); }
    float rideCycleSeconds() const;
    float travelDistance(float cycleSeconds) const;
    const auto& segments() const { return segments_; }

private:
    static constexpr int kSamplesPerSegment = 64;
    std::array<BezierSegment, kSegments> segments_{};
    std::array<float, kSegments * kSamplesPerSegment + 1> cumulative_{};
};

} // namespace team13
