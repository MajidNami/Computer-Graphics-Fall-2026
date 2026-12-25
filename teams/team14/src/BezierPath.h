#pragma once

#include <vector>

#include <citylab/CityLab.h>

namespace team14 {

struct CubicBezier {
    glm::vec3 p0{0.0f}, p1{0.0f}, p2{0.0f}, p3{0.0f};

    glm::vec3 evalDeCasteljau(float t) const;
    glm::vec3 evalDerivative(float t) const;
};

struct PathSample {
    glm::vec3 position{0.0f};
    glm::vec3 tangent{0.0f, 0.0f, 1.0f};
};

// Converts Catmull-Rom waypoints to C1-continuous cubic Bezier segments.
std::vector<CubicBezier> catmullRomToBezier(const std::vector<glm::vec3>& waypoints, bool closed);

class BezierPath {
public:
    void build(const std::vector<glm::vec3>& waypoints, bool closed);

    // Uniform-t sampling across all segments: u in [0, 1).
    PathSample sampleUniform(float u) const;
    // Constant-speed arc-length sampling (Bonus 2): distance s in metres.
    PathSample sampleByDistance(float distanceMeters) const;
    float totalLength() const { return totalLength_; }
    glm::vec3 segmentPoint(size_t segIndex, float t) const;

    const std::vector<CubicBezier>& segments() const { return segments_; }
    void drawDebug(bool showPath) const;

private:
    struct LutEntry {
        float dist = 0.0f;
        size_t seg = 0;
        float t = 0.0f;
    };

    void buildArcLengthLut();

    std::vector<CubicBezier> segments_;
    std::vector<LutEntry> lut_;
    float totalLength_ = 0.0f;
    bool closed_ = true;
};

}  // namespace team14
