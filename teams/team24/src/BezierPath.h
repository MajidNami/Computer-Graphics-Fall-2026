#pragma once

// Phase 2 - cubic Bezier paths built from scratch (no GLM spline helpers).
//
// A path is a list of cubic segments. Segment i has control points P0..P3. The path is C1 at a joint
// when  P3(i) == P0(i+1)  (C0)  and  P3(i) - P2(i) == P1(i+1) - P0(i+1)  (same tangent vector).
// Catmull-Rom input points are converted to such segments, so C1 holds by construction.

#include <array>
#include <vector>

#include <glm/glm.hpp>

namespace team24 {

struct BezierSegment {
    std::array<glm::vec3, 4> p{};  // P0, P1, P2, P3
};

class BezierPath {
public:
    // Bernstein form:  B(t) = (1-t)^3 P0 + 3 (1-t)^2 t P1 + 3 (1-t) t^2 P2 + t^3 P3
    static glm::vec3 evaluate(const BezierSegment& s, float t);
    // De Casteljau: three lerps, two lerps, one lerp. Same point as evaluate(); fills `levels` when given.
    static glm::vec3 deCasteljau(const BezierSegment& s, float t, std::vector<glm::vec3>* levels = nullptr);
    // B'(t) = 3 [(1-t)^2 (P1-P0) + 2 (1-t) t (P2-P1) + t^2 (P3-P2)]
    static glm::vec3 derivative(const BezierSegment& s, float t);

    // Closed Catmull-Rom spline through `points` (>= 4), each span converted to one Bezier segment:
    //   P0 = Pi,  P1 = Pi + (Pi+1 - Pi-1) / 6,  P2 = Pi+1 - (Pi+2 - Pi) / 6,  P3 = Pi+1   (indices wrap).
    static BezierPath closedCatmullRom(const std::vector<glm::vec3>& points);

    // Builds the table used for constant-speed travel (call once after the segments are set).
    void buildArcLengthTable();

    int segmentCount() const { return static_cast<int>(segments_.size()); }
    const BezierSegment& segment(int i) const { return segments_[static_cast<size_t>(i)]; }
    float totalLength() const { return totalLength_; }

    // A position on the path from "global t" in [0, segmentCount): integer part = segment.
    glm::vec3 positionAtT(float globalT) const;
    glm::vec3 tangentAtT(float globalT) const;  // unnormalised B'(t)
    // The same from DISTANCE travelled in metres (wraps round): uniform speed for uniform distance.
    float tAtDistance(float metres) const;

    // Largest |tangent difference| / |P3 - P2| over all joints, and the largest joint gap (0 = C1).
    // Used by the self-test in init() to prove the continuity numerically.
    void joinErrors(float& positionGap, float& tangentGap) const;

    // Draws the curve and its control polygon as lines (call with lighting off).
    void drawOverlay() const;

private:
    std::vector<BezierSegment> segments_;
    // cumulative arc length at kSamplesPerSegment + 1 sample points of every segment
    std::vector<float> cumulative_;
    float totalLength_ = 0.0f;
    static constexpr int kSamplesPerSegment = 48;
};

}  // namespace team24
