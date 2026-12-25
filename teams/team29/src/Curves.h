#pragma once

// Cubic Bezier curves, closed Catmull-Rom to Bezier conversion (C1 continuous),
// de Casteljau evaluation, analytical tangent derivatives, and arc-length
// parameterization for constant-speed motion. No GLM spline helpers are used.

#include <vector>

#include <citylab/CityLab.h>

namespace team29 {

struct CubicBezier {
    glm::vec3 p0{0.0f};
    glm::vec3 p1{0.0f};
    glm::vec3 p2{0.0f};
    glm::vec3 p3{0.0f};

    // Evaluates B(t) for t in [0, 1] using de Casteljau's algorithm.
    glm::vec3 evaluateDeCasteljau(float t) const;

    // Analytical first derivative B'(t) for t in [0, 1].
    glm::vec3 derivative(float t) const;
};

class BezierPath {
public:
    // Builds a closed C1 cubic Bezier loop passing through all waypoints via
    // uniform Catmull-Rom spline conversion (tau = 0.5).
    static BezierPath fromClosedCatmullRom(const std::vector<glm::vec3>& waypoints);

    float totalLength() const { return totalLength_; }
    size_t segmentCount() const { return segments_.size(); }
    const std::vector<CubicBezier>& segments() const { return segments_; }
    const std::vector<glm::vec3>& waypoints() const { return waypoints_; }

    // Constant-speed sampling by arc length s in [0, totalLength) (wraps).
    void sampleByDistance(float distance, glm::vec3& position, glm::vec3& tangent) const;

    // Uniform-parameter sampling by u in [0, 1) across all segments (wraps).
    void sampleByUniformT(float u, glm::vec3& position, glm::vec3& tangent) const;

    // Draws the smooth curve, control polygon, control points, and a small
    // verification sphere at B(highlightT) on highlightSegment.
    void drawDebug(int highlightSegment = 0, float highlightT = 0.5f) const;

private:
    struct ArcSample {
        int segment = 0;
        float t = 0.0f;
        float s = 0.0f;
    };

    void buildArcLengthTable();

    std::vector<glm::vec3> waypoints_;
    std::vector<CubicBezier> segments_;
    std::vector<ArcSample> arcTable_;
    float totalLength_ = 0.0f;
};

}  // namespace team29
