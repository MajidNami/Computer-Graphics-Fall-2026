#pragma once
// Cubic Bezier paths made of several segments, built by hand (no GLM curves).
// Points come from the de Casteljau algorithm, the direction of travel from
// the derivative B'(t), and constant speed from an arc-length table.
#include <vector>

#include "Layout.h"

namespace team15 {

struct CubicSegment {
    glm::vec3 p0, p1, p2, p3;
};

// B(t) by three levels of linear interpolation (de Casteljau).
glm::vec3 deCasteljau(const CubicSegment& s, float t);

// B'(t) = 3[(1-t)^2 (P1-P0) + 2(1-t)t (P2-P1) + t^2 (P3-P2)].
glm::vec3 cubicDerivative(const CubicSegment& s, float t);

struct PathSample {
    glm::vec3 position{0.0f};
    glm::vec3 tangent{1.0f, 0.0f, 0.0f};  // unit vector, direction of motion
};

class BezierPath {
public:
    explicit BezierPath(bool closed = false) : closed_(closed) {}

    // Turns points into one cubic segment per point pair (Catmull-Rom spline).
    static BezierPath fromCatmullRom(const std::vector<glm::vec3>& points, bool closed);

    void add(const CubicSegment& s) { segments_.push_back(s); }
    void buildLengthTable(int stepsPerSegment = 256);

    bool closed() const { return closed_; }
    float length() const { return length_; }
    const std::vector<CubicSegment>& segments() const { return segments_; }

    // u in [0, segmentCount): the integer part picks the segment, the rest is t.
    PathSample atParameter(float u) const;
    // Equal steps in distance, so the speed along the path is constant.
    PathSample atDistance(float meters) const;

    // C1 at every joint: P3 == Q0 and P3 - P2 == Q1 - Q0 (also last to first when closed).
    bool isC1(float tolerance = 1e-4f) const;

private:
    std::vector<CubicSegment> segments_;
    std::vector<float> cumulative_;  // arc length at each sample
    int steps_ = 256;
    float length_ = 0.0f;
    bool closed_;
};

// Heading, climb and lean of something that flies along a path at speed v.
struct PathPose {
    float yawDeg = 0.0f;    // rotation about y that turns the model front (+x) to the path direction
    float pitchDeg = 0.0f;  // positive when climbing
    float bankDeg = 0.0f;   // positive leans to the left: tan(bank) = v^2 * curvature / g
};
PathPose poseOnPath(const BezierPath& path, float distanceMeters, float speedMetersPerSecond);

// Draws the curve and its control polygon (lit off, so the colours stay flat).
void drawPathGuide(const BezierPath& path, Color curve, Color polygon);

}  // namespace team15
