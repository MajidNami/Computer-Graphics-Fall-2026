#pragma once
// Cubic Bezier curves and closed paths made of several of them. Points are
// computed here with the Bernstein form (no GLM curve helpers).

#include "Config.h"

namespace team02 {

// One cubic segment with control points p0..p3.
struct CubicBezier {
    glm::vec3 p0, p1, p2, p3;

    // B(t) = (1-t)^3 p0 + 3 (1-t)^2 t p1 + 3 (1-t) t^2 p2 + t^3 p3,  t in [0, 1]
    glm::vec3 point(float t) const;

    // B'(t) = 3 (1-t)^2 (p1-p0) + 6 (1-t) t (p2-p1) + 3 t^2 (p3-p2)
    // Not normalised: its direction is the direction of travel.
    glm::vec3 derivative(float t) const;
};

// A closed loop of cubic segments, one per anchor. Segment i runs from anchor i
// to anchor i+1 (the last one back to anchor 0).
//
// C1 joins: at every anchor A the incoming handle and the outgoing handle are
// A -/+ T, with the same T = (next - previous) / 6. So the anchor is the
// midpoint of P2 and Q1 (and the three are collinear), which makes the
// velocity equal on both sides of the join, also where the last segment
// meets the first.
class BezierLoop {
public:
    void build(const std::vector<glm::vec3>& anchors);

    int segmentCount() const { return static_cast<int>(segments_.size()); }
    const CubicBezier& segment(int i) const { return segments_[i]; }

    // u runs through [0, segmentCount()): the integer part picks the segment,
    // the fraction is its parameter t. u wraps round at segmentCount().
    glm::vec3 point(float u) const;
    glm::vec3 derivative(float u) const;

    // Polyline length (m) and the worst join mismatch |B'_end - B'_start| (m per unit t).
    float length(int samplesPerSegment = 64) const;
    float worstJoinError() const;

private:
    void locate(float u, int& index, float& t) const;
    std::vector<CubicBezier> segments_;
};

}  // namespace team02
