#pragma once

// The mathematics shared by the phase-2 motions, written by hand (no GLM
// curve or spline helpers): an easing function, a value eased between two
// states, cubic Bezier segments and C1 splines made of them.

#include <vector>

#include <glm/glm.hpp>

namespace team08::anim {

constexpr float kPi = 3.14159265358979f;
constexpr float kDegPerRad = 180.0f / kPi;

// ---- Easing ------------------------------------------------------------------
// Cubic ease-in-out (smoothstep):  e(u) = 3u^2 - 2u^3,  0 <= u <= 1.
// e(0) = 0, e(1) = 1 and e'(u) = 6u - 6u^2 is 0 at both ends, so a motion
// driven by it starts and stops with zero speed (slow in, slow out).
float easeInOut(float u);       // u is clamped to [0, 1]
float easeInOutSlope(float u);  // e'(u)
float easeInOutBend(float u);   // e''(u) = 6 - 12u (0 outside [0, 1])

// A value that moves from one state to another in `duration` seconds with
// easeInOut. retarget() starts a new motion from wherever the value is now,
// so pressing a key in the middle of a motion never makes it jump.
class EasedValue {
public:
    EasedValue(float start, float duration) : from_(start), to_(start), duration_(duration) {}

    void retarget(float to);
    void update(float dt);
    void reset(float start);

    float value() const;
    float target() const { return to_; }

private:
    float from_, to_;
    float elapsed_ = 0.0f;
    float duration_;  // seconds
};

// ---- Cubic Bezier --------------------------------------------------------------
struct CubicBezier {
    glm::vec3 p0, p1, p2, p3;

    // Bernstein form: B(t) = (1-t)^3 P0 + 3(1-t)^2 t P1 + 3(1-t) t^2 P2 + t^3 P3.
    glm::vec3 point(float t) const;
    // The same point by de Casteljau: three rounds of linear interpolation.
    glm::vec3 deCasteljau(float t) const;
    // B'(t) = 3[(1-t)^2 (P1-P0) + 2(1-t)t (P2-P1) + t^2 (P3-P2)]
    glm::vec3 derivative(float t) const;
    // B''(t) = 6[(1-t)(P2 - 2P1 + P0) + t(P3 - 2P2 + P1)]
    glm::vec3 secondDerivative(float t) const;
};

// A knot of a spline: a point the curve passes through and its velocity
// dB/dt there. Two neighbouring segments share the knot and its tangent:
//     segment i:   P0 = K_i,  P1 = K_i + T_i / 3,  P2 = K_i+1 - T_i+1 / 3,  P3 = K_i+1
// so at every joint P3 - P2 of one segment equals Q1 - Q0 of the next
// (= T / 3): the joints are C0 and C1 by construction.
struct Knot {
    glm::vec3 at;
    glm::vec3 tangent;
};

// A path of cubic Bezier segments. A parameter u in [0, segments) picks a
// segment with its integer part and t with its fraction. An arc-length
// table (built once) turns distances along the path into parameters.
class BezierPath {
public:
    void build(const std::vector<Knot>& knots, bool closed);

    int segments() const { return static_cast<int>(segments_.size()); }
    const CubicBezier& segment(int i) const { return segments_[i]; }
    bool closed() const { return closed_; }
    float length() const { return table_.empty() ? 0.0f : table_.back(); }

    glm::vec3 point(float u) const;
    glm::vec3 derivative(float u) const;  // dB/du
    glm::vec3 secondDerivative(float u) const;
    // Signed curvature in the ground plane, positive when the path turns left.
    float groundCurvature(float u) const;

    float wrap(float u) const;                 // closed paths: u modulo the segment count
    float distanceAt(float u) const;           // arc length from the start to u
    float paramAtDistance(float s) const;      // the inverse (s wraps on a closed path)

    // Largest |(P3 - P2) - (Q1 - Q0)| over all joints: 0 means C1 everywhere.
    float largestJointMismatch() const;

    // The curve, its control polygon and its control points (key P), lifted
    // `lift` metres. Unlit lines; the GL state is saved and restored.
    void drawDebug(float lift) const;

private:
    static constexpr int kSamplesPerSegment = 64;
    int locate(float u, float& t) const;  // segment index and local t

    std::vector<CubicBezier> segments_;
    bool closed_ = false;
    std::vector<float> table_;  // arc length at u = k / kSamplesPerSegment
};

}  // namespace team08::anim
