// Closed path of cubic Bezier segments for the hotel shuttle. Points are
// computed with our own de Casteljau algorithm (no GLM curve functions).
#pragma once

#include <vector>

#include <citylab/CityLab.h>

namespace team09 {

class BezierPath {
public:
    struct Segment {
        glm::vec2 p[4];  // control points in the plot's xz plane
    };

    void init(citylab::Context& ctx);
    void update(const citylab::Frame& frame);
    void draw(const citylab::Context& ctx) const;  // the curve and its control polygon, after P
    void reset();
    void onKey(int key);  // P: show / hide the path

    // de Casteljau: the point B(t) and, from the last level, the derivative B'(t).
    static glm::vec2 deCasteljau(const Segment& s, float t, glm::vec2* derivative = nullptr);

    // Walking the path by distance (arc length), for constant speed.
    float length() const { return table_.back(); }
    glm::vec2 point(float s) const;
    glm::vec2 direction(float s) const;   // unit tangent, from the derivative
    float speedLimit(float s) const;       // m/s allowed by the curvature at s
    float distanceTo(const glm::vec2& p) const;  // arc length of the path point nearest p

    glm::vec2 pointAtParameter(float u) const;
    glm::vec2 directionAtParameter(float u) const;
    float parameterAt(float s) const;
    float distanceAt(float u) const;


    int segmentCount() const { return static_cast<int>(segments_.size()); }
    const Segment& segment(int i) const { return segments_[i]; }

private:
    void locate(float s, int* seg, float* t) const;  // arc length -> segment and parameter

    std::vector<Segment> segments_;
    std::vector<float> table_;  // arc length at each sample (kSamples per segment)
    std::vector<float> limit_;  // speed limit at each sample
    bool show_ = false;
};

}  // namespace team09
